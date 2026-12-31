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
		if (Grid.NodeHeight(CellIndex) == RoomFloorHeight(Room, Cell) && Cell.X >= Room.Min.X && Cell.Y >= Room.Min.Y && Cell.X < Room.Min.X + Room.Size.X && Cell.Y < Room.Min.Y + Room.Size.Y)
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
			if (!bInside) Grid.SetTerrain({X,Y}, EDungeonTerrainType::ReinforcedRock);
			else
			{
				const int32 Node = Grid.AddDeck({X,Y}, 0.f);
				if (X > Min.X) Grid.LinkDecks(Node, Grid.ToIndex(X-1,Y));
				if (Y > Min.Y) Grid.LinkDecks(Node, Grid.ToIndex(X,Y-1));
			}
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
	Layout.EntranceCell = GetEntranceCell(0);
	Layout.RelicStructureID = PlaceStructure(EDungeonStructureType::Relic, Throne);
	Grid.MarkAllChunksVisualDirty();
	return Layout.RelicStructureID != INDEX_NONE && !SpawnUnit(Guard, Grid.CellCenter(Spawn), true).IsNull();
}

static FIntPoint GetRotatedDungeonRoomSize(const FDungeonRoomSpec& Spec, bool bRotate)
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
	const FIntPoint Size = GetRotatedDungeonRoomSize(RoomTypes()[Kind], bRotate);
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
		[this, CellIndex](const FDungeonDoor& Door) { return Grid.DeckAt(Door.Cell, Door.Level * StairRise) == CellIndex; });
}

int32 FDungeonSimulation::GetEntranceCell(int32 Branch) const
{
	return Layout.OpenDoors.IsValidIndex(Branch) ? Grid.DeckAt(Layout.OpenDoors[Branch].Cell, Layout.OpenDoors[Branch].Level * StairRise) : Layout.EntranceCell;
}

float FDungeonSimulation::RoomFloorHeight(const FDungeonRoom& Room, const FIntPoint& Cell) const
{
	float Height = Room.Level * StairRise;
	const int32 StairStep = RoomTypes().IsValidIndex(Room.Kind) ? RoomTypes()[Room.Kind].StairStep : 0;
	if (StairStep != 0)
	{
		const auto Distance = [](const FIntPoint& A, const FIntPoint& B) { return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y); };
		// Straight flights have level treads across their width. Turning flights follow the two door axes.
		const FIntPoint Run = Room.Entry.Cell - Room.Exit.Cell;
		const FIntPoint Offset = Cell - Room.Exit.Cell;
		const int32 Steps = Distance(Room.Exit.Cell, Room.Entry.Cell) + 1;
		const int32 Along = FMath::Clamp(Offset.X * FMath::Sign(Run.X), 0, FMath::Abs(Run.X))
			+ FMath::Clamp(Offset.Y * FMath::Sign(Run.Y), 0, FMath::Abs(Run.Y));
		Height += StairStep * StairRise * (Along + 1) / Steps;
	}
	return Height;
}

ECastleEdge FDungeonSimulation::RoomEdge(const FDungeonRoom& Room, FIntPoint Cell, FIntPoint Dir) const
{
	const FIntPoint Other = Cell + Dir;
	const FIntPoint Local = Other - Room.Min;
	if (Local.X >= 0 && Local.Y >= 0 && Local.X < Room.Size.X && Local.Y < Room.Size.Y)
		return ECastleEdge::Open;

	const float Z = RoomFloorHeight(Room, Cell);
	const int32 Node = Grid.DeckAt(Cell, Z);
	if (Node == Layout.EntranceCell && !Layout.OpenDoors.IsEmpty() && Layout.OpenDoors[0].Dir == Dir)
		return ECastleEdge::Gate;
	if (Grid.NextNode(Node, Other) != INDEX_NONE) return ECastleEdge::Door;
	// At a crossing, a room on a different floor does not turn this edge into a partition.
	for (float Height : Grid.GetHeightLevels())
	{
		if (FMath::Abs(Z-Height) < DeckClearance && Grid.IsRoomNode(Grid.DeckAt(Other, Height)))
			return ECastleEdge::Partition;
	}
	return ECastleEdge::Exterior;
}

const TCHAR* FDungeonSimulation::RoomError(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn) const
{
	if (Layout.OpenDoors.IsEmpty() || !RoomTypes().IsValidIndex(Kind) ||
		GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost)
	{
		return TEXT("Building unavailable");
	}
	const auto& Spec = RoomTypes()[Kind];
	const FIntPoint Size = GetRotatedDungeonRoomSize(Spec, bRotate);
	if (!Grid.IsInBounds(Min) || !Grid.IsInBounds(Min + Size - FIntPoint(1,1))) return TEXT("Outside the grid");
	if (!CanAfford(Spec.Stone, 0)) return TEXT("Need more stone");

	FDungeonRoom Plan{Min, Size, Min, Kind};
	if (!PlanDoors(Kind, Min, bRotate, Turn, Plan.Exit, Plan.Entry)) return TEXT("Cover an open entrance");
	Plan.Level = Plan.Exit.Level;
	const auto& Entry = Plan.Entry;
	const int32 Branch = FindCoveredDoor(Min, Size);
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			const FIntPoint Cell = Min + FIntPoint(X,Y);
			if (!Grid.HasClearance(Cell, RoomFloorHeight(Plan, Cell), DeckClearance)) return TEXT("Insufficient clearance");
		}
	}
	for (int32 Index = 0; Index < Layout.OpenDoors.Num(); ++Index)
	{
		if (Index == Branch) continue;
		// Building over another entrance's doorstep, or facing into it, would seal one of them for good.
		const FIntPoint Front = Layout.OpenDoors[Index].Cell + Layout.OpenDoors[Index].Dir;
		const FIntPoint Inside = Front - Min;
		const float OtherZ = Layout.OpenDoors[Index].Level * StairRise;
		if ((Inside.X >= 0 && Inside.Y >= 0 && Inside.X < Size.X && Inside.Y < Size.Y
			&& FMath::Abs(RoomFloorHeight(Plan, Front) - OtherZ) < DeckClearance)
			|| (Front == Entry.Cell + Entry.Dir && Entry.Level == Layout.OpenDoors[Index].Level))
		{
			return TEXT("Would block another entrance");
		}
	}
	return Grid.HasClearance(Entry.Cell + Entry.Dir, Entry.Level * StairRise, DeckClearance) ? nullptr : TEXT("The new entry would be blocked (E to turn)");
}

bool FDungeonSimulation::BuildRoom(int32 Kind, FIntPoint Min, bool bRotate, int32 Turn)
{
	if (RoomError(Kind, Min, bRotate, Turn)) return false;
	const auto& Spec = RoomTypes()[Kind];
	const FIntPoint Size = GetRotatedDungeonRoomSize(Spec, bRotate);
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
			const int32 Node = Grid.AddDeck(Cell, RoomFloorHeight(Room, Cell));
			for (const FIntPoint Delta : {FIntPoint(-1,0), FIntPoint(0,-1)})
			{
				const FIntPoint Other = Cell + Delta;
				if (Other.X >= Min.X && Other.Y >= Min.Y)
					Grid.LinkDecks(Node, Grid.DeckAt(Other, RoomFloorHeight(Room, Other)));
			}
		}
	}
	Grid.LinkDecks(Grid.DeckAt(Room.Exit.Cell, RoomFloorHeight(Room, Room.Exit.Cell)),
		Grid.DeckAt(Room.Exit.Cell + Room.Exit.Dir, Room.Level * StairRise));
	Layout.Rooms.Add(Room);
	Layout.OpenDoors[Branch] = Room.Entry;
	Layout.EntranceCell = GetEntranceCell(0);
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
		const auto Unit = SpawnUnit(DefIndex, Grid.CellCenter(Cell), true);
		if (Units.IsValid(Unit)) Units.Movement[Unit.Index].CurrentCell = Grid.DeckAt(Cell, RoomFloorHeight(Room, Cell));
	}
}
