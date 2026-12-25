#include "DungeonRTS/DungeonStructures.h"

#include "DungeonRTS/DungeonGrid.h"

int32 FDungeonStructureStore::Create(FDungeonGrid& Grid, EDungeonStructureType Type, const FIntPoint& Cell, float Health, int32 Value, uint8 OwnerID)
{
	int32 ID = INDEX_NONE;
	if (FreeList.Num() > 0)
	{
		ID = FreeList.Last();
	}
	else
	{
		ID = Structures.Num();
	}

	// The grid is the validator. Only commit the record when the cell accepted the structure.
	if (!Grid.SetStructure(Cell, ID, FlagsForType(Type)))
	{
		return INDEX_NONE;
	}

	if (FreeList.Num() > 0)
	{
		FreeList.Pop(EAllowShrinking::No);
	}
	else
	{
		Structures.AddDefaulted();
	}

	FDungeonStructure& Record = Structures[ID];
	Record = FDungeonStructure();
	Record.ID = ID;
	Record.Type = Type;
	Record.Cell = Cell;
	Record.Health = Health;
	Record.MaxHealth = Health;
	Record.Value = Value;
	Record.OwnerID = OwnerID;
	Record.bActive = true;
	// Gates are built open so construction never traps anyone.
	Record.bOpen = Type == EDungeonStructureType::Gate;
	Record.bWantsOpen = Record.bOpen;
	++ActiveCount;
	return ID;
}

bool FDungeonStructureStore::Destroy(FDungeonGrid& Grid, int32 StructureID)
{
	FDungeonStructure* Record = Find(StructureID);
	if (!Record)
	{
		return false;
	}

	Grid.ClearStructure(Record->Cell);
	Record->bActive = false;
	Record->Type = EDungeonStructureType::None;
	FreeList.Add(StructureID);
	--ActiveCount;
	return true;
}

bool FDungeonStructureStore::SetGateOpen(FDungeonGrid& Grid, int32 StructureID, bool bOpen)
{
	FDungeonStructure* Record = Find(StructureID);
	if (!Record || !Record->IsGate())
	{
		return false;
	}
	if (Record->bOpen == bOpen)
	{
		return true;
	}

	EDungeonCellFlags Flags = FlagsForType(EDungeonStructureType::Gate);
	if (!bOpen)
	{
		Flags |= EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::BlocksVision;
	}

	// Re-adding the structure goes through the grid's mutation API, which bumps the navigation revision.
	Grid.ClearStructure(Record->Cell);
	Grid.SetStructure(Record->Cell, StructureID, Flags);
	Record->bOpen = bOpen;
	return true;
}

FDungeonStructure* FDungeonStructureStore::Find(int32 StructureID)
{
	if (Structures.IsValidIndex(StructureID) && Structures[StructureID].bActive)
	{
		return &Structures[StructureID];
	}
	return nullptr;
}

const FDungeonStructure* FDungeonStructureStore::Find(int32 StructureID) const
{
	if (Structures.IsValidIndex(StructureID) && Structures[StructureID].bActive)
	{
		return &Structures[StructureID];
	}
	return nullptr;
}

int32 FDungeonStructureStore::FindAtCell(const FDungeonGrid& Grid, const FIntPoint& Cell) const
{
	const FDungeonGridCell* GridCell = Grid.FindCell(Cell);
	if (!GridCell || GridCell->StructureID == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	return Find(GridCell->StructureID) ? GridCell->StructureID : INDEX_NONE;
}

void FDungeonStructureStore::Reset()
{
	Structures.Reset();
	FreeList.Reset();
	ActiveCount = 0;
}

EDungeonCellFlags FDungeonStructureStore::FlagsForType(EDungeonStructureType Type)
{
	switch (Type)
	{
	case EDungeonStructureType::Wall:
	case EDungeonStructureType::ReinforcedWall:
		return EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::BlocksVision | EDungeonCellFlags::Destructible;
	case EDungeonStructureType::Relic:
		return EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::Destructible;
	case EDungeonStructureType::Trap:
		return EDungeonCellFlags::HasTrap;
	case EDungeonStructureType::Treasure:
		return EDungeonCellFlags::HasResource;
	case EDungeonStructureType::Gate:
		return EDungeonCellFlags::Destructible;
	default:
		return EDungeonCellFlags::None;
	}
}
