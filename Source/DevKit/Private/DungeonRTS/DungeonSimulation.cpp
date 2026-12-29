#include "DungeonRTS/DungeonSimulation.h"

#include "ProfilingDebugging/CpuProfilerTrace.h"

FDungeonSimulation::FDungeonSimulation(FDungeonGrid& InGrid)
	: Grid(InGrid)
{
}

void FDungeonSimulation::Initialize(const FDungeonSimSettings& InSettings, const TArray<FDungeonUnitDefData>& InDefinitions)
{
	Settings = InSettings;
	Definitions = InDefinitions;
	StepSeconds = 1.f / static_cast<float>(FMath::Max(10, Settings.SimulationHz));
	Random.Initialize(Settings.RandomSeed);
	ResetRuntimeState();
}

void FDungeonSimulation::ResetRuntimeState()
{
	Units.Reset();
	Characters.Reset();
	Structures.Reset();
	Tasks.Reset();
	Parties.Reset();
	Projectiles.Reset();
	CommandQueue.Reset();
	EventBuffer.Reset();
	PendingDeaths.Reset();
	QueuedOrders.Reset();
	WaveSpawnQueue.Reset();

	Layout = FDungeonLayout();
	Stats = FDungeonSimStats();
	GameState = EDungeonGameState::Preparing;
	WaveNumber = 0;
	WavesCleared = 0;
	WaveCountdown = Settings.FirstWaveDelay;
	WaveSpawnTimer = 0.f;
	WavePartyID = INDEX_NONE;
	bWaveActive = false;
	bWaveSpawningDone = true;
	WaveAliveAtStart = 0;
	LootEscaped = 0;
	SimTime = 0.0;
	Accumulator = 0.f;
	LastGridRevision = Grid.GetRevision();

	StoneAmount = Settings.StartingStone;
	GoldAmount = Settings.StartingGold;

	const FVector2D Extent(static_cast<double>(Grid.GetWidth()) * Grid.GetCellSize(), static_cast<double>(Grid.GetHeight()) * Grid.GetCellSize());
	Spatial.Initialize(Grid.GetOrigin(), Extent, Settings.SpatialCellSize);

	Navigation.Initialize(&Grid, &Structures);
	Navigation.FlowFieldMinRebuildSeconds = Settings.FlowFieldRebuildSeconds;
	Navigation.MaxFlowFields = 12;

	FDungeonNavProfile Monster;
	Monster.Radius = 35.f;
	Monster.MoveSpeed = 320.f;
	Monster.SiegeDPS = 0.f;
	ProfileMonster = Navigation.RegisterProfile(Monster);

	FDungeonNavProfile NoBreach;
	NoBreach.Radius = 36.f;
	NoBreach.MoveSpeed = 300.f;
	NoBreach.SiegeDPS = 0.f;
	NoBreach.GateDPS = Settings.GateBashDPS;
	ProfileAdventurerNoBreach = Navigation.RegisterProfile(NoBreach);

	FDungeonNavProfile Light = NoBreach;
	Light.SiegeDPS = 8.f;
	Light.GateDPS = FMath::Max(Light.SiegeDPS, Settings.GateBashDPS);
	ProfileAdventurerLight = Navigation.RegisterProfile(Light);

	FDungeonNavProfile Heavy = NoBreach;
	Heavy.SiegeDPS = 45.f;
	Heavy.GateDPS = FMath::Max(Heavy.SiegeDPS, Settings.GateBashDPS);
	Heavy.MoveSpeed = 270.f;
	ProfileAdventurerHeavy = Navigation.RegisterProfile(Heavy);
}

int32 FDungeonSimulation::ProfileForDefinition(const FDungeonUnitDefData& Def) const
{
	if (Def.Faction == EDungeonFaction::Monster)
	{
		return ProfileMonster;
	}
	if (Def.SiegeDPS >= 30.f)
	{
		return ProfileAdventurerHeavy;
	}
	if (Def.SiegeDPS > 0.f)
	{
		return ProfileAdventurerLight;
	}
	return ProfileAdventurerNoBreach;
}

int32 FDungeonSimulation::Update(float DeltaSeconds, float TimeScale)
{
	if (GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost || TimeScale <= 0.f)
	{
		return 0;
	}

	Accumulator += DeltaSeconds * TimeScale;

	int32 StepsRun = 0;
	const int32 MaxSteps = FMath::Clamp(Settings.MaxStepsPerFrame, 1, 10);
	while (Accumulator >= StepSeconds && StepsRun < MaxSteps)
	{
		Step();
		Accumulator -= StepSeconds;
		++StepsRun;
	}

	// Overload policy: never carry more than one step of backlog, the simulation slows down instead of spiralling.
	Stats.Backlog = FMath::FloorToInt(Accumulator / StepSeconds);
	if (Accumulator > StepSeconds)
	{
		Accumulator = StepSeconds;
	}
	return StepsRun;
}

void FDungeonSimulation::Step()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(DungeonSimulation_Step);

	const double StepStart = FPlatformTime::Seconds();

	// 01 Process player commands
	ProcessCommands();

	// 02 Apply pending world changes
	UpdateGates();
	ApplyWorldChanges();

	// 03 Attributes are event-driven (level-up recalculates them), nothing to do per step.

	// 04, 05 Needs and AI decisions, task and order assignment
	double Mark = FPlatformTime::Seconds();
	UpdateAI();
	Stats.AIMs = static_cast<float>((FPlatformTime::Seconds() - Mark) * 1000.0);

	// 06 Navigation requests
	Mark = FPlatformTime::Seconds();
	ProcessPathRequests();
	Stats.NavigationMs = static_cast<float>((FPlatformTime::Seconds() - Mark) * 1000.0);

	// 07 Spatial index
	Spatial.Rebuild(Units);

	// 08 Desired movement
	Mark = FPlatformTime::Seconds();
	CalculateDesiredMovement();
	Stats.MovementMs = static_cast<float>((FPlatformTime::Seconds() - Mark) * 1000.0);

	// 09 Local avoidance
	Mark = FPlatformTime::Seconds();
	ResolveLocalAvoidance();
	Stats.AvoidanceMs = static_cast<float>((FPlatformTime::Seconds() - Mark) * 1000.0);

	// 10 Integrate movement, 11 refresh spatial positions
	IntegrateMovement();
	Spatial.Rebuild(Units);

	// 12 Combat and interactions
	Mark = FPlatformTime::Seconds();
	ResolveCombat();
	UpdateProjectiles();
	UpdateTraps();
	Stats.CombatMs = static_cast<float>((FPlatformTime::Seconds() - Mark) * 1000.0);

	// 13 Death and destruction
	ResolveDeaths();

	// 14 Events accumulate in EventBuffer and are drained by the Unreal-facing subsystem.
	// 15 The presentation snapshot is the unit storage itself (PrevPosition / Position).

	SimTime += static_cast<double>(StepSeconds);
	++Stats.StepCount;
	Stats.StepMs = static_cast<float>((FPlatformTime::Seconds() - StepStart) * 1000.0);

	if (Stats.StepCount % 10 == 0)
	{
		RefreshStats();
	}
}

void FDungeonSimulation::RefreshStats()
{
	Stats.ActiveUnits = Units.GetActiveCount();
	Stats.ActiveMonsters = 0;
	Stats.ActiveAdventurers = 0;
	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot))
		{
			continue;
		}
		if (Units.Brain[Slot].Faction == EDungeonFaction::Monster)
		{
			++Stats.ActiveMonsters;
		}
		else
		{
			++Stats.ActiveAdventurers;
		}
	}

	int32 TaskCount = 0;
	for (const FDungeonTask& Task : Tasks)
	{
		if (Task.bActive)
		{
			++TaskCount;
		}
	}
	int32 ProjectileCount = 0;
	for (const FDungeonProjectile& Projectile : Projectiles)
	{
		if (Projectile.bActive)
		{
			++ProjectileCount;
		}
	}

	Stats.ActiveCharacters = Characters.CountAlive();
	Stats.ActiveStructures = Structures.GetActiveCount();
	Stats.ActiveTasks = TaskCount;
	Stats.ActiveProjectiles = ProjectileCount;
	Stats.PendingPathRequests = Navigation.GetPendingRequestCount();
	Stats.ActivePaths = Navigation.GetActivePathCount();
	Stats.FlowFieldBuilds = Navigation.StatFlowFieldBuilds;
}

// Commands

void FDungeonSimulation::SubmitCommand(FDungeonCommand&& Command)
{
	CommandQueue.Add(MoveTemp(Command));
}

void FDungeonSimulation::ProcessCommands()
{
	if (CommandQueue.Num() == 0)
	{
		return;
	}

	TArray<FDungeonCommand> Pending = MoveTemp(CommandQueue);
	CommandQueue.Reset();
	for (const FDungeonCommand& Command : Pending)
	{
		ExecuteCommand(Command);
	}
}

void FDungeonSimulation::RejectCommand(const FString& Reason)
{
	PublishEvent(EDungeonEventType::CommandRejected, FUnitHandle(), FUnitHandle(), FIntPoint::ZeroValue, 0.f, 0, Reason);
}

void FDungeonSimulation::ExecuteCommand(const FDungeonCommand& Command)
{
	if (GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost)
	{
		return;
	}

	// Only monsters belong to the player. Stale or foreign handles are dropped here, once.
	TArray<int32> Slots;
	for (const FUnitHandle& Handle : Command.Units)
	{
		if (Units.IsValid(Handle) && Units.Brain[Handle.Index].Faction == EDungeonFaction::Monster && !Units.Brain[Handle.Index].bDying)
		{
			Slots.Add(Handle.Index);
		}
	}

	switch (Command.Type)
	{
	case EDungeonCommandType::Move:
	case EDungeonCommandType::AttackMove:
	{
		if (Slots.Num() == 0)
		{
			return;
		}

		const FIntPoint Goal = FindNearestWalkableCell(Command.Cell, 6);
		if (!Grid.IsInBounds(Goal) || !Grid.IsWalkable(Goal))
		{
			RejectCommand(TEXT("No reachable ground there"));
			return;
		}

		// Four quarter-cell centers leave room for the unit radius and avoidance margin.
		const float Quarter = Grid.GetCellSize() * 0.25f;
		const bool bCompact = Slots.Num() > 1 && !Slots.ContainsByPredicate([&](int32 Slot)
		{
			return Units.Movement[Slot].Radius + 4.f > Quarter;
		});
		const int32 PerCell = bCompact ? 4 : 1;
		TArray<int32> FormationCells;
		Navigation.CollectOpenCellsNear(Grid.ToIndex(Goal), (Slots.Num() + PerCell - 1) / PerCell, FormationCells);
		if (FormationCells.Num() == 0)
		{
			RejectCommand(TEXT("No reachable ground there"));
			return;
		}

		const EUnitOrderType Type = Command.Type == EDungeonCommandType::Move ? EUnitOrderType::Move : EUnitOrderType::AttackMove;
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const int32 Cell = FormationCells[(Index / PerCell) % FormationCells.Num()];
			const FVector2f Offset = bCompact
				? FVector2f((Index & 1) ? Quarter : -Quarter, (Index & 2) ? Quarter : -Quarter)
				: FVector2f::ZeroVector;
			const bool bWorker = Units.Brain[Slots[Index]].Role == EDungeonUnitRole::Worker;
			IssueOrder(Slots[Index], bWorker ? EUnitOrderType::Move : Type, Cell, INDEX_NONE, FUnitHandle(), Command.bQueue, Offset);
		}
		return;
	}
	case EDungeonCommandType::AttackTarget:
	{
		if (!Units.IsValid(Command.TargetUnit) || Units.Brain[Command.TargetUnit.Index].Faction != EDungeonFaction::Adventurer)
		{
			return;
		}
		for (const int32 Slot : Slots)
		{
			IssueOrder(Slot, EUnitOrderType::AttackTarget, INDEX_NONE, INDEX_NONE, Command.TargetUnit, Command.bQueue);
		}
		return;
	}
	case EDungeonCommandType::HoldPosition:
	case EDungeonCommandType::Guard:
	case EDungeonCommandType::Stop:
	{
		const EUnitOrderType Type = Command.Type == EDungeonCommandType::HoldPosition ? EUnitOrderType::HoldPosition : EUnitOrderType::Guard;
		for (const int32 Slot : Slots)
		{
			IssueOrder(Slot, Type, INDEX_NONE, INDEX_NONE, FUnitHandle(), false);
		}
		return;
	}
	case EDungeonCommandType::Patrol:
	{
		const FIntPoint Goal = FindNearestWalkableCell(Command.Cell, 6);
		if (!Grid.IsInBounds(Goal) || !Grid.IsWalkable(Goal))
		{
			return;
		}
		for (const int32 Slot : Slots)
		{
			IssueOrder(Slot, EUnitOrderType::Patrol, Grid.ToIndex(Goal), Units.Movement[Slot].CurrentCell, FUnitHandle(), Command.bQueue);
		}
		return;
	}
	case EDungeonCommandType::Retreat:
	{
		if (Layout.LairCell == INDEX_NONE)
		{
			return;
		}

		TArray<int32> LairCells;
		Navigation.CollectOpenCellsNear(Layout.LairCell, Slots.Num(), LairCells);
		for (int32 Index = 0; Index < Slots.Num() && LairCells.Num() > 0; ++Index)
		{
			IssueOrder(Slots[Index], EUnitOrderType::Retreat, LairCells[FMath::Min(Index, LairCells.Num() - 1)], INDEX_NONE, FUnitHandle(), false);
		}
		return;
	}
	case EDungeonCommandType::Mine:
	{
		const FIntPoint Min(FMath::Min(Command.Cell.X, Command.CellB.X), FMath::Min(Command.Cell.Y, Command.CellB.Y));
		const FIntPoint Max(FMath::Max(Command.Cell.X, Command.CellB.X), FMath::Max(Command.Cell.Y, Command.CellB.Y));
		int32 Designated = 0;
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 X = Min.X; X <= Max.X; ++X)
			{
				const FIntPoint Cell(X, Y);
				const FDungeonGridCell* GridCell = Grid.FindCell(Cell);
				if (!GridCell || !GridCell->HasFlag(EDungeonCellFlags::Diggable) || GridCell->HasFlag(EDungeonCellFlags::Claimed))
				{
					continue;
				}

				if (Settings.bInstantConstruction)
				{
					Grid.SetTerrain(Cell, EDungeonTerrainType::DirtFloor, 0);
					AddResources(Settings.StonePerMinedRock, 0);
				}
				else
				{
					Grid.SetMetaFlag(Cell, EDungeonCellFlags::Claimed, true);
					CreateTask(EDungeonTaskType::MineWall, Grid.ToIndex(Cell), EDungeonStructureType::None, 0, Settings.RockDigWork);
				}
				++Designated;
			}
		}
		if (Designated == 0)
		{
			RejectCommand(TEXT("Nothing to dig there"));
		}
		return;
	}
	case EDungeonCommandType::CancelDesignation:
	{
		const FIntPoint Min(FMath::Min(Command.Cell.X, Command.CellB.X), FMath::Min(Command.Cell.Y, Command.CellB.Y));
		const FIntPoint Max(FMath::Max(Command.Cell.X, Command.CellB.X), FMath::Max(Command.Cell.Y, Command.CellB.Y));
		for (int32 TaskID = 0; TaskID < Tasks.Num(); ++TaskID)
		{
			const FDungeonTask& Task = Tasks[TaskID];
			if (!Task.bActive)
			{
				continue;
			}
			const FIntPoint Cell = Grid.ToPoint(Task.TargetCell);
			if (Cell.X >= Min.X && Cell.X <= Max.X && Cell.Y >= Min.Y && Cell.Y <= Max.Y)
			{
				CancelTask(TaskID, true);
			}
		}
		return;
	}
	case EDungeonCommandType::BuildStructure:
	{
		const FIntPoint Min(FMath::Min(Command.Cell.X, Command.CellB.X), FMath::Min(Command.Cell.Y, Command.CellB.Y));
		const FIntPoint Max(FMath::Max(Command.Cell.X, Command.CellB.X), FMath::Max(Command.Cell.Y, Command.CellB.Y));
		const int32 Cost = GetStructureCostStone(Command.Structure);
		const bool bChest = Command.Structure == EDungeonStructureType::Treasure;
		const int32 GoldCost = bChest ? FMath::Min(Settings.TreasureDeposit, Settings.TreasureMaxPerChest) : 0;
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 X = Min.X; X <= Max.X; ++X)
			{
				const FIntPoint Cell(X, Y);
				if (bChest)
				{
					// Ordering a chest onto an existing one adds gold to it.
					FDungeonStructure* Existing = Structures.Find(Structures.FindAtCell(Grid, Cell));
					if (Existing && Existing->Type == EDungeonStructureType::Treasure)
					{
						DepositTreasure(*Existing);
						continue;
					}
				}

				FString Reason;
				if (!CanPlaceStructure(Command.Structure, Cell, Reason))
				{
					RejectCommand(Reason);
					continue;
				}
				if (Grid.GetCell(Grid.ToIndex(Cell)).HasFlag(EDungeonCellFlags::Claimed))
				{
					continue;
				}
				if (!TrySpend(Cost, GoldCost))
				{
					RejectCommand(bChest ? TEXT("Not enough stone or gold") : TEXT("Not enough stone"));
					return;
				}

				if (Settings.bInstantConstruction)
				{
					const int32 ID = PlaceStructure(Command.Structure, Cell);
					FDungeonStructure* Built = Structures.Find(ID);
					if (Built && bChest)
					{
						Built->Value = GoldCost;
					}
				}
				else
				{
					Grid.SetMetaFlag(Cell, EDungeonCellFlags::Claimed, true);
					const int32 TaskID = CreateTask(EDungeonTaskType::Build, Grid.ToIndex(Cell), Command.Structure, Cost, Settings.WallBuildWork);
					Tasks[TaskID].ReservedGold = GoldCost;
				}
			}
		}
		return;
	}
	case EDungeonCommandType::RemoveStructure:
	{
		const FIntPoint Min(FMath::Min(Command.Cell.X, Command.CellB.X), FMath::Min(Command.Cell.Y, Command.CellB.Y));
		const FIntPoint Max(FMath::Max(Command.Cell.X, Command.CellB.X), FMath::Max(Command.Cell.Y, Command.CellB.Y));
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 X = Min.X; X <= Max.X; ++X)
			{
				RemoveStructureAt(FIntPoint(X, Y));
			}
		}
		return;
	}
	case EDungeonCommandType::ToggleGate:
		ToggleGates(Command.Cell);
		return;
	case EDungeonCommandType::DebugSpawn:
	{
		const int32 DefIndex = FindDefinitionIndex(Command.DefinitionID);
		const FDungeonUnitDefData* Def = GetDefinition(DefIndex);
		if (!Def)
		{
			RejectCommand(TEXT("Unknown unit type"));
			return;
		}

		const FIntPoint SpawnCell = FindNearestWalkableCell(Command.Cell, 6);
		if (!Grid.IsInBounds(SpawnCell) || !Grid.IsWalkable(SpawnCell))
		{
			RejectCommand(TEXT("No walkable ground there"));
			return;
		}

		const FUnitHandle Spawned = SpawnUnit(DefIndex, Grid.CellCenter(SpawnCell), Def->Faction == EDungeonFaction::Monster);
		if (!Units.IsValid(Spawned))
		{
			RejectCommand(TEXT("Unit limit reached"));
		}
		return;
	}
	case EDungeonCommandType::DebugStartWave:
	{
		if (bWaveActive)
		{
			RejectCommand(TEXT("A wave is already in progress"));
			return;
		}
		WaveCountdown = 0.f;
		return;
	}
	case EDungeonCommandType::DebugAddResources:
		// Negative amounts take resources away but never below zero.
		AddResources(FMath::Max(Command.Cell.X, -StoneAmount), FMath::Max(Command.Cell.Y, -GoldAmount));
		return;
	case EDungeonCommandType::Recruit:
	{
		const int32 DefIndex = FindDefinitionIndex(Command.DefinitionID);
		const FDungeonUnitDefData* Def = GetDefinition(DefIndex);
		if (!Def || Def->Faction != EDungeonFaction::Monster)
		{
			RejectCommand(TEXT("Unknown monster type"));
			return;
		}
		if (Def->Role == EDungeonUnitRole::Worker && !Settings.bWorkersEnabled)
		{
			RejectCommand(TEXT("Workers are disabled"));
			return;
		}
		if (Layout.LairCell == INDEX_NONE)
		{
			RejectCommand(TEXT("The dungeon has no lair"));
			return;
		}
		if (!TrySpend(0, Def->RecruitCostGold))
		{
			RejectCommand(TEXT("Not enough gold"));
			return;
		}

		TArray<int32> SpawnCells;
		Navigation.CollectOpenCellsNear(Layout.LairCell, 12, SpawnCells);
		const int32 Pick = SpawnCells.Num() > 0 ? SpawnCells[Random.RandRange(0, SpawnCells.Num() - 1)] : Layout.LairCell;
		const FUnitHandle Spawned = SpawnUnit(DefIndex, Grid.CellCenter(Grid.ToPoint(Pick)), true);
		if (!Units.IsValid(Spawned))
		{
			AddResources(0, Def->RecruitCostGold);
			RejectCommand(TEXT("Unit limit reached"));
		}
		return;
	}
	default:
		return;
	}
}

void FDungeonSimulation::ApplyWorldChanges()
{
	ScratchCells.Reset();
	Grid.DrainChangedCells(ScratchCells);

	if (Grid.GetRevision() == LastGridRevision)
	{
		return;
	}
	LastGridRevision = Grid.GetRevision();

	// Designations whose cell changed under them are no longer valid. Revalidate once per change.
	for (int32 TaskID = 0; TaskID < Tasks.Num(); ++TaskID)
	{
		const FDungeonTask& Task = Tasks[TaskID];
		if (!Task.bActive)
		{
			continue;
		}

		const FDungeonGridCell& Cell = Grid.GetCell(Task.TargetCell);
		const bool bValid = Task.TaskType == EDungeonTaskType::MineWall
			? Cell.HasFlag(EDungeonCellFlags::Diggable)
			: (Cell.StructureID == INDEX_NONE && Cell.HasFlag(EDungeonCellFlags::Buildable));
		if (!bValid)
		{
			CancelTask(TaskID, true);
		}
	}
}

// Events

void FDungeonSimulation::PublishEvent(EDungeonEventType Type, const FUnitHandle& Unit, const FUnitHandle& Other, const FIntPoint& Cell, float Value, int32 Param, const FString& Text)
{
	// Bounded queue: if nobody drains it, drop the noisy events first.
	if (EventBuffer.Num() >= 8192 && Type == EDungeonEventType::UnitDamaged)
	{
		return;
	}
	if (EventBuffer.Num() >= 16384)
	{
		return;
	}

	FDungeonEvent& Event = EventBuffer.AddDefaulted_GetRef();
	Event.Type = Type;
	Event.Unit = Unit;
	Event.Other = Other;
	Event.Cell = Cell;
	Event.Value = Value;
	Event.Param = Param;
	Event.Text = Text;
}

void FDungeonSimulation::DrainEvents(TArray<FDungeonEvent>& OutEvents)
{
	OutEvents.Append(MoveTemp(EventBuffer));
	EventBuffer.Reset();
}

// Definitions

int32 FDungeonSimulation::FindDefinitionIndex(FName UnitID) const
{
	for (int32 Index = 0; Index < Definitions.Num(); ++Index)
	{
		if (Definitions[Index].ID == UnitID)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

const FDungeonUnitDefData* FDungeonSimulation::GetDefinition(int32 DefIndex) const
{
	return Definitions.IsValidIndex(DefIndex) ? &Definitions[DefIndex] : nullptr;
}

// Units

FUnitHandle FDungeonSimulation::SpawnUnit(int32 DefIndex, const FVector2f& Position, bool bCreateCharacter)
{
	const FDungeonUnitDefData* Def = GetDefinition(DefIndex);
	if (!Def || Units.GetActiveCount() >= Settings.MaxUnits)
	{
		return FUnitHandle();
	}

	const FUnitHandle Handle = Units.Allocate();
	const int32 Slot = Handle.Index;

	FUnitMovementData& Move = Units.Movement[Slot];
	Move.Position = Position;
	Move.PrevPosition = Position;
	Move.MovementSpeed = Def->MoveSpeed;
	Move.Radius = Def->Radius;
	const FIntPoint Cell = Grid.PosToCell(Position);
	Move.CurrentCell = Grid.IsInBounds(Cell) ? Grid.ToIndex(Cell) : INDEX_NONE;

	FUnitCombatData& Combat = Units.Combat[Slot];
	Combat.MaxHealth = Def->MaxHealth;
	Combat.CurrentHealth = Def->MaxHealth;
	Combat.AttackDamage = Def->Damage;
	Combat.AttackRange = Def->AttackRange;
	Combat.Armor = Def->Armor;
	Combat.AttackInterval = Def->AttackInterval;
	Combat.SiegeDPS = Def->SiegeDPS;
	Combat.ProjectileSpeed = Def->ProjectileSpeed;
	Combat.SightRange = Def->SightRange;
	// Stagger first attacks so a freshly spawned group does not strike in the same step.
	Combat.AttackCooldown = Random.FRandRange(0.f, Def->AttackInterval);

	FUnitBrainData& Brain = Units.Brain[Slot];
	Brain.Faction = Def->Faction;
	Brain.Role = Def->Role;
	Brain.DefIndex = DefIndex;
	Brain.NavProfile = ProfileForDefinition(*Def);
	Brain.HomePos = Position;
	Brain.Aggression = Def->Aggression;
	Brain.Courage = Def->Courage;
	Brain.Greed = Def->Greed;
	Brain.OrderType = EUnitOrderType::Guard;
	Brain.OrderSource = EOrderSource::Autonomous;

	if (bCreateCharacter && Def->Faction == EDungeonFaction::Monster)
	{
		Brain.CharacterIndex = Characters.CreateRecord(DefIndex, *Def, Random);
		if (const FMonsterCharacterRecord* Record = Characters.Find(Brain.CharacterIndex))
		{
			Brain.Aggression = Record->Aggression;
			Brain.Courage = Record->Courage;
			Brain.Greed = Record->Greed;
		}
	}

	PublishEvent(EDungeonEventType::UnitSpawned, Handle, FUnitHandle(), Grid.ToPoint(FMath::Max(0, Move.CurrentCell)), 0.f, DefIndex);
	return Handle;
}

void FDungeonSimulation::SetUnitHome(const FUnitHandle& Handle, const FVector2f& Home)
{
	if (Units.IsValid(Handle))
	{
		Units.Brain[Handle.Index].HomePos = Home;
	}
}

void FDungeonSimulation::ApplyLevelStats(int32 Slot)
{
	const FUnitBrainData& Brain = Units.Brain[Slot];
	const FDungeonUnitDefData* Def = GetDefinition(Brain.DefIndex);
	const FMonsterCharacterRecord* Record = Characters.Find(Brain.CharacterIndex);
	if (!Def || !Record)
	{
		return;
	}

	const float Multiplier = FDungeonCharacterManager::LevelMultiplier(Record->Level);
	FUnitCombatData& Combat = Units.Combat[Slot];
	const float OldMax = Combat.MaxHealth;
	Combat.MaxHealth = Def->MaxHealth * Multiplier;
	Combat.AttackDamage = Def->Damage * Multiplier;
	Combat.CurrentHealth = FMath::Min(Combat.MaxHealth, Combat.CurrentHealth + (Combat.MaxHealth - OldMax) + Combat.MaxHealth * 0.2f);
}

void FDungeonSimulation::ReleaseUnitResources(int32 Slot)
{
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitBrainData& Brain = Units.Brain[Slot];

	if (Move.PathID != INDEX_NONE)
	{
		Navigation.FreePath(Move.PathID);
		Move.PathID = INDEX_NONE;
	}
	if (Brain.TaskID != INDEX_NONE)
	{
		ReleaseTaskAssignment(Brain.TaskID);
		Brain.TaskID = INDEX_NONE;
	}
	QueuedOrders.Remove(Slot);
}

FUnitHandle FDungeonSimulation::PickUnit(const FVector2f& Point, float Tolerance, EDungeonFaction Faction) const
{
	int32 BestSlot = INDEX_NONE;
	float BestDistance = TNumericLimits<float>::Max();
	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot) || Units.Brain[Slot].Faction != Faction)
		{
			continue;
		}

		const FUnitMovementData& Move = Units.Movement[Slot];
		const float Distance = FVector2f::Distance(Move.Position, Point);
		if (Distance <= Move.Radius + Tolerance && Distance < BestDistance)
		{
			BestDistance = Distance;
			BestSlot = Slot;
		}
	}
	return BestSlot == INDEX_NONE ? FUnitHandle() : Units.MakeHandle(BestSlot);
}

void FDungeonSimulation::CollectUnitsInRect(const FVector2f& MinCorner, const FVector2f& MaxCorner, EDungeonFaction Faction, TArray<FUnitHandle>& OutUnits) const
{
	const FVector2f Low(FMath::Min(MinCorner.X, MaxCorner.X), FMath::Min(MinCorner.Y, MaxCorner.Y));
	const FVector2f High(FMath::Max(MinCorner.X, MaxCorner.X), FMath::Max(MinCorner.Y, MaxCorner.Y));
	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot) || Units.Brain[Slot].Faction != Faction)
		{
			continue;
		}

		const FVector2f& Position = Units.Movement[Slot].Position;
		if (Position.X >= Low.X && Position.X <= High.X && Position.Y >= Low.Y && Position.Y <= High.Y)
		{
			OutUnits.Add(Units.MakeHandle(Slot));
		}
	}
}

// Structures

int32 FDungeonSimulation::GetStructureCostStone(EDungeonStructureType Type) const
{
	switch (Type)
	{
	case EDungeonStructureType::Wall:
		return Settings.WallCostStone;
	case EDungeonStructureType::ReinforcedWall:
		return Settings.ReinforcedWallCostStone;
	case EDungeonStructureType::Trap:
		return Settings.TrapCostStone;
	case EDungeonStructureType::Gate:
		return Settings.GateCostStone;
	case EDungeonStructureType::Treasure:
		return Settings.ChestCostStone;
	default:
		return 0;
	}
}

float FDungeonSimulation::GetStructureHealth(EDungeonStructureType Type) const
{
	switch (Type)
	{
	case EDungeonStructureType::Wall:
		return Settings.WallHealth;
	case EDungeonStructureType::ReinforcedWall:
		return Settings.ReinforcedWallHealth;
	case EDungeonStructureType::Relic:
		return Settings.RelicHealth;
	case EDungeonStructureType::Gate:
		return Settings.GateHealth;
	case EDungeonStructureType::Trap:
		return 1.f;
	case EDungeonStructureType::Treasure:
		return 1.f;
	default:
		return 1.f;
	}
}

bool FDungeonSimulation::CanPlaceStructure(EDungeonStructureType Type, const FIntPoint& Cell, FString& OutReason) const
{
	if (Type == EDungeonStructureType::None)
	{
		OutReason = TEXT("Nothing selected to build");
		return false;
	}

	const FDungeonGridCell* GridCell = Grid.FindCell(Cell);
	if (!GridCell)
	{
		OutReason = TEXT("Outside the dungeon");
		return false;
	}
	if (!GridCell->HasFlag(EDungeonCellFlags::Buildable))
	{
		OutReason = TEXT("Can only build on floor");
		return false;
	}
	if (GridCell->StructureID != INDEX_NONE)
	{
		OutReason = TEXT("Something is already built there");
		return false;
	}

	const int32 CellIndex = Grid.ToIndex(Cell);
	if (CellIndex == Layout.EntranceCell || CellIndex == Layout.LairCell || CellIndex == Layout.RelicCell)
	{
		OutReason = TEXT("That cell is reserved");
		return false;
	}

	if ((Type == EDungeonStructureType::Wall || Type == EDungeonStructureType::ReinforcedWall) && IsCellOccupiedByUnit(Cell))
	{
		OutReason = TEXT("Units are in the way");
		return false;
	}
	return true;
}

bool FDungeonSimulation::IsCellOccupiedByUnit(const FIntPoint& Cell) const
{
	const FVector2f Center = Grid.CellCenter(Cell);
	const float HalfCell = Grid.GetCellSize() * 0.5f;
	bool bOccupied = false;
	Spatial.ForEachNear(Center, Grid.GetCellSize(), [&](int32 Slot)
	{
		if (bOccupied || !Units.IsSlotActive(Slot))
		{
			return;
		}
		const FUnitMovementData& Move = Units.Movement[Slot];
		const float DX = FMath::Max(FMath::Abs(Move.Position.X - Center.X) - HalfCell, 0.f);
		const float DY = FMath::Max(FMath::Abs(Move.Position.Y - Center.Y) - HalfCell, 0.f);
		if (DX * DX + DY * DY < Move.Radius * Move.Radius)
		{
			bOccupied = true;
		}
	});
	return bOccupied;
}

int32 FDungeonSimulation::GetExposedGold() const
{
	int32 Total = 0;
	for (const FDungeonStructure& Structure : Structures.Structures)
	{
		if (Structure.bActive && Structure.Type == EDungeonStructureType::Treasure)
		{
			Total += Structure.Value;
		}
	}
	return Total;
}

void FDungeonSimulation::DepositTreasure(FDungeonStructure& Chest)
{
	if (Chest.bFixed)
	{
		RejectCommand(TEXT("The old hoard cannot be changed"));
		return;
	}

	const int32 Amount = FMath::Min(Settings.TreasureDeposit, Settings.TreasureMaxPerChest - Chest.Value);
	if (Amount <= 0)
	{
		RejectCommand(TEXT("That chest is full"));
		return;
	}
	if (!TrySpend(0, Amount))
	{
		RejectCommand(TEXT("Not enough gold"));
		return;
	}
	Chest.Value += Amount;
}

void FDungeonSimulation::RemoveStructureAt(const FIntPoint& Cell)
{
	const int32 StructureID = Structures.FindAtCell(Grid, Cell);
	const FDungeonStructure* Structure = Structures.Find(StructureID);
	if (!Structure || Structure->Type == EDungeonStructureType::Relic)
	{
		return;
	}

	int32 GoldRefund = 0;
	if (Structure->Type == EDungeonStructureType::Treasure)
	{
		if (Structure->bFixed)
		{
			RejectCommand(TEXT("The old hoard cannot be moved"));
			return;
		}

		const FVector2f Center = Grid.CellCenter(Cell);
		bool bThreatened = false;
		Spatial.ForEachNear(Center, Settings.TreasureWithdrawSafeRadius, [&](int32 Slot)
		{
			if (Units.IsSlotActive(Slot) && Units.Brain[Slot].Faction == EDungeonFaction::Adventurer
				&& FVector2f::Distance(Units.Movement[Slot].Position, Center) <= Settings.TreasureWithdrawSafeRadius)
			{
				bThreatened = true;
			}
		});
		if (bThreatened)
		{
			RejectCommand(TEXT("Invaders are too close to move the treasure"));
			return;
		}
		GoldRefund = Structure->Value;
	}

	const int32 StoneRefund = GetStructureCostStone(Structure->Type) / 2;
	Structures.Destroy(Grid, StructureID);
	AddResources(StoneRefund, GoldRefund);
	PublishEvent(EDungeonEventType::StructureDestroyed, FUnitHandle(), FUnitHandle(), Cell, 0.f, 0);
}

void FDungeonSimulation::ToggleGates(const FIntPoint& Cell)
{
	const FDungeonStructure* First = Structures.Find(Structures.FindAtCell(Grid, Cell));
	if (!First || !First->IsGate())
	{
		RejectCommand(TEXT("No gate there"));
		return;
	}

	// A doorway wider than one cell moves as one gate.
	const bool bOpen = !First->bWantsOpen;
	TArray<FIntPoint> Pending;
	TSet<FIntPoint> Visited;
	Pending.Add(Cell);
	Visited.Add(Cell);
	while (Pending.Num() > 0)
	{
		const FIntPoint Current = Pending.Pop(EAllowShrinking::No);
		FDungeonStructure* Gate = Structures.Find(Structures.FindAtCell(Grid, Current));
		if (!Gate || !Gate->IsGate())
		{
			continue;
		}

		if (Gate->bWantsOpen != bOpen)
		{
			Gate->bWantsOpen = bOpen;
			Gate->ToggleTimer = Settings.GateToggleSeconds;
		}

		for (const FIntPoint& Offset : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			const FIntPoint Next = Current + Offset;
			if (!Visited.Contains(Next))
			{
				Visited.Add(Next);
				Pending.Add(Next);
			}
		}
	}
}

void FDungeonSimulation::UpdateGates()
{
	for (FDungeonStructure& Structure : Structures.Structures)
	{
		if (!Structure.bActive || !Structure.IsGate() || Structure.bOpen == Structure.bWantsOpen)
		{
			continue;
		}

		Structure.ToggleTimer -= StepSeconds;
		if (Structure.ToggleTimer > 0.f)
		{
			continue;
		}

		// A closing gate waits for the doorway to clear.
		if (!Structure.bWantsOpen && IsCellOccupiedByUnit(Structure.Cell))
		{
			continue;
		}
		Structures.SetGateOpen(Grid, Structure.ID, Structure.bWantsOpen);
	}
}

int32 FDungeonSimulation::PlaceStructure(EDungeonStructureType Type, const FIntPoint& Cell)
{
	const int32 Value = Type == EDungeonStructureType::Treasure ? Settings.TreasureValue : 0;
	const int32 ID = Structures.Create(Grid, Type, Cell, GetStructureHealth(Type), Value, DungeonConst::MonsterOwnerID);
	if (ID == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	Grid.SetOwner(Cell, DungeonConst::MonsterOwnerID);
	PublishEvent(EDungeonEventType::StructureBuilt, FUnitHandle(), FUnitHandle(), Cell, 0.f, static_cast<int32>(Type));
	return ID;
}

void FDungeonSimulation::DamageStructure(int32 StructureID, float Amount, const FUnitHandle& Source)
{
	FDungeonStructure* Structure = Structures.Find(StructureID);
	if (!Structure || Amount <= 0.f || Structure->Type == EDungeonStructureType::Trap || Structure->Type == EDungeonStructureType::Treasure)
	{
		return;
	}

	Structure->Health -= Amount;
	if (Structure->Type == EDungeonStructureType::Relic)
	{
		PublishEvent(EDungeonEventType::RelicDamaged, Source, FUnitHandle(), Structure->Cell, Structure->Health, 0);
	}

	if (Structure->Health > 0.f)
	{
		return;
	}

	const FIntPoint Cell = Structure->Cell;
	const EDungeonStructureType Type = Structure->Type;
	Structures.Destroy(Grid, StructureID);
	PublishEvent(EDungeonEventType::StructureDestroyed, Source, FUnitHandle(), Cell, 0.f, static_cast<int32>(Type));

	if (Type == EDungeonStructureType::Relic)
	{
		Layout.RelicStructureID = INDEX_NONE;
		GameState = EDungeonGameState::Lost;
		PublishEvent(EDungeonEventType::GameLost, FUnitHandle(), FUnitHandle(), Cell, 0.f, 0);
	}
}

// Economy

bool FDungeonSimulation::TrySpend(int32 Stone, int32 Gold)
{
	if (!CanAfford(Stone, Gold))
	{
		return false;
	}
	StoneAmount -= Stone;
	GoldAmount -= Gold;
	PublishEvent(EDungeonEventType::ResourcesChanged, FUnitHandle(), FUnitHandle(), FIntPoint::ZeroValue, 0.f, 0);
	return true;
}

void FDungeonSimulation::AddResources(int32 Stone, int32 Gold)
{
	StoneAmount += Stone;
	GoldAmount += Gold;
	PublishEvent(EDungeonEventType::ResourcesChanged, FUnitHandle(), FUnitHandle(), FIntPoint::ZeroValue, 0.f, 0);
}

FIntPoint FDungeonSimulation::FindNearestWalkableCell(const FIntPoint& Center, int32 MaxRadius) const
{
	if (Grid.IsWalkable(Center))
	{
		return Center;
	}

	for (int32 Radius = 1; Radius <= MaxRadius; ++Radius)
	{
		FIntPoint Best(-1, -1);
		int32 BestDistance = TNumericLimits<int32>::Max();
		for (int32 DY = -Radius; DY <= Radius; ++DY)
		{
			for (int32 DX = -Radius; DX <= Radius; ++DX)
			{
				if (FMath::Max(FMath::Abs(DX), FMath::Abs(DY)) != Radius)
				{
					continue;
				}

				const FIntPoint Candidate(Center.X + DX, Center.Y + DY);
				const int32 Distance = DX * DX + DY * DY;
				if (Grid.IsWalkable(Candidate) && Distance < BestDistance)
				{
					BestDistance = Distance;
					Best = Candidate;
				}
			}
		}
		if (Best.X >= 0)
		{
			return Best;
		}
	}
	return FIntPoint(-1, -1);
}
