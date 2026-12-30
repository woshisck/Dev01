#include "DungeonRTS/DungeonSimulation.h"

TConstArrayView<FDungeonRoomSpec> FDungeonSimulation::RoomTypes()
{
	static const FDungeonRoomSpec Types[] = {
		{TEXT("Corridor"), {2,4}, 3, 'Q', {0.f, 0.f, 0.f, 1.3f, 1.f}, TEXT("+30% move speed")},
		{TEXT("Treasury"), {3,3}, 8, 'Z', {0.f, 0.f, 3.f, 1.f, 1.f}, TEXT("+3 armor")},
		{TEXT("Kitchen"), {3,4}, 6, 'V', {1.f, 0.f, 0.f, 1.f, 1.f}, TEXT("+1 HP per second")},
		{TEXT("Bedroom"), {3,3}, 5, 'N', {0.f, 0.f, 0.f, 1.f, 1.2f}, TEXT("+20% attack speed")},
		{TEXT("Barracks"), {4,4}, 10, 'M', {}, TEXT("Trains 1 warrior / 10 seconds"), 0, 0, TEXT("GoblinWarrior"), 0, 10.f},
		{TEXT("Mine"), {3,3}, 20, 'I', {}, TEXT("+10 stone, +10 gold /s"), 10, 10},
		{TEXT("Resource Room"), {3,3}, 8, 'J', {}, TEXT("+1 stone / second"), 1, 0},
		{TEXT("Stairs Up"), {3,3}, 6, 'U', {}, TEXT("Rooms after this are one floor higher"), 0, 0, nullptr, 1},
		{TEXT("Stairs Down"), {3,3}, 6, 'L', {}, TEXT("Rooms after this are one floor lower"), 0, 0, nullptr, -1}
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
			const bool bInside = X >= Min.X && X < Min.X+5 && Y >= Min.Y && Y < Min.Y+5;
			Grid.SetTerrain({X,Y}, bInside ? EDungeonTerrainType::StoneFloor : EDungeonTerrainType::ReinforcedRock);
		}
	}
	const FIntPoint Throne = Min + FIntPoint(2,2);
	const FIntPoint Spawn = Min + FIntPoint(1,1);
	Layout.bCastleInterior = true;
	Layout.Rooms.Add(FDungeonRoom{Min, {5,5}, Spawn, INDEX_NONE});
	// One way in through the middle of each side.
	Layout.OpenDoors = {
		{Min + FIntPoint(2,0), FIntPoint(0,-1)},
		{Min + FIntPoint(2,4), FIntPoint(0,1)},
		{Min + FIntPoint(0,2), FIntPoint(-1,0)},
		{Min + FIntPoint(4,2), FIntPoint(1,0)}
	};
	Layout.RelicCell = Grid.ToIndex(Throne);
	Layout.LairCell = Grid.ToIndex(Spawn);
	Layout.EntranceCell = Grid.ToIndex(Layout.OpenDoors[0].Cell);
	Layout.RelicStructureID = PlaceStructure(EDungeonStructureType::Relic, Throne);
	Grid.MarkAllChunksVisualDirty();
	return Layout.RelicStructureID != INDEX_NONE && !SpawnUnit(Guard, Grid.CellCenter(Spawn), true).IsNull();
}

static FIntPoint DungeonRoomSize(const FDungeonRoomSpec& Spec, bool bRotate)
{
	return bRotate ? FIntPoint(Spec.Size.Y, Spec.Size.X) : Spec.Size;
}

int32 FDungeonSimulation::FindCoveredDoor(const FIntPoint& Min, const FIntPoint& Size) const
{
	for (int32 Index = 0; Index < Layout.OpenDoors.Num(); ++Index)
	{
		const FIntPoint Inside = Layout.OpenDoors[Index].Cell + Layout.OpenDoors[Index].Dir - Min;
		if (Inside.X >= 0 && Inside.Y >= 0 && Inside.X < Size.X && Inside.Y < Size.Y)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

bool FDungeonSimulation::PlanDoors(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn, FDungeonDoor& OutExit, FDungeonDoor& OutEntry) const
{
	if (!RoomTypes().IsValidIndex(Kind))
	{
		return false;
	}
	const FIntPoint Size = DungeonRoomSize(RoomTypes()[Kind], bRotate);
	const int32 Branch = FindCoveredDoor(Min, Size);
	if (Branch == INDEX_NONE)
	{
		return false;
	}
	const FDungeonDoor& Open = Layout.OpenDoors[Branch];
	OutExit = {Open.Cell + Open.Dir, FIntPoint(-Open.Dir.X, -Open.Dir.Y), Open.Level};

	const FIntPoint Dir = Turn == 1 ? FIntPoint(-Open.Dir.Y, Open.Dir.X)
		: Turn == 2 ? FIntPoint(Open.Dir.Y, -Open.Dir.X) : Open.Dir;
	OutEntry.Dir = Dir;
	OutEntry.Cell.X = Min.X + (Dir.X > 0 ? Size.X - 1 : Dir.X < 0 ? 0 : (Size.X - 1) / 2);
	OutEntry.Cell.Y = Min.Y + (Dir.Y > 0 ? Size.Y - 1 : Dir.Y < 0 ? 0 : (Size.Y - 1) / 2);
	OutEntry.Level = Open.Level + RoomTypes()[Kind].StairStep;
	return true;
}

int32 FDungeonSimulation::LevelAt(const FIntPoint& Cell) const
{
	int32 Level = 0;
	int32 Best = MAX_int32;
	for (const FDungeonDoor& Door : Layout.OpenDoors)
	{
		const int32 Distance = FMath::Abs(Door.Cell.X - Cell.X) + FMath::Abs(Door.Cell.Y - Cell.Y);
		if (Distance < Best)
		{
			Best = Distance;
			Level = Door.Level;
		}
	}
	return Level;
}

bool FDungeonSimulation::IsEntranceCell(int32 CellIndex) const
{
	return CellIndex == Layout.EntranceCell || Layout.OpenDoors.ContainsByPredicate(
		[this, CellIndex](const FDungeonDoor& Door) { return Grid.ToIndex(Door.Cell) == CellIndex; });
}

int32 FDungeonSimulation::GetEntranceCell(int32 Branch) const
{
	return Layout.OpenDoors.IsValidIndex(Branch) ? Grid.ToIndex(Layout.OpenDoors[Branch].Cell) : Layout.EntranceCell;
}

float FDungeonSimulation::RoomFloorHeight(const FDungeonRoom& Room, const FIntPoint& Cell) const
{
	float Height = Room.Level * StairRise;
	const int32 StairStep = RoomTypes().IsValidIndex(Room.Kind) ? RoomTypes()[Room.Kind].StairStep : 0;
	if (StairStep != 0)
	{
		const auto Distance = [](const FIntPoint& A, const FIntPoint& B) { return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y); };
		const int32 Steps = Distance(Room.Exit.Cell, Room.Entry.Cell) + 1;
		Height += StairStep * StairRise * FMath::Min(Distance(Room.Exit.Cell, Cell) + 1, Steps) / Steps;
	}
	return Height;
}

const TCHAR* FDungeonSimulation::RoomError(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn) const
{
	if (Layout.OpenDoors.IsEmpty() || !RoomTypes().IsValidIndex(Kind) ||
		GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost)
	{
		return TEXT("Building unavailable");
	}
	const auto& Spec = RoomTypes()[Kind];
	const FIntPoint Size = DungeonRoomSize(Spec, bRotate);
	if (!Grid.IsInBounds(Min) || !Grid.IsInBounds(Min + Size - FIntPoint(1,1))) return TEXT("Outside the grid");
	if (!CanAfford(Spec.Stone, 0)) return TEXT("Need more stone");

	const auto IsFree = [this](const FIntPoint& Cell)
	{
		if (!Grid.IsInBounds(Cell)) return false;
		const auto& Tile = Grid.GetCell(Grid.ToIndex(Cell));
		return Tile.GetTerrain() == EDungeonTerrainType::ReinforcedRock && Tile.StructureID == INDEX_NONE;
	};
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			if (!IsFree(Min + FIntPoint(X,Y))) return TEXT("Already occupied");
		}
	}
	FDungeonDoor Exit, Entry;
	if (!PlanDoors(Kind, Min, bRotate, Turn, Exit, Entry)) return TEXT("Cover an open entrance");
	const int32 Branch = FindCoveredDoor(Min, Size);
	for (int32 Index = 0; Index < Layout.OpenDoors.Num(); ++Index)
	{
		if (Index == Branch) continue;
		// Building over another entrance's doorstep, or facing into it, would seal one of them for good.
		const FIntPoint Front = Layout.OpenDoors[Index].Cell + Layout.OpenDoors[Index].Dir;
		const FIntPoint Inside = Front - Min;
		if ((Inside.X >= 0 && Inside.Y >= 0 && Inside.X < Size.X && Inside.Y < Size.Y) || Front == Entry.Cell + Entry.Dir)
		{
			return TEXT("Would block another entrance");
		}
	}
	return IsFree(Entry.Cell + Entry.Dir) ? nullptr : TEXT("The new entry would be blocked (E to turn)");
}

bool FDungeonSimulation::BuildRoom(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn)
{
	if (RoomError(Kind, Min, bRotate, Turn)) return false;
	const auto& Spec = RoomTypes()[Kind];
	const FIntPoint Size = DungeonRoomSize(Spec, bRotate);
	FDungeonRoom Room{Min, Size, Min + FIntPoint(Size.X/2, Size.Y/2), Kind};
	PlanDoors(Kind, Min, bRotate, Turn, Room.Exit, Room.Entry);
	const int32 Branch = FindCoveredDoor(Min, Size);
	Room.Level = Room.Exit.Level;
	TrySpend(Spec.Stone, 0);
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			const FIntPoint Cell = Min + FIntPoint(X,Y);
			Grid.SetTerrain(Cell, EDungeonTerrainType::StoneFloor);
			Grid.SetFloorHeight(Cell, RoomFloorHeight(Room, Cell));
			// Wall in the whole perimeter, then open the one connection below.
			if (X == 0) Grid.SetWall(Cell, {-1,0}, true);
			if (X == Size.X-1) Grid.SetWall(Cell, {1,0}, true);
			if (Y == 0) Grid.SetWall(Cell, {0,-1}, true);
			if (Y == Size.Y-1) Grid.SetWall(Cell, {0,1}, true);
		}
	}
	Grid.SetWall(Room.Exit.Cell, Room.Exit.Dir, false);
	Layout.Rooms.Add(Room);
	Layout.OpenDoors[Branch] = Room.Entry;
	Layout.EntranceCell = Grid.ToIndex(Layout.OpenDoors[0].Cell);
	Grid.MarkAllChunksVisualDirty();
	return true;
}

void FDungeonSimulation::TrainUnit(const FDungeonRoom& Room, const TCHAR* UnitID)
{
	const int32 DefIndex = FindDefinitionIndex(UnitID);
	if (DefIndex == INDEX_NONE || Units.GetActiveCount() >= Settings.MaxUnits - ReservedInvaderSlots)
	{
		return;
	}
	const FIntPoint Cell = Room.Min + FIntPoint(Random.RandRange(0, Room.Size.X - 1), Random.RandRange(0, Room.Size.Y - 1));
	if (Grid.IsWalkable(Cell))
	{
		SpawnUnit(DefIndex, Grid.CellCenter(Cell), true);
	}
}
