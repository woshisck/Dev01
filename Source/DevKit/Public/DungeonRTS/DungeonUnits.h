#pragma once

#include "CoreMinimal.h"
#include "DungeonRTS/DungeonTypes.h"

/** Plain copy of a UDungeonUnitDefinition so the simulation never touches UObjects. */
struct FDungeonUnitDefData
{
	FName ID;
	FString DisplayName;
	FString Species;

	EDungeonFaction Faction = EDungeonFaction::Monster;
	EDungeonUnitRole Role = EDungeonUnitRole::Melee;

	float MaxHealth = 80.f;
	float Damage = 12.f;
	float Armor = 3.f;
	float MoveSpeed = 320.f;
	float Radius = 35.f;

	/** Gap between collision circle edges at which an attack can land. */
	float AttackRange = 30.f;
	float AttackInterval = 1.f;
	float SightRange = 900.f;

	/** Damage per second against walls. Zero means the unit cannot breach. */
	float SiegeDPS = 0.f;

	/** Zero for melee. */
	float ProjectileSpeed = 0.f;

	/** Mining / building work units per second. Zero means the unit never takes tasks. */
	float WorkRate = 0.f;

	int32 RecruitCostGold = 0;
	int32 XPReward = 10;
	int32 GoldReward = 0;

	float Aggression = 0.5f;
	float Courage = 0.5f;
	float Greed = 0.3f;

	FLinearColor Color = FLinearColor::White;

	/** Cylinder diameter X/Y and height Z in centimetres. */
	FVector3f VisualSize = FVector3f(70.f, 70.f, 150.f);

	bool IsRanged() const { return ProjectileSpeed > KINDA_SMALL_NUMBER; }
};

struct FUnitMovementData
{
	FVector2f Position = FVector2f::ZeroVector;
	FVector2f PrevPosition = FVector2f::ZeroVector;
	FVector2f Velocity = FVector2f::ZeroVector;
	FVector2f DesiredVelocity = FVector2f::ZeroVector;

	float MovementSpeed = 0.f;
	float Radius = 35.f;
	float FacingYaw = 0.f;

	int32 CurrentCell = INDEX_NONE;
	int32 PathID = INDEX_NONE;
	int32 PathStep = 0;

	int16 Layer = 0;
};

struct FUnitCombatData
{
	float CurrentHealth = 1.f;
	float MaxHealth = 1.f;

	float AttackDamage = 0.f;
	float AttackRange = 0.f;
	float Armor = 0.f;
	float AttackCooldown = 0.f;
	float AttackInterval = 1.f;
	float SiegeDPS = 0.f;
	float ProjectileSpeed = 0.f;
	float SightRange = 0.f;
};

enum class EUnitNavState : uint8
{
	None,
	Pending,
	Following,
	Failed
};

/** Order, action and autonomy state. Cold RPG data lives in the character record instead. */
struct FUnitBrainData
{
	EDungeonFaction Faction = EDungeonFaction::Monster;
	EDungeonUnitRole Role = EDungeonUnitRole::Melee;
	int32 DefIndex = INDEX_NONE;
	int32 NavProfile = 0;

	EUnitOrderType OrderType = EUnitOrderType::None;
	EOrderSource OrderSource = EOrderSource::Autonomous;
	EUnitAction Action = EUnitAction::Idle;

	/** Move / AttackMove / Patrol destination, and the flow-field goal for adventurers. */
	int32 OrderCell = INDEX_NONE;
	FVector2f OrderOffset = FVector2f::ZeroVector;
	int32 OrderCellB = INDEX_NONE;

	/** Explicit target for AttackTarget and Follow. */
	FUnitHandle OrderTarget;

	/** Autonomously acquired enemy. */
	FUnitHandle CombatTarget;

	/** Structure being breached or attacked (wall, relic). */
	int32 TargetStructure = INDEX_NONE;

	FVector2f HomePos = FVector2f::ZeroVector;

	int32 TaskID = INDEX_NONE;
	int32 PartyID = INDEX_NONE;
	/** Invaders: which open entrance they came through. */
	int32 EntryBranch = 0;
	int32 CharacterIndex = INDEX_NONE;
	int32 CarriedGold = 0;
	bool bUsedSecondWind = false;

	EUnitNavState NavState = EUnitNavState::None;

	/** Current movement goal. Separate from OrderCell because chasing and breaching retarget temporarily. */
	int32 NavGoalCell = INDEX_NONE;
	uint32 NavSerial = 0;

	/** Consecutive failed first-path searches, so unreachable orders are abandoned instead of retried forever. */
	uint8 PathFailures = 0;
	bool bUseFlowField = false;

	/** Path goal is an occupied cell (relic) the unit only has to reach attack range of. */
	bool bGoalIsTarget = false;
	bool bDying = false;

	float CommitTimer = 0.f;
	float RetryTimer = 0.f;

	/** Melee approach bookkeeping: gives up for a moment when the gap to the target stops shrinking. */
	FUnitHandle ApproachTarget;
	/** Where the unit was when the current progress window started. */
	FVector2f ApproachAnchor = FVector2f::ZeroVector;
	float ApproachStallTime = 0.f;
	float ApproachWaitTime = 0.f;

	/** Hero skills: a positive time means the skill is running. */
	float ChargeTime = 0.f;
	float ChargeCooldown = 0.f;
	float ShieldTime = 0.f;
	float ShieldCooldown = 0.f;
	float HealTime = 0.f;
	float HealCooldown = 0.f;
	float WorkProgress = 0.f;

	float Aggression = 0.5f;
	float Courage = 0.5f;
	float Greed = 0.3f;
};

/**
 * Structure-of-arrays unit storage with generational handles.
 * A released slot bumps its generation so stale handles are rejected, then joins the free list.
 */
class DEVKIT_API FDungeonUnitStorage
{
public:
	TArray<FUnitMovementData> Movement;
	TArray<FUnitCombatData> Combat;
	TArray<FUnitBrainData> Brain;

	FUnitHandle Allocate();

	/** False when the handle is stale or null. */
	bool Release(const FUnitHandle& Handle);

	bool IsValid(const FUnitHandle& Handle) const;
	bool IsSlotActive(int32 Slot) const { return Active.IsValidIndex(Slot) && Active[Slot] != 0; }

	FUnitHandle MakeHandle(int32 Slot) const;

	int32 GetCapacity() const { return Generation.Num(); }
	int32 GetActiveCount() const { return ActiveCount; }

	void Reset();

private:
	TArray<uint32> Generation;
	TArray<uint8> Active;
	TArray<int32> FreeList;
	int32 ActiveCount = 0;
};

/** Long-term identity of a monster. Survives its runtime slot and is what save files reference. */
struct FMonsterCharacterRecord
{
	FGuid PersistentID;
	FString GivenName;

	int32 UnitDefinitionID = INDEX_NONE;

	int32 Experience = 0;
	int32 Level = 1;

	int32 KillCount = 0;
	int32 BattlesSurvived = 0;

	bool bDead = false;

	float Aggression = 0.5f;
	float Courage = 0.5f;
	float Greed = 0.3f;
};

class DEVKIT_API FDungeonCharacterManager
{
public:
	int32 CreateRecord(int32 DefIndex, const FDungeonUnitDefData& Def, FRandomStream& Random);

	FMonsterCharacterRecord* Find(int32 Index);
	const FMonsterCharacterRecord* Find(int32 Index) const;

	/** Returns true when the character gained at least one level. */
	bool AddExperience(int32 Index, int32 Amount);

	static int32 ExperienceForNextLevel(int32 Level);

	/** Stat multiplier applied to health and damage per level above 1. */
	static float LevelMultiplier(int32 Level);

	int32 GetCount() const { return Records.Num(); }
	int32 CountAlive() const;
	void Reset() { Records.Reset(); }

	TArray<FMonsterCharacterRecord> Records;
};

/**
 * Uniform bucket grid rebuilt every step with a counting sort, so queries and rebuilds never allocate
 * after the first call. Cell size is independent of the construction grid.
 */
class DEVKIT_API FDungeonSpatialGrid
{
public:
	void Initialize(const FVector2D& InOrigin, const FVector2D& InExtent, float InCellSize);
	void Rebuild(const FDungeonUnitStorage& Units);

	/** Calls Func(Slot) for every unit whose bucket overlaps the circle. Callers still do the exact distance test. */
	template <typename FuncType>
	void ForEachNear(const FVector2f& Center, float Radius, FuncType&& Func) const
	{
		if (BucketsX <= 0)
		{
			return;
		}

		const int32 MinX = FMath::Clamp(FMath::FloorToInt((Center.X - Radius - static_cast<float>(Origin.X)) / CellSize), 0, BucketsX - 1);
		const int32 MaxX = FMath::Clamp(FMath::FloorToInt((Center.X + Radius - static_cast<float>(Origin.X)) / CellSize), 0, BucketsX - 1);
		const int32 MinY = FMath::Clamp(FMath::FloorToInt((Center.Y - Radius - static_cast<float>(Origin.Y)) / CellSize), 0, BucketsY - 1);
		const int32 MaxY = FMath::Clamp(FMath::FloorToInt((Center.Y + Radius - static_cast<float>(Origin.Y)) / CellSize), 0, BucketsY - 1);

		for (int32 Y = MinY; Y <= MaxY; ++Y)
		{
			for (int32 X = MinX; X <= MaxX; ++X)
			{
				const int32 Bucket = X + Y * BucketsX;
				for (int32 Entry = BucketStart[Bucket]; Entry < BucketStart[Bucket + 1]; ++Entry)
				{
					Func(Entries[Entry]);
				}
			}
		}
	}

	int32 GetBucketCount() const { return BucketsX * BucketsY; }

private:
	int32 ToBucket(const FVector2f& Pos) const;

	FVector2D Origin = FVector2D::ZeroVector;
	float CellSize = 400.f;
	int32 BucketsX = 0;
	int32 BucketsY = 0;

	TArray<int32> BucketStart;
	TArray<int32> Entries;
	TArray<int32> ScratchBucket;
	TArray<int32> ScratchFill;
};
