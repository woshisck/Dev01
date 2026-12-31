#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "DungeonRTS/DungeonGenerator.h"
#include "DungeonRTS/DungeonGrid.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "Engine/World.h"
#include "DungeonRTS/DungeonNavigation.h"
#include "DungeonRTS/DungeonSimulation.h"
#include "DungeonRTS/DungeonUnitDefinition.h"

/** Headless simulation over an open dirt-floor grid. No world, no subsystems. */
struct FDungeonTestWorld
{
	FDungeonGrid Grid;
	TUniquePtr<FDungeonSimulation> Sim;

	FDungeonTestWorld(int32 Width, int32 Height)
	{
		FDungeonSimSettings Settings;
		Settings.GridWidth = Width;
		Settings.GridHeight = Height;
		Settings.FirstWaveDelay = 1.0e6f;

		Grid.Initialize(Width, Height, 1, Settings.CellSize, FVector2D::ZeroVector, Settings.ChunkSize);

		TArray<FDungeonUnitDefData> Definitions;
		UDungeonUnitDefinition::BuildDefaultDefinitions(Definitions);

		Sim = MakeUnique<FDungeonSimulation>(Grid);
		Sim->Initialize(Settings, Definitions);

		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				Grid.SetTerrain(FIntPoint(X, Y), EDungeonTerrainType::DirtFloor, 0);
			}
		}
	}

	void StepFor(int32 Steps)
	{
		for (int32 Index = 0; Index < Steps; ++Index)
		{
			Sim->Step();
		}
	}
};

/** Headless simulation over the generated starter dungeon, with the first wave timed by the caller. */
struct FDungeonGeneratedWorld
{
	FDungeonGrid Grid;
	TUniquePtr<FDungeonSimulation> Sim;

	explicit FDungeonGeneratedWorld(float FirstWaveDelay, TConstArrayView<FBox> Floors = {})
	{
		FDungeonSimSettings Settings;
		Settings.GridWidth = FMath::Max(Settings.GridWidth, FDungeonGenerator::MinWidth);
		Settings.GridHeight = FMath::Max(Settings.GridHeight, FDungeonGenerator::MinHeight);
		Settings.FirstWaveDelay = FirstWaveDelay;

		Grid.Initialize(Settings.GridWidth, Settings.GridHeight, 1, Settings.CellSize, FVector2D::ZeroVector, Settings.ChunkSize);

		TArray<FDungeonUnitDefData> Definitions;
		UDungeonUnitDefinition::BuildDefaultDefinitions(Definitions);

		Sim = MakeUnique<FDungeonSimulation>(Grid);
		Sim->Initialize(Settings, Definitions);
		FDungeonGenerator::GenerateStarterDungeon(*Sim, Floors);
	}
};

/** Running totals of simulation events, so a long run can be asserted on after the fact. */
struct FDungeonEventTally
{
	int32 Damaged = 0;
	int32 MonsterDeaths = 0;
	int32 AdventurerDeaths = 0;
	int32 WavesStarted = 0;
	int32 WavesCleared = 0;
	int32 RelicHits = 0;
	int32 GameLost = 0;

	void Collect(FDungeonSimulation& Sim)
	{
		TArray<FDungeonEvent> Events;
		Sim.DrainEvents(Events);
		for (const FDungeonEvent& Event : Events)
		{
			switch (Event.Type)
			{
			case EDungeonEventType::UnitDamaged:
				++Damaged;
				break;
			case EDungeonEventType::UnitDied:
			{
				const FDungeonUnitDefData* Def = Sim.GetDefinition(Event.Param);
				if (Def && Def->Faction == EDungeonFaction::Adventurer)
				{
					++AdventurerDeaths;
				}
				else
				{
					++MonsterDeaths;
				}
				break;
			}
			case EDungeonEventType::WaveStarted:
				++WavesStarted;
				break;
			case EDungeonEventType::WaveCleared:
				++WavesCleared;
				break;
			case EDungeonEventType::RelicDamaged:
				++RelicHits;
				break;
			case EDungeonEventType::GameLost:
				++GameLost;
				break;
			default:
				break;
			}
		}
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonStoneRoomTest,
	"DevKit.Dungeon.Castle.StoneRoomIncome",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonStoneRoomTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32,32);
	auto& Sim = *World.Sim;
	if (!TestTrue(TEXT("Castle"), Sim.StartCastle())) return false;
	const int32 Kind = Sim.RoomTypes().IndexOfByPredicate([](const FDungeonRoomSpec& Room)
	{
		return Room.Key == 'J';
	});
	if (!TestTrue(TEXT("First resource room"), Sim.BuildRoom(Kind, {15,11}, false))) return false;
	const int32 Second = FMath::RoundToInt(1.f / Sim.StepSeconds);
	const int32 Offset = Second / 2;
	World.StepFor(Offset);
	if (!TestTrue(TEXT("Second resource room"), Sim.BuildRoom(Kind, {15,8}, false))) return false;
	TestFalse(TEXT("Overlap rejected"), Sim.BuildRoom(Kind, {15,8}, false));
	const int32 Stone = Sim.GetStone();
	World.StepFor(Second - Offset - 1);
	TestEqual(TEXT("No early stone"), Sim.GetStone(), Stone);
	World.StepFor(1);
	TestEqual(TEXT("First payout"), Sim.GetStone(), Stone + 1);
	World.StepFor(Offset);
	TestEqual(TEXT("Independent second payout"), Sim.GetStone(), Stone + 2);
	World.StepFor(3 * Second);
	TestEqual(TEXT("Two stone per second"), Sim.GetStone(), Stone + 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonRoomTest,
	"DevKit.Dungeon.Castle.RuntimeRooms",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonRoomTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32,32);
	auto& Sim = *World.Sim;
	if (!TestTrue(TEXT("Throne initialized"), Sim.StartCastle())) return false;
	TestEqual(TEXT("One guard"), Sim.Units.GetActiveCount(), 1);
	const int32 Stone = Sim.GetStone();
	TestFalse(TEXT("Side contact without the door"), Sim.BuildRoom(1,{19,17},false));
	TestFalse(TEXT("Overlap"), Sim.BuildRoom(1,{14,14},false));
	TestFalse(TEXT("Bounds"), Sim.BuildRoom(0,{-1,0},false));
	TestEqual(TEXT("Rejected builds free"), Sim.GetStone(), Stone);
	const FIntPoint Origins[] = {{16,10},{15,7},{15,4},{15,1},{18,0}};
	const int32 Turns[] = {0,0,0,1,0};
	for (int32 I=0; I<5; ++I)
	{
		if (!TestTrue(TEXT("Attached room"), Sim.BuildRoom(I,Origins[I],I==2,Turns[I]))) return false;
		const auto& Room = Sim.Layout.Rooms.Last();
		TestTrue(TEXT("Spawn walkable"), World.Grid.IsWalkable(Room.Spawn));
		TestTrue(TEXT("Exit is open"), World.Grid.CanStep(Room.Exit.Cell, Room.Exit.Cell + Room.Exit.Dir));
		TestFalse(TEXT("No duplicate placement"), Sim.BuildRoom(I,Origins[I],I==2,Turns[I]));
	}
	TestTrue(TEXT("Kitchen rotated"), Sim.Layout.Rooms[3].Size == FIntPoint(4,3));
	TestFalse(TEXT("Walls separate touching rooms"), World.Grid.CanStep({17,3}, {17,4}));
	TestEqual(TEXT("Entrance follows the last room"), Sim.Layout.EntranceCell, World.Grid.ToIndex(21,1));
	TestEqual(TEXT("Still four ways in"), Sim.Layout.OpenDoors.Num(), 4);
	FDungeonPath Path;
	TestTrue(TEXT("Entrance reaches the throne through the doors"), Sim.Navigation.FindPath(
		Sim.Layout.EntranceCell, Sim.Layout.LairCell, Sim.ProfileAdventurerNoBreach, false, Path));
	TestEqual(TEXT("Rooms spawn no units"), Sim.Units.GetActiveCount(), 1);
	TestEqual(TEXT("Stone spent once"), Sim.GetStone(), Stone-32);
	Sim.TrySpend(Sim.GetStone(),0);
	TestFalse(TEXT("Out of stone"), Sim.BuildRoom(1,{11,10},false));
	TestEqual(TEXT("No free minions"), Sim.Units.GetActiveCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonRoomBonusTest,
	"DevKit.Dungeon.Castle.RoomBonuses",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonRoomBonusTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32, 32);
	FDungeonSimulation& Sim = *World.Sim;
	if (!TestTrue(TEXT("Throne initialized"), Sim.StartCastle())
		|| !TestTrue(TEXT("Kitchen built"), Sim.BuildRoom(2, {15, 11}, true)))
	{
		return false;
	}

	const int32 WarriorDef = Sim.FindDefinitionIndex(TEXT("GoblinWarrior"));
	const FUnitHandle Warrior = Sim.SpawnUnit(WarriorDef, World.Grid.CellCenter(FIntPoint(17, 11)), true);
	Sim.Units.Combat[Warrior.Index].CurrentHealth = 10.f;
	World.StepFor(20);
	TestTrue(TEXT("Kitchen restores 1 health per second"), FMath::IsNearlyEqual(Sim.Units.Combat[Warrior.Index].CurrentHealth, 11.f, 0.01f));

	if (!TestTrue(TEXT("Barracks built"), Sim.BuildRoom(4, {15, 7}, false))) return false;
	const int32 Units = Sim.Units.GetActiveCount();
	const int32 Gold = Sim.GetGold();
	World.StepFor(199);
	TestEqual(TEXT("No early warrior"), Sim.Units.GetActiveCount(), Units);
	World.StepFor(401);
	TestEqual(TEXT("One warrior per ten seconds"), Sim.Units.GetActiveCount(), Units + 3);
	TestEqual(TEXT("Training is free"), Sim.GetGold(), Gold);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonAutoWallsTest,
	"DevKit.Dungeon.Castle.AutoWalls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonAutoWallsTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32,32);
	auto& Sim = *World.Sim;
	if (!TestTrue(TEXT("Castle"), Sim.StartCastle())) return false;
	const auto& Rooms = Sim.Layout.Rooms;
	const FIntPoint North(0,-1);
	TestTrue(TEXT("Starting gate"), Sim.RoomEdge(Rooms[0],{16,14},North)==ECastleEdge::Gate);
	if (!TestTrue(TEXT("Extend entrance"), Sim.BuildRoom(1,{15,11},false))) return false;
	TestTrue(TEXT("New gate"), Sim.RoomEdge(Rooms[1],{16,11},North)==ECastleEdge::Gate);
	TestTrue(TEXT("Old gate opens"), Sim.RoomEdge(Rooms[0],{16,14},North)==ECastleEdge::Door);
	TestTrue(TEXT("Return doorway"), Sim.RoomEdge(Rooms[1],{16,13},{0,1})==ECastleEdge::Door);
	TestTrue(TEXT("Shared partition"), Sim.RoomEdge(Rooms[0],{15,14},North)==ECastleEdge::Partition);
	TestFalse(TEXT("Partition blocks movement"), World.Grid.CanStep({15,14},{15,13}));
	TestTrue(TEXT("Exposed corner"), Sim.RoomEdge(Rooms[0],{14,14},North)==ECastleEdge::Exterior);
	TestTrue(TEXT("Clear floor"), Sim.RoomEdge(Rooms[1],{16,12},North)==ECastleEdge::Open);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonUnderpassTest,
	"DevKit.Dungeon.Castle.StairUnderpass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonUnderpassTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32,32);
	auto& Sim = *World.Sim;
	auto& Grid = World.Grid;
	const int32 Up = Sim.RoomTypes().IndexOfByPredicate([](const auto& Spec) { return Spec.StairStep > 0; });
	Sim.AddResources(100,0);
	if (!TestTrue(TEXT("North staircase"), Sim.StartCastle() && Sim.BuildRoom(Up,{15,11},false))
		|| !TestTrue(TEXT("Upper gallery"), Sim.BuildRoom(1,{15,8},false))
		|| !TestTrue(TEXT("East branch bends north"), Sim.BuildRoom(1,{19,15},false,2))
		|| !TestTrue(TEXT("Continue north"), Sim.BuildRoom(1,{19,12},false))
		|| !TestTrue(TEXT("Turn west"), Sim.BuildRoom(1,{19,9},false,2))) return false;
	const int32 Upper = Grid.ToIndex(16,11);
	Sim.Navigation.GetFlowField(Sim.Layout.LairCell, Sim.ProfileMonster, 0.0);
	if (!TestTrue(TEXT("Pass below high end of stair"), Sim.BuildRoom(1,{16,9},false))
		|| !TestTrue(TEXT("Continue beneath gallery"), Sim.BuildRoom(1,{13,9},false))) return false;
	const int32 Lower = Grid.DeckAt({16,11},0.f);
	if (!TestTrue(TEXT("Distinct floors"), Lower != INDEX_NONE && Upper != Lower)) return false;
	TestFalse(TEXT("Low stair blocks a room"), Grid.HasClearance({16,13},0,Sim.DeckClearance));
	TestFalse(TEXT("No sight through overlapping floors"), Grid.HasLineOfSight(Grid.CellCenter({16,11}), Grid.CellCenter({16,11}), Lower, Upper));
	TestEqual(TEXT("Straight stair tread is level"), Grid.NodeHeight(Grid.ToIndex(15,13)), Grid.NodeHeight(Grid.ToIndex(16,13)));
	TestEqual(TEXT("Upper deck remains selectable"), Grid.TopDeck({16,11}), Upper);
	FDungeonPath Path;
	if (!TestTrue(TEXT("A* routes between floors via throne"), Sim.Navigation.FindPath(Lower, Upper, Sim.ProfileMonster, false, Path))) return false;
	TestTrue(TEXT("No vertical shortcut"), Path.Steps.Num() > 10);
	const auto* Field = Sim.Navigation.GetFlowField(Sim.Layout.LairCell, Sim.ProfileMonster, 0.0);
	if (!TestTrue(TEXT("Flow field resized"), Field && Field->NextCell.IsValidIndex(Lower))) return false;
	TestTrue(TEXT("Both floors reach throne"), Field->NextCell[Lower] != INDEX_NONE && Field->NextCell[Upper] != INDEX_NONE);
	const auto Guard = Sim.Units.MakeHandle(0);
	FDungeonCommand Move;
	Move.Type = EDungeonCommandType::Move;
	Move.Cell = {13,10};
	Move.Units.Add(Guard);
	Sim.SubmitCommand(MoveTemp(Move));
	bool bPassedBelow = false;
	for (int32 Tick = 0; Tick < 600; ++Tick)
	{
		World.StepFor(1);
		const int32 Cell = Sim.Units.Movement[Guard.Index].CurrentCell;
		if (Cell == Grid.ToIndex(13,10)) break;
		if (Cell >= Grid.GetCellCountPerLayer() && Grid.NodeHeight(Cell) == 0.f) bPassedBelow = true;
	}
	TestTrue(TEXT("Guard traverses the covered passage"), bPassedBelow);
	TestEqual(TEXT("Guard reaches the far side"), Sim.Units.Movement[Guard.Index].CurrentCell, Grid.ToIndex(13,10));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonStairsTest,
	"DevKit.Dungeon.Castle.StairsRaiseTheNextRoom",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonStairsTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32, 32);
	FDungeonSimulation& Sim = *World.Sim;
	const int32 Stairs = Sim.RoomTypes().IndexOfByPredicate([](const FDungeonRoomSpec& Room) { return Room.StairStep > 0; });
	if (!TestTrue(TEXT("Throne initialized"), Sim.StartCastle())
		|| !TestTrue(TEXT("Stairs built"), Sim.BuildRoom(Stairs, {15, 11}, false))
		|| !TestTrue(TEXT("Room above built"), Sim.BuildRoom(1, {15, 8}, false)))
	{
		return false;
	}
	const FDungeonRoom& Flight = Sim.Layout.Rooms[1];
	TestEqual(TEXT("First step"), Sim.RoomFloorHeight(Flight, {16, 13}), Sim.StairRise / 3.f);
	TestEqual(TEXT("Top step"), Sim.RoomFloorHeight(Flight, {16, 11}), Sim.StairRise);
	TestEqual(TEXT("Next room is one floor up"), Sim.Layout.Rooms[2].Level, 1);

	// An archer one floor up reaches further down; the reverse shot gets nothing.
	const int32 ArcherDef = Sim.FindDefinitionIndex(TEXT("GoblinArcher"));
	const FUnitHandle High = Sim.SpawnUnit(ArcherDef, World.Grid.CellCenter(FIntPoint(16, 9)), true);
	const FUnitHandle Low = Sim.SpawnUnit(ArcherDef, World.Grid.CellCenter(FIntPoint(15, 15)), true);
	const float Range = Sim.Units.Combat[High.Index].AttackRange;
	TestEqual(TEXT("High ground adds range"), Sim.AttackRangeAgainst(High.Index, Low.Index), Range + FDungeonSimulation::HighGroundRange);
	TestEqual(TEXT("No penalty or bonus from below"), Sim.AttackRangeAgainst(Low.Index, High.Index), Range);

	const int32 Down = Sim.RoomTypes().IndexOfByPredicate([](const FDungeonRoomSpec& Room) { return Room.StairStep < 0; });
	if (!TestTrue(TEXT("Down stairs built"), Sim.BuildRoom(Down, {15, 5}, false))
		|| !TestTrue(TEXT("Room below built"), Sim.BuildRoom(1, {15, 2}, false)))
	{
		return false;
	}
	TestEqual(TEXT("Back to the throne level"), Sim.Layout.Rooms.Last().Level, 0);
	TestEqual(TEXT("Descending steps"), Sim.RoomFloorHeight(Sim.Layout.Rooms[3], {16, 5}), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonArrowWallTest,
	"DevKit.Dungeon.Combat.ArrowsStopAtThinWalls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonArrowWallTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32, 32);
	FDungeonSimulation& Sim = *World.Sim;
	if (!TestTrue(TEXT("Throne initialized"), Sim.StartCastle())) return false;
	Sim.Grid.SetWall({15, 15}, {1, 0}, true);

	FDungeonProjectile Arrow;
	Arrow.Position = World.Grid.CellCenter(FIntPoint(15, 15));
	Arrow.Velocity = FVector2f(1400.f, 0.f);
	Arrow.RemainingLife = 3.f;
	Sim.Projectiles.Add(Arrow);

	World.StepFor(1);
	TestEqual(TEXT("Still flying before the wall"), Sim.Projectiles.Num(), 1);
	World.StepFor(2);
	TestEqual(TEXT("Removed at the wall"), Sim.Projectiles.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonKeepGateTest,
	"DevKit.Dungeon.Castle.SingleGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonKeepGateTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32,32);
	auto& Sim = *World.Sim;
	if (!Sim.StartCastle() || !Sim.BuildRoom(1,{15,11},false,1) || !Sim.BuildRoom(1,{19,15},false))
	{
		AddError(TEXT("Could not build gate branch and side room"));
		return false;
	}
	Sim.Settings.WaveBaseSize = 4;
	Sim.Settings.WaveSpawnInterval = 0.f;
	FDungeonCommand Start;
	Start.Type = EDungeonCommandType::DebugStartWave;
	Sim.SubmitCommand(MoveTemp(Start));
	World.StepFor(6);
	int32 Count = 0;
	for (int32 Slot=0; Slot<Sim.Units.GetCapacity(); ++Slot)
	{
		if (!Sim.Units.IsSlotActive(Slot) || Sim.Units.Brain[Slot].Faction != EDungeonFaction::Adventurer) continue;
		++Count;
		TestEqual(TEXT("Invader uses main gate"), Sim.GetEntranceCell(Sim.Units.Brain[Slot].EntryBranch), Sim.Layout.EntranceCell);
	}
	TestEqual(TEXT("All four invaders spawned"), Count, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonLooterRaidTest,
	"DevKit.Dungeon.Raid.HeroStealsFromTheThrone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonLooterRaidTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32, 32);
	FDungeonSimulation& Sim = *World.Sim;
	if (!TestTrue(TEXT("Throne initialized"), Sim.StartCastle()))
	{
		return false;
	}
	Sim.bLooterRaid = true;
	Sim.Settings.WaveBaseSize = 1;
	// Remove the guard so nothing stands between the hero and the gold.
	for (int32 Slot = 0; Slot < Sim.Units.GetCapacity(); ++Slot)
	{
		if (Sim.Units.IsSlotActive(Slot))
		{
			Sim.Units.Release(Sim.Units.MakeHandle(Slot));
		}
	}

	const int32 Gold = Sim.GetGold();
	FDungeonCommand Start;
	Start.Type = EDungeonCommandType::DebugStartWave;
	Sim.SubmitCommand(MoveTemp(Start));
	World.StepFor(2);
	TestEqual(TEXT("A raid is one hero"), Sim.Units.GetActiveCount(), 1);

	for (int32 Step = 0; Step < 1200 && Sim.LootEscaped == 0; ++Step)
	{
		World.StepFor(1);
	}
	TestEqual(TEXT("The hero carried out one load"), Sim.LootEscaped, Sim.Settings.LooterCarry);
	TestEqual(TEXT("It came from the stockpile"), Sim.GetGold(), Gold - Sim.Settings.LooterCarry);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonResourceRoomTest,
	"DevKit.Dungeon.Castle.ResourceRoomIncome",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonResourceRoomTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(32, 32);
	FDungeonSimulation& Sim = *World.Sim;
	if (!TestTrue(TEXT("Throne initialized"), Sim.StartCastle())
		|| !TestTrue(TEXT("Mine built"), Sim.BuildRoom(5, {15, 11}, false)))
	{
		return false;
	}

	const int32 Stone = Sim.GetStone();
	const int32 Gold = Sim.GetGold();
	// Twenty steps are one second and contain exactly one payout.
	World.StepFor(20);
	TestEqual(TEXT("10 stone per second"), Sim.GetStone(), Stone + 10);
	TestEqual(TEXT("10 gold per second"), Sim.GetGold(), Gold + 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonGridIndexTest,
	"DevKit.Dungeon.Grid.IndexConversionAndBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonGridIndexTest::RunTest(const FString& Parameters)
{
	FDungeonGrid Grid;
	Grid.Initialize(20, 12, 1, 200.f, FVector2D::ZeroVector, 8);

	for (int32 Y = 0; Y < 12; ++Y)
	{
		for (int32 X = 0; X < 20; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (Grid.ToPoint(Grid.ToIndex(Cell)) != Cell)
			{
				AddError(FString::Printf(TEXT("Index round trip failed for (%d, %d)"), X, Y));
				return false;
			}
		}
	}

	TestTrue(TEXT("A corner cell is in bounds"), Grid.IsInBounds(FIntPoint(19, 11)));
	TestFalse(TEXT("One past the width is out of bounds"), Grid.IsInBounds(FIntPoint(20, 0)));
	TestFalse(TEXT("Negative coordinates are out of bounds"), Grid.IsInBounds(FIntPoint(-1, 3)));
	TestTrue(TEXT("FindCell returns null outside the grid"), Grid.FindCell(FIntPoint(0, 12)) == nullptr);
	TestFalse(TEXT("SetTerrain rejects an invalid cell"), Grid.SetTerrain(FIntPoint(-4, 2), EDungeonTerrainType::DirtFloor, 0));
	TestFalse(TEXT("An invalid cell is never walkable"), Grid.IsWalkable(FIntPoint(50, 50)));

	const FVector2f Center = Grid.CellCenter(FIntPoint(3, 2));
	TestTrue(TEXT("PosToCell inverts CellCenter"), Grid.PosToCell(Center) == FIntPoint(3, 2));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonGridRevisionTest,
	"DevKit.Dungeon.Grid.RevisionsTrackChanges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonGridRevisionTest::RunTest(const FString& Parameters)
{
	FDungeonGrid Grid;
	Grid.Initialize(16, 16, 1, 200.f, FVector2D::ZeroVector, 8);

	const FIntPoint Cell(4, 4);
	const uint32 Start = Grid.GetRevision();

	TestTrue(TEXT("Digging a void cell succeeds"), Grid.SetTerrain(Cell, EDungeonTerrainType::DirtFloor, 0));
	const uint32 AfterChange = Grid.GetRevision();
	TestTrue(TEXT("A real change bumps the grid revision"), AfterChange > Start);

	TestTrue(TEXT("Setting the same terrain again is accepted"), Grid.SetTerrain(Cell, EDungeonTerrainType::DirtFloor, 0));
	TestTrue(TEXT("An unchanged cell does not bump the revision"), Grid.GetRevision() == AfterChange);

	TArray<int32> Dirty;
	Grid.ConsumeDirtyVisualChunks(Dirty);
	TestTrue(TEXT("The changed chunk is reported dirty"), Dirty.Contains(Grid.GetChunkIndexForCell(Cell)));

	Dirty.Reset();
	Grid.ConsumeDirtyVisualChunks(Dirty);
	TestEqual(TEXT("Dirty flags are cleared once consumed"), Dirty.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonStructurePlacementTest,
	"DevKit.Dungeon.Structures.PlacementValidationAndRemoval",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonStructurePlacementTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;
	FString Reason;

	const FIntPoint Floor(5, 5);
	TestTrue(TEXT("A wall can be placed on open floor"), Sim.CanPlaceStructure(EDungeonStructureType::Wall, Floor, Reason));

	World.Grid.SetTerrain(FIntPoint(8, 8), EDungeonTerrainType::SolidRock, 100);
	TestFalse(TEXT("A wall cannot be placed in solid rock"), Sim.CanPlaceStructure(EDungeonStructureType::Wall, FIntPoint(8, 8), Reason));
	TestFalse(TEXT("A wall cannot be placed outside the grid"), Sim.CanPlaceStructure(EDungeonStructureType::Wall, FIntPoint(-1, 0), Reason));

	const int32 WallID = Sim.PlaceStructure(EDungeonStructureType::Wall, Floor);
	TestTrue(TEXT("Placing a wall returns an ID"), WallID != INDEX_NONE);
	TestFalse(TEXT("The wall blocks walking through the cell"), World.Grid.IsWalkable(Floor));
	TestFalse(TEXT("The occupied cell rejects a second structure"), Sim.CanPlaceStructure(EDungeonStructureType::Wall, Floor, Reason));
	TestFalse(TEXT("Terrain cannot be changed under a structure"), World.Grid.SetTerrain(Floor, EDungeonTerrainType::StoneFloor, 0));

	const uint32 NavBefore = World.Grid.GetNavigationRevision();
	TestTrue(TEXT("The structure can be removed"), World.Sim->Structures.Destroy(World.Grid, WallID));
	TestTrue(TEXT("The cell is walkable again"), World.Grid.IsWalkable(Floor));
	TestTrue(TEXT("Removing a wall invalidates navigation"), World.Grid.GetNavigationRevision() > NavBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonUnitHandleTest,
	"DevKit.Dungeon.Units.StaleHandlesAreRejectedAfterSlotReuse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonUnitHandleTest::RunTest(const FString& Parameters)
{
	FDungeonUnitStorage Storage;

	const FUnitHandle First = Storage.Allocate();
	TestTrue(TEXT("A fresh handle is valid"), Storage.IsValid(First));
	TestFalse(TEXT("A null handle is invalid"), Storage.IsValid(FUnitHandle()));

	TestTrue(TEXT("Releasing a live unit succeeds"), Storage.Release(First));
	TestFalse(TEXT("The released handle is stale"), Storage.IsValid(First));
	TestFalse(TEXT("A second release of a stale handle is rejected"), Storage.Release(First));

	const FUnitHandle Second = Storage.Allocate();
	TestEqual(TEXT("The freed slot is recycled"), Second.Index, First.Index);
	TestTrue(TEXT("The recycled slot has a newer generation"), Second.Generation != First.Generation);
	TestTrue(TEXT("The new handle is valid"), Storage.IsValid(Second));
	TestFalse(TEXT("The old handle stays invalid after reuse"), Storage.IsValid(First));
	TestEqual(TEXT("Exactly one unit is active"), Storage.GetActiveCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonPathAroundObstacleTest,
	"DevKit.Dungeon.Navigation.PathsAvoidSolidRock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonPathAroundObstacleTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	// A rock curtain with a gap at the top.
	for (int32 Y = 0; Y < 18; ++Y)
	{
		World.Grid.SetTerrain(FIntPoint(12, Y), EDungeonTerrainType::SolidRock, 100);
	}

	const int32 Start = World.Grid.ToIndex(FIntPoint(4, 2));
	const int32 Goal = World.Grid.ToIndex(FIntPoint(20, 2));

	FDungeonPath Path;
	TestTrue(TEXT("A route exists through the gap"), Sim.Navigation.FindPath(Start, Goal, Sim.ProfileMonster, false, Path));
	if (Path.Steps.Num() == 0)
	{
		AddError(TEXT("The path has no steps"));
		return false;
	}

	TestEqual(TEXT("The path ends at the goal"), Path.Steps.Last().Cell, Goal);

	bool bUsedGap = false;
	for (const FDungeonNavStep& Step : Path.Steps)
	{
		const FIntPoint Cell = World.Grid.ToPoint(Step.Cell);
		TestTrue(TEXT("Every step is walkable"), World.Grid.IsWalkable(Cell));
		bUsedGap |= Cell.Y >= 17;
	}
	TestTrue(TEXT("The path goes around the curtain"), bUsedGap);

	// Seal the gap: no profile can cross solid rock.
	World.Grid.SetTerrain(FIntPoint(12, 18), EDungeonTerrainType::SolidRock, 100);
	World.Grid.SetTerrain(FIntPoint(12, 19), EDungeonTerrainType::SolidRock, 100);
	for (int32 Y = 20; Y < 24; ++Y)
	{
		World.Grid.SetTerrain(FIntPoint(12, Y), EDungeonTerrainType::SolidRock, 100);
	}
	TestFalse(TEXT("A fully sealed map has no route"), Sim.Navigation.FindPath(Start, Goal, Sim.ProfileAdventurerHeavy, false, Path));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonSiegeRouteTest,
	"DevKit.Dungeon.Navigation.SiegeUnitsBreachWhenFasterThanTheDetour",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonSiegeRouteTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(40, 24);
	FDungeonSimulation& Sim = *World.Sim;

	// A wall line with one open gap at the top. Heavy breachers should cut through, others should walk around.
	for (int32 Y = 0; Y < 21; ++Y)
	{
		if (Sim.PlaceStructure(EDungeonStructureType::Wall, FIntPoint(20, Y)) == INDEX_NONE)
		{
			AddError(TEXT("Could not place the test wall"));
			return false;
		}
	}

	const int32 Start = World.Grid.ToIndex(FIntPoint(10, 1));
	const int32 Goal = World.Grid.ToIndex(FIntPoint(30, 1));

	const auto CountBreaches = [&](int32 Profile, int32& OutSteps)
	{
		FDungeonPath Path;
		const bool bFound = Sim.Navigation.FindPath(Start, Goal, Profile, false, Path);
		OutSteps = Path.Steps.Num();
		int32 Breaches = 0;
		for (const FDungeonNavStep& Step : Path.Steps)
		{
			Breaches += Step.Action == ENavigationAction::BreakWall ? 1 : 0;
		}
		return bFound ? Breaches : -1;
	};

	int32 Steps = 0;
	TestEqual(TEXT("Monsters cannot breach and take the gap"), CountBreaches(Sim.ProfileMonster, Steps), 0);
	TestEqual(TEXT("Units without siege damage take the gap"), CountBreaches(Sim.ProfileAdventurerNoBreach, Steps), 0);
	TestEqual(TEXT("Weak breachers prefer the detour over a long breach"), CountBreaches(Sim.ProfileAdventurerLight, Steps), 0);
	TestEqual(TEXT("Heavy breachers go through one wall"), CountBreaches(Sim.ProfileAdventurerHeavy, Steps), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonTaskReservationTest,
	"DevKit.Dungeon.Tasks.CancelReleasesClaimsAndReservations",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonTaskReservationTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	const FIntPoint Rock(10, 10);
	World.Grid.SetTerrain(Rock, EDungeonTerrainType::SolidRock, 100);

	const int32 WorkerDef = Sim.FindDefinitionIndex(TEXT("Worker"));
	const FUnitHandle Worker = Sim.SpawnUnit(WorkerDef, World.Grid.CellCenter(FIntPoint(6, 10)), true);
	if (!Sim.Units.IsValid(Worker))
	{
		AddError(TEXT("Could not spawn the worker"));
		return false;
	}

	FDungeonCommand Mine;
	Mine.Type = EDungeonCommandType::Mine;
	Mine.Cell = Rock;
	Mine.CellB = Rock;
	Sim.SubmitCommand(MoveTemp(Mine));
	World.StepFor(8);

	TestTrue(TEXT("The designated cell is claimed"), World.Grid.GetCell(World.Grid.ToIndex(Rock)).HasFlag(EDungeonCellFlags::Claimed));
	TestTrue(TEXT("An idle worker took the task"), Sim.Units.Brain[Worker.Index].TaskID != INDEX_NONE);

	FDungeonCommand Cancel;
	Cancel.Type = EDungeonCommandType::CancelDesignation;
	Cancel.Cell = Rock;
	Cancel.CellB = Rock;
	Sim.SubmitCommand(MoveTemp(Cancel));
	World.StepFor(1);

	TestFalse(TEXT("The claim is released"), World.Grid.GetCell(World.Grid.ToIndex(Rock)).HasFlag(EDungeonCellFlags::Claimed));
	TestEqual(TEXT("The worker is free again"), Sim.Units.Brain[Worker.Index].TaskID, static_cast<int32>(INDEX_NONE));

	int32 ReservedCells = 0;
	for (int32 Index = 0; Index < World.Grid.GetCellCount(); ++Index)
	{
		ReservedCells += World.Grid.GetCell(Index).HasFlag(EDungeonCellFlags::Reserved) ? 1 : 0;
	}
	TestEqual(TEXT("No standing cell stays reserved"), ReservedCells, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonOrderInterruptionTest,
	"DevKit.Dungeon.Orders.NewPlayerOrderReplacesCurrentOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonOrderInterruptionTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	const int32 WarriorDef = Sim.FindDefinitionIndex(TEXT("GoblinWarrior"));
	const FUnitHandle Warrior = Sim.SpawnUnit(WarriorDef, World.Grid.CellCenter(FIntPoint(3, 3)), true);
	if (!Sim.Units.IsValid(Warrior))
	{
		AddError(TEXT("Could not spawn the warrior"));
		return false;
	}

	FDungeonCommand Move;
	Move.Type = EDungeonCommandType::Move;
	Move.Cell = FIntPoint(20, 20);
	Move.Units.Add(Warrior);
	Sim.SubmitCommand(MoveTemp(Move));
	World.StepFor(1);

	TestTrue(TEXT("The move order is active"), Sim.Units.Brain[Warrior.Index].OrderType == EUnitOrderType::Move);
	TestTrue(TEXT("The order came from the player"), Sim.Units.Brain[Warrior.Index].OrderSource == EOrderSource::Player);

	FDungeonCommand Hold;
	Hold.Type = EDungeonCommandType::HoldPosition;
	Hold.Units.Add(Warrior);
	Sim.SubmitCommand(MoveTemp(Hold));
	World.StepFor(1);

	TestTrue(TEXT("Hold position interrupts the move"), Sim.Units.Brain[Warrior.Index].OrderType == EUnitOrderType::HoldPosition);

	// A stale handle in a command must be ignored without touching the recycled slot.
	const FUnitHandle Stale = Warrior;
	Sim.Units.Release(Warrior);
	const FUnitHandle Replacement = Sim.SpawnUnit(WarriorDef, World.Grid.CellCenter(FIntPoint(15, 15)), true);
	TestEqual(TEXT("The slot was recycled"), Replacement.Index, Stale.Index);

	FDungeonCommand StaleMove;
	StaleMove.Type = EDungeonCommandType::Move;
	StaleMove.Cell = FIntPoint(5, 5);
	StaleMove.Units.Add(Stale);
	Sim.SubmitCommand(MoveTemp(StaleMove));
	World.StepFor(1);

	TestTrue(TEXT("A stale handle does not order the recycled unit"), Sim.Units.Brain[Replacement.Index].OrderType != EUnitOrderType::Move);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonAttackersDoNotShoveTargetTest,
	"DevKit.Dungeon.Combat.CrowdingAttackersDoNotShoveTheTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonAttackersDoNotShoveTargetTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	const FUnitHandle Knight = Sim.SpawnUnit(Sim.FindDefinitionIndex(TEXT("Knight")), World.Grid.CellCenter(FIntPoint(8, 12)), false);
	if (!Sim.Units.IsValid(Knight))
	{
		AddError(TEXT("Could not spawn the knight"));
		return false;
	}

	// Single file, so the rear warriors have to get past the front one.
	TArray<FUnitHandle> Warriors;
	for (int32 Column = 10; Column <= 12; ++Column)
	{
		Warriors.Add(Sim.SpawnUnit(Sim.FindDefinitionIndex(TEXT("GoblinWarrior")), World.Grid.CellCenter(FIntPoint(Column, 12)), true));
	}

	FDungeonEventTally Tally;
	for (int32 Step = 0; Step < 200 && Tally.Damaged == 0; ++Step)
	{
		World.StepFor(1);
		Tally.Collect(Sim);
	}
	// Let the first contact settle before taking the reference position.
	World.StepFor(10);
	if (!Sim.Units.IsValid(Knight))
	{
		AddError(TEXT("The knight died before the fight settled"));
		return false;
	}

	const FVector2f Start = Sim.Units.Movement[Knight.Index].Position;
	float MaxDrift = 0.f;
	int32 MaxInRange = 0;
	for (int32 Step = 0; Step < 60 && Sim.Units.IsValid(Knight); ++Step)
	{
		World.StepFor(1);
		if (!Sim.Units.IsValid(Knight))
		{
			break;
		}

		const FUnitMovementData& KnightMove = Sim.Units.Movement[Knight.Index];
		MaxDrift = FMath::Max(MaxDrift, FVector2f::Distance(Start, KnightMove.Position));

		int32 InRange = 0;
		for (const FUnitHandle& Warrior : Warriors)
		{
			if (Sim.Units.IsValid(Warrior))
			{
				const FUnitMovementData& Move = Sim.Units.Movement[Warrior.Index];
				const float Gap = FVector2f::Distance(Move.Position, KnightMove.Position) - Move.Radius - KnightMove.Radius;
				InRange += Gap <= Sim.Units.Combat[Warrior.Index].AttackRange ? 1 : 0;
			}
		}
		MaxInRange = FMath::Max(MaxInRange, InRange);
	}

	AddInfo(FString::Printf(TEXT("Target drift %.1f cm, attackers in range %d"), MaxDrift, MaxInRange));
	TestTrue(TEXT("The fighting target stays put"), MaxDrift < 10.f);
	TestTrue(TEXT("Rear attackers get around the front one"), MaxInRange >= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonSurroundedTargetTest,
	"DevKit.Dungeon.Combat.ExtraAttackersWaitWhenTargetIsSurrounded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonSurroundedTargetTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	// Nobody dies, so the crowd can be observed after it settles.
	const auto MakeImmortal = [&Sim](const FUnitHandle& Unit)
	{
		Sim.Units.Combat[Unit.Index].MaxHealth = 1.0e6f;
		Sim.Units.Combat[Unit.Index].CurrentHealth = 1.0e6f;
	};

	const FUnitHandle Knight = Sim.SpawnUnit(Sim.FindDefinitionIndex(TEXT("Knight")), World.Grid.CellCenter(FIntPoint(9, 12)), false);
	MakeImmortal(Knight);
	TArray<FUnitHandle> Warriors;
	for (int32 Column = 11; Column <= 13; ++Column)
	{
		for (int32 Row = 10; Row <= 13; ++Row)
		{
			const FUnitHandle Warrior = Sim.SpawnUnit(Sim.FindDefinitionIndex(TEXT("GoblinWarrior")), World.Grid.CellCenter(FIntPoint(Column, Row)), true);
			MakeImmortal(Warrior);
			Warriors.Add(Warrior);
		}
	}

	World.StepFor(300);
	TArray<FVector2f> Before;
	for (const FUnitHandle& Warrior : Warriors)
	{
		Before.Add(Sim.Units.Movement[Warrior.Index].Position);
	}
	World.StepFor(40);

	int32 InRange = 0;
	float MaxWaitingMove = 0.f;
	const FUnitMovementData& KnightMove = Sim.Units.Movement[Knight.Index];
	for (int32 Index = 0; Index < Warriors.Num(); ++Index)
	{
		const FUnitMovementData& Move = Sim.Units.Movement[Warriors[Index].Index];
		const float Gap = FVector2f::Distance(Move.Position, KnightMove.Position) - Move.Radius - KnightMove.Radius;
		if (Gap <= Sim.Units.Combat[Warriors[Index].Index].AttackRange)
		{
			++InRange;
		}
		else
		{
			MaxWaitingMove = FMath::Max(MaxWaitingMove, FVector2f::Distance(Before[Index], Move.Position));
		}
	}

	AddInfo(FString::Printf(TEXT("Attackers in range %d, furthest a waiting unit moved %.1f cm"), InRange, MaxWaitingMove));
	TestTrue(TEXT("The target is surrounded"), InRange >= 4);
	TestTrue(TEXT("Attackers without room stand still"), MaxWaitingMove < 60.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonMinionsVersusHeroTest,
	"DevKit.Dungeon.Combat.MinionsKillALoneHeroInOpenGround",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonMinionsVersusHeroTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	// The hero marches toward a relic cell on the far side, straight through the minions.
	Sim.Layout.RelicCell = World.Grid.ToIndex(FIntPoint(22, 12));

	const int32 KnightDef = Sim.FindDefinitionIndex(TEXT("Knight"));
	const int32 WarriorDef = Sim.FindDefinitionIndex(TEXT("GoblinWarrior"));
	const FUnitHandle Knight = Sim.SpawnUnit(KnightDef, World.Grid.CellCenter(FIntPoint(3, 12)), false);
	if (!Sim.Units.IsValid(Knight))
	{
		AddError(TEXT("Could not spawn the knight"));
		return false;
	}

	TArray<FUnitHandle> Warriors;
	for (int32 Row = 11; Row <= 13; ++Row)
	{
		Warriors.Add(Sim.SpawnUnit(WarriorDef, World.Grid.CellCenter(FIntPoint(10, Row)), true));
	}

	FDungeonEventTally Tally;
	int32 StepsUntilDeath = INDEX_NONE;
	constexpr int32 MaxSteps = 1200;
	for (int32 Step = 0; Step < MaxSteps; ++Step)
	{
		World.StepFor(1);
		Tally.Collect(Sim);
		if (!Sim.Units.IsValid(Knight))
		{
			StepsUntilDeath = Step + 1;
			break;
		}
	}

	AddInfo(FString::Printf(TEXT("Hero died after %d steps; damage events %d, minion deaths %d"), StepsUntilDeath, Tally.Damaged, Tally.MonsterDeaths));

	TestTrue(TEXT("The hero was killed within 60 simulated seconds"), StepsUntilDeath != INDEX_NONE);
	TestTrue(TEXT("Combat produced damage events"), Tally.Damaged > 0);
	TestEqual(TEXT("The hero death was reported"), Tally.AdventurerDeaths, 1);

	int32 SurvivingMinions = 0;
	for (const FUnitHandle& Warrior : Warriors)
	{
		SurvivingMinions += Sim.Units.IsValid(Warrior) ? 1 : 0;
	}
	TestTrue(TEXT("At least one minion survived the fight"), SurvivingMinions > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonCastleStairsTest,
	"DevKit.Dungeon.Castle.StairPicking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonCastleStairsTest::RunTest(const FString& Parameters)
{
	auto* Surface = NewObject<UDungeonGridSubsystem>(NewObject<UWorld>());
	Surface->SetFloorSections({
		FBox(FVector(0, 0, -100), FVector(600, 400, 0)),
		FBox(FVector(0, 400, -100), FVector(600, 440, 16)),
		FBox(FVector(0, 440, -100), FVector(600, 480, 32))
	});
	TestEqual(TEXT("Foot of stairs"), Surface->FloorAt(FVector2f(300, 390)), 0.f);
	TestEqual(TEXT("First tread"), Surface->FloorAt(FVector2f(300, 420)), 16.f);
	TestEqual(TEXT("Second tread"), Surface->FloorAt(FVector2f(300, 440)), 32.f);
	FVector Hit;
	TestTrue(TEXT("Angled pick"), Surface->RayToFloor(FVector(300, 0, 492), FVector(0, 1, -1), Hit));
	TestTrue(TEXT("Pick lands on raised tread"), Hit.Equals(FVector(300, 460, 32)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonCastleFloorTest,
	"DevKit.Dungeon.Castle.FloorsReplaceStarterRooms",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonCastleFloorTest::RunTest(const FString& Parameters)
{
	const TArray<FBox> Floors = {
		FBox(FVector(12600, 800, -100), FVector(13200, 6200, 0)),
		FBox(FVector(11600, 6200, -100), FVector(16600, 8400, 0))
	};
	FDungeonGeneratedWorld World(1.f, Floors);
	const FDungeonGrid& Grid = World.Grid;
	TestTrue(TEXT("Castle presentation"), World.Sim->Layout.bCastleInterior);
	TestTrue(TEXT("Entrance"), Grid.IsWalkable(World.Sim->Layout.EntranceCell));
	TestTrue(TEXT("Passage"), Grid.IsWalkable(Grid.ToIndex(64, 16)));
	TestTrue(TEXT("Walls block sight"), Grid.BlocksVision(Grid.ToIndex(62, 16)));
	TestFalse(TEXT("No old room outside slabs"), Grid.IsWalkable(Grid.ToIndex(50, 9)));
	TestEqual(TEXT("Relic and three hoards"), World.Sim->Structures.GetActiveCount(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonFirstWaveTest,
	"DevKit.Dungeon.Waves.FirstWaveFightsTheStarterMinions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonFirstWaveTest::RunTest(const FString& Parameters)
{
	FDungeonGeneratedWorld World(1.f);
	FDungeonSimulation& Sim = *World.Sim;

	// Intercept the party in the entrance hall before it can bypass the lair.
	FDungeonCommand Intercept;
	Intercept.Type = EDungeonCommandType::AttackMove;
	Intercept.Cell = World.Grid.ToPoint(Sim.Layout.EntranceCell);
	for (int32 Slot = 0; Slot < Sim.Units.GetCapacity(); ++Slot)
	{
		if (Sim.Units.IsSlotActive(Slot) && Sim.Units.Brain[Slot].Faction == EDungeonFaction::Monster)
		{
			Intercept.Units.Add(Sim.Units.MakeHandle(Slot));
		}
	}
	Sim.SubmitCommand(MoveTemp(Intercept));

	FDungeonEventTally Tally;
	int32 PeakAdventurers = 0;
	constexpr int32 MaxSteps = 6000;
	int32 StepsRun = 0;
	for (; StepsRun < MaxSteps; ++StepsRun)
	{
		Sim.Step();
		Tally.Collect(Sim);
		PeakAdventurers = FMath::Max(PeakAdventurers, Sim.Stats.ActiveAdventurers);
		if (Tally.WavesCleared > 0 || Tally.GameLost > 0)
		{
			break;
		}
	}

	AddInfo(FString::Printf(TEXT("After %d steps: wave started %d, cleared %d, lost %d, peak heroes %d, damage events %d, hero deaths %d, minion deaths %d, relic hits %d"),
		StepsRun, Tally.WavesStarted, Tally.WavesCleared, Tally.GameLost, PeakAdventurers, Tally.Damaged, Tally.AdventurerDeaths, Tally.MonsterDeaths, Tally.RelicHits));

	TestTrue(TEXT("The first wave started"), Tally.WavesStarted >= 1);
	TestTrue(TEXT("Heroes were spawned at the entrance"), PeakAdventurers > 0);
	TestTrue(TEXT("Heroes and minions exchanged damage"), Tally.Damaged > 0);
	TestTrue(TEXT("Somebody died"), Tally.AdventurerDeaths + Tally.MonsterDeaths > 0);
	TestTrue(TEXT("The wave resolved: cleared, or the relic fell"), Tally.WavesCleared > 0 || Tally.GameLost > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonUndefendedRelicTest,
	"DevKit.Dungeon.Waves.UndefendedRelicIsReachedAndHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonUndefendedRelicTest::RunTest(const FString& Parameters)
{
	FDungeonGeneratedWorld World(1.f);
	FDungeonSimulation& Sim = *World.Sim;

	// Remove every minion so the heroes' route from the entrance to the relic is the only thing under test.
	for (int32 Slot = 0; Slot < Sim.Units.GetCapacity(); ++Slot)
	{
		if (Sim.Units.IsSlotActive(Slot) && Sim.Units.Brain[Slot].Faction == EDungeonFaction::Monster)
		{
			Sim.Units.Release(Sim.Units.MakeHandle(Slot));
		}
	}

	FDungeonEventTally Tally;
	constexpr int32 MaxSteps = 6000;
	int32 StepsRun = 0;
	for (; StepsRun < MaxSteps && Tally.RelicHits == 0 && Tally.GameLost == 0; ++StepsRun)
	{
		Sim.Step();
		Tally.Collect(Sim);
	}

	AddInfo(FString::Printf(TEXT("After %d steps: wave started %d, relic hits %d, lost %d"), StepsRun, Tally.WavesStarted, Tally.RelicHits, Tally.GameLost));

	TestTrue(TEXT("The wave started"), Tally.WavesStarted >= 1);
	TestTrue(TEXT("Heroes walked from the entrance to the relic and damaged it"), Tally.RelicHits > 0 || Tally.GameLost > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonDebugCommandsTest,
	"DevKit.Dungeon.Debug.SpawnHeroAndStartWaveCommands",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonDebugCommandsTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;

	FDungeonCommand Spawn;
	Spawn.Type = EDungeonCommandType::DebugSpawn;
	Spawn.DefinitionID = TEXT("Knight");
	Spawn.Cell = FIntPoint(8, 8);
	Sim.SubmitCommand(MoveTemp(Spawn));
	World.StepFor(10); // Faction statistics refresh every ten steps.

	TestEqual(TEXT("The debug spawn created one hero"), Sim.Stats.ActiveAdventurers, 1);

	FDungeonCommand Unknown;
	Unknown.Type = EDungeonCommandType::DebugSpawn;
	Unknown.DefinitionID = TEXT("NoSuchUnit");
	Unknown.Cell = FIntPoint(8, 8);
	Sim.SubmitCommand(MoveTemp(Unknown));
	World.StepFor(1);
	TestEqual(TEXT("An unknown unit id spawns nothing"), Sim.Units.GetActiveCount(), 1);

	FDungeonCommand StartWave;
	StartWave.Type = EDungeonCommandType::DebugStartWave;
	Sim.SubmitCommand(MoveTemp(StartWave));
	World.StepFor(2);

	FDungeonEventTally Tally;
	Tally.Collect(Sim);
	TestEqual(TEXT("The wave started without waiting for the countdown"), Tally.WavesStarted, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonMoveResponseTest,
	"DevKit.Dungeon.Orders.ImmediateCompactGroupMove",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonMoveResponseTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;
	FDungeonCommand Command;
	Command.Type = EDungeonCommandType::Move;
	Command.Cell = FIntPoint(12, 12);
	const FVector2f Center = World.Grid.CellCenter(Command.Cell);
	TArray<FUnitHandle> Group;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector2f Start = World.Grid.CellCenter(FIntPoint(8, 11 + Index));
		Group.Add(Sim.SpawnUnit(Sim.FindDefinitionIndex(TEXT("GoblinWarrior")), Start, true));
	}
	Command.Units = Group;
	Sim.SubmitCommand(MoveTemp(Command));
	World.StepFor(1);
	for (const FUnitHandle Unit : Group)
	{
		const auto& Move = Sim.Units.Movement[Unit.Index];
		TestTrue(TEXT("Every AI phase moves on the command step"), Move.Position.X > Move.PrevPosition.X);
	}
	World.StepFor(160);
	for (const FUnitHandle Unit : Group)
	{
		const FVector2f Position = Sim.Units.Movement[Unit.Index].Position;
		TestTrue(TEXT("All four fit within the destination cell"), FVector2f::Distance(Position, Center) < 90.f);
		for (const FUnitHandle Other : Group)
		{
			if (Unit.Index < Other.Index)
			{
				TestTrue(TEXT("Warriors do not overlap"), FVector2f::Distance(Position, Sim.Units.Movement[Other.Index].Position) >= 70.f);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonLooterTest,
	"DevKit.Dungeon.Combat.LooterSecondWind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonLooterTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;
	Sim.Layout.RelicCell = World.Grid.ToIndex(FIntPoint(22, 12));
	const FUnitHandle Hero = Sim.SpawnUnit(Sim.FindDefinitionIndex(TEXT("Looter")), World.Grid.CellCenter(FIntPoint(3, 12)), false);
	if (!TestTrue(TEXT("Looter spawned"), Sim.Units.IsValid(Hero)))
	{
		return false;
	}
	FUnitCombatData& Combat = Sim.Units.Combat[Hero.Index];
	Combat.CurrentHealth = 65.f;
	World.StepFor(8);
	TestEqual(TEXT("Saves the spell"), Combat.CurrentHealth, 65.f);
	Combat.CurrentHealth = 40.f;
	World.StepFor(8);
	TestEqual(TEXT("Heals while invading"), Combat.CurrentHealth, 70.f);
	Combat.CurrentHealth = 35.f;
	World.StepFor(8);
	TestEqual(TEXT("Only one cast"), Combat.CurrentHealth, 35.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonReinforcementTest,
	"DevKit.Dungeon.Defense.KnightBountyFundsReinforcement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonReinforcementTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(24, 24);
	FDungeonSimulation& Sim = *World.Sim;
	Sim.Layout.RelicCell = World.Grid.ToIndex(FIntPoint(22, 12));
	Sim.Layout.LairCell = World.Grid.ToIndex(FIntPoint(18, 12));
	const int32 Warrior = Sim.FindDefinitionIndex(TEXT("GoblinWarrior"));
	const int32 Knight = Sim.FindDefinitionIndex(TEXT("Knight"));
	if (!Sim.GetDefinition(Warrior) || !Sim.GetDefinition(Knight))
	{
		AddError(TEXT("Missing warrior or knight definition"));
		return false;
	}
	const int32 Cost = Sim.GetDefinition(Warrior)->RecruitCostGold;
	const int32 Reward = Sim.GetDefinition(Knight)->GoldReward;
	const int32 Budget = Cost - Reward;
	if (Reward <= 0 || Budget < 0 || Budget > Sim.GetGold() || !Sim.TrySpend(0, Sim.GetGold() - Budget))
	{
		AddError(TEXT("Cannot set up a treasury one bounty short of a warrior"));
		return false;
	}
	for (int32 Row = 11; Row <= 13; ++Row)
	{
		Sim.SpawnUnit(Warrior, World.Grid.CellCenter(FIntPoint(10, Row)), true);
	}
	auto Recruit = [&]()
	{
		FDungeonCommand Command;
		Command.Type = EDungeonCommandType::Recruit;
		Command.DefinitionID = TEXT("GoblinWarrior");
		Sim.SubmitCommand(MoveTemp(Command));
		World.StepFor(1);
	};
	Recruit();
	TestEqual(TEXT("Unaffordable order preserves gold"), Sim.GetGold(), Budget);
	TestEqual(TEXT("No free reinforcement"), Sim.Units.GetActiveCount(), 3);

	const FUnitHandle Raider = Sim.SpawnUnit(Knight, World.Grid.CellCenter(FIntPoint(3, 12)), false);
	if (!TestTrue(TEXT("Knight entered"), Sim.Units.IsValid(Raider)))
	{
		return false;
	}
	for (int32 Step = 0; Step < 1200 && Sim.Units.IsValid(Raider); ++Step)
	{
		World.StepFor(1);
	}
	TestFalse(TEXT("Knight defeated within 60 seconds"), Sim.Units.IsValid(Raider));
	TestEqual(TEXT("One bounty completes the budget"), Sim.GetGold(), Cost);
	const int32 Survivors = Sim.Units.GetActiveCount();
	Recruit();
	TestEqual(TEXT("Warrior joins the survivors"), Sim.Units.GetActiveCount(), Survivors + 1);
	TestEqual(TEXT("Recruitment spends the exact balance"), Sim.GetGold(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonExperienceTest,
	"DevKit.Dungeon.Characters.ExperienceRaisesLevelAndStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonExperienceTest::RunTest(const FString& Parameters)
{
	TArray<FDungeonUnitDefData> Definitions;
	UDungeonUnitDefinition::BuildDefaultDefinitions(Definitions);

	FDungeonCharacterManager Characters;
	FRandomStream Random(7);
	const int32 Index = Characters.CreateRecord(1, Definitions[1], Random);

	const FMonsterCharacterRecord* Record = Characters.Find(Index);
	if (!Record)
	{
		AddError(TEXT("The character record was not created"));
		return false;
	}

	TestEqual(TEXT("New characters start at level 1"), Record->Level, 1);
	TestFalse(TEXT("The character is given a name"), Record->GivenName.IsEmpty());

	const int32 Needed = FDungeonCharacterManager::ExperienceForNextLevel(1);
	TestFalse(TEXT("Small experience gains do not level up"), Characters.AddExperience(Index, Needed - 1));
	TestEqual(TEXT("Still level 1"), Characters.Find(Index)->Level, 1);

	TestTrue(TEXT("Crossing the threshold levels up"), Characters.AddExperience(Index, 1));
	TestEqual(TEXT("The character reached level 2"), Characters.Find(Index)->Level, 2);

	TestTrue(TEXT("Higher levels grant stronger stats"), FDungeonCharacterManager::LevelMultiplier(2) > FDungeonCharacterManager::LevelMultiplier(1));
	TestTrue(TEXT("Each level needs more experience"), FDungeonCharacterManager::ExperienceForNextLevel(2) > FDungeonCharacterManager::ExperienceForNextLevel(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonGateToggleTest,
	"DevKit.Dungeon.Structures.GateOpensAndCloses",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonGateToggleTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(20, 12);
	FDungeonSimulation& Sim = *World.Sim;
	Sim.PlaceStructure(EDungeonStructureType::Gate, FIntPoint(10, 5));
	Sim.PlaceStructure(EDungeonStructureType::Gate, FIntPoint(10, 6));
	TestTrue(TEXT("A new gate is open"), World.Grid.IsWalkable(FIntPoint(10, 5)));

	FDungeonCommand Command;
	Command.Type = EDungeonCommandType::ToggleGate;
	Command.Cell = FIntPoint(10, 5);
	Sim.SubmitCommand(MoveTemp(Command));
	World.StepFor(1);
	TestTrue(TEXT("The gate does not close instantly"), World.Grid.IsWalkable(FIntPoint(10, 5)));

	World.StepFor(FMath::CeilToInt(Sim.Settings.GateToggleSeconds / Sim.StepSeconds) + 1);
	TestFalse(TEXT("The ordered cell is shut"), World.Grid.IsWalkable(FIntPoint(10, 5)));
	TestFalse(TEXT("The connected cell shuts with it"), World.Grid.IsWalkable(FIntPoint(10, 6)));

	const int32 Cell = World.Grid.ToIndex(FIntPoint(10, 5));
	TestTrue(TEXT("Monsters cannot pass a shut gate"), Sim.Navigation.GetCellCost(Cell, Sim.Navigation.GetProfile(Sim.ProfileMonster)).Class == ENavCellClass::Blocked);
	TestTrue(TEXT("Any adventurer can bash it"), Sim.Navigation.GetCellCost(Cell, Sim.Navigation.GetProfile(Sim.ProfileAdventurerNoBreach)).Class == ENavCellClass::Breach);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDungeonTreasureInvestmentTest,
	"DevKit.Dungeon.Economy.ChestGoldMovesWithoutDuplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDungeonTreasureInvestmentTest::RunTest(const FString& Parameters)
{
	FDungeonTestWorld World(20, 12);
	FDungeonSimulation& Sim = *World.Sim;
	Sim.Settings.bInstantConstruction = true;
	const int32 StartGold = Sim.GetGold();

	const auto Order = [&](EDungeonCommandType Type)
	{
		FDungeonCommand Command;
		Command.Type = Type;
		Command.Structure = EDungeonStructureType::Treasure;
		Command.Cell = FIntPoint(10, 5);
		Command.CellB = Command.Cell;
		Sim.SubmitCommand(MoveTemp(Command));
		World.StepFor(1);
	};

	Order(EDungeonCommandType::BuildStructure);
	Order(EDungeonCommandType::BuildStructure);
	TestEqual(TEXT("Two orders expose two deposits"), Sim.GetExposedGold(), Sim.Settings.TreasureDeposit * 2);
	TestEqual(TEXT("The gold left the stockpile"), Sim.GetGold(), StartGold - Sim.Settings.TreasureDeposit * 2);

	Order(EDungeonCommandType::RemoveStructure);
	TestEqual(TEXT("Withdrawing returns every coin"), Sim.GetGold(), StartGold);
	TestEqual(TEXT("Nothing stays exposed"), Sim.GetExposedGold(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
