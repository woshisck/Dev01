#include "DungeonRTS/DungeonDefinitionSubsystem.h"

#include "DungeonRTS/DungeonSettings.h"
#include "DungeonRTS/DungeonTypes.h"
#include "DungeonRTS/DungeonUnitDefinition.h"

void UDungeonDefinitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

void UDungeonDefinitionSubsystem::Reload()
{
	UnitDefinitions.Reset();

	const UDungeonSettings* Settings = UDungeonSettings::Get();
	if (Settings)
	{
		for (const TSoftObjectPtr<UDungeonUnitDefinition>& Soft : Settings->UnitDefinitions)
		{
			if (const UDungeonUnitDefinition* Definition = Soft.LoadSynchronous())
			{
				UnitDefinitions.Add(Definition->ToData());
			}
		}
	}

	if (UnitDefinitions.Num() == 0)
	{
		UDungeonUnitDefinition::BuildDefaultDefinitions(UnitDefinitions);
		UE_LOG(DevKitDungeon, Log, TEXT("No unit definitions configured, using %d built-in definitions"), UnitDefinitions.Num());
	}
}

int32 UDungeonDefinitionSubsystem::FindUnitIndex(FName UnitID) const
{
	for (int32 Index = 0; Index < UnitDefinitions.Num(); ++Index)
	{
		if (UnitDefinitions[Index].ID == UnitID)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}
