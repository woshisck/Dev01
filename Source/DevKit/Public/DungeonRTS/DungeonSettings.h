#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DungeonSettings.generated.h"

class UAnimSequenceBase;
class UDungeonUnitDefinition;
class UMaterialInterface;
class USkeletalMesh;

/** Optional skeletal art for one unit type. Units without an entry keep the placeholder cylinder. */
USTRUCT()
struct DEVKIT_API FDungeonSkeletalVisual
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<UAnimSequenceBase> IdleAnim;

	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<UAnimSequenceBase> MoveAnim;

	/** Without one the unit lunges at its target instead. */
	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<UAnimSequenceBase> AttackAnim;

	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<UAnimSequenceBase> HitAnim;

	/** Without one the unit disappears the moment it dies. */
	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<UAnimSequenceBase> DeathAnim;

	/** Optional override for material slot 0, used for team colours. */
	UPROPERTY(EditAnywhere, Category = "Visual")
	TSoftObjectPtr<UMaterialInterface> Material;

	/** Mesh height that maps to the unit's VisualSize height. Zero uses the mesh bounds, which include raised weapons. */
	UPROPERTY(EditAnywhere, Category = "Visual", meta = (ClampMin = "0", Units = "cm"))
	float ReferenceHeight = 0.f;

	/** Added to the facing yaw. Characters authored looking down +Y need -90. */
	UPROPERTY(EditAnywhere, Category = "Visual", meta = (Units = "deg"))
	float YawOffset = -90.f;
};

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

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 GateCostStone = 10;

	UPROPERTY(EditAnywhere, Category = "Economy")
	int32 ChestCostStone = 4;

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

	UPROPERTY(EditAnywhere, Category = "Construction")
	float GateHealth = 450.f;

	/** Delay between ordering a gate and it moving. */
	UPROPERTY(EditAnywhere, Category = "Construction", meta = (ClampMin = "0", Units = "s"))
	float GateToggleSeconds = 2.f;

	/** Damage per second any adventurer deals to a closed gate, even one that cannot breach walls. */
	UPROPERTY(EditAnywhere, Category = "Construction", meta = (ClampMin = "0"))
	float GateBashDPS = 6.f;

	/** Build and dig orders are instant for prototyping instead of going through workers. */
	UPROPERTY(EditAnywhere, Category = "Construction")
	bool bInstantConstruction = false;

	// Workers

	/** Off for now: workers cannot be recruited or start in the dungeon, and construction is instant. */
	UPROPERTY(EditAnywhere, Category = "Workers")
	bool bWorkersEnabled = false;

	// Looter raid

	/** The defender loses once the hero has carried this much gold out. */
	UPROPERTY(EditAnywhere, Category = "Looter Raid", meta = (ClampMin = "1"))
	int32 LooterGoldToLose = 200;

	/** Most gold the hero takes in one raid. */
	UPROPERTY(EditAnywhere, Category = "Looter Raid", meta = (ClampMin = "1"))
	int32 LooterCarry = 100;

	/** Extra starting gold in the raid mode, since rooms no longer grant units. */
	UPROPERTY(EditAnywhere, Category = "Looter Raid", meta = (ClampMin = "0"))
	int32 LooterBonusGold = 180;

	// Relic and treasure

	UPROPERTY(EditAnywhere, Category = "Defense")
	float RelicHealth = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Defense")
	int32 TreasureValue = 200;

	/** Gold moved from the stockpile by one chest order. */
	UPROPERTY(EditAnywhere, Category = "Defense", meta = (ClampMin = "1"))
	int32 TreasureDeposit = 50;

	UPROPERTY(EditAnywhere, Category = "Defense", meta = (ClampMin = "1"))
	int32 TreasureMaxPerChest = 200;

	/** Chests cannot be withdrawn while an adventurer is this close. */
	UPROPERTY(EditAnywhere, Category = "Defense", meta = (ClampMin = "0", Units = "cm"))
	float TreasureWithdrawSafeRadius = 600.f;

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

	/** Keyed by unit ID. The mesh is scaled to the unit's VisualSize height. */
	UPROPERTY(Config, EditAnywhere, Category = "Definitions")
	TMap<FName, FDungeonSkeletalVisual> SkeletalVisuals;

	static const UDungeonSettings* Get() { return GetDefault<UDungeonSettings>(); }
};
