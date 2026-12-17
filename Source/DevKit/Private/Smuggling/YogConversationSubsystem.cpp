#include "Smuggling/YogConversationSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Character/PlayerCharacterBase.h"
#include "Character/YogPlayerControllerBase.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Smuggling/YogNpcCharacter.h"
#include "Smuggling/YogReputationSubsystem.h"
#include "Smuggling/YogSmugglingRules.h"
#include "System/YogBubbleSubsystem.h"
#include "System/YogSettings.h"
#include "Trade/YogTradeComponent.h"
#include "UI/YogConversationWidget.h"
#include "UI/YogDemandBoardWidget.h"

#define LOCTEXT_NAMESPACE "YogConversation"

// Guards against Line rows whose failing conditions skip into each other in a cycle.
static constexpr int32 GConversationMaxSkipDepth = 32;

// Longer than any real conversation; the bubble is dismissed by hand, never by its timer.
static constexpr float GConversationBubbleSeconds = 3600.f;

static const FName& Conversation_EndName()
{
	static const FName Name(TEXT("End"));
	return Name;
}

// Not a table row: the answer a UYogTradeComponent adds to a line. Choose handles it before any row lookup.
static const FName& Conversation_TradeChoiceId()
{
	static const FName Name(TEXT("__Trade"));
	return Name;
}

// Added next to the Trade answer on a closing line, so the player can still walk away.
static const FName& Conversation_LeaveChoiceId()
{
	static const FName Name(TEXT("__Leave"));
	return Name;
}

UYogConversationSubsystem* UYogConversationSubsystem::GetConversationSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UYogConversationSubsystem>() : nullptr;
}

bool UYogConversationSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UYogConversationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReloadTables();
}

void UYogConversationSubsystem::Deinitialize()
{
	if (AYogPlayerControllerBase* PC = HeldController.Get())
	{
		PC->OnInteractPressedRaw.Remove(InteractHandle);
	}
	InteractHandle.Reset();
	HeldController.Reset();
	ConversationWidget = nullptr;
	DemandBoardWidget = nullptr;
	bActive = false;
	BoardNpc = NAME_None;
	Super::Deinitialize();
}

void UYogConversationSubsystem::ReloadTables()
{
	Rows.Reset();
	EntriesByConversation.Reset();
	ChoicesByParent.Reset();

	const UYogSettings* Settings = UYogSettings::Get();
	UDataTable* Table = Settings ? Settings->DialogueTable.LoadSynchronous() : nullptr;
	if (!Table)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("No DialogueTable set in Project Settings > Yog > Smuggling."));
		return;
	}
	if (Table->GetRowStruct() != FYogDialogueRow::StaticStruct())
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("DialogueTable %s does not use FYogDialogueRow."), *GetNameSafe(Table));
		return;
	}

	Table->ForeachRow<FYogDialogueRow>(TEXT("YogDialogue"), [this](const FName& RowName, const FYogDialogueRow& Source)
	{
		FDialogueRow Row;
		Row.RowId = RowName;
		Row.Conversation = Source.Conversation;
		Row.Type = Source.Type;
		Row.Speaker = Source.Speaker;
		Row.Text = Source.Text;
		Row.Next = Source.Next;

		FString Error;
		if (!YogSmuggling::ParseConditions(Source.Condition, Row.Conditions, Error))
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Dialogue '%s' dropped, Condition: %s"), *RowName.ToString(), *Error);
			return;
		}
		if (!YogSmuggling::ParseEffects(Source.Effects, Row.Effects, Error))
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Dialogue '%s' dropped, Effects: %s"), *RowName.ToString(), *Error);
			return;
		}

		if (Row.Type == EYogDialogueRowType::Entry)
		{
			EntriesByConversation.FindOrAdd(Row.Conversation).Add(RowName);
		}
		else if (Row.Type == EYogDialogueRowType::Choice)
		{
			ChoicesByParent.FindOrAdd(Source.Parent).Add(RowName);
		}
		Rows.Add(RowName, MoveTemp(Row));
	});

	for (const TPair<FName, FDialogueRow>& Pair : Rows)
	{
		const FName Next = Pair.Value.Next;
		if (Next.IsNone() || Next == Conversation_EndName())
		{
			continue;
		}
		const FDialogueRow* Target = Rows.Find(Next);
		if (!Target || Target->Type != EYogDialogueRowType::Line)
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Dialogue '%s' Next '%s' is not a Line row; the conversation will close there."),
				*Pair.Key.ToString(), *Next.ToString());
		}
	}
	for (const TPair<FName, TArray<FName>>& Pair : ChoicesByParent)
	{
		const FDialogueRow* Parent = Rows.Find(Pair.Key);
		if (!Parent || Parent->Type != EYogDialogueRowType::Line)
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Dialogue choices under '%s' have no Line row to attach to."), *Pair.Key.ToString());
		}
	}

	UE_LOG(LogYogSmuggling, Log, TEXT("Loaded %d dialogue row(s) in %d conversation(s)."), Rows.Num(), EntriesByConversation.Num());
}

// ---- Conversation ----

bool UYogConversationSubsystem::StartConversationWithNpc(FName Npc, AActor* NpcActor)
{
	const UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(this);
	const FYogNpcRow* NpcRow = Reputation ? Reputation->FindNpc(Npc) : nullptr;
	if (!NpcRow || NpcRow->Conversation.IsNone())
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("NPC '%s' has no row or no Conversation in the NPC table."), *Npc.ToString());
		return false;
	}
	return StartConversation(NpcRow->Conversation, Npc, NpcActor);
}

bool UYogConversationSubsystem::StartConversation(FName ConversationId, FName Npc, AActor* NpcActor)
{
	if (bActive)
	{
		return false;
	}

	const TArray<FName>* Entries = EntriesByConversation.Find(ConversationId);
	if (!Entries || Entries->IsEmpty())
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("Conversation '%s' has no Entry rows."), *ConversationId.ToString());
		return false;
	}

	const FDialogueRow* Entry = nullptr;
	for (const FName& EntryId : *Entries)
	{
		const FDialogueRow& Candidate = Rows.FindChecked(EntryId);
		if (YogSmuggling::EvaluateConditions(this, Npc, Candidate.Conditions))
		{
			Entry = &Candidate;
			break;
		}
	}
	if (!Entry)
	{
		UE_LOG(LogYogSmuggling, Log, TEXT("Conversation '%s': no Entry condition passed, nothing to say."), *ConversationId.ToString());
		return false;
	}

	bActive = true;
	ActiveConversation = ConversationId;
	ActiveNpc = Npc;
	ActiveNpcActor = NpcActor;
	HoldPlayer(true);

	if (!ConversationWidget)
	{
		const UYogSettings* Settings = UYogSettings::Get();
		UClass* WidgetClass = Settings ? Settings->ConversationWidgetClass.LoadSynchronous() : nullptr;
		if (!WidgetClass)
		{
			WidgetClass = UYogConversationWidget::StaticClass();
		}
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			ConversationWidget = CreateWidget<UYogConversationWidget>(PC, WidgetClass);
		}
	}
	if (ConversationWidget && !ConversationWidget->IsInViewport())
	{
		ConversationWidget->AddToViewport(20);
	}

	OnConversationStarted.Broadcast(ConversationId, Npc);

	const FName FirstLine = Entry->Next;
	FYogEffectSignals Signals;
	YogSmuggling::ApplyEffects(this, Npc, Entry->Effects, Signals);
	GoTo(FirstLine);
	HandleSignals(Signals, Npc);
	return true;
}

void UYogConversationSubsystem::Advance()
{
	if (!bActive || IsDemandBoardOpen() || !CurrentNode.Choices.IsEmpty())
	{
		return;
	}
	const FDialogueRow* Row = Rows.Find(CurrentNodeId);
	GoTo(Row ? Row->Next : NAME_None);
}

void UYogConversationSubsystem::Choose(int32 ChoiceIndex)
{
	if (!bActive || IsDemandBoardOpen() || !CurrentNode.Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	if (CurrentNode.Choices[ChoiceIndex].ChoiceId == Conversation_TradeChoiceId())
	{
		UYogTradeComponent* Trade = UYogTradeComponent::FindTradeOn(ActiveNpcActor.Get());
		const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		if (!Trade || !Trade->OpenTrade(PC ? Cast<APlayerCharacterBase>(PC->GetPawn()) : nullptr))
		{
			// Trading was switched off since the answers were drawn.
			ShowCurrentNode();
		}
		return;
	}

	if (CurrentNode.Choices[ChoiceIndex].ChoiceId == Conversation_LeaveChoiceId())
	{
		EndConversation();
		return;
	}

	const FDialogueRow* Choice = Rows.Find(CurrentNode.Choices[ChoiceIndex].ChoiceId);
	if (!Choice)
	{
		return;
	}

	// The world may have moved on since the answers were drawn (an item dropped, a demand expired).
	const FName Npc = ActiveNpc;
	if (!YogSmuggling::EvaluateConditions(this, Npc, Choice->Conditions))
	{
		ShowCurrentNode();
		return;
	}

	const FName Next = Choice->Next;
	FYogEffectSignals Signals;
	YogSmuggling::ApplyEffects(this, Npc, Choice->Effects, Signals);
	GoTo(Next);
	HandleSignals(Signals, Npc);
}

void UYogConversationSubsystem::EndConversation()
{
	if (!bActive)
	{
		return;
	}

	const FName EndedConversation = ActiveConversation;
	const FName EndedNpc = ActiveNpc;

	// Cleared before closing the board so the close does not redraw a line of a finished conversation.
	bActive = false;
	CloseDemandBoard();
	DismissLineBubble();

	if (ConversationWidget)
	{
		ConversationWidget->RemoveFromParent();
	}

	ActiveConversation = NAME_None;
	ActiveNpc = NAME_None;
	ActiveNpcActor.Reset();
	CurrentNodeId = NAME_None;
	CurrentNode = FYogDialogueNode();
	HoldPlayer(false);

	OnConversationEnded.Broadcast(EndedConversation, EndedNpc);
}

void UYogConversationSubsystem::GoTo(FName NodeId, int32 Depth)
{
	if (!bActive)
	{
		return;
	}
	if (NodeId.IsNone() || NodeId == Conversation_EndName())
	{
		EndConversation();
		return;
	}
	if (Depth > GConversationMaxSkipDepth)
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("Conversation '%s' skipped more than %d lines in a row at '%s'; closing it."),
			*ActiveConversation.ToString(), GConversationMaxSkipDepth, *NodeId.ToString());
		EndConversation();
		return;
	}

	const FDialogueRow* Row = Rows.Find(NodeId);
	if (!Row || Row->Type != EYogDialogueRowType::Line)
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("Conversation '%s' went to '%s', which is not a Line row; closing it."),
			*ActiveConversation.ToString(), *NodeId.ToString());
		EndConversation();
		return;
	}

	if (!YogSmuggling::EvaluateConditions(this, ActiveNpc, Row->Conditions))
	{
		GoTo(Row->Next, Depth + 1);
		return;
	}

	CurrentNodeId = NodeId;
	const FName Npc = ActiveNpc;
	FYogEffectSignals Signals;
	YogSmuggling::ApplyEffects(this, Npc, Row->Effects, Signals);
	ShowCurrentNode();
	HandleSignals(Signals, Npc);
}

void UYogConversationSubsystem::RebuildCurrentNode()
{
	const FDialogueRow* Row = Rows.Find(CurrentNodeId);
	if (!Row)
	{
		return;
	}

	FYogDialogueNode Node;
	Node.NodeId = CurrentNodeId;
	Node.Text = Row->Text;
	ResolveSpeaker(Row->Speaker, Node);

	if (const TArray<FName>* ChoiceIds = ChoicesByParent.Find(CurrentNodeId))
	{
		for (const FName& ChoiceId : *ChoiceIds)
		{
			const FDialogueRow& Choice = Rows.FindChecked(ChoiceId);
			if (YogSmuggling::EvaluateConditions(this, ActiveNpc, Choice.Conditions))
			{
				FYogDialogueChoice& Added = Node.Choices.AddDefaulted_GetRef();
				Added.ChoiceId = ChoiceId;
				Added.Text = Choice.Text;
			}
		}
	}

	// Trade is offered on every menu line, and on a closing line too: that line becomes a Trade / Leave
	// menu so the option is never skipped just because the dialogue table ended the conversation there.
	const bool bClosingLine = Node.Choices.IsEmpty() && (Row->Next.IsNone() || Row->Next == Conversation_EndName());
	if (!Node.Choices.IsEmpty() || bClosingLine)
	{
		const UYogTradeComponent* Trade = UYogTradeComponent::FindTradeOn(ActiveNpcActor.Get());
		if (Trade && Trade->ShouldOfferInConversation(CurrentNodeId))
		{
			FYogDialogueChoice& TradeChoice = Node.Choices.AddDefaulted_GetRef();
			TradeChoice.ChoiceId = Conversation_TradeChoiceId();
			TradeChoice.Text = Trade->ConversationOptionText;
			if (bClosingLine)
			{
				FYogDialogueChoice& LeaveChoice = Node.Choices.AddDefaulted_GetRef();
				LeaveChoice.ChoiceId = Conversation_LeaveChoiceId();
				LeaveChoice.Text = NSLOCTEXT("YogConversation", "LeaveOption", "Leave");
			}
		}
	}

	Node.bEndsConversation = Node.Choices.IsEmpty() && (Row->Next.IsNone() || Row->Next == Conversation_EndName());
	CurrentNode = MoveTemp(Node);
}

void UYogConversationSubsystem::PresentLineBubble(const FYogDialogueNode& Node)
{
	UYogBubbleSubsystem* Bubbles = GetWorld() ? GetWorld()->GetSubsystem<UYogBubbleSubsystem>() : nullptr;
	if (!Bubbles)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("No UYogBubbleSubsystem in this world; the line '%s' is not shown."), *Node.Text.ToString());
		return;
	}

	// Taken down first: bubbles are keyed per speaker, so the previous speaker's line would
	// otherwise stay up next to the new one.
	DismissLineBubble();

	AActor* Speaker = ResolveSpeakerActor(Node.SpeakerId);
	Bubbles->RequestBubbleText(Speaker, Node.SpeakerName, Node.Text, GConversationBubbleSeconds,
		EBubbleAnchorMode::Auto, YogBubblePriority::Story, FGameplayTag());
	LineBubbleSpeaker = Speaker;
	bLineBubbleShown = true;
}

void UYogConversationSubsystem::DismissLineBubble()
{
	if (!bLineBubbleShown)
	{
		return;
	}
	bLineBubbleShown = false;

	// A speaker that left the world resolves to null, which is the screen-corner slot: harmless.
	if (UYogBubbleSubsystem* Bubbles = GetWorld() ? GetWorld()->GetSubsystem<UYogBubbleSubsystem>() : nullptr)
	{
		Bubbles->DismissBubbleFor(LineBubbleSpeaker.Get());
	}
	LineBubbleSpeaker.Reset();
}

AActor* UYogConversationSubsystem::ResolveSpeakerActor(FName SpeakerId) const
{
	static const FName PlayerName(TEXT("Player"));
	static const FName NarratorName(TEXT("Narrator"));

	const UWorld* World = GetWorld();
	if (!World || SpeakerId.IsNone() || SpeakerId == NarratorName)
	{
		return nullptr;
	}
	if (SpeakerId == PlayerName)
	{
		const APlayerController* PC = World->GetFirstPlayerController();
		return PC ? PC->GetPawn() : nullptr;
	}

	if (SpeakerId == ActiveNpc && ActiveNpcActor.IsValid())
	{
		return ActiveNpcActor.Get();
	}
	for (TActorIterator<AYogNpcCharacter> It(World); It; ++It)
	{
		if (It->NpcId == SpeakerId)
		{
			return *It;
		}
	}
	return nullptr;
}

void UYogConversationSubsystem::ShowCurrentNode()
{
	RebuildCurrentNode();
	PresentLineBubble(CurrentNode);
	if (ConversationWidget)
	{
		ConversationWidget->ShowNode(CurrentNode);
	}
	OnNodeShown.Broadcast(CurrentNode);
}

void UYogConversationSubsystem::HandleSignals(const FYogEffectSignals& Signals, FName Npc)
{
	for (const FName& EventName : Signals.Events)
	{
		OnConversationEvent.Broadcast(EventName, Npc);
	}
	if (!Signals.OpenDemandsNpc.IsNone())
	{
		OpenDemandBoard(Signals.OpenDemandsNpc);
	}
}

void UYogConversationSubsystem::ResolveSpeaker(FName Speaker, FYogDialogueNode& OutNode) const
{
	static const FName PlayerName(TEXT("Player"));
	static const FName NarratorName(TEXT("Narrator"));

	const FName SpeakerId = YogSmuggling::ResolveNpc(Speaker, ActiveNpc);
	OutNode.SpeakerId = SpeakerId;

	if (SpeakerId == PlayerName)
	{
		OutNode.SpeakerName = LOCTEXT("PlayerSpeaker", "You");
		return;
	}
	if (SpeakerId == NarratorName || SpeakerId.IsNone())
	{
		OutNode.SpeakerName = FText::GetEmpty();
		return;
	}

	const UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(this);
	OutNode.SpeakerName = Reputation ? Reputation->GetNpcDisplayName(SpeakerId) : FText::FromName(SpeakerId);
	if (const FYogNpcRow* NpcRow = Reputation ? Reputation->FindNpc(SpeakerId) : nullptr)
	{
		OutNode.Portrait = NpcRow->Portrait;
	}
}

void UYogConversationSubsystem::NotifyTradePanel(bool bOpen)
{
	if (!bActive || !ConversationWidget)
	{
		return;
	}
	ConversationWidget->SetCoveredByDemandBoard(bOpen);
	if (!bOpen)
	{
		ShowCurrentNode();
	}
}

// ---- Demand board ----

void UYogConversationSubsystem::OpenDemandBoard(FName Npc)
{
	if (Npc.IsNone())
	{
		return;
	}

	if (!DemandBoardWidget)
	{
		const UYogSettings* Settings = UYogSettings::Get();
		UClass* WidgetClass = Settings ? Settings->DemandBoardWidgetClass.LoadSynchronous() : nullptr;
		if (!WidgetClass)
		{
			WidgetClass = UYogDemandBoardWidget::StaticClass();
		}
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		DemandBoardWidget = PC ? CreateWidget<UYogDemandBoardWidget>(PC, WidgetClass) : nullptr;
		if (!DemandBoardWidget)
		{
			// Opening a board nobody can see or close would leave the player held forever.
			UE_LOG(LogYogSmuggling, Warning, TEXT("Could not create the demand board for '%s'."), *Npc.ToString());
			return;
		}
	}

	BoardNpc = Npc;
	DemandBoardWidget->SetNpc(Npc);
	if (!DemandBoardWidget->IsInViewport())
	{
		DemandBoardWidget->AddToViewport(30);
	}
	DemandBoardWidget->Refresh();

	if (bActive && ConversationWidget)
	{
		ConversationWidget->SetCoveredByDemandBoard(true);
	}
	HoldPlayer(true);
	OnDemandBoardChanged.Broadcast(Npc, true);
}

void UYogConversationSubsystem::CloseDemandBoard()
{
	if (BoardNpc.IsNone())
	{
		return;
	}

	const FName ClosedNpc = BoardNpc;
	BoardNpc = NAME_None;
	if (DemandBoardWidget)
	{
		DemandBoardWidget->RemoveFromParent();
	}

	if (bActive)
	{
		if (ConversationWidget)
		{
			ConversationWidget->SetCoveredByDemandBoard(false);
		}
		// Accepting or delivering on the board changes which answers are available.
		ShowCurrentNode();
	}
	HoldPlayer(bActive);
	OnDemandBoardChanged.Broadcast(ClosedNpc, false);
}

// ---- Player hold ----

AYogPlayerControllerBase* UYogConversationSubsystem::GetPlayerController() const
{
	const UWorld* World = GetWorld();
	return World ? Cast<AYogPlayerControllerBase>(World->GetFirstPlayerController()) : nullptr;
}

void UYogConversationSubsystem::HoldPlayer(bool bHold)
{
	if (bHold == bPlayerHeld)
	{
		return;
	}
	bPlayerHeld = bHold;

	if (bHold)
	{
		AYogPlayerControllerBase* PC = GetPlayerController();
		HeldController = PC;
		if (PC)
		{
			PC->EnterConversationMode();
			InteractHandle = PC->OnInteractPressedRaw.AddUObject(this, &UYogConversationSubsystem::HandleInteractPressed);
		}
		return;
	}

	if (AYogPlayerControllerBase* PC = HeldController.Get())
	{
		PC->OnInteractPressedRaw.Remove(InteractHandle);
		PC->ExitConversationMode();
	}
	InteractHandle.Reset();
	HeldController.Reset();
}

void UYogConversationSubsystem::HandleInteractPressed()
{
	if (bActive && !IsDemandBoardOpen() && CurrentNode.Choices.IsEmpty())
	{
		Advance();
	}
}

#undef LOCTEXT_NAMESPACE
