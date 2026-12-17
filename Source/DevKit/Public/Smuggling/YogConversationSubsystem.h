#pragma once

#include "CoreMinimal.h"
#include "Smuggling/YogSmugglingTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "YogConversationSubsystem.generated.h"

class AYogPlayerControllerBase;
class UDataTable;
class UYogConversationWidget;
class UYogDemandBoardWidget;
struct FYogEffectSignals;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogConversationStartedSignature, FName, ConversationId, FName, Npc);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogConversationEndedSignature, FName, ConversationId, FName, Npc);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogDialogueNodeShownSignature, const FYogDialogueNode&, Node);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogConversationEventSignature, FName, EventName, FName, Npc);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogDemandBoardSignature, FName, Npc, bool, bOpen);

/**
 * Runs table-driven NPC conversations (Project Settings > Yog > Smuggling > DialogueTable).
 *
 * Start picks the conversation's first Entry row whose condition passes, then walks Line rows;
 * Choice rows hang under a Line through Parent. Lines are speech bubbles from UYogBubbleSubsystem
 * above the speaker; answers are a UYogConversationWidget. While a conversation runs the player
 * controller is in conversation mode (game input blocked, AI held) and the interact key advances
 * lines without answers. The demand board (OpenDemands effect) opens on top of the conversation
 * and returns to it when closed.
 *
 * Bubbles are shown as non-blocking with a very long duration and replaced by hand: a blocking
 * bubble would exit conversation mode when it finished and release the player mid-conversation.
 *
 * One conversation at a time per world.
 */
UCLASS()
class DEVKIT_API UYogConversationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Conversation", meta = (WorldContext = "WorldContextObject"))
	static UYogConversationSubsystem* GetConversationSubsystem(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void ReloadTables();

	// ---- Conversation ----

	/** Talks to Npc using the Conversation column of its NPC row. */
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	bool StartConversationWithNpc(FName Npc, AActor* NpcActor = nullptr);

	/** False when a conversation is already running or no Entry of ConversationId passes. */
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	bool StartConversation(FName ConversationId, FName Npc, AActor* NpcActor = nullptr);

	/** Moves past a line that has no visible answers. Ignored while answers are showing. */
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void Advance();

	/** ChoiceIndex into FYogDialogueNode::Choices of the current node. */
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void Choose(int32 ChoiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void EndConversation();

	UFUNCTION(BlueprintPure, Category = "Conversation")
	bool IsInConversation() const { return bActive; }

	UFUNCTION(BlueprintPure, Category = "Conversation")
	FYogDialogueNode GetCurrentNode() const { return CurrentNode; }

	UFUNCTION(BlueprintPure, Category = "Conversation")
	FName GetConversationNpc() const { return ActiveNpc; }

	UFUNCTION(BlueprintPure, Category = "Conversation")
	AActor* GetConversationNpcActor() const { return ActiveNpcActor.Get(); }

	/**
	 * A trade panel opened (true) or closed (false) on top of this conversation. Hides the answers
	 * underneath while it is open and redraws the line when it closes. C++ only; called by UYogTradeComponent.
	 */
	void NotifyTradePanel(bool bOpen);

	// ---- Demand board ----

	/** Can also be opened without a conversation (a terminal, a notice board). */
	UFUNCTION(BlueprintCallable, Category = "Conversation|Demands")
	void OpenDemandBoard(FName Npc);

	UFUNCTION(BlueprintCallable, Category = "Conversation|Demands")
	void CloseDemandBoard();

	UFUNCTION(BlueprintPure, Category = "Conversation|Demands")
	bool IsDemandBoardOpen() const { return !BoardNpc.IsNone(); }

	// ---- Events ----

	UPROPERTY(BlueprintAssignable, Category = "Conversation")
	FYogConversationStartedSignature OnConversationStarted;

	UPROPERTY(BlueprintAssignable, Category = "Conversation")
	FYogConversationEndedSignature OnConversationEnded;

	UPROPERTY(BlueprintAssignable, Category = "Conversation")
	FYogDialogueNodeShownSignature OnNodeShown;

	/** Event:<name> effects, for Blueprint / Lua hooks (cutscenes, spawning, alarms). */
	UPROPERTY(BlueprintAssignable, Category = "Conversation")
	FYogConversationEventSignature OnConversationEvent;

	UPROPERTY(BlueprintAssignable, Category = "Conversation|Demands")
	FYogDemandBoardSignature OnDemandBoardChanged;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FDialogueRow
	{
		FName RowId;
		FName Conversation;
		EYogDialogueRowType Type = EYogDialogueRowType::Line;
		FName Speaker;
		FText Text;
		FName Next;
		TArray<FYogCondition> Conditions;
		TArray<FYogEffect> Effects;
	};

	void GoTo(FName NodeId, int32 Depth = 0);
	void RebuildCurrentNode();
	void ShowCurrentNode();
	/** Npc is passed in because the effects that raised Signals may have ended the conversation. */
	void HandleSignals(const FYogEffectSignals& Signals, FName Npc);
	void ResolveSpeaker(FName Speaker, FYogDialogueNode& OutNode) const;

	/** Speaks the node as a speech bubble through UYogBubbleSubsystem. */
	void PresentLineBubble(const FYogDialogueNode& Node);
	void DismissLineBubble();
	/** Player pawn, the NPC actor with that id, or null (Narrator, or an NPC that is not in the world). */
	AActor* ResolveSpeakerActor(FName SpeakerId) const;

	AYogPlayerControllerBase* GetPlayerController() const;
	void HoldPlayer(bool bHold);
	void HandleInteractPressed();

	TMap<FName, FDialogueRow> Rows;
	TMap<FName, TArray<FName>> EntriesByConversation;
	TMap<FName, TArray<FName>> ChoicesByParent;

	bool bActive = false;
	bool bPlayerHeld = false;
	FName ActiveConversation;
	FName ActiveNpc;
	TWeakObjectPtr<AActor> ActiveNpcActor;
	FName CurrentNodeId;
	FYogDialogueNode CurrentNode;

	FName BoardNpc;

	/** Who owns the bubble currently on screen, so the next line can take it down first. */
	TWeakObjectPtr<AActor> LineBubbleSpeaker;
	bool bLineBubbleShown = false;

	UPROPERTY()
	TObjectPtr<UYogConversationWidget> ConversationWidget;

	UPROPERTY()
	TObjectPtr<UYogDemandBoardWidget> DemandBoardWidget;

	TWeakObjectPtr<AYogPlayerControllerBase> HeldController;
	FDelegateHandle InteractHandle;
};
