#include "UI/YogDemandBoardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Smuggling/YogConversationSubsystem.h"
#include "Smuggling/YogDemandSubsystem.h"
#include "Smuggling/YogReputationSubsystem.h"
#include "UI/YogUiClickProxy.h"

#define LOCTEXT_NAMESPACE "YogDemandBoard"

static FText Board_FormatItems(const UObject* WorldContextObject, const TArray<FYogItemAmount>& Items)
{
	const UYogRecipeSubsystem* Recipes = UYogRecipeSubsystem::GetRecipeSubsystem(WorldContextObject);

	TArray<FText> Parts;
	for (const FYogItemAmount& Entry : Items)
	{
		FText Name = FText::FromName(Entry.Item);
		FYogItemRow Row;
		if (Recipes && Recipes->FindItem(Entry.Item, Row) && !Row.DisplayName.IsEmpty())
		{
			Name = Row.DisplayName;
		}
		Parts.Add(FText::Format(LOCTEXT("ItemCount", "{0} x {1}"), FText::AsNumber(Entry.Count), Name));
	}
	return Parts.IsEmpty() ? LOCTEXT("ItemsNothing", "nothing") : FText::Join(LOCTEXT("ItemListSeparator", ", "), Parts);
}

static FText Board_ContrabandTag(bool bContraband)
{
	return bContraband ? LOCTEXT("ContrabandTag", "[CONTRABAND] ") : FText::GetEmpty();
}

void UYogDemandBoardWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Built here rather than in NativeConstruct: by then the slate widget has already been
	// generated from an empty WidgetTree. A WBP subclass arrives with its RootWidget and is left alone.
	BuildFallbackLayout();
}

void UYogDemandBoardWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this))
	{
		Demands->OnDemandStateChanged.AddUniqueDynamic(this, &UYogDemandBoardWidget::HandleDemandStateChanged);
		Demands->OnOffersRefreshed.AddUniqueDynamic(this, &UYogDemandBoardWidget::HandleOffersRefreshed);
	}
}

void UYogDemandBoardWidget::NativeDestruct()
{
	// The demand subsystem outlives this widget (game instance), so the bindings must go.
	if (UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this))
	{
		Demands->OnDemandStateChanged.RemoveDynamic(this, &UYogDemandBoardWidget::HandleDemandStateChanged);
		Demands->OnOffersRefreshed.RemoveDynamic(this, &UYogDemandBoardWidget::HandleOffersRefreshed);
	}
	Super::NativeDestruct();
}

void UYogDemandBoardWidget::SetNpc(FName InNpc)
{
	Npc = InNpc;
}

FText UYogDemandBoardWidget::GetNpcDisplayName() const
{
	const UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(this);
	return Reputation ? Reputation->GetNpcDisplayName(Npc) : FText::FromName(Npc);
}

void UYogDemandBoardWidget::Refresh()
{
	const TArray<FYogDemand> Offers = GetOffers();
	const TArray<FYogDemand> Active = GetActiveDemands();
	if (bFallbackLayout)
	{
		RebuildFallbackRows(Offers, Active);
	}
	OnBoardRefreshed(Npc, Offers, Active);
}

TArray<FYogDemand> UYogDemandBoardWidget::GetOffers() const
{
	const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	return Demands ? Demands->GetOffers(Npc) : TArray<FYogDemand>();
}

TArray<FYogDemand> UYogDemandBoardWidget::GetActiveDemands() const
{
	const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	return Demands && !Npc.IsNone() ? Demands->GetActiveDemands(Npc) : TArray<FYogDemand>();
}

bool UYogDemandBoardWidget::CanDeliver(FName DemandId) const
{
	const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	return Demands && Demands->CanDeliver(DemandId);
}

int32 UYogDemandBoardWidget::GetDeadlineDay(FName DemandId) const
{
	const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	FYogDemandStatus Status;
	return Demands && Demands->GetDemandStatus(DemandId, Status) ? Status.DeadlineDay : 0;
}

bool UYogDemandBoardWidget::AcceptDemand(FName DemandId)
{
	UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	return Demands && Demands->AcceptDemand(DemandId);
}

EYogDeliverResult UYogDemandBoardWidget::DeliverDemand(FName DemandId)
{
	UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	return Demands ? Demands->DeliverDemand(DemandId) : EYogDeliverResult::UnknownDemand;
}

bool UYogDemandBoardWidget::AbandonDemand(FName DemandId)
{
	UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	return Demands && Demands->AbandonDemand(DemandId);
}

void UYogDemandBoardWidget::CloseBoard()
{
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->CloseDemandBoard();
	}
}

void UYogDemandBoardWidget::HandleDemandStateChanged(FName DemandId, EYogDemandState NewState)
{
	Refresh();
}

void UYogDemandBoardWidget::HandleOffersRefreshed()
{
	Refresh();
}

// ---- Built-in layout ----

void UYogDemandBoardWidget::BuildFallbackLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BoardRoot"));
	WidgetTree->RootWidget = Canvas;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BoardPanel"));
	Panel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.04f, 0.92f));
	Panel->SetPadding(FMargin(18.f, 14.f));

	ContentBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BoardContent"));
	Panel->SetContent(ContentBox);

	if (UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Panel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PanelSlot->SetPosition(FVector2D::ZeroVector);
		PanelSlot->SetAutoSize(true);
	}

	bFallbackLayout = true;
}

UTextBlock* UYogDemandBoardWidget::AddLabel(const FText& Text, const FLinearColor& Color, float WrapAt)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetColorAndOpacity(FSlateColor(Color));
	Label->SetAutoWrapText(true);
	Label->SetWrapTextAt(WrapAt);
	if (UVerticalBoxSlot* RowSlot = ContentBox->AddChildToVerticalBox(Label))
	{
		RowSlot->SetPadding(FMargin(0.f, 4.f));
	}
	return Label;
}

void UYogDemandBoardWidget::AddDemandRow(const FText& Text, const FLinearColor& Color,
                                         const FText& ButtonText, bool bButtonEnabled, TFunction<void()> OnButton,
                                         const FText& SecondButtonText, TFunction<void()> OnSecondButton)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* RowSlot = ContentBox->AddChildToVerticalBox(Row))
	{
		RowSlot->SetPadding(FMargin(0.f, 4.f));
	}

	if (!Text.IsEmpty())
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(Text);
		Label->SetColorAndOpacity(FSlateColor(Color));
		Label->SetAutoWrapText(true);
		Label->SetWrapTextAt(520.f);
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
			LabelSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}
	}

	const auto AddButton = [this, Row](const FText& Caption, bool bEnabled, TFunction<void()> Callback)
	{
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(Caption);

		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.08f, 0.08f, 0.12f, 1.f));
		Button->SetIsEnabled(bEnabled);
		Button->SetContent(Label);

		UYogUiClickProxy* Proxy = NewObject<UYogUiClickProxy>(this);
		Proxy->Callback = MoveTemp(Callback);
		Button->OnClicked.AddDynamic(Proxy, &UYogUiClickProxy::HandleClicked);
		RowProxies.Add(Proxy);

		if (UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(4.f, 0.f));
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	AddButton(ButtonText, bButtonEnabled, MoveTemp(OnButton));
	if (!SecondButtonText.IsEmpty() && OnSecondButton)
	{
		AddButton(SecondButtonText, true, MoveTemp(OnSecondButton));
	}
}

void UYogDemandBoardWidget::RebuildFallbackRows(const TArray<FYogDemand>& Offers, const TArray<FYogDemand>& Active)
{
	if (!ContentBox || !WidgetTree)
	{
		return;
	}

	ContentBox->ClearChildren();
	RowProxies.Reset();

	const FLinearColor Gold(1.f, 0.85f, 0.45f, 1.f);
	const FLinearColor Red(1.f, 0.5f, 0.45f, 1.f);
	const FLinearColor White = FLinearColor::White;
	const FLinearColor Grey(0.7f, 0.7f, 0.72f, 1.f);

	const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(this);
	const int32 ActiveTotal = Demands ? Demands->GetActiveDemandCount() : 0;
	const int32 MaxActive = Demands ? Demands->GetMaxActiveDemands() : 0;
	const bool bRoomForMore = ActiveTotal < MaxActive;

	AddLabel(FText::Format(LOCTEXT("BoardTitle", "{0} - Demands"), GetNpcDisplayName()), Gold);

	AddLabel(LOCTEXT("OffersHeader", "Offers"), Grey);
	if (Offers.IsEmpty())
	{
		AddLabel(LOCTEXT("NoOffers", "Nothing on offer right now. Check back tomorrow."), Grey);
	}
	for (const FYogDemand& Demand : Offers)
	{
		const FText Text = FText::Format(LOCTEXT("OfferRow", "{0}{1}\n   Wants: {2}\n   Pays: {3}   (+{4} rep)"),
			Board_ContrabandTag(Demand.bContraband), Demand.DisplayName,
			Board_FormatItems(this, Demand.Wants), Board_FormatItems(this, Demand.Reward), FText::AsNumber(Demand.RepReward));

		AddDemandRow(Text, Demand.bContraband ? Red : White, LOCTEXT("AcceptButton", "Accept"), bRoomForMore,
			[WeakThis = TWeakObjectPtr<UYogDemandBoardWidget>(this), Id = Demand.DemandId]()
			{
				if (UYogDemandBoardWidget* Widget = WeakThis.Get())
				{
					Widget->AcceptDemand(Id);
				}
			});
	}

	AddLabel(FText::Format(LOCTEXT("JobsHeader", "Your jobs ({0} / {1} held in total)"),
		FText::AsNumber(ActiveTotal), FText::AsNumber(MaxActive)), Grey);
	if (Active.IsEmpty())
	{
		AddLabel(LOCTEXT("NoJobs", "You have no accepted jobs for this person."), Grey);
	}
	for (const FYogDemand& Demand : Active)
	{
		const int32 Deadline = GetDeadlineDay(Demand.DemandId);
		const FText DueText = Deadline > 0
			? FText::Format(LOCTEXT("DueDay", "   Due: day {0}"), FText::AsNumber(Deadline))
			: FText::GetEmpty();
		const FText Text = FText::Format(LOCTEXT("JobRow", "{0}{1}\n   Bring: {2}\n   Pays: {3}{4}"),
			Board_ContrabandTag(Demand.bContraband), Demand.DisplayName,
			Board_FormatItems(this, Demand.Wants), Board_FormatItems(this, Demand.Reward), DueText);

		const TWeakObjectPtr<UYogDemandBoardWidget> WeakThis(this);
		AddDemandRow(Text, Demand.bContraband ? Red : White, LOCTEXT("DeliverButton", "Deliver"), CanDeliver(Demand.DemandId),
			[WeakThis, Id = Demand.DemandId]()
			{
				if (UYogDemandBoardWidget* Widget = WeakThis.Get())
				{
					Widget->DeliverDemand(Id);
				}
			},
			LOCTEXT("AbandonButton", "Abandon"),
			[WeakThis, Id = Demand.DemandId]()
			{
				if (UYogDemandBoardWidget* Widget = WeakThis.Get())
				{
					Widget->AbandonDemand(Id);
				}
			});
	}

	AddDemandRow(FText::GetEmpty(), White, LOCTEXT("CloseButton", "Close"), true,
		[WeakThis = TWeakObjectPtr<UYogDemandBoardWidget>(this)]()
		{
			if (UYogDemandBoardWidget* Widget = WeakThis.Get())
			{
				Widget->CloseBoard();
			}
		});
}

#undef LOCTEXT_NAMESPACE
