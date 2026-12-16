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
 * One deal as the panel shows it, and as it is settled on confirm. Receive is what the player takes
 * from the trader, Send is what the player puts in the sending grid. Net is Gold only: positive =
 * the player pays it, negative = the trader pays it. The two lists are kept apart; Net is never a
 * unit price.
 */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogTradeDeal
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	TArray<FYogItemAmount> Receive;

	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	TArray<FYogItemAmount> Send;

	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 ReceiveValue = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 SendValue = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	int32 Net = 0;

	/** Why the deal cannot be confirmed right now, or Ok. */
	UPROPERTY(BlueprintReadOnly, Category = "Trade")
	EYogTradeResult Result = EYogTradeResult::EmptyDeal;
};
