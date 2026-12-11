#include "Fishing/YogFishingTypes.h"

void FYogFishingLootRow::OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems)
{
	const FString Row = InRowName.ToString();
	if (Item.IsNone())
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Fishing loot '%s' has no Item."), *Row));
	}
	if (MinCount < 1 || MaxCount < MinCount)
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Fishing loot '%s' needs 1 <= MinCount <= MaxCount."), *Row));
	}
	if (Weight < 0.f)
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Fishing loot '%s' has a negative Weight."), *Row));
	}
	if (MinRoughness < 0.f || MaxRoughness > 1.f || MinRoughness > MaxRoughness)
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Fishing loot '%s' needs 0 <= MinRoughness <= MaxRoughness <= 1."), *Row));
	}
}
