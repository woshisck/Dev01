#include "DungeonRTS/DungeonSimulation.h"

TConstArrayView<FDungeonRoomSpec> FDungeonSimulation::RoomTypes()
{
	static const FDungeonRoomSpec Types[] = {
		{TEXT("Corridor"), TEXT("Worker"), {2,4}, 3, 'Q'},
		{TEXT("Treasury"), TEXT("GoblinArcher"), {3,3}, 8, 'Z'},
		{TEXT("Kitchen"), TEXT("Worker"), {3,4}, 6, 'V'},
		{TEXT("Bedroom"), TEXT("Worker"), {3,3}, 5, 'N'},
		{TEXT("Barracks"), TEXT("GoblinWarrior"), {4,4}, 10, 'M'}
	};
	return MakeArrayView(Types);
}

bool FDungeonSimulation::StartCastle()
{
	const FIntPoint Min(Grid.GetWidth()/2 - 2, Grid.GetHeight()/2 - 2);
	const int32 Guard = FindDefinitionIndex(TEXT("GoblinWarrior"));
	if (Min.X < 0 || Min.Y < 0 || Guard == INDEX_NONE || !Layout.Rooms.IsEmpty())
	{
		return false;
	}
	for (int32 Y = 0; Y < Grid.GetHeight(); ++Y)
	{
		for (int32 X = 0; X < Grid.GetWidth(); ++X)
		{
			const bool bInside = X >= Min.X && X < Min.X+4 && Y >= Min.Y && Y < Min.Y+4;
			Grid.SetTerrain({X,Y}, bInside ? EDungeonTerrainType::StoneFloor : EDungeonTerrainType::ReinforcedRock);
		}
	}
	const FIntPoint Throne = Min + FIntPoint(2,3);
	const FIntPoint Spawn = Min + FIntPoint(1,2);
	Layout.bCastleInterior = true;
	Layout.Rooms.Add(FDungeonRoom{Min, {4,4}, Spawn, INDEX_NONE});
	Layout.RelicCell = Grid.ToIndex(Throne);
	Layout.LairCell = Grid.ToIndex(Spawn);
	Layout.EntranceCell = Grid.ToIndex(Min + FIntPoint(1,0));
	Layout.RelicStructureID = PlaceStructure(EDungeonStructureType::Relic, Throne);
	Grid.MarkAllChunksVisualDirty();
	return Layout.RelicStructureID != INDEX_NONE && !SpawnUnit(Guard, Grid.CellCenter(Spawn), true).IsNull();
}

const TCHAR* FDungeonSimulation::RoomError(int32 Kind, FIntPoint Min, bool bRotate) const
{
	if (Layout.Rooms.IsEmpty() || !RoomTypes().IsValidIndex(Kind) ||
		GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost)
	{
		return TEXT("Building unavailable");
	}
	const auto& Spec = RoomTypes()[Kind];
	FIntPoint Size = Spec.Size;
	if (bRotate) Swap(Size.X, Size.Y);
	if (!Grid.IsInBounds(Min) || !Grid.IsInBounds(Min + Size - FIntPoint(1,1))) return TEXT("Outside the grid");
	if (!CanAfford(Spec.Stone, 0)) return TEXT("Need more stone");
	if (Units.GetActiveCount() >= Settings.MaxUnits) return TEXT("Unit limit reached");
	if (FindDefinitionIndex(Spec.Unit) == INDEX_NONE) return TEXT("Minion unavailable");

	bool bConnected = false;
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			const FIntPoint Cell = Min + FIntPoint(X,Y);
			const auto& Tile = Grid.GetCell(Grid.ToIndex(Cell));
			if (Tile.GetTerrain() != EDungeonTerrainType::ReinforcedRock || Tile.StructureID != INDEX_NONE)
				return TEXT("Already occupied");
			for (FIntPoint D : {FIntPoint(-1,0), FIntPoint(1,0), FIntPoint(0,-1), FIntPoint(0,1)})
			{
				bConnected |= Grid.IsInBounds(Cell+D) && Grid.IsWalkable(Cell+D);
			}
		}
	}
	return bConnected ? nullptr : TEXT("Touch an open castle edge");
}

bool FDungeonSimulation::BuildRoom(int32 Kind, FIntPoint Min, bool bRotate)
{
	if (RoomError(Kind, Min, bRotate)) return false;
	const auto& Spec = RoomTypes()[Kind];
	FIntPoint Size = Spec.Size;
	if (bRotate) Swap(Size.X, Size.Y);
	const FIntPoint Spawn = Min + FIntPoint(Size.X/2, Size.Y/2);
	if (SpawnUnit(FindDefinitionIndex(Spec.Unit), Grid.CellCenter(Spawn), true).IsNull()) return false;
	TrySpend(Spec.Stone, 0);
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			Grid.SetTerrain(Min + FIntPoint(X,Y), EDungeonTerrainType::StoneFloor);
		}
	}
	Layout.Rooms.Add(FDungeonRoom{Min, Size, Spawn, Kind});
	// Extend the approach when the player builds directly south of the gate.
	const FIntPoint Gate = Grid.ToPoint(Layout.EntranceCell);
	if (Min.Y + Size.Y == Gate.Y && Gate.X >= Min.X && Gate.X < Min.X + Size.X)
	{
		Grid.MarkAllChunksVisualDirty();
		Layout.EntranceCell = Grid.ToIndex(Gate.X, Min.Y);
	}
	return true;
}
