#pragma once

#include "CoreMinimal.h"
#include "DungeonRTS/DungeonGrid.h"
#include "DungeonRTS/DungeonNavigation.h"
#include "DungeonRTS/DungeonSettings.h"
#include "DungeonRTS/DungeonStructures.h"
#include "DungeonRTS/DungeonTypes.h"
#include "DungeonRTS/DungeonUnits.h"

enum class EDungeonCommandType : uint8
{
	None,
	Move,
	AttackMove,
	AttackTarget,
	HoldPosition,
	Guard,
	Patrol,
	Stop,
	Retreat,
	Mine,
	CancelDesignation,
	BuildStructure,
	RemoveStructure,
	Recruit,

	/** Opens or closes the gate at Cell together with every gate cell connected to it. */
	ToggleGate,

	/** Beta-test helper: spawns DefinitionID of either faction at Cell for free. */
	DebugSpawn,

	/** Beta-test helper: skips the countdown so the next wave starts now. */
	DebugStartWave,

	/** Beta-test helper: adds Cell.X stone and Cell.Y gold. */
	DebugAddResources
};

/** Player intent. Input creates these; the simulation validates and executes them at the start of a step. */
struct FDungeonCommand
{
	EDungeonCommandType Type = EDungeonCommandType::None;
	TArray<FUnitHandle> Units;

	/** Target cell, or the minimum corner of a rectangle. */
	FIntPoint Cell = FIntPoint::ZeroValue;

	/** Maximum corner (inclusive) of a rectangle for Mine / Build / Cancel. */
	FIntPoint CellB = FIntPoint::ZeroValue;

	FUnitHandle TargetUnit;
	FName DefinitionID;
	EDungeonStructureType Structure = EDungeonStructureType::None;

	/** Append to the unit's order queue instead of replacing the current order. */
	bool bQueue = false;
};

enum class EDungeonEventType : uint8
{
	UnitSpawned,
	UnitDied,
	UnitEscaped,
	UnitLevelUp,
	UnitDamaged,
	StructureBuilt,
	StructureDestroyed,
	TrapTriggered,
	ResourcesChanged,
	WaveStarted,
	WaveCleared,
	RelicDamaged,
	GameWon,
	GameLost,
	CommandRejected,
	LootStolen,
	HeroSkill,
	SecondWindCast
};

struct FDungeonEvent
{
	EDungeonEventType Type = EDungeonEventType::UnitSpawned;
	FUnitHandle Unit;
	FUnitHandle Other;
	FIntPoint Cell = FIntPoint::ZeroValue;
	float Value = 0.f;
	int32 Param = 0;
	FString Text;
};

struct FDungeonProjectile
{
	int32 FloorNode = INDEX_NONE;
	FVector2f Position = FVector2f::ZeroVector;
	FVector2f PrevPosition = FVector2f::ZeroVector;
	FVector2f Velocity = FVector2f::ZeroVector;
	float Damage = 0.f;
	float RemainingLife = 0.f;
	EDungeonFaction Faction = EDungeonFaction::Monster;
	FUnitHandle Owner;
};

struct FDungeonTask
{
	int32 TaskID = INDEX_NONE;
	int32 TargetCell = INDEX_NONE;
	FUnitHandle AssignedUnit;
	float Priority = 1.f;
	float RemainingWork = 0.f;
	EDungeonTaskType TaskType = EDungeonTaskType::None;
	EDungeonStructureType Structure = EDungeonStructureType::None;

	/** Cell the worker stands on while working. Reserved while the task is assigned. */
	int32 WorkCell = INDEX_NONE;

	int32 ReservedStone = 0;
	int32 ReservedGold = 0;
	bool bActive = false;
};

enum class EPartyObjective : uint8
{
	Relic,
	Treasure,
	Retreat
};

struct FAdventurerParty
{
	int32 ID = INDEX_NONE;
	TArray<FUnitHandle> Members;
	EPartyObjective Objective = EPartyObjective::Relic;
	int32 TargetCell = INDEX_NONE;
	int32 InitialSize = 0;
	bool bActive = false;
};

/** A doorway: the cell inside the room and the direction it leads out. */
struct FDungeonDoor
{
	FIntPoint Cell = FIntPoint::ZeroValue;
	FIntPoint Dir = FIntPoint::ZeroValue;
	/** Floor level of the branch behind an open entrance, in stair rises above the base. */
	int32 Level = 0;
};

enum class ECastleEdge : uint8 { Open, Gate, Door, Partition, Exterior };

struct FDungeonRoom
{
	FIntPoint Min;
	FIntPoint Size;
	FIntPoint Spawn;
	int32 Kind;
	int32 IncomeTicks = 0;
	int32 TrainTicks = 0;
	/** Toward the throne. Unused by the throne room itself. */
	FDungeonDoor Exit;
	/** Away from the throne: invaders come in here. The last room's one is the open entrance. */
	FDungeonDoor Entry;
	/** Floor level on the Exit side, in stair rises above the throne. */
	int32 Level = 0;
};

/** What a room grants to the player's units while they stand inside it. */
struct FDungeonRoomBonus
{
	float HealPerSecond = 0.f;
	float Damage = 0.f;
	float Armor = 0.f;
	float MoveSpeedScale = 1.f;
	float AttackSpeedScale = 1.f;
};

struct FDungeonRoomSpec
{
	const TCHAR* Name;
	FIntPoint Size;
	int32 Stone;
	TCHAR Key;
	FDungeonRoomBonus Bonus;
	const TCHAR* BonusText;
	int32 StonePerSecond = 0;
	int32 GoldPerSecond = 0;
	/** Unit the room creates once a second, free of charge. */
	const TCHAR* TrainsUnit = nullptr;
	/** +1 raises the rooms built after this one by a floor, -1 lowers them. */
	int32 StairStep = 0;
	float TrainSeconds = 0.f;
};

struct FDungeonLayout
{
	TArray<FDungeonRoom> Rooms;
	bool bCastleInterior = false;
	/** Interior landing of the main gate. */
	int32 EntranceCell = INDEX_NONE;
	/** Build sockets. The first branch connects to the exterior gate. */
	TArray<FDungeonDoor> OpenDoors;
	int32 RelicCell = INDEX_NONE;
	int32 LairCell = INDEX_NONE;
	int32 RelicStructureID = INDEX_NONE;
};

struct FDungeonSimStats
{
	int32 ActiveUnits = 0;
	int32 ActiveMonsters = 0;
	int32 ActiveAdventurers = 0;
	int32 ActiveCharacters = 0;
	int32 ActiveStructures = 0;
	int32 ActiveTasks = 0;
	int32 ActiveProjectiles = 0;
	int32 PendingPathRequests = 0;
	int32 ActivePaths = 0;
	int32 FlowFieldBuilds = 0;
	int32 Backlog = 0;
	uint64 StepCount = 0;

	float StepMs = 0.f;
	float NavigationMs = 0.f;
	float AIMs = 0.f;
	float MovementMs = 0.f;
	float AvoidanceMs = 0.f;
	float CombatMs = 0.f;
};

/**
 * Authoritative game simulation. Plain C++: no actors, no UObjects, so it runs headless and in tests.
 *
 * A fixed-timestep Step() runs the systems in the order documented in section 16.3 of the design sheet.
 * System logic is split by file: DungeonSimulation.cpp (clock, commands, spawning, structures),
 * DungeonSimMovement.cpp, DungeonSimCombat.cpp, DungeonSimAI.cpp (orders, utility, tasks, parties, waves).
 *
 * Members are public on purpose. This class is the aggregate of the simulation systems; the Unreal-facing
 * subsystems read them and submit FDungeonCommand to change anything.
 */
class DEVKIT_API FDungeonSimulation
{
public:
	explicit FDungeonSimulation(FDungeonGrid& InGrid);

	void Initialize(const FDungeonSimSettings& InSettings, const TArray<FDungeonUnitDefData>& InDefinitions);

	/** Clears all runtime state but keeps the grid; the generator repopulates it. */
	void ResetRuntimeState();

	/** Advances the accumulator and runs whole steps. Returns the number of steps executed. */
	int32 Update(float DeltaSeconds, float TimeScale);

	/** One fixed step. Public for tests and benchmarks. */
	void Step();

	void SubmitCommand(FDungeonCommand&& Command);
	void DrainEvents(TArray<FDungeonEvent>& OutEvents);

	// Definitions

	int32 FindDefinitionIndex(FName UnitID) const;
	const FDungeonUnitDefData* GetDefinition(int32 DefIndex) const;

	// Units

	FUnitHandle SpawnUnit(int32 DefIndex, const FVector2f& Position, bool bCreateCharacter);
	void SetUnitHome(const FUnitHandle& Handle, const FVector2f& Home);

	float GetInterpolationAlpha() const { return StepSeconds > KINDA_SMALL_NUMBER ? FMath::Clamp(Accumulator / StepSeconds, 0.f, 1.f) : 1.f; }

	/** Nearest unit of the faction under a point, or a null handle. */
	FUnitHandle PickUnit(const FVector2f& Point, float Tolerance, EDungeonFaction Faction) const;
	void CollectUnitsInRect(const FVector2f& MinCorner, const FVector2f& MaxCorner, EDungeonFaction Faction, TArray<FUnitHandle>& OutUnits) const;

	// Structures

	bool CanPlaceStructure(EDungeonStructureType Type, const FIntPoint& Cell, FString& OutReason) const;
	int32 PlaceStructure(EDungeonStructureType Type, const FIntPoint& Cell);

	/** True when any unit overlaps the cell. */
	bool IsCellOccupiedByUnit(const FIntPoint& Cell) const;

	/** Gold sitting in chests, where adventurers can take it. */
	int32 GetExposedGold() const;
	int32 GetStructureCostStone(EDungeonStructureType Type) const;
	float GetStructureHealth(EDungeonStructureType Type) const;
	void DamageStructure(int32 StructureID, float Amount, const FUnitHandle& Source);

	// Economy

	bool CanAfford(int32 Stone, int32 Gold) const { return Stone <= StoneAmount && Gold <= GoldAmount; }
	bool TrySpend(int32 Stone, int32 Gold);
	void AddResources(int32 Stone, int32 Gold);

	int32 GetStone() const { return StoneAmount; }
	int32 GetGold() const { return GoldAmount; }

	// Navigation helpers shared by systems

	FIntPoint FindNearestWalkableCell(const FIntPoint& Center, int32 MaxRadius) const;
	int32 GetNextWaveNumber() const { return WaveNumber + 1; }

	// Data (systems)

	FDungeonGrid& Grid;
	FDungeonSimSettings Settings;
	FRandomStream Random;

	TArray<FDungeonUnitDefData> Definitions;
	FDungeonUnitStorage Units;
	FDungeonCharacterManager Characters;
	FDungeonSpatialGrid Spatial;
	FDungeonStructureStore Structures;
	FDungeonNavigation Navigation;
	FDungeonLayout Layout;
	static TConstArrayView<FDungeonRoomSpec> RoomTypes();
	bool StartCastle();
	/** Turn picks the new entry's side, seen from the incoming invader path: 0 straight, 1 and 2 to either side. */
	const TCHAR* RoomError(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn = 0) const;
	bool BuildRoom(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn = 0);
	/** Doors a room would get at this placement. False when there is no open entrance to attach to. */
	bool PlanDoors(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn, FDungeonDoor& OutExit, FDungeonDoor& OutEntry) const;
	/** Floor height in cm above the throne room for a cell of a built room. */
	float RoomFloorHeight(const FDungeonRoom& Room, const FIntPoint& Cell) const;
	ECastleEdge RoomEdge(const FDungeonRoom& Room, FIntPoint Cell, FIntPoint Dir) const;
	/** Level of the branch whose open entrance is nearest to the cell. */
	int32 LevelAt(const FIntPoint& Cell) const;
	/** Branch whose open entrance a footprint would attach to, or INDEX_NONE. */
	int32 FindCoveredDoor(const FIntPoint& Min, const FIntPoint& Size) const;
	bool IsEntranceCell(int32 CellIndex) const;
	/** Cell invaders of a branch arrive on and flee back to. */
	int32 GetEntranceCell(int32 Branch) const;
	static constexpr float StairRise = 360.f;
	static constexpr float DeckClearance = 260.f;
	/** Extra ranged attack distance for each floor the shooter stands above the target. */
	static constexpr float HighGroundRange = 150.f;
	float AttackRangeAgainst(int32 Slot, int32 TargetSlot) const;
	/** Unit slots rooms leave free so invaders can always spawn. */
	static constexpr int32 ReservedInvaderSlots = 64;
	/** The built room a monster is standing in. Null for adventurers, the throne room and open floor. */
	const FDungeonRoomSpec* FindUnitRoom(int32 Slot) const;
	FDungeonRoomBonus GetRoomBonus(int32 Slot) const;
	FDungeonSimStats Stats;

	TArray<FDungeonTask> Tasks;
	TArray<FAdventurerParty> Parties;
	/** Arrows in flight only, packed: a finished one is swap-removed, so order is not stable. */
	TArray<FDungeonProjectile> Projectiles;

	EDungeonGameState GameState = EDungeonGameState::Preparing;
	int32 WaveNumber = 0;
	int32 WavesCleared = 0;
	/** Set by the raid game mode: each wave is a single hero looter. */
	bool bLooterRaid = false;
	int32 LootEscaped = 0;
	float WaveCountdown = 0.f;

	double SimTime = 0.0;
	float StepSeconds = DungeonConst::StepSeconds;

	/** Navigation profiles, registered once at Initialize. */
	int32 ProfileMonster = 0;
	int32 ProfileAdventurerNoBreach = 0;
	int32 ProfileAdventurerLight = 0;
	int32 ProfileAdventurerHeavy = 0;

private:
	struct FQueuedOrder
	{
		EUnitOrderType Type = EUnitOrderType::None;
		int32 Cell = INDEX_NONE;
		int32 CellB = INDEX_NONE;
		FVector2f Offset = FVector2f::ZeroVector;
		FUnitHandle Target;
	};

	struct FPendingDeath
	{
		FUnitHandle Victim;
		FUnitHandle Killer;
	};

	// DungeonSimulation.cpp
	void ProcessCommands();
	void ExecuteCommand(const FDungeonCommand& Command);
	void RejectCommand(const FString& Reason);
	void PublishEvent(EDungeonEventType Type, const FUnitHandle& Unit, const FUnitHandle& Other, const FIntPoint& Cell, float Value, int32 Param, const FString& Text = FString());
	void ApplyWorldChanges();
	void UpdateGates();
	void ToggleGates(const FIntPoint& Cell);
	void DepositTreasure(FDungeonStructure& Chest);
	void RemoveStructureAt(const FIntPoint& Cell);
	void RefreshStats();
	void ApplyLevelStats(int32 Slot);
	void ReleaseUnitResources(int32 Slot);
	int32 ProfileForDefinition(const FDungeonUnitDefData& Def) const;

	// DungeonSimMovement.cpp
	void ProcessPathRequests();
	void CalculateDesiredMovement();
	void ResolveLocalAvoidance();
	void IntegrateMovement();
	/** True when the unit stopped moving this call (arrived, failed or cut off); false while it is still travelling. */
	bool FollowNavigation(int32 Slot);
	bool BeginBreach(int32 Slot, int32 WallCell);
	void RequestPathForUnit(int32 Slot);
	void SteerToward(int32 Slot, const FVector2f& Target, float SpeedScale);
	void ResolveStaticCollision(FUnitMovementData& Move) const;
	float GapToCell(const FVector2f& Position, float Radius, const FIntPoint& Cell) const;
	void StopMoving(int32 Slot);
	/** True when the unit is in reach of what it is hitting, so it should not be walking or shoved. */
	bool IsEngaged(int32 Slot) const;
	/** Closest open position beside the target from which this unit could hit it. */
	bool FindMeleeSpot(int32 Slot, int32 TargetSlot, FVector2f& OutSpot) const;
	/** Moves a nearby melee attacker onto a free spot or makes it wait. False leaves the normal chase in charge. */
	bool ApproachMeleeTarget(int32 Slot, int32 TargetSlot);

	// DungeonHero.cpp
	void UpdateHeroSkills(int32 Slot);

	// DungeonSimCombat.cpp
	void ResolveCombat();
	void UpdateProjectiles();
	void UpdateTraps();
	void ApplyDamage(int32 Slot, float Amount, const FUnitHandle& Source);
	void FireProjectile(int32 Slot, int32 TargetSlot);
	void ResolveDeaths();
	FUnitHandle FindNearestEnemy(int32 Slot, float Range, bool bRequireLineOfSight) const;
	float GapBetween(int32 SlotA, int32 SlotB) const;

	// DungeonRooms.cpp
	void TrainUnit(const FDungeonRoom& Room, const TCHAR* UnitID);

	// DungeonSimAI.cpp
	void UpdateAI();
	void UpdateMonsterAI(int32 Slot);
	void UpdateAdventurerAI(int32 Slot);
	void UpdateWorkerAI(int32 Slot);
	bool TryEngage(int32 Slot, float Leash, const FVector2f& Anchor);
	void SetOrder(int32 Slot, EUnitOrderType Type, int32 Cell, int32 CellB, const FUnitHandle& Target, EOrderSource Source, FVector2f Offset = FVector2f::ZeroVector);
	void IssueOrder(int32 Slot, EUnitOrderType Type, int32 Cell, int32 CellB, const FUnitHandle& Target, bool bQueue, FVector2f Offset = FVector2f::ZeroVector);
	void CompleteOrder(int32 Slot);
	void BeginMoveTo(int32 Slot, int32 Cell, bool bGoalIsTarget, bool bFlow);
	void AssignTasks();
	void UpdateTaskWork();
	int32 CreateTask(EDungeonTaskType Type, int32 TargetCell, EDungeonStructureType Structure, int32 ReservedStone, float Work);
	void CancelTask(int32 TaskID, bool bRefund);
	void ReleaseTaskAssignment(int32 TaskID);
	void CompleteTask(int32 TaskID);
	void UpdateParties();
	void UpdateWaves();
	void StartWave();
	void SpawnWaveUnit(int32 DefIndex, int32 PartyID);
	int32 CreateParty();
	void TryLoot(int32 Slot);
	void HandleEscape(int32 Slot);

	// Data

	TArray<FDungeonCommand> CommandQueue;
	TArray<FDungeonEvent> EventBuffer;
	TArray<FPendingDeath> PendingDeaths;
	TMap<int32, TArray<FQueuedOrder>> QueuedOrders;

	TArray<int32> ScratchCells;
	float Accumulator = 0.f;
	uint32 LastGridRevision = 0;
	int32 StoneAmount = 0;
	int32 GoldAmount = 0;

	// Wave director
	TArray<int32> WaveSpawnQueue;
	float WaveSpawnTimer = 0.f;
	int32 WavePartyID = INDEX_NONE;
	bool bWaveActive = false;
	bool bWaveSpawningDone = true;
	int32 WaveAliveAtStart = 0;
};
