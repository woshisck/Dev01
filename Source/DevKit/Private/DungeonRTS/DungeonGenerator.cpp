#include "DungeonRTS/DungeonGenerator.h"

#include "DungeonRTS/DungeonSimulation.h"

// Room metrics from the building design document: 3 x 3 rooms of 12 x 12 cells, one-cell walls, two-cell doors.
static const int32 DungeonRoomSize = 12;
static const int32 DungeonRoomPitch = DungeonRoomSize + 1;
static const int32 DungeonDoorWidth = 2;
static const FIntPoint DungeonFirstRoomMin(45, 4);

static void DungeonGenerator_Carve(FDungeonGrid& Grid, int32 MinX, int32 MinY, int32 MaxX, int32 MaxY, EDungeonTerrainType Terrain)
{
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		for (int32 X = MinX; X <= MaxX; ++X)
		{
			Grid.SetTerrain(FIntPoint(X, Y), Terrain, 0);
		}
	}
}

static FIntPoint DungeonGenerator_RoomMin(int32 Column, int32 Row)
{
	return DungeonFirstRoomMin + FIntPoint(Column * DungeonRoomPitch, Row * DungeonRoomPitch);
}

/** Opens the middle of the wall between a room and its neighbour at +X, or at +Y when bAlongY is set. */
static void DungeonGenerator_CarveDoor(FDungeonGrid& Grid, int32 Column, int32 Row, bool bAlongY)
{
	const FIntPoint Min = DungeonGenerator_RoomMin(Column, Row);
	const int32 Start = (DungeonRoomSize - DungeonDoorWidth) / 2;
	const int32 End = Start + DungeonDoorWidth - 1;
	if (bAlongY)
	{
		const int32 WallY = Min.Y + DungeonRoomSize;
		DungeonGenerator_Carve(Grid, Min.X + Start, WallY, Min.X + End, WallY, EDungeonTerrainType::DirtFloor);
	}
	else
	{
		const int32 WallX = Min.X + DungeonRoomSize;
		DungeonGenerator_Carve(Grid, WallX, Min.Y + Start, WallX, Min.Y + End, EDungeonTerrainType::DirtFloor);
	}
}

void FDungeonGenerator::GenerateStarterDungeon(FDungeonSimulation& Sim, TConstArrayView<FBox> CastleFloors)
{
	FDungeonGrid& Grid = Sim.Grid;
	if (Grid.GetWidth() < MinWidth || Grid.GetHeight() < MinHeight)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Starter dungeon needs at least a %d x %d grid, got %d x %d"), MinWidth, MinHeight, Grid.GetWidth(), Grid.GetHeight());
		return;
	}

	if (!CastleFloors.IsEmpty())
	{
		// Masonry blocks movement, excavation and sight outside the floor sections.
		DungeonGenerator_Carve(Grid, 0, 0, Grid.GetWidth() - 1, Grid.GetHeight() - 1, EDungeonTerrainType::ReinforcedRock);
		for (const FBox& Floor : CastleFloors)
		{
			const FIntPoint Min = Grid.PosToCell(FVector2f(Floor.Min.X + 1, Floor.Min.Y + 1));
			const FIntPoint Max = Grid.PosToCell(FVector2f(Floor.Max.X - 1, Floor.Max.Y - 1));
			DungeonGenerator_Carve(Grid, FMath::Max(0, Min.X), FMath::Max(0, Min.Y),
				FMath::Min(Grid.GetWidth() - 1, Max.X), FMath::Min(Grid.GetHeight() - 1, Max.Y), EDungeonTerrainType::StoneFloor);
		}
	}
	else
	{
		const int32 Width = Grid.GetWidth();
		const int32 Height = Grid.GetHeight();
		const uint16 RockDurability = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(Sim.Settings.RockDigWork), 1, 60000));

		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				const bool bBorder = X == 0 || Y == 0 || X == Width - 1 || Y == Height - 1;
				if (bBorder)
				{
					Grid.SetTerrain(FIntPoint(X, Y), EDungeonTerrainType::ReinforcedRock, 0);
				}
				else
				{
					Grid.SetTerrain(FIntPoint(X, Y), EDungeonTerrainType::SolidRock, RockDurability);
				}
			}
		}

		// Row 0 is the entrance side and row 2 holds the relic. Column 1 is the main route.
		for (int32 Row = 0; Row < 3; ++Row)
		{
			for (int32 Column = 0; Column < 3; ++Column)
			{
				const FIntPoint Min = DungeonGenerator_RoomMin(Column, Row);
				DungeonGenerator_Carve(Grid, Min.X, Min.Y, Min.X + DungeonRoomSize - 1, Min.Y + DungeonRoomSize - 1, EDungeonTerrainType::StoneFloor);
			}
		}

		// Main route: entrance, hall, relic room.
		DungeonGenerator_CarveDoor(Grid, 1, 0, true);
		DungeonGenerator_CarveDoor(Grid, 1, 1, true);

		// Side loop through column 0: a way around anything the player builds between the hall and the relic.
		DungeonGenerator_CarveDoor(Grid, 0, 1, false);
		DungeonGenerator_CarveDoor(Grid, 0, 1, true);
		DungeonGenerator_CarveDoor(Grid, 0, 2, false);

		// Treasure room beside the relic, and spare rooms off the entrance and the hall.
		DungeonGenerator_CarveDoor(Grid, 1, 2, false);
		DungeonGenerator_CarveDoor(Grid, 0, 0, false);
		DungeonGenerator_CarveDoor(Grid, 1, 0, false);
		DungeonGenerator_CarveDoor(Grid, 1, 1, false);
	}
	FDungeonLayout& Layout = Sim.Layout;
	Layout.bCastleInterior = !CastleFloors.IsEmpty();
	const FIntPoint EntranceCell(64, 5);
	const FIntPoint RelicCell(64, 38);
	const FIntPoint LairCell(60, 34);
	Layout.EntranceCell = Grid.ToIndex(EntranceCell);
	Layout.RelicCell = Grid.ToIndex(RelicCell);
	Layout.LairCell = Grid.ToIndex(LairCell);

	Layout.RelicStructureID = Sim.PlaceStructure(EDungeonStructureType::Relic, RelicCell);
	if (Layout.RelicStructureID == INDEX_NONE)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Could not place the relic at %d,%d"), RelicCell.X, RelicCell.Y);
	}

	// The starting hoards are bait the player did not pay for, so they cannot be cashed out.
	for (const FIntPoint& HoardCell : { FIntPoint(75, 34), FIntPoint(79, 38), FIntPoint(80, 32) })
	{
		if (FDungeonStructure* Hoard = Sim.Structures.Find(Sim.PlaceStructure(EDungeonStructureType::Treasure, HoardCell)))
		{
			Hoard->bFixed = true;
		}
	}

	// Starting garrison around the lair.
	TArray<int32> SpawnCells;
	Sim.Navigation.CollectOpenCellsNear(Layout.LairCell, 10, SpawnCells);

	struct FStarter
	{
		const TCHAR* ID;
		int32 Count;
	};
	const FStarter Starters[] = { { TEXT("Worker"), Sim.Settings.bWorkersEnabled ? 3 : 0 }, { TEXT("GoblinWarrior"), 2 }, { TEXT("GoblinArcher"), 1 } };

	int32 CellCursor = 0;
	for (const FStarter& Starter : Starters)
	{
		const int32 DefIndex = Sim.FindDefinitionIndex(Starter.ID);
		for (int32 Index = 0; Index < Starter.Count && DefIndex != INDEX_NONE && SpawnCells.Num() > 0; ++Index)
		{
			const int32 Cell = SpawnCells[CellCursor++ % SpawnCells.Num()];
			Sim.SpawnUnit(DefIndex, Grid.CellCenter(Grid.ToPoint(Cell)), true);
		}
	}

	Grid.MarkAllChunksVisualDirty();
}
