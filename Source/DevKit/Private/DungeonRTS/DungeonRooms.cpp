#include "DungeonRTS/DungeonSimulation.h"

TConstArrayView<FDungeonRoomSpec> FDungeonSimulation::RoomTypes()
{
	static const FDungeonRoomSpec Types[] = {
		{TEXT("Corridor"), {2,4}, 3, 'Q', {0.f, 0.f, 0.f, 1.3f, 1.f}, TEXT("+30% move speed")},
		{TEXT("Treasury"), {3,3}, 8, 'Z', {0.f, 0.f, 3.f, 1.f, 1.f}, TEXT("+3 armor")},
		{TEXT("Kitchen"), {3,4}, 6, 'V', {1.f, 0.f, 0.f, 1.f, 1.f}, TEXT("+1 HP per second")},
		{TEXT("Bedroom"), {3,3}, 5, 'N', {0.f, 0.f, 0.f, 1.f, 1.2f}, TEXT("+20% attack speed")},
		{TEXT("Barracks"), {4,4}, 10, 'M', {0.f, 5.f, 0.f, 1.f, 1.f}, TEXT("+5 attack damage")},
		{TEXT("Mine"), {3,3}, 20, 'I', {}, TEXT("+10 stone, +10 gold /s"), 10, 10},
		{TEXT("Resource Room"), {3,3}, 8, 'J', {}, TEXT("+1 stone / second"), 1, 0}
	};
	return MakeArrayView(Types);
}

const FDungeonRoomSpec* FDungeonSimulation::FindUnitRoom(int32 Slot) const
{
	const int32 CellIndex = Units.Movement[Slot].CurrentCell;
	if (Units.Brain[Slot].Faction != EDungeonFaction::Monster || CellIndex == INDEX_NONE)
	{
		return nullptr;
	}

	const FIntPoint Cell = Grid.ToPoint(CellIndex);
	for (const FDungeonRoom& Room : Layout.Rooms)
	{
		if (Cell.X >= Room.Min.X && Cell.Y >= Room.Min.Y && Cell.X < Room.Min.X + Room.Size.X && Cell.Y < Room.Min.Y + Room.Size.Y)
		{
			return RoomTypes().IsValidIndex(Room.Kind) ? &RoomTypes()[Room.Kind] : nullptr;
		}
	}
	return nullptr;
}

FDungeonRoomBonus FDungeonSimulation::GetRoomBonus(int32 Slot) const
{
	const FDungeonRoomSpec* Room = FindUnitRoom(Slot);
	return Room ? Room->Bonus : FDungeonRoomBonus();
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
