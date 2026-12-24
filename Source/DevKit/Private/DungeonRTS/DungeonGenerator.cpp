#include "DungeonRTS/DungeonGenerator.h"

#include "DungeonRTS/DungeonSimulation.h"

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

void FDungeonGenerator::GenerateStarterDungeon(FDungeonSimulation& Sim)
{
	FDungeonGrid& Grid = Sim.Grid;
	if (Grid.GetWidth() < MinWidth || Grid.GetHeight() < MinHeight)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Starter dungeon needs at least a %d x %d grid, got %d x %d"), MinWidth, MinHeight, Grid.GetWidth(), Grid.GetHeight());
		return;
	}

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

	// Entrance hall at the bottom, then the main route north to the relic.
	DungeonGenerator_Carve(Grid, 58, 4, 69, 9, EDungeonTerrainType::StoneFloor);
	DungeonGenerator_Carve(Grid, 63, 10, 65, 44, EDungeonTerrainType::DirtFloor);
	DungeonGenerator_Carve(Grid, 54, 45, 74, 56, EDungeonTerrainType::StoneFloor);
	DungeonGenerator_Carve(Grid, 63, 57, 65, 70, EDungeonTerrainType::DirtFloor);

	// Relic room and treasure room.
	DungeonGenerator_Carve(Grid, 56, 71, 72, 86, EDungeonTerrainType::StoneFloor);
	DungeonGenerator_Carve(Grid, 73, 76, 75, 77, EDungeonTerrainType::DirtFloor);
	DungeonGenerator_Carve(Grid, 76, 71, 90, 82, EDungeonTerrainType::StoneFloor);

	// Side loop: a longer way around the main corridor that the player can wall off.
	DungeonGenerator_Carve(Grid, 40, 50, 53, 51, EDungeonTerrainType::DirtFloor);
	DungeonGenerator_Carve(Grid, 40, 52, 41, 78, EDungeonTerrainType::DirtFloor);
	DungeonGenerator_Carve(Grid, 42, 77, 55, 78, EDungeonTerrainType::DirtFloor);

	FDungeonLayout& Layout = Sim.Layout;
	const FIntPoint EntranceCell(63, 5);
	const FIntPoint RelicCell(64, 82);
	const FIntPoint LairCell(60, 75);
	Layout.EntranceCell = Grid.ToIndex(EntranceCell);
	Layout.RelicCell = Grid.ToIndex(RelicCell);
	Layout.LairCell = Grid.ToIndex(LairCell);

	Layout.RelicStructureID = Sim.PlaceStructure(EDungeonStructureType::Relic, RelicCell);
	if (Layout.RelicStructureID == INDEX_NONE)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Could not place the relic at %d,%d"), RelicCell.X, RelicCell.Y);
	}

	Sim.PlaceStructure(EDungeonStructureType::Treasure, FIntPoint(80, 76));
	Sim.PlaceStructure(EDungeonStructureType::Treasure, FIntPoint(85, 79));
	Sim.PlaceStructure(EDungeonStructureType::Treasure, FIntPoint(86, 73));

	// Starting garrison around the lair.
	TArray<int32> SpawnCells;
	Sim.Navigation.CollectOpenCellsNear(Layout.LairCell, 10, SpawnCells);

	struct FStarter
	{
		const TCHAR* ID;
		int32 Count;
	};
	const FStarter Starters[] = { { TEXT("Worker"), 3 }, { TEXT("GoblinWarrior"), 2 }, { TEXT("GoblinArcher"), 1 } };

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
