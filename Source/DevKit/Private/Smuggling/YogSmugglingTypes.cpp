#include "Smuggling/YogSmugglingTypes.h"

#include "Smuggling/YogSmugglingRules.h"

DEFINE_LOG_CATEGORY(LogYogSmuggling);

void FYogDemandRow::OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems)
{
	const FString Id = InRowName.ToString();
	FString Error;

	TArray<FYogItemAmount> Items;
	if (!YogEconomy::ParseItemList(Wants, Items, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Demand '%s' Wants: %s"), *Id, *Error));
	}
	else if (Items.IsEmpty())
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Demand '%s' wants nothing."), *Id));
	}
	if (!YogEconomy::ParseItemList(Reward, Items, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Demand '%s' Reward: %s"), *Id, *Error));
	}

	TArray<FYogCondition> Conditions;
	if (!YogSmuggling::ParseConditions(Condition, Conditions, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Demand '%s' Condition: %s"), *Id, *Error));
	}
	if (Npc.IsNone())
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Demand '%s' has no Npc."), *Id));
	}
}

void FYogDialogueRow::OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems)
{
	const FString Id = InRowName.ToString();
	FString Error;

	TArray<FYogCondition> Conditions;
	if (!YogSmuggling::ParseConditions(Condition, Conditions, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Dialogue '%s' Condition: %s"), *Id, *Error));
	}
	TArray<FYogEffect> ParsedEffects;
	if (!YogSmuggling::ParseEffects(Effects, ParsedEffects, Error))
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Dialogue '%s' Effects: %s"), *Id, *Error));
	}

	if (Conversation.IsNone() && Type != EYogDialogueRowType::Choice)
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Dialogue '%s' has no Conversation."), *Id));
	}
	if (Type == EYogDialogueRowType::Choice && Parent.IsNone())
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Dialogue choice '%s' has no Parent line."), *Id));
	}
	if (Type == EYogDialogueRowType::Entry && Next.IsNone())
	{
		OutCollectedImportProblems.Add(FString::Printf(TEXT("Dialogue entry '%s' has no Next line."), *Id));
	}
	// Next targets are checked by UYogConversationSubsystem::ReloadTables: rows arrive here one at a
	// time during import, so a forward reference would look missing.
}
