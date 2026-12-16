#pragma once

#include "CoreMinimal.h"
#include "Inventory/YogItemContainerComponent.h"
#include "Trade/YogTradeTypes.h"
#include "YogTradeComponent.generated.h"

class APlayerCharacterBase;
class APlayerController;
class UYogTradeWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FYogTradeChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogDealCompletedSignature, const FYogTradeDeal&, Deal);

/**
 * An item container that can trade with the player: put it on any actor (a character, a stall, a
 * vending machine, an altar) and that actor gains a trade option. The grid (Columns, Rows,
 * InitialItems, DisplayName) is the trader's stock.
 *
 * The option is always there while bTradingEnabled is on: interacting with a station or talking to
 * a character lists "Trade", whether or not anything is priced. What a deal means is up to the
 * data: a stall prices its goods, an offering shrine prices nothing and takes gifts, a demand
 * board will list what it wants (see Plans/Trade_FuturePlan).
 *
 * The panel has the trader's stock, a sending grid and the player's bag. The player drags items
 * from the bag into the sending grid and clicks stock to add it to the order; nothing changes hands
 * until Confirm. Gold balances the two lists: Net = value taken - value sent, so the player pays
 * Net when positive and the trader pays when negative. Confirm is all or nothing. Closing the panel
 * cancels: sent items go back to the bag.
 *
 * Money moves through UYogRunEconomySubsystem and the player's goods through the item backpack.
 * Stock, prices and the trader's cash (Budget) reset on level reload.
 */
UCLASS(ClassGroup = (Trade), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogTradeComponent : public UYogItemContainerComponent
{
	GENERATED_BODY()

public:
	UYogTradeComponent();

	/** Optional prices. See FYogTradePrice for how items without a row behave. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	TArray<FYogTradePrice> PriceList;

	/** Stock items with no price (or a 0 buy price) can be taken for free. Off = they are not for sale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	bool bUnpricedItemsFree = false;

	/** Gold the trader can pay out when the player comes out ahead. -1 = unlimited. Rises when the player pays. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade", meta = (ClampMin = "-1"))
	int32 Budget = -1;

	/** The one switch for the trade option. Flip at runtime with SetTradingEnabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	bool bTradingEnabled = true;

	/** Size of the sending grid. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trade", meta = (ClampMin = "1"))
	int32 SendColumns = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trade", meta = (ClampMin = "1"))
	int32 SendRows = 3;

	/** Conversation effect Event:<this name> also opens the panel while the owner is the conversation partner. None = off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Conversation")
	FName TradeEventName = TEXT("OpenTrade");

	/** Text of the Trade answer that is added to a conversation with the owner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Conversation")
	FText ConversationOptionText;

	/** Blueprint subclass of the trade panel. Empty = the built-in code layout. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	TSubclassOf<UYogTradeWidget> WidgetClass;

	/** The trade component on Actor, or null. (Not FindOn: that name belongs to the container base.) */
	UFUNCTION(BlueprintPure, Category = "Trade")
	static UYogTradeComponent* FindTradeOn(const AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Trade")
	void SetTradingEnabled(bool bEnabled);

	/** Opens the trade panel for Player and holds them. False when it could not open. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	bool OpenTrade(APlayerCharacterBase* Player);

	/** Cancels the open deal (sent items return to the bag) and closes the panel. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	void CloseTrade();

	/** True while trading is on and no panel is open. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	bool CanOpenTrade() const;

	UFUNCTION(BlueprintPure, Category = "Trade")
	bool IsTradeOpen() const { return bTradeOpen; }

	// ---- The deal ----

	/** The grid the player drops items into to send them. Null while no panel is open. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetSendGrid() const { return SendGrid; }

	/** Adds up to Count of Item to the order; returns how many were added (stock limits it). */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	int32 AddToReceive(FName Item, int32 Count);

	/** Removes up to Count of Item from the order; returns how many were removed. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	int32 RemoveFromReceive(FName Item, int32 Count);

	UFUNCTION(BlueprintCallable, Category = "Trade")
	void ClearReceive();

	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetReceiveCount(FName Item) const;

	/** The deal as it stands: both lists, values, Net and whether it could be confirmed. Changes nothing. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	FYogTradeDeal EvaluateDeal() const;

	/** Settles the deal all or nothing. Anything but Ok left everything where it was. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	EYogTradeResult ConfirmDeal();

	/** Units the trader can supply: the stock count, or -1 for an unlimited row. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetStock(FName Item) const;

	/** Gold per unit the player pays for Item; 0 when it is not priced for sale. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetBuyPrice(FName Item) const;

	/** Gold per unit the trader pays for Item; 0 when it takes it as a gift. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetSellPrice(FName Item) const;

	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetBudget() const { return LiveBudget; }

	/** True when the conversation subsystem should list a Trade answer. Called by it. */
	bool ShouldOfferInConversation(FName NodeId) const;

	UFUNCTION(BlueprintPure, Category = "Trade")
	static FText DescribeResult(EYogTradeResult Result);

	/** Fires whenever the order, the sending grid, the stock or the cash changed. */
	UPROPERTY(BlueprintAssignable, Category = "Trade")
	FYogTradeChangedSignature OnTradeChanged;

	/** Fires after a deal is settled. The hook for quests, reputation and rewards. */
	UPROPERTY(BlueprintAssignable, Category = "Trade")
	FYogDealCompletedSignature OnDealCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Trade")
	FYogTradeChangedSignature OnTradeOpened;

	UPROPERTY(BlueprintAssignable, Category = "Trade")
	FYogTradeChangedSignature OnTradeClosed;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	const FYogTradePrice* FindPrice(FName Item) const;
	bool IsUnlimited(FName Item) const;
	TArray<FYogItemAmount> CollectSendGrid() const;
	void ReturnSentItems();

	UFUNCTION()
	void HandleConversationEvent(FName EventName, FName Npc);

	UFUNCTION()
	void HandleSendGridChanged(int32 SlotIndex);

	UPROPERTY()
	TObjectPtr<UYogItemContainerComponent> SendGrid;

	UPROPERTY()
	TObjectPtr<UYogTradeWidget> TradeWidget;

	/** The order: what the player takes from the stock. Counts only; nothing moves before Confirm. */
	TArray<FYogItemAmount> ReceiveOrder;

	TWeakObjectPtr<APlayerController> HeldController;
	int32 LiveBudget = -1;
	bool bTradeOpen = false;
	bool bOwnsPlayerHold = false;
};
