#pragma once

#include "CoreMinimal.h"
#include "DungeonTypes.generated.h"

DEVKIT_API DECLARE_LOG_CATEGORY_EXTERN(DevKitDungeon, Log, All);

/** Grid address. Layer is stored from the start; navigation only walks layer 0 for now. */
USTRUCT(BlueprintType)
struct DEVKIT_API FDungeonGridCoord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	int32 X = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	int32 Y = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	int32 Layer = 0;

	FDungeonGridCoord() = default;

	FDungeonGridCoord(int32 InX, int32 InY, int32 InLayer = 0)
		: X(InX)
		, Y(InY)
		, Layer(InLayer)
	{
	}

	bool operator==(const FDungeonGridCoord& Other) const
	{
		return X == Other.X && Y == Other.Y && Layer == Other.Layer;
	}

	bool operator!=(const FDungeonGridCoord& Other) const
	{
		return !(*this == Other);
	}

	FIntPoint ToIntPoint() const
	{
		return FIntPoint(X, Y);
	}

	FString ToString() const
	{
		return FString::Printf(TEXT("(%d, %d, L%d)"), X, Y, Layer);
	}
};

FORCEINLINE uint32 GetTypeHash(const FDungeonGridCoord& Coord)
{
	return HashCombine(HashCombine(GetTypeHash(Coord.X), GetTypeHash(Coord.Y)), GetTypeHash(Coord.Layer));
}

UENUM(BlueprintType)
enum class EDungeonTerrainType : uint8
{
	Void,
	SolidRock,
	ReinforcedRock,
	DirtFloor,
	StoneFloor,
	Water,
	Lava,
	Bridge,
	Ramp
};

enum class EDungeonCellFlags : uint16
{
	None = 0,
	Walkable = 1 << 0,
	Buildable = 1 << 1,
	Diggable = 1 << 2,
	Destructible = 1 << 3,
	BlocksVision = 1 << 4,
	BlocksMovement = 1 << 5,
	HasTrap = 1 << 6,
	HasResource = 1 << 7,
	Reserved = 1 << 8,
	Claimed = 1 << 9,
};
ENUM_CLASS_FLAGS(EDungeonCellFlags)

UENUM(BlueprintType)
enum class EDungeonFaction : uint8
{
	Monster,
	Adventurer
};

UENUM(BlueprintType)
enum class EDungeonUnitRole : uint8
{
	Worker,
	Melee,
	Ranged,
	Siege,
	Thief,
	/** Lone looter with charge, heal and shield skills. */
	Hero
};

enum class EDungeonStructureType : uint8
{
	None,
	Wall,
	ReinforcedWall,
	Trap,
	Relic,
	Treasure,
	Gate
};

/** Orders express intent; actions express the current execution step. */
enum class EUnitOrderType : uint8
{
	None,
	Move,
	AttackTarget,
	AttackMove,
	HoldPosition,
	Patrol,
	Guard,
	Retreat,
	Work,
	Follow
};

enum class EOrderSource : uint8
{
	Autonomous,
	TaskManager,
	PartyLeader,
	Player,
	Forced
};

enum class EUnitAction : uint8
{
	Idle,
	Moving,
	Attacking,
	BreakingWall,
	Working,
	Looting
};

enum class ENavigationAction : uint8
{
	None,
	Move,
	OpenDoor,
	BreakWall,
	UseStairs,
	UsePortal,
	Wait
};

enum class EDungeonTaskType : uint8
{
	None,
	MineWall,
	Build,
	Repair,
	HaulResource,
	CollectCorpse,
	DeliverResource,
	OperateMachine,
	Patrol
};

enum class EDungeonGameState : uint8
{
	Preparing,
	Running,
	Won,
	Lost
};

/** Stable generational handle. Index is a storage slot, Generation rejects stale references. */
struct FUnitHandle
{
	int32 Index = INDEX_NONE;
	uint32 Generation = 0;

	FUnitHandle() = default;

	FUnitHandle(int32 InIndex, uint32 InGeneration)
		: Index(InIndex)
		, Generation(InGeneration)
	{
	}

	bool IsNull() const
	{
		return Index == INDEX_NONE;
	}

	bool operator==(const FUnitHandle& Other) const
	{
		return Index == Other.Index && Generation == Other.Generation;
	}

	bool operator!=(const FUnitHandle& Other) const
	{
		return !(*this == Other);
	}
};

FORCEINLINE uint32 GetTypeHash(const FUnitHandle& Handle)
{
	return HashCombine(GetTypeHash(Handle.Index), GetTypeHash(Handle.Generation));
}

/** One construction/navigation cell. 16 bytes with padding, matches the design sheet. */
struct FDungeonGridCell
{
	int32 StructureID = INDEX_NONE;
	int32 RoomID = INDEX_NONE;

	uint16 TerrainDurability = 0;
	uint16 BaseMovementCost = 100;

	uint16 Flags = 0;

	uint8 TerrainType = 0;
	uint8 OwnerID = 0;

	bool HasFlag(EDungeonCellFlags Flag) const
	{
		return (Flags & static_cast<uint16>(Flag)) != 0;
	}

	EDungeonTerrainType GetTerrain() const
	{
		return static_cast<EDungeonTerrainType>(TerrainType);
	}
};

namespace DungeonConst
{
	/** Fixed simulation step. 20 Hz, see design sheet section 16. */
	static constexpr float StepSeconds = 0.05f;
	static constexpr int32 MaxStepsPerFrame = 5;
	static constexpr int32 MonsterOwnerID = 1;
	static constexpr int32 AdventurerOwnerID = 2;
}
