#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Smuggling/YogSmugglingTypes.h"
#include "YogConversationWidget.generated.h"

class UVerticalBox;
class UYogUiClickProxy;

/**
 * Answer list of a conversation. The spoken lines themselves are speech bubbles
 * (UYogBubbleSubsystem); this widget only shows the player's choices.
 *
 * With no Blueprint layout it builds its own: a column of numbered buttons at the bottom centre of
 * the screen, collapsed while the current line has no answers. A WBP subclass (Project Settings >
 * Yog > Smuggling | UI > ConversationWidgetClass) replaces that: implement OnNodeShown, call Choose
 * from each answer button. Created and removed by UYogConversationSubsystem.
 */
UCLASS(Blueprintable)
class DEVKIT_API UYogConversationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void Advance();

	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void Choose(int32 ChoiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void EndConversation();

	/** Called by the subsystem for every node, including refreshes after the demand board closes. */
	void ShowNode(const FYogDialogueNode& Node);

	/** Called by the subsystem while the demand board covers the conversation. */
	void SetCoveredByDemandBoard(bool bInCovered);

protected:
	virtual void NativeOnInitialized() override;

	/** Fires with the current line and its answers. Optional: use it for a portrait or a custom answer list. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Conversation")
	void OnNodeShown(const FYogDialogueNode& Node);

	/** Hide or dim the widget while the board is up; it returns to the same node afterwards. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Conversation")
	void OnDemandBoardCover(bool bCovered);

private:
	void BuildFallbackLayout();
	void RebuildChoiceButtons(const FYogDialogueNode& Node);

	UPROPERTY()
	TObjectPtr<UVerticalBox> ChoiceBox;

	UPROPERTY()
	TArray<TObjectPtr<UYogUiClickProxy>> ChoiceProxies;

	bool bFallbackLayout = false;
	bool bCoveredByBoard = false;
	bool bHasChoices = false;
};
