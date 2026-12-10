#include "Economy/YogEconomyTypes.h"

bool YogEconomy::ParseItemList(const FString& Text, TArray<FYogItemAmount>& OutItems, FString& OutError)
{
	OutItems.Reset();

	// Both separators are accepted because Excel in some locales rewrites list separators.
	static const TCHAR* Delimiters[] = { TEXT(";"), TEXT(",") };
	TArray<FString> Entries;
	Text.ParseIntoArray(Entries, Delimiters, UE_ARRAY_COUNT(Delimiters), true);

	for (const FString& RawEntry : Entries)
	{
		const FString Entry = RawEntry.TrimStartAndEnd();
		if (Entry.IsEmpty())
		{
			continue;
		}

		FString ItemText = Entry;
		FString CountText;
		Entry.Split(TEXT(":"), &ItemText, &CountText);
		ItemText.TrimStartAndEndInline();
		CountText.TrimStartAndEndInline();

		if (ItemText.IsEmpty())
		{
			OutError = FString::Printf(TEXT("entry '%s' has no item name"), *Entry);
			return false;
		}

		int32 Count = 1;
		if (!CountText.IsEmpty())
		{
			if (!CountText.IsNumeric() || CountText.Contains(TEXT(".")))
			{
				OutError = FString::Printf(TEXT("entry '%s' has a count that is not a whole number"), *Entry);
				return false;
			}
			Count = FCString::Atoi(*CountText);
		}
		if (Count <= 0)
		{
			OutError = FString::Printf(TEXT("entry '%s' needs a count above 0"), *Entry);
			return false;
		}

		const FName Item(*ItemText);
		FYogItemAmount* Existing = OutItems.FindByPredicate([Item](const FYogItemAmount& A)
		{
			return A.Item == Item;
		});
		if (Existing)
		{
			Existing->Count += Count;
		}
		else
		{
			OutItems.Add({ Item, Count });
		}
	}
	return true;
}

bool YogEconomy::IsHourInWindow(int32 Hour, int32 StartHour, int32 EndHour)
{
	const int32 Start = FMath::Clamp(StartHour, 0, 24) % 24;
	const int32 End = FMath::Clamp(EndHour, 0, 24) % 24;
	if (Start == End)
	{
		return true;
	}
	if (Start < End)
	{
		return Hour >= Start && Hour < End;
	}
	return Hour >= Start || Hour < End;
}

void FYogRecipeRow::OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems)
{
	TArray<FYogItemAmount> Parsed;
	FString Error;
	if (!YogEconomy::ParseItemList(Inputs, Parsed, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Recipe '%s' Inputs: %s"), *InRowName.ToString(), *Error));
	}
	if (!YogEconomy::ParseItemList(Outputs, Parsed, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Recipe '%s' Outputs: %s"), *InRowName.ToString(), *Error));
	}
	else if (Parsed.IsEmpty())
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Recipe '%s' has no Outputs."), *InRowName.ToString()));
	}
	if (DurationMinutes < 0.f)
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Recipe '%s' has a negative DurationMinutes."), *InRowName.ToString()));
	}
	if (StartHour < 0 || StartHour > 24 || EndHour < 0 || EndHour > 24)
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Recipe '%s' hours must be within 0-24."), *InRowName.ToString()));
	}
}
