#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Trade/YogTradeTypes.h"
#include "YogTradeWidget.generated.h"

class UButton;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;
class UYogItemContainerComponent;
class UYogItemContainerWidget;
class UYogTradeComponent;
class UYogUiClickProxy;

/**
 * Trade panel for one UYogTradeComponent (the component's WidgetClass, or this class).
 *
 * The built-in layout has three item grids, a deal summary and three buttons:
 *  - Their goods: the trader's stock. Click a stack to add 1 to your order, Shift+click for all of
 *    it, right-click to take one back out.
 *  - Your offer: the sending grid. Drag items into it from Your bag (and back out to cancel).
 *  - Summary: prices, what you receive, what you send and the Gold difference.
 *  - Confirm deal settles everything at once; Clear order empties the order; Close cancels the deal.
 *
 * A WBP subclass replaces the layout: implement OnPanelRefreshed and call ConfirmDeal / ClearOrder /
 * ClosePanel, and show the grids with UYogItemContainerWidget (GetStockContainer / GetSendContainer).
 * Created and removed by the trade component.
 */
UCLASS(Blueprintable)
class DEVKIT_API UYogTradeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Grid widget used for all three grids. Empty = the built-in UYogItemContainerWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	TSubclassOf<UYogItemContainerWidget> GridWidgetClass;

	void SetTrader(UYogTradeComponent* InTrader);

	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogTradeComponent* GetTrader() const { return Trader.Get(); }

	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetStockContainer() const;

	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetSendContainer() const;

	UFUNCTION(BlueprintCallable, Category = "Trade")
	void Refresh();

	UFUNCTION(BlueprintCallable, Category = "Trade")
	EYogTradeResult ConfirmDeal();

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

	void BuildFallbackLayout();
	void RebuildSummary(const FYogTradeDeal& Deal, int32 PlayerGold);
	void HandleStockClicked(UYogItemContainerComponent* Container, int32 SlotIndex, FKey Button, bool bShift);

	UTextBlock* AddLabel(UVerticalBox* Box, const FText& Text, const FLinearColor& Color);
	UButton* MakeButton(const FText& Caption, TFunction<void()> Callback, bool bFixed);
	UYogItemContainerWidget* MakeGrid(float SlotSize);

	TWeakObjectPtr<UYogTradeComponent> Trader;
	FText LastStatus;

	UPROPERTY()
	TObjectPtr<UTextBlock> TitleLabel;

	UPROPERTY()
	TObjectPtr<UTextBlock> GoldLabel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> SummaryBox;

	UPROPERTY()
	TObjectPtr<UButton> ConfirmButton;

	UPROPERTY()
	TObjectPtr<UYogItemContainerWidget> StockGrid;

	UPROPERTY()
	TObjectPtr<UYogItemContainerWidget> SendGrid;

	UPROPERTY()
	TObjectPtr<UYogItemContainerWidget> BagGrid;

	/** Click handlers of the fixed buttons; they live as long as the widget. */
	UPROPERTY()
	TArray<TObjectPtr<UYogUiClickProxy>> ButtonProxies;

	/** Click handlers of the summary's remove buttons; replaced on every refresh. */
	UPROPERTY()
	TArray<TObjectPtr<UYogUiClickProxy>> RowProxies;

	bool bFallbackLayout = false;
};
