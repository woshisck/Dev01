#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Trade/YogTradeTypes.h"
#include "Types/SlateEnums.h"
#include "YogTradeWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class USizeBox;
class USpinBox;
class UTextBlock;
class UVerticalBox;
class UYogItemContainerComponent;
class UYogItemContainerWidget;
class UYogTradeComponent;
class UYogUiClickProxy;

/** The widgets of one side of the deal; built once, refreshed in place. */
USTRUCT()
struct FYogTradeOfferView
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UTextBlock> TagLabel;

	UPROPERTY()
	TObjectPtr<UYogItemContainerWidget> Grid;

	UPROPERTY()
	TObjectPtr<USpinBox> GoldSpin;

	UPROPERTY()
	TObjectPtr<UTextBlock> TotalLabel;

	/** Rebuilt on every refresh: the items this side could still add to its offer. */
	UPROPERTY()
	TObjectPtr<UVerticalBox> ShelfBox;
};

/**
 * Trade panel for one UYogTradeComponent (the component's WidgetClass, or this class).
 *
 * The built-in layout is two offers side by side, your offer (blue) and their offer (green):
 *  - Each offer is a grid of items plus a Gold stepper and a total value. Click an item in a grid to
 *    take it back out. Under it, a shelf lists what that side could still add (your bag, their stock)
 *    with the price; click to add 1, "All" to add everything.
 *  - Under the offers: what you will receive and give, the verdict, Cancel and Confirm.
 *  - The deal goes through when your total value is at least their total value; see FYogTradeDeal.
 *
 * A WBP subclass replaces the layout: implement OnPanelRefreshed and call ConfirmDeal / ClearOrder /
 * ClosePanel, and show the grids with UYogItemContainerWidget (GetSendContainer / GetReceiveContainer).
 * Created and removed by the trade component.
 */
UCLASS(Blueprintable)
class DEVKIT_API UYogTradeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Grid widget used for both offer grids. Empty = the built-in UYogItemContainerWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	TSubclassOf<UYogItemContainerWidget> GridWidgetClass;

	void SetTrader(UYogTradeComponent* InTrader);

	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogTradeComponent* GetTrader() const { return Trader.Get(); }

	/** The trader's stock. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetStockContainer() const;

	/** Your offer. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetSendContainer() const;

	/** Their offer. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetReceiveContainer() const;

	UFUNCTION(BlueprintCallable, Category = "Trade")
	void Refresh();

	UFUNCTION(BlueprintCallable, Category = "Trade")
	EYogTradeResult ConfirmDeal();

	/** Empties both offers: your items return to the bag and both Gold amounts go to 0. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	void ClearOrder();

	UFUNCTION(BlueprintCallable, Category = "Trade")
	void ClosePanel();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Trade")
	void OnPanelRefreshed(const FYogTradeDeal& Deal, int32 PlayerGold, const FText& Status);

private:
	UFUNCTION()
	void HandleTradeChanged();

	UFUNCTION()
	void HandleYourGoldCommitted(float Value, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleTheirGoldCommitted(float Value, ETextCommit::Type CommitMethod);

	void BuildFallbackLayout();
	USizeBox* BuildOfferPanel(bool bYours);
	void RebuildDeal(const FYogTradeDeal& Deal, int32 PlayerGold);
	void RebuildShelf(bool bYours);
	void RebuildSummary(const FYogTradeDeal& Deal);
	void HandleSendClicked(UYogItemContainerComponent* Container, int32 SlotIndex, FKey Button, bool bShift);
	void HandleReceiveClicked(UYogItemContainerComponent* Container, int32 SlotIndex, FKey Button, bool bShift);

	UTextBlock* AddLabel(UVerticalBox* Box, const FText& Text, const FLinearColor& Color, int32 FontSize = 11);
	UTextBlock* MakeText(const FText& Text, const FLinearColor& Color, int32 FontSize, bool bBold = false);
	UButton* MakeButton(const FText& Caption, TFunction<void()> Callback, TArray<TObjectPtr<UYogUiClickProxy>>& Store);
	UYogItemContainerWidget* MakeGrid(float SlotSize);

	/** A rounded column with a title, a tag and a body to fill. The returned box is what goes into the layout. */
	USizeBox* MakePanel(float MinWidth, const FLinearColor& Fill, const FLinearColor& Outline,
		UTextBlock*& OutTitle, UTextBlock*& OutTag, UVerticalBox*& OutBody);

	TWeakObjectPtr<UYogTradeComponent> Trader;
	FText LastStatus;

	UPROPERTY()
	TObjectPtr<UTextBlock> TitleLabel;

	UPROPERTY()
	FYogTradeOfferView YourView;

	UPROPERTY()
	FYogTradeOfferView TheirView;

	/** Rebuilt on every refresh. */
	UPROPERTY()
	TObjectPtr<UVerticalBox> ReceiveLinesBox;

	UPROPERTY()
	TObjectPtr<UVerticalBox> GiveLinesBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> VerdictLabel;

	UPROPERTY()
	TObjectPtr<UBorder> SwapFrame;

	UPROPERTY()
	TObjectPtr<UTextBlock> SwapLabel;

	UPROPERTY()
	TObjectPtr<UButton> ConfirmButton;

	/** Click handlers of the fixed buttons; they live as long as the widget. */
	UPROPERTY()
	TArray<TObjectPtr<UYogUiClickProxy>> ButtonProxies;

	/** Click handlers of the shelf buttons; replaced on every refresh. */
	UPROPERTY()
	TArray<TObjectPtr<UYogUiClickProxy>> ShelfProxies;

	bool bFallbackLayout = false;

	/** True while a refresh writes the Gold boxes, so the write is not read back as a player edit. */
	bool bSyncingGold = false;
};
