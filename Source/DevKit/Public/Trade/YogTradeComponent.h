#pragma once

#include "CoreMinimal.h"
#include "Inventory/YogItemBackpackComponent.h"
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
 * A deal is two offers side by side. Your offer holds items from your bag plus Gold you add; their
 * offer holds items from the stock plus Gold they add. Everything has a value in Gold, so settling is
 * one comparison: YourTotal >= TheirTotal (see FYogTradeDeal), and both offers fit in their grids.
 * Items you add leave your bag at once and return if you cancel or take them back out; their items
 * stay in the stock until Confirm. Confirm is all or nothing. Closing the panel cancels the deal.
 *
 * A trade component is also a backpack (it derives from UYogItemBackpackComponent). Put one on the
 * player character and tick bIsPlayerBackpack: it then IS the player's bag, so the Tab panel, pickups,
 * building ports, fishing and every deal use its grid and its InitialItems.
 *
 * Money moves through UYogRunEconomySubsystem and the player's goods through the item backpack.
 * Stock, prices and the trader's cash (Budget) reset on level reload.
 */
UCLASS(ClassGroup = (Trade), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogTradeComponent : public UYogItemBackpackComponent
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

	/**
	 * Tick on the player character's component: this component becomes the player's real backpack
	 * (Tab panel, pickups, ports, production, deals), and the player may drop items into it. Leave off
	 * on traders, where the grid is the stock.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	bool bIsPlayerBackpack = false;

	virtual bool IsPlayerBackpack() const override { return bIsPlayerBackpack; }

	/** The one switch for the trade option. Flip at runtime with SetTradingEnabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	bool bTradingEnabled = true;

	/** Size of both offer grids (yours and theirs). Columns x Rows cells is the most either side can put on the table. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trade", meta = (ClampMin = "1"))
	int32 SendColumns = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trade", meta = (ClampMin = "1"))
	int32 SendRows = 2;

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

	/** Your offer: the items the player has put on the table. Null while no panel is open. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetSendGrid() const { return SendGrid; }

	/** Their offer: the items the player asked for. A draft view; the items stay in the stock until Confirm. Null while no panel is open. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	UYogItemContainerComponent* GetReceiveGrid() const { return ReceiveGrid; }

	/** Moves up to Count of Item from the player's bag into your offer; returns how many moved (the bag, the grid and AllowedItems limit it). */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	int32 AddToSend(FName Item, int32 Count);

	/** Moves up to Count of Item from your offer back into the bag; returns how many moved. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	int32 RemoveFromSend(FName Item, int32 Count);

	/** Adds up to Count of Item to their offer; returns how many were added (stock, price and the grid limit it). */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	int32 AddToReceive(FName Item, int32 Count);

	/** Removes up to Count of Item from their offer; returns how many were removed. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	int32 RemoveFromReceive(FName Item, int32 Count);

	/** Empties their offer's items (Gold untouched). */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	void ClearReceive();

	/** Empties both offers: your items return to the bag and both Gold amounts go to 0. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	void ClearOffers();

	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetReceiveCount(FName Item) const;

	/** Sets the Gold you add, clamped to 0..GetMaxYourGold. Nothing is spent before Confirm. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	void SetYourGold(int32 Amount);

	/** Sets the Gold they add, clamped to 0..GetMaxTheirGold. */
	UFUNCTION(BlueprintCallable, Category = "Trade")
	void SetTheirGold(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetYourGold() const { return YourGold; }

	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetTheirGold() const { return TheirGold; }

	/** The most Gold the player can add: their wallet. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetMaxYourGold() const;

	/** The most Gold the trader can add: its cash, or a large cap when its cash is unlimited. */
	UFUNCTION(BlueprintPure, Category = "Trade")
	int32 GetMaxTheirGold() const;

	/** The deal as it stands: both offers, values, totals and whether it could be confirmed. Changes nothing. */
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
	UYogItemContainerComponent* MakeOfferGrid(const FText& Name);
	void ReleaseOfferGrid(TObjectPtr<UYogItemContainerComponent>& Grid);
	void ReturnSentItems();

	UFUNCTION()
	void HandleConversationEvent(FName EventName, FName Npc);

	UFUNCTION()
	void HandleOfferGridChanged(int32 SlotIndex);

	/** Your offer. Real items: they left the bag when added. */
	UPROPERTY()
	TObjectPtr<UYogItemContainerComponent> SendGrid;

	/** Their offer. A draft view of what the player asked for; nothing leaves the stock before Confirm. */
	UPROPERTY()
	TObjectPtr<UYogItemContainerComponent> ReceiveGrid;

	UPROPERTY()
	TObjectPtr<UYogTradeWidget> TradeWidget;

	TWeakObjectPtr<APlayerController> HeldController;
	int32 YourGold = 0;
	int32 TheirGold = 0;
	int32 LiveBudget = -1;
	bool bTradeOpen = false;
	bool bOwnsPlayerHold = false;

	/** Set while a deal settles, so the grids changing do not refresh the panel half way. */
	bool bSettling = false;
};
