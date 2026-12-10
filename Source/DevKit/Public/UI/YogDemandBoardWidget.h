#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Smuggling/YogSmugglingTypes.h"
#include "YogDemandBoardWidget.generated.h"

class UHorizontalBox;
class UTextBlock;
class UVerticalBox;
class UYogUiClickProxy;

/**
 * One NPC's demand list (Project Settings > Yog > Smuggling | UI > DemandBoardWidgetClass).
 *
 * With no Blueprint layout it builds its own: a centred panel listing the NPC's offers (Accept)
 * and the player's accepted demands for that NPC (Deliver / Abandon), plus a Close button. A WBP
 * subclass replaces that: implement OnBoardRefreshed and call AcceptDemand / DeliverDemand /
 * AbandonDemand / CloseBoard. Refreshes itself whenever any demand changes. Created and removed by
 * UYogConversationSubsystem.
 */
UCLASS(Blueprintable)
class DEVKIT_API UYogDemandBoardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetNpc(FName InNpc);

	UFUNCTION(BlueprintPure, Category = "Demand Board")
	FName GetNpc() const { return Npc; }

	UFUNCTION(BlueprintPure, Category = "Demand Board")
	FText GetNpcDisplayName() const;

	UFUNCTION(BlueprintCallable, Category = "Demand Board")
	void Refresh();

	UFUNCTION(BlueprintPure, Category = "Demand Board")
	TArray<FYogDemand> GetOffers() const;

	/** The player's active demands for this NPC. */
	UFUNCTION(BlueprintPure, Category = "Demand Board")
	TArray<FYogDemand> GetActiveDemands() const;

	UFUNCTION(BlueprintPure, Category = "Demand Board")
	bool CanDeliver(FName DemandId) const;

	/** Last game day of the demand's deadline; 0 = none. */
	UFUNCTION(BlueprintPure, Category = "Demand Board")
	int32 GetDeadlineDay(FName DemandId) const;

	UFUNCTION(BlueprintCallable, Category = "Demand Board")
	bool AcceptDemand(FName DemandId);

	UFUNCTION(BlueprintCallable, Category = "Demand Board")
	EYogDeliverResult DeliverDemand(FName DemandId);

	UFUNCTION(BlueprintCallable, Category = "Demand Board")
	bool AbandonDemand(FName DemandId);

	UFUNCTION(BlueprintCallable, Category = "Demand Board")
	void CloseBoard();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Demand Board")
	void OnBoardRefreshed(FName BoardNpc, const TArray<FYogDemand>& Offers, const TArray<FYogDemand>& Active);

private:
	UFUNCTION()
	void HandleDemandStateChanged(FName DemandId, EYogDemandState NewState);

	UFUNCTION()
	void HandleOffersRefreshed();

	void BuildFallbackLayout();
	void RebuildFallbackRows(const TArray<FYogDemand>& Offers, const TArray<FYogDemand>& Active);
	UTextBlock* AddLabel(const FText& Text, const FLinearColor& Color, float WrapAt = 640.f);
	void AddDemandRow(const FText& Text, const FLinearColor& Color,
	                  const FText& ButtonText, bool bButtonEnabled, TFunction<void()> OnButton,
	                  const FText& SecondButtonText = FText::GetEmpty(), TFunction<void()> OnSecondButton = nullptr);

	FName Npc;

	UPROPERTY()
	TObjectPtr<UVerticalBox> ContentBox;

	UPROPERTY()
	TArray<TObjectPtr<UYogUiClickProxy>> RowProxies;

	bool bFallbackLayout = false;
};
