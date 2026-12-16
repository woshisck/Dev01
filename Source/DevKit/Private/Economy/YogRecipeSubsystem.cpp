#include "Economy/YogRecipeSubsystem.h"

#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "System/YogSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogEconomy, Log, All);

UYogRecipeSubsystem* UYogRecipeSubsystem::GetRecipeSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UYogRecipeSubsystem>() : nullptr;
}

void UYogRecipeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReloadTables();
}

void UYogRecipeSubsystem::ReloadTables()
{
	Items.Reset();
	Recipes.Reset();

	const UYogSettings* Settings = UYogSettings::Get();
	if (!Settings)
	{
		return;
	}

	// Items first: recipe validation checks item ids against them.
	LoadItems(Settings->ItemTable.LoadSynchronous());
	LoadRecipes(Settings->RecipeTable.LoadSynchronous());

	UE_LOG(LogYogEconomy, Log, TEXT("Loaded %d item(s), %d recipe(s)."), Items.Num(), Recipes.Num());
}

void UYogRecipeSubsystem::LoadItems(UDataTable* Table)
{
	if (!Table)
	{
		return;
	}
	if (Table->GetRowStruct() != FYogItemRow::StaticStruct())
	{
		UE_LOG(LogYogEconomy, Error, TEXT("ItemTable %s does not use FYogItemRow."), *GetNameSafe(Table));
		return;
	}

	Table->ForeachRow<FYogItemRow>(TEXT("YogItems"), [this](const FName& RowName, const FYogItemRow& Row)
	{
		Items.Add(RowName, Row);
	});
}

void UYogRecipeSubsystem::LoadRecipes(UDataTable* Table)
{
	if (!Table)
	{
		UE_LOG(LogYogEconomy, Warning, TEXT("No RecipeTable set in Project Settings > Yog > Economy."));
		return;
	}
	if (Table->GetRowStruct() != FYogRecipeRow::StaticStruct())
	{
		UE_LOG(LogYogEconomy, Error, TEXT("RecipeTable %s does not use FYogRecipeRow."), *GetNameSafe(Table));
		return;
	}

	Table->ForeachRow<FYogRecipeRow>(TEXT("YogRecipes"), [this](const FName& RowName, const FYogRecipeRow& Row)
	{
		FYogRecipe Recipe;
		Recipe.RecipeId = RowName;
		Recipe.DisplayName = Row.DisplayName.IsEmpty() ? FText::FromName(RowName) : Row.DisplayName;
		Recipe.Building = Row.Building;
		Recipe.DurationMinutes = FMath::Max(0.f, Row.DurationMinutes);
		Recipe.MinDay = FMath::Max(1, Row.MinDay);
		Recipe.StartHour = FMath::Clamp(Row.StartHour, 0, 24);
		Recipe.EndHour = FMath::Clamp(Row.EndHour, 0, 24);

		FString Error;
		if (!YogEconomy::ParseItemList(Row.Inputs, Recipe.Inputs, Error))
		{
			UE_LOG(LogYogEconomy, Error, TEXT("Recipe '%s' dropped, Inputs: %s"), *RowName.ToString(), *Error);
			return;
		}
		if (!YogEconomy::ParseItemList(Row.Outputs, Recipe.Outputs, Error))
		{
			UE_LOG(LogYogEconomy, Error, TEXT("Recipe '%s' dropped, Outputs: %s"), *RowName.ToString(), *Error);
			return;
		}

		WarnUnknownItems(Recipe, Recipe.Inputs, TEXT("Inputs"));
		WarnUnknownItems(Recipe, Recipe.Outputs, TEXT("Outputs"));
		Recipes.Add(RowName, MoveTemp(Recipe));
	});
}

void UYogRecipeSubsystem::WarnUnknownItems(const FYogRecipe& Recipe, const TArray<FYogItemAmount>& List, const TCHAR* ListName) const
{
	// With no item table at all every id would be "unknown"; that is a setup gap, not a typo.
	if (Items.IsEmpty())
	{
		return;
	}
	for (const FYogItemAmount& Entry : List)
	{
		if (!Items.Contains(Entry.Item))
		{
			UE_LOG(LogYogEconomy, Warning, TEXT("Recipe '%s' %s uses '%s', which is not in the item table."),
				*Recipe.RecipeId.ToString(), ListName, *Entry.Item.ToString());
		}
	}
}

bool UYogRecipeSubsystem::FindRecipe(FName RecipeId, FYogRecipe& OutRecipe) const
{
	const FYogRecipe* Found = Recipes.Find(RecipeId);
	if (!Found)
	{
		return false;
	}
	OutRecipe = *Found;
	return true;
}

TArray<FName> UYogRecipeSubsystem::GetAllRecipeIds() const
{
	TArray<FName> Ids;
	Recipes.GetKeys(Ids);
	return Ids;
}

TArray<FYogRecipe> UYogRecipeSubsystem::GetRecipesForBuilding(FName BuildingId) const
{
	TArray<FYogRecipe> Result;
	for (const TPair<FName, FYogRecipe>& Pair : Recipes)
	{
		if (Pair.Value.Building.IsNone() || Pair.Value.Building == BuildingId)
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

bool UYogRecipeSubsystem::FindItem(FName ItemId, FYogItemRow& OutItem) const
{
	const FYogItemRow* Found = Items.Find(ItemId);
	if (!Found)
	{
		return false;
	}
	OutItem = *Found;
	return true;
}

TArray<FName> UYogRecipeSubsystem::GetItemIdsByCategory(FName Category) const
{
	TArray<FName> Result;
	for (const TPair<FName, FYogItemRow>& Pair : Items)
	{
		if (Pair.Value.Category == Category)
		{
			Result.Add(Pair.Key);
		}
	}
	return Result;
}

int32 UYogRecipeSubsystem::GetMaxStack(FName ItemId) const
{
	const FYogItemRow* Found = Items.Find(ItemId);
	return Found ? FMath::Max(1, Found->MaxStack) : DefaultMaxStack;
}
