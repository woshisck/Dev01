#pragma once

#include "CoreMinimal.h"
#include "Economy/YogEconomyTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "YogRecipeSubsystem.generated.h"

class UDataTable;

/**
 * Read-only recipe / item database built from the tables in Project Settings > Yog > Economy.
 * Rows are parsed once on Initialize; a row whose item list does not parse is dropped with a warning
 * so one bad Excel cell cannot stall a production chain with a half-read recipe.
 */
UCLASS()
class DEVKIT_API UYogRecipeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Economy", meta = (WorldContext = "WorldContextObject"))
	static UYogRecipeSubsystem* GetRecipeSubsystem(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Re-reads both tables, e.g. after reimporting the CSVs while the game is running. */
	UFUNCTION(BlueprintCallable, Category = "Economy")
	void ReloadTables();

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool FindRecipe(FName RecipeId, FYogRecipe& OutRecipe) const;

	const FYogRecipe* FindRecipe(FName RecipeId) const { return Recipes.Find(RecipeId); }

	UFUNCTION(BlueprintPure, Category = "Economy")
	TArray<FName> GetAllRecipeIds() const;

	/** Recipes whose Building matches BuildingId, plus the ones with no Building requirement. */
	UFUNCTION(BlueprintCallable, Category = "Economy")
	TArray<FYogRecipe> GetRecipesForBuilding(FName BuildingId) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool FindItem(FName ItemId, FYogItemRow& OutItem) const;

	UFUNCTION(BlueprintPure, Category = "Economy")
	bool IsKnownItem(FName ItemId) const { return Items.Contains(ItemId); }

	/** Ids of every item whose Category column matches, in no particular order. */
	UFUNCTION(BlueprintPure, Category = "Economy")
	TArray<FName> GetItemIdsByCategory(FName Category) const;

	/** MaxStack from the item table; DefaultMaxStack for an item the table does not list. */
	UFUNCTION(BlueprintPure, Category = "Economy")
	int32 GetMaxStack(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Economy")
	bool IsContraband(FName ItemId) const
	{
		const FYogItemRow* Row = Items.Find(ItemId);
		return Row && Row->bContraband;
	}

	static constexpr int32 DefaultMaxStack = 99;

private:
	void LoadItems(UDataTable* Table);
	void LoadRecipes(UDataTable* Table);
	void WarnUnknownItems(const FYogRecipe& Recipe, const TArray<FYogItemAmount>& List, const TCHAR* ListName) const;

	TMap<FName, FYogItemRow> Items;
	TMap<FName, FYogRecipe> Recipes;
};
