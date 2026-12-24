#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DungeonSettings.generated.h"

class UDungeonUnitDefinition;

/** Every tunable the simulation reads. A plain struct copy is handed to the simulation, which never reads UObjects. */
USTRUCT(BlueprintType)
struct DEVKIT_API FDungeonSimSettings
{
	GENERATED_BODY()

	// Grid

	UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "16", ClampMax = "512"))
	int32 GridWidth = 128;

	UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "16", ClampMax = "512"))
	int32 GridHeight = 128;

	UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "1", ClampMax = "4"))
	int32 GridLayers = 1;

	UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "100", Units = "cm"))
	float CellSize = 200.f;

	UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "4", ClampMax = "64"))
	int32 ChunkSize = 16;

	UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "200", Units = "cm"))
	float SpatialCellSize = 400.f;

	// Simulation

	UPROPERTY(EditAnywhere, Category = "Simulation", meta = (ClampMin = "10", ClampMax = "30", Units = "Hz"))
	int32 SimulationHz = 20;

	UPROPERTY(EditAnywhere, Category = "Simulation", meta = (ClampMin = "1", ClampMax = "10"))
	int32 MaxStepsPerFrame = 5;

	UPROPERTY(EditAnywhere, Category = "Simulation")
	int32 RandomSeed = 1337;

	UPROPERTY(EditAnywhere, Category = "Simulation", meta = (ClampMin = "100"))
	int32 MaxUnits = 3000;

	// Navigation

	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ClampMin = "0.1", Units = "ms"))
	float PathBudgetMs = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Navigation", meta = (ClampMin = "0.1", Units = "s"))
	float FlowFieldRebuildSeconds = 0.5f;

	// Economy

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 StartingStone = 60;

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 StartingGold = 120;

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 StonePerMinedRock = 3;

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 WallCostStone = 4;

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 ReinforcedWallCostStone = 10;

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 TrapCostStone = 12;

	// Construction

	UPROPERTY(EditAnywhere, Category = "Construction")
	float RockDigWork = 100.f;

	UPROPERTY(EditAnywhere, Category = "Construction")
	float WallBuildWork = 40.f;

	UPROPERTY(EditAnywhere, Category = "Construction")
	float WallHealth = 300.f;

	UPROPERTY(EditAnywhere, Category = "Construction")
	float ReinforcedWallHealth = 900.f;

	UPROPERTY(EditAnywhere, Category = "Construction")
	float TrapDamage = 45.f;

	UPROPERTY(EditAnywhere, Category = "Construction", meta = (Units = "cm"))
	float TrapRadius = 160.f;

	UPROPERTY(EditAnywhere, Category = "Construction", meta = (Units = "s"))
	float TrapCooldown = 4.f;

	/** Build and dig orders are instant for prototyping instead of going through workers. */
	UPROPERTY(EditAnywhere, Category = "Construction")
	bool bInstantConstruction = false;

	// Relic and treasure

	UPROPERTY(EditAnywhere, Category = "Defense")
	float RelicHealth = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Defense")
	int32 TreasureValue = 200;

	// Waves

	UPROPERTY(EditAnywhere, Category = "Waves", meta = (Units = "s"))
	float FirstWaveDelay = 45.f;

	UPROPERTY(EditAnywhere, Category = "Waves", meta = (Units = "s"))
	float WaveRestSeconds = 25.f;

	UPROPERTY(EditAnywhere, Category = "Waves", meta = (ClampMin = "1"))
	int32 WavesToWin = 8;

	UPROPERTY(EditAnywhere, Category = "Waves")
	int32 WaveBaseSize = 4;

	UPROPERTY(EditAnywhere, Category = "Waves")
	int32 WaveSizeGrowth = 2;

	UPROPERTY(EditAnywhere, Category = "Waves", meta = (Units = "s"))
	float WaveSpawnInterval = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Waves")
	int32 WaveClearGold = 25;
};

/** Project Settings > Game > Dungeon RTS. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Dungeon RTS"))
class DEVKIT_API UDungeonSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDungeonSettings();

	UPROPERTY(Config, EditAnywhere, Category = "Simulation")
	FDungeonSimSettings Simulation;

	/** Leave empty to use the built-in worker, goblin, archer, knight, archer, sapper and thief. */
	UPROPERTY(Config, EditAnywhere, Category = "Definitions")
	TArray<TSoftObjectPtr<UDungeonUnitDefinition>> UnitDefinitions;

	static const UDungeonSettings* Get() { return GetDefault<UDungeonSettings>(); }
};
