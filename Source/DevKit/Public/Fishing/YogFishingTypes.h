#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "YogFishingTypes.generated.h"

UENUM(BlueprintType)
enum class EYogFishingState : uint8
{
	Idle,
	/** The player is holding the mouse button over valid water; casting when the hold completes. */
	Holding,
	/** Line is going out; input is locked. */
	Casting,
	/** Line is in the water, waiting for a bite. */
	Waiting,
	/** A fish is on; the player has BiteWindow seconds to react. */
	Bite
};

UENUM(BlueprintType)
enum class EYogFishingResult : uint8
{
	/** The player reacted inside the bite window. */
	Caught,
	/** The bite window ran out. */
	Escaped,
	/** The player reeled in before a bite. */
	Cancelled,
	/** Death, stun, being pushed away, or the water going away. */
	Interrupted
};

/**
 * Fishing loot table row. The row name is just a label for the catch; Item is what the player gets.
 *
 * One table can serve every water: rows with an empty Pool are eligible everywhere, rows with a Pool
 * only on waters whose LootPool matches. Every column is a flat scalar so the table survives a CSV
 * round trip (see SourceData/Fishing/DT_FishingLoot.csv).
 */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogFishingLootRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Water LootPool this row belongs to. None = every water. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing")
	FName Pool;

	/** Item id in the item table (Project Settings > Yog > Economy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing")
	FName Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing", meta = (ClampMin = "1"))
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing", meta = (ClampMin = "1"))
	int32 MaxCount = 1;

	/** Relative chance among the rows that are eligible. 0 = never rolled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** Water Roughness (0 calm .. 1 storm) range this row can be caught in, inclusive. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing|Condition", meta = (ClampMin = "0", ClampMax = "1"))
	float MinRoughness = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing|Condition", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxRoughness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing", meta = (MultiLine = "true"))
	FString Notes;

	// Reports bad rows in the CSV reimport dialog instead of at the first catch.
	virtual void OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems) override;
};

/** Per-water tuning for one fishing session. */
USTRUCT(BlueprintType)
struct FYogFishingSettings
{
	GENERATED_BODY()

	/** How long (s) the left mouse button must be held over valid water before the line is cast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float CastHoldTime = 0.5f;

	/** Time (s) the line takes to go out; the player cannot act and presses are ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float CastDuration = 0.6f;

	/** Shortest wait (s) between the line landing and a bite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float BiteDelayMin = 3.f;

	/** Longest wait (s) between the line landing and a bite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float BiteDelayMax = 8.f;

	/** How long (s) the player has to press the interact key after a bite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0.1", Units = "s"))
	float BiteWindow = 1.f;
};
