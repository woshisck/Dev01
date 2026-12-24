#pragma once

#include "CoreMinimal.h"
#include "DungeonRTS/DungeonTypes.h"

class FDungeonGrid;

struct FDungeonStructure
{
	int32 ID = INDEX_NONE;
	EDungeonStructureType Type = EDungeonStructureType::None;
	FIntPoint Cell = FIntPoint(-1, -1);

	float Health = 0.f;
	float MaxHealth = 0.f;

	/** Treasure: remaining gold. Other types: unused. */
	int32 Value = 0;

	float Cooldown = 0.f;
	uint8 OwnerID = 0;

	bool bActive = false;

	/** Traps are hidden from adventurer routing until they have fired once. */
	bool bRevealed = false;

	bool IsWall() const
	{
		return Type == EDungeonStructureType::Wall || Type == EDungeonStructureType::ReinforcedWall;
	}
};

/** Owns structure records. Cells only reference them by ID, so terrain and structure stay separate. */
class DEVKIT_API FDungeonStructureStore
{
public:
	/** Returns the new structure ID, or INDEX_NONE when the grid rejects the cell. */
	int32 Create(FDungeonGrid& Grid, EDungeonStructureType Type, const FIntPoint& Cell, float Health, int32 Value, uint8 OwnerID);

	/** Removes the record and its grid occupancy. */
	bool Destroy(FDungeonGrid& Grid, int32 StructureID);

	FDungeonStructure* Find(int32 StructureID);
	const FDungeonStructure* Find(int32 StructureID) const;

	int32 FindAtCell(const FDungeonGrid& Grid, const FIntPoint& Cell) const;

	int32 GetActiveCount() const { return ActiveCount; }
	void Reset();

	static EDungeonCellFlags FlagsForType(EDungeonStructureType Type);

	TArray<FDungeonStructure> Structures;

private:
	TArray<int32> FreeList;
	int32 ActiveCount = 0;
};
