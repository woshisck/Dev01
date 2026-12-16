#pragma once

#include "CoreMinimal.h"
#include "Economy/YogEconomyTypes.h"
#include "YogTradeTypes.generated.h"

/** Outcome of evaluating or confirming a deal. Ok is the only result that moved goods and Gold. */
UENUM(BlueprintType)
enum class EYogTradeResult : uint8
{
	Ok,
	TradingDisabled,
	EmptyDeal,
	NotForSale,
	OutOfStock,
	NotEnoughGold,
	NoSpace,
	TraderNoBudget,
	TraderFull,
	NoPlayer,
	/** The player's side is worth less than the trader's side. */
	OfferTooLow,
	/** An offer grid has no free cell left. */
	OfferFull,
	/** The trader does not take this item (AllowedItems). */
	NotAccepted,
};

/**
 * Optional price for one item. Trading works without any: unpriced items are worth 0 Gold when sent
 * and cannot be taken unless the trader's bUnpricedItemsFree is on. A price of 0 switches that
 * direction off for the item.
 */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogTradePrice
{
	GENERATED_BODY()

	/** Item id from the item table. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	FName Item;

	/** Gold the player pays per unit taken. 0 = the player cannot take this item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade", meta = (ClampMin = "0"))
	int32 BuyPrice = 0;

	/** Gold the trader pays per unit sent to it. 0 = the item counts as a gift worth nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade", meta = (ClampMin = "0"))
	int32 SellPrice = 0;

	/**
	 * The trader can always supply this item whatever its stock holds (a vending machine), and units
	 * sent to it are not stored.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trade")
	bool bUnlimitedStock = false;
};

/**
 * One deal as the panel shows it, and as it is settled on confirm. Each side puts items and Gold on
 * the table, and everything has a value in Gold, so the deal is one comparison:
 *   YourTotal  = SendValue    + YourGold     (your items, at what the trader pays for them, plus your Gold)
 *   TheirTotal = ReceiveValue + TheirGold    (their items, at what you pay for them, plus their Gold)
 * The deal goes through when YourTotal >= TheirTotal (the trader is not shortchanged) and both
 * offers fit. A surplus is a gift to the trader.
 */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogTradeDeal
{
	GENERATED_BODY()

	/** Their offer: the items the player takes from the trader. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	TArray<FYogItemAmount> Receive;

	/** Your offer: the items the player puts on the table. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	TArray<FYogItemAmount> Send;

	/** Gold value of the items in Receive, at the buy prices. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 ReceiveValue = 0;

	/** Gold value of the items in Send, at the sell prices. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 SendValue = 0;

	/** Gold the player adds to their offer. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 YourGold = 0;

	/** Gold the trader adds to their offer. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 TheirGold = 0;

	/** SendValue + YourGold. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 YourTotal = 0;

	/** ReceiveValue + TheirGold. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 TheirTotal = 0;

	/** YourTotal - TheirTotal. Negative = the player's offer is short by that much; positive = a gift. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 Surplus = 0;

	/** Gold the player's wallet loses: YourGold - TheirGold. Negative = the player comes out ahead in Gold. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 Net = 0;

	/** Why the deal cannot be confirmed right now, or Ok. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	EYogTradeResult Result = EYogTradeResult::EmptyDeal;
};
