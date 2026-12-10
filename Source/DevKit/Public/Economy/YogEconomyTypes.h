#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "YogEconomyTypes.generated.h"

class UStaticMesh;
class UTexture2D;

USTRUCT(BlueprintType)
struct DEVKIT_API FYogItemAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy")
	FName Item;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy", meta = (ClampMin = "1"))
	int32 Count = 1;
};

/** One backpack cell. An empty cell has Item == None and Count == 0. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy")
	FName Item;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy")
	int32 Count = 0;

	bool IsEmpty() const { return Item.IsNone() || Count <= 0; }
};

/** Item table row. The row name is the item id used by recipes and the item backpack. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	FName Category;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Mesh drawn when the item lies on the ground. Empty = Project Settings > Yog > Economy > DefaultPickupMesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	TSoftObjectPtr<UStaticMesh> PickupMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "0.01"))
	float PickupScale = 1.f;

	/** Most of this item one backpack cell can hold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "1"))
	int32 MaxStack = 99;

	/** Illegal on the Ark: smuggling demands for it pay more, and security can confiscate it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	bool bContraband = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (MultiLine = "true"))
	FString Notes;
};

/**
 * Recipe table row. The row name is the recipe id.
 *
 * Every column is a flat scalar or plain string so the table survives a CSV / Excel round trip:
 * item lists are written "Wood:2; Stone:1" (a missing count means 1) instead of a struct array,
 * which UE would export as one unreadable "((Item=...,Count=...))" cell.
 */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogRecipeRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FText DisplayName;

	/** BuildingId of the structure that runs this recipe. None = any actor with a production component. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FName Building;

	/** Taken from the player's item backpack when a cycle starts. Empty = produces from nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FString Inputs;

	/** Put into the player's item backpack when a cycle completes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FString Outputs;

	/** Game minutes per cycle (1 game day = 1440 game minutes). Scales with the game clock's time scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe", meta = (ClampMin = "0.0"))
	float DurationMinutes = 60.f;

	/** First game day (1-based) on which a cycle may start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe|Condition", meta = (ClampMin = "1"))
	int32 MinDay = 1;

	/**
	 * Hours of the day in which a cycle may start: StartHour <= hour < EndHour. StartHour > EndHour
	 * wraps past midnight (20 -> 6 = night only). Equal values, or 0 -> 24, mean any hour.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe|Condition", meta = (ClampMin = "0", ClampMax = "24"))
	int32 StartHour = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe|Condition", meta = (ClampMin = "0", ClampMax = "24"))
	int32 EndHour = 24;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe", meta = (MultiLine = "true"))
	FString Notes;

	// Reports malformed item lists / hour windows in the CSV reimport dialog instead of at runtime.
	virtual void OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems) override;
};

/** A recipe row with its item lists parsed. This is what gameplay code works with. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogRecipe
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	FName RecipeId;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	FName Building;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	TArray<FYogItemAmount> Inputs;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	TArray<FYogItemAmount> Outputs;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	float DurationMinutes = 60.f;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	int32 MinDay = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	int32 StartHour = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Recipe")
	int32 EndHour = 24;
};

UENUM(BlueprintType)
enum class EYogProductionResult : uint8
{
	Started,
	Busy,
	UnknownRecipe,
	WrongBuilding,
	NotPlaced,
	DayLocked,
	OutsideHours,
	MissingInputs,
	OutputFull,
};

namespace YogEconomy
{
	/** Parses "Wood:2; Stone, Plank:3". Duplicate items are merged. Fails on the first malformed entry. */
	DEVKIT_API bool ParseItemList(const FString& Text, TArray<FYogItemAmount>& OutItems, FString& OutError);

	DEVKIT_API bool IsHourInWindow(int32 Hour, int32 StartHour, int32 EndHour);
}
