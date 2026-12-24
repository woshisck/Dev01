#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DungeonRTS/DungeonUnits.h"
#include "DungeonDefinitionSubsystem.generated.h"

/**
 * Runtime lookup for unit definitions. Loads the assets listed in Project Settings > Dungeon RTS and falls
 * back to the built-in defaults when the list is empty, so the game runs before any data asset exists.
 */
UCLASS()
class DEVKIT_API UDungeonDefinitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void Reload();

	const TArray<FDungeonUnitDefData>& GetUnitDefinitions() const { return UnitDefinitions; }
	int32 FindUnitIndex(FName UnitID) const;

private:
	TArray<FDungeonUnitDefData> UnitDefinitions;
};
