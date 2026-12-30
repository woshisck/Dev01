#include "DungeonRTS/DungeonSimulation.h"

#include "Algo/Reverse.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

// AI units think at 5 Hz, one quarter of them per step. Fixed rather than derived from StepSeconds so the
// stagger stays correct if SimulationHz changes.
static const int32 DungeonAIStaggerPeriod = 4;
static const float DungeonUnlimitedLeash = 1.0e9f;

void FDungeonSimulation::UpdateAI()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(DungeonSimulation_AI);

	UpdateWaves();

	// Parties decide at 1 Hz, task assignment at 2 Hz. Counters come from the step index, so there is no extra timer state.
	const int32 StepsPerSecond = FMath::Max(1, FMath::RoundToInt(1.f / StepSeconds));
	if (Stats.StepCount % StepsPerSecond == 0)
	{
		UpdateParties();
	}
	const auto Types = RoomTypes();
	for (FDungeonRoom& Room : Layout.Rooms)
	{
		if (!Types.IsValidIndex(Room.Kind)) continue;
		const auto& Spec = Types[Room.Kind];
		if ((Spec.StonePerSecond || Spec.GoldPerSecond) && ++Room.IncomeTicks >= StepsPerSecond)
		{
			Room.IncomeTicks = 0;
			AddResources(Spec.StonePerSecond, Spec.GoldPerSecond);
		}
	}
	if (Stats.StepCount % FMath::Max(1, StepsPerSecond / 2) == 0)
	{
		AssignTasks();
	}
	UpdateTaskWork();

	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot) || (static_cast<uint64>(Slot) + Stats.StepCount) % DungeonAIStaggerPeriod != 0)
		{
			continue;
		}

		if (Units.Brain[Slot].Faction == EDungeonFaction::Monster)
		{
			UpdateMonsterAI(Slot);
		}
		else
		{
			UpdateAdventurerAI(Slot);
		}
	}
}

// Orders

void FDungeonSimulation::SetOrder(int32 Slot, EUnitOrderType Type, int32 Cell, int32 CellB, const FUnitHandle& Target, EOrderSource Source, FVector2f Offset)
{
	FUnitBrainData& Brain = Units.Brain[Slot];

	// Anything but the task manager overriding a worker frees its task for someone else.
	if (Brain.TaskID != INDEX_NONE && Source != EOrderSource::TaskManager)
	{
		ReleaseTaskAssignment(Brain.TaskID);
		Brain.TaskID = INDEX_NONE;
	}

	StopMoving(Slot);
	Brain.Action = EUnitAction::Idle;
	Brain.CombatTarget = FUnitHandle();
	Brain.TargetStructure = INDEX_NONE;
	Brain.WorkProgress = 0.f;
	Brain.PathFailures = 0;
	Brain.CommitTimer = 0.f;

	Brain.OrderType = Type;
	Brain.OrderSource = Source;
	Brain.OrderCell = Cell;
	Brain.OrderCellB = CellB;
	Brain.OrderTarget = Target;
	Brain.OrderOffset = Offset;

	// Start player movement before the staggered AI pass, including queued waypoints.
	if (Source == EOrderSource::Player && (Type == EUnitOrderType::Move || Type == EUnitOrderType::AttackMove))
	{
		Brain.RetryTimer = 0.f;
		BeginMoveTo(Slot, Cell, false, false);
	}

	if (Type == EUnitOrderType::Guard || Type == EUnitOrderType::HoldPosition)
	{
		Brain.HomePos = Units.Movement[Slot].Position;
	}
}

void FDungeonSimulation::IssueOrder(int32 Slot, EUnitOrderType Type, int32 Cell, int32 CellB, const FUnitHandle& Target, bool bQueue, FVector2f Offset)
{
	const FUnitBrainData& Brain = Units.Brain[Slot];
	const bool bBusyWithPlayerOrder = Brain.OrderSource == EOrderSource::Player
		&& Brain.OrderType != EUnitOrderType::None
		&& Brain.OrderType != EUnitOrderType::Guard
		&& Brain.OrderType != EUnitOrderType::HoldPosition;

	if (bQueue && bBusyWithPlayerOrder)
	{
		FQueuedOrder Queued;
		Queued.Type = Type;
		Queued.Cell = Cell;
		Queued.CellB = CellB;
		Queued.Target = Target;
		Queued.Offset = Offset;
		QueuedOrders.FindOrAdd(Slot).Add(Queued);
		return;
	}

	QueuedOrders.Remove(Slot);
	SetOrder(Slot, Type, Cell, CellB, Target, EOrderSource::Player, Offset);
}

void FDungeonSimulation::CompleteOrder(int32 Slot)
{
	if (TArray<FQueuedOrder>* Queue = QueuedOrders.Find(Slot))
	{
		if (Queue->Num() > 0)
		{
			const FQueuedOrder Next = (*Queue)[0];
			Queue->RemoveAt(0);
			if (Queue->Num() == 0)
			{
				QueuedOrders.Remove(Slot);
			}
			SetOrder(Slot, Next.Type, Next.Cell, Next.CellB, Next.Target, EOrderSource::Player, Next.Offset);
			return;
		}
		QueuedOrders.Remove(Slot);
	}

	SetOrder(Slot, EUnitOrderType::Guard, INDEX_NONE, INDEX_NONE, FUnitHandle(), EOrderSource::Autonomous);
}

void FDungeonSimulation::BeginMoveTo(int32 Slot, int32 Cell, bool bGoalIsTarget, bool bFlow)
{
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitBrainData& Brain = Units.Brain[Slot];

	if (Move.PathID != INDEX_NONE)
	{
		Navigation.FreePath(Move.PathID);
		Move.PathID = INDEX_NONE;
	}

	Move.PathStep = 0;
	Brain.NavGoalCell = Cell;
	Brain.bGoalIsTarget = bGoalIsTarget;
	Brain.bUseFlowField = bFlow;
	Brain.Action = EUnitAction::Moving;
	Brain.NavState = EUnitNavState::None;

	if (bFlow)
	{
		Brain.NavState = EUnitNavState::Following;
	}
	else
	{
		RequestPathForUnit(Slot);
	}
}

bool FDungeonSimulation::TryEngage(int32 Slot, float Leash, const FVector2f& Anchor)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	const FUnitMovementData& Move = Units.Movement[Slot];
	const FUnitCombatData& Combat = Units.Combat[Slot];

	// Leash <= 0 means hold position: only targets already in attack range count.
	const bool bHold = Leash <= 0.f;
	const float AcquireRange = bHold ? Combat.AttackRange + Move.Radius * 2.f + 20.f : Combat.SightRange;

	if (Units.IsValid(Brain.CombatTarget) && !Units.Brain[Brain.CombatTarget.Index].bDying)
	{
		const FUnitMovementData& TargetMove = Units.Movement[Brain.CombatTarget.Index];
		const float Gap = GapBetween(Slot, Brain.CombatTarget.Index);
		const bool bWithinLeash = bHold
			? Gap <= Combat.AttackRange * 1.1f
			: (Leash >= DungeonUnlimitedLeash || FVector2f::Distance(TargetMove.Position, Anchor) <= Leash)
				&& FVector2f::Distance(Move.Position, TargetMove.Position) <= Combat.SightRange * 1.4f;
		if (bWithinLeash)
		{
			Brain.Action = EUnitAction::Attacking;
			return true;
		}
	}

	Brain.CombatTarget = FUnitHandle();
	const FUnitHandle Candidate = FindNearestEnemy(Slot, AcquireRange, true);
	if (Units.IsValid(Candidate))
	{
		const FVector2f& CandidatePosition = Units.Movement[Candidate.Index].Position;
		const bool bAllowed = bHold || Leash >= DungeonUnlimitedLeash || FVector2f::Distance(CandidatePosition, Anchor) <= Leash;
		if (bAllowed)
		{
			if (Brain.Action != EUnitAction::Attacking)
			{
				StopMoving(Slot);
			}
			Brain.CombatTarget = Candidate;
			Brain.Action = EUnitAction::Attacking;
			return true;
		}
	}

	if (Brain.Action == EUnitAction::Attacking && Brain.TargetStructure == INDEX_NONE)
	{
		Brain.Action = EUnitAction::Idle;
	}
	return false;
}

// Monsters

void FDungeonSimulation::UpdateMonsterAI(int32 Slot)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitCombatData& Combat = Units.Combat[Slot];

	if (Brain.bDying)
	{
		return;
	}

	Brain.CommitTimer = FMath::Max(0.f, Brain.CommitTimer - StepSeconds * DungeonAIStaggerPeriod);

	if (Brain.Role == EDungeonUnitRole::Worker)
	{
		UpdateWorkerAI(Slot);
		return;
	}

	const float CellSize = Grid.GetCellSize();
	const float HealthFraction = Combat.CurrentHealth / FMath::Max(1.f, Combat.MaxHealth);

	// Resting at the lair heals wounded monsters that are not fighting.
	if (Layout.LairCell != INDEX_NONE && HealthFraction < 1.f && Brain.Action != EUnitAction::Attacking)
	{
		const FVector2f LairPosition = Grid.CellCenter(Grid.ToPoint(Layout.LairCell));
		if (FVector2f::Distance(Move.Position, LairPosition) <= CellSize * 3.f)
		{
			Combat.CurrentHealth = FMath::Min(Combat.MaxHealth, Combat.CurrentHealth + Combat.MaxHealth * 0.015f);
		}
	}

	// Utility: wounded, timid monsters leave a losing fight when nothing explicit tells them to stay.
	if (Brain.OrderSource == EOrderSource::Autonomous && Layout.LairCell != INDEX_NONE && Brain.CommitTimer <= 0.f
		&& Brain.OrderType != EUnitOrderType::Retreat && HealthFraction < 0.45f)
	{
		const float Threat = Units.IsValid(FindNearestEnemy(Slot, Combat.SightRange, false)) ? 1.f : 0.f;
		const float RetreatScore = (1.f - HealthFraction) * (1.f - Brain.Courage) * 2.f * (Threat > 0.f ? 1.f : 0.2f);
		const float AttackScore = Threat * Brain.Aggression * 1.5f;
		if (RetreatScore > AttackScore)
		{
			SetOrder(Slot, EUnitOrderType::Retreat, Layout.LairCell, INDEX_NONE, FUnitHandle(), EOrderSource::Autonomous);
			Brain.CommitTimer = 4.f;
			return;
		}
	}

	const FVector2f HomePosition = Brain.HomePos;
	const float NearDistance = CellSize * 0.9f;

	switch (Brain.OrderType)
	{
	case EUnitOrderType::Move:
	case EUnitOrderType::Retreat:
	{
		if (Brain.Action == EUnitAction::Moving)
		{
			return;
		}

		const FVector2f Goal = Grid.CellCenter(Grid.ToPoint(Brain.OrderCell)) + Brain.OrderOffset;
		if (FVector2f::Distance(Move.Position, Goal) <= NearDistance || Brain.PathFailures >= 2)
		{
			CompleteOrder(Slot);
			return;
		}
		if (Brain.RetryTimer <= 0.f)
		{
			BeginMoveTo(Slot, Brain.OrderCell, false, false);
		}
		return;
	}

	case EUnitOrderType::AttackMove:
	case EUnitOrderType::Patrol:
	{
		if (TryEngage(Slot, DungeonUnlimitedLeash, Move.Position))
		{
			return;
		}
		if (Brain.Action == EUnitAction::Moving)
		{
			return;
		}

		const FVector2f Goal = Grid.CellCenter(Grid.ToPoint(Brain.OrderCell)) + Brain.OrderOffset;
		if (FVector2f::Distance(Move.Position, Goal) <= NearDistance || Brain.PathFailures >= 2)
		{
			if (Brain.OrderType == EUnitOrderType::Patrol && Brain.OrderCellB != INDEX_NONE)
			{
				Swap(Brain.OrderCell, Brain.OrderCellB);
				Brain.PathFailures = 0;
				return;
			}
			CompleteOrder(Slot);
			return;
		}
		if (Brain.RetryTimer <= 0.f)
		{
			BeginMoveTo(Slot, Brain.OrderCell, false, false);
		}
		return;
	}

	case EUnitOrderType::HoldPosition:
	{
		TryEngage(Slot, 0.f, Move.Position);
		return;
	}

	case EUnitOrderType::AttackTarget:
	{
		if (!Units.IsValid(Brain.OrderTarget) || Units.Brain[Brain.OrderTarget.Index].bDying)
		{
			CompleteOrder(Slot);
			return;
		}
		Brain.CombatTarget = Brain.OrderTarget;
		if (Brain.Action != EUnitAction::Attacking)
		{
			StopMoving(Slot);
			Brain.Action = EUnitAction::Attacking;
		}
		return;
	}

	case EUnitOrderType::None:
	case EUnitOrderType::Guard:
	default:
	{
		if (TryEngage(Slot, Combat.SightRange * 1.5f, HomePosition))
		{
			return;
		}
		if (Brain.Action == EUnitAction::Moving)
		{
			return;
		}

		if (FVector2f::Distance(Move.Position, HomePosition) > CellSize * 1.5f && Brain.RetryTimer <= 0.f)
		{
			const FIntPoint HomeCell = Grid.PosToCell(HomePosition);
			if (Grid.IsInBounds(HomeCell))
			{
				BeginMoveTo(Slot, Grid.ToIndex(HomeCell), false, false);
			}
		}
		return;
	}
	}
}

// Workers and the task manager

void FDungeonSimulation::UpdateWorkerAI(int32 Slot)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	FUnitMovementData& Move = Units.Movement[Slot];

	const bool bPlayerControlled = Brain.OrderSource == EOrderSource::Player || Brain.OrderSource == EOrderSource::Forced;

	// Workers do not fight. They run to the lair when invaders get close, unless the player says otherwise.
	if (!bPlayerControlled && Layout.LairCell != INDEX_NONE && Brain.OrderType != EUnitOrderType::Retreat && Brain.CommitTimer <= 0.f
		&& Units.IsValid(FindNearestEnemy(Slot, 600.f, false)))
	{
		SetOrder(Slot, EUnitOrderType::Retreat, Layout.LairCell, INDEX_NONE, FUnitHandle(), EOrderSource::Autonomous);
		Brain.CommitTimer = 3.f;
		return;
	}

	switch (Brain.OrderType)
	{
	case EUnitOrderType::Work:
	{
		if (Brain.TaskID == INDEX_NONE || !Tasks.IsValidIndex(Brain.TaskID) || !Tasks[Brain.TaskID].bActive || Tasks[Brain.TaskID].AssignedUnit != Units.MakeHandle(Slot))
		{
			Brain.TaskID = INDEX_NONE;
			CompleteOrder(Slot);
			return;
		}

		if (Brain.Action == EUnitAction::Working || Brain.Action == EUnitAction::Moving)
		{
			return;
		}

		const FDungeonTask& Task = Tasks[Brain.TaskID];
		if (Move.CurrentCell == Task.WorkCell)
		{
			StopMoving(Slot);
			Brain.Action = EUnitAction::Working;
			return;
		}

		if (Brain.PathFailures >= 2)
		{
			// The work cell cannot be reached. Give the task back and stay away from it for a while.
			ReleaseTaskAssignment(Brain.TaskID);
			Brain.TaskID = INDEX_NONE;
			Brain.RetryTimer = 6.f;
			CompleteOrder(Slot);
			return;
		}
		if (Brain.RetryTimer <= 0.f)
		{
			BeginMoveTo(Slot, Task.WorkCell, false, false);
		}
		return;
	}

	case EUnitOrderType::Move:
	case EUnitOrderType::Retreat:
	{
		if (Brain.Action == EUnitAction::Moving)
		{
			return;
		}

		const FVector2f Goal = Grid.CellCenter(Grid.ToPoint(Brain.OrderCell)) + Brain.OrderOffset;
		if (FVector2f::Distance(Move.Position, Goal) <= Grid.GetCellSize() * 0.9f || Brain.PathFailures >= 2)
		{
			CompleteOrder(Slot);
			return;
		}
		if (Brain.RetryTimer <= 0.f)
		{
			BeginMoveTo(Slot, Brain.OrderCell, false, false);
		}
		return;
	}

	default:
		return;
	}
}

int32 FDungeonSimulation::CreateTask(EDungeonTaskType Type, int32 TargetCell, EDungeonStructureType Structure, int32 ReservedStone, float Work)
{
	int32 TaskID = INDEX_NONE;
	for (int32 Index = 0; Index < Tasks.Num(); ++Index)
	{
		if (!Tasks[Index].bActive)
		{
			TaskID = Index;
			break;
		}
	}
	if (TaskID == INDEX_NONE)
	{
		TaskID = Tasks.AddDefaulted();
	}

	FDungeonTask& Task = Tasks[TaskID];
	Task = FDungeonTask();
	Task.TaskID = TaskID;
	Task.TargetCell = TargetCell;
	Task.TaskType = Type;
	Task.Structure = Structure;
	Task.ReservedStone = ReservedStone;
	Task.RemainingWork = Work;
	Task.bActive = true;
	return TaskID;
}

void FDungeonSimulation::ReleaseTaskAssignment(int32 TaskID)
{
	if (!Tasks.IsValidIndex(TaskID) || !Tasks[TaskID].bActive)
	{
		return;
	}

	FDungeonTask& Task = Tasks[TaskID];
	if (Task.WorkCell != INDEX_NONE)
	{
		Grid.SetMetaFlag(Grid.ToPoint(Task.WorkCell), EDungeonCellFlags::Reserved, false);
		Task.WorkCell = INDEX_NONE;
	}

	if (Units.IsValid(Task.AssignedUnit) && Units.Brain[Task.AssignedUnit.Index].TaskID == TaskID)
	{
		Units.Brain[Task.AssignedUnit.Index].TaskID = INDEX_NONE;
	}
	Task.AssignedUnit = FUnitHandle();
}

void FDungeonSimulation::CancelTask(int32 TaskID, bool bRefund)
{
	if (!Tasks.IsValidIndex(TaskID) || !Tasks[TaskID].bActive)
	{
		return;
	}

	ReleaseTaskAssignment(TaskID);
	FDungeonTask& Task = Tasks[TaskID];
	if (bRefund && (Task.ReservedStone > 0 || Task.ReservedGold > 0))
	{
		AddResources(Task.ReservedStone, Task.ReservedGold);
	}
	Grid.SetMetaFlag(Grid.ToPoint(Task.TargetCell), EDungeonCellFlags::Claimed, false);
	Task.bActive = false;
}

void FDungeonSimulation::CompleteTask(int32 TaskID)
{
	FDungeonTask& Task = Tasks[TaskID];
	const FIntPoint Cell = Grid.ToPoint(Task.TargetCell);

	ReleaseTaskAssignment(TaskID);
	Grid.SetMetaFlag(Cell, EDungeonCellFlags::Claimed, false);

	if (Task.TaskType == EDungeonTaskType::MineWall)
	{
		if (Grid.SetTerrain(Cell, EDungeonTerrainType::DirtFloor, 0))
		{
			AddResources(Settings.StonePerMinedRock, 0);
		}
	}
	else if (Task.TaskType == EDungeonTaskType::Build)
	{
		FDungeonStructure* Built = Structures.Find(PlaceStructure(Task.Structure, Cell));
		if (!Built)
		{
			AddResources(Task.ReservedStone, Task.ReservedGold);
		}
		else if (Built->Type == EDungeonStructureType::Treasure)
		{
			Built->Value = Task.ReservedGold;
		}
	}
	Task.bActive = false;
}

void FDungeonSimulation::AssignTasks()
{
	for (int32 TaskID = 0; TaskID < Tasks.Num(); ++TaskID)
	{
		FDungeonTask& Task = Tasks[TaskID];
		if (!Task.bActive || Units.IsValid(Task.AssignedUnit))
		{
			continue;
		}

		const FIntPoint TargetCell = Grid.ToPoint(Task.TargetCell);
		const FVector2f TargetPosition = Grid.CellCenter(TargetCell);

		int32 BestWorker = INDEX_NONE;
		float BestDistance = TNumericLimits<float>::Max();
		for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
		{
			if (!Units.IsSlotActive(Slot))
			{
				continue;
			}

			const FUnitBrainData& Brain = Units.Brain[Slot];
			const bool bAvailable = Brain.Faction == EDungeonFaction::Monster && Brain.Role == EDungeonUnitRole::Worker
				&& Brain.TaskID == INDEX_NONE && !Brain.bDying && Brain.RetryTimer <= 0.f
				&& Brain.OrderSource != EOrderSource::Player && Brain.OrderSource != EOrderSource::Forced
				&& Brain.OrderType != EUnitOrderType::Retreat;
			if (!bAvailable)
			{
				continue;
			}

			const float Distance = FVector2f::DistSquared(Units.Movement[Slot].Position, TargetPosition);
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				BestWorker = Slot;
			}
		}
		if (BestWorker == INDEX_NONE)
		{
			// Workers are scarce. Later tasks would find none either.
			return;
		}

		// Work position: a free walkable neighbour of the target cell, nearest to the worker.
		static const int32 OffsetX[4] = { 1, -1, 0, 0 };
		static const int32 OffsetY[4] = { 0, 0, 1, -1 };
		int32 BestWorkCell = INDEX_NONE;
		float BestWorkDistance = TNumericLimits<float>::Max();
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const FIntPoint Candidate(TargetCell.X + OffsetX[Dir], TargetCell.Y + OffsetY[Dir]);
			if (!Grid.IsWalkable(Candidate) || Grid.GetCell(Grid.ToIndex(Candidate)).HasFlag(EDungeonCellFlags::Reserved))
			{
				continue;
			}

			const float Distance = FVector2f::DistSquared(Units.Movement[BestWorker].Position, Grid.CellCenter(Candidate));
			if (Distance < BestWorkDistance)
			{
				BestWorkDistance = Distance;
				BestWorkCell = Grid.ToIndex(Candidate);
			}
		}
		if (BestWorkCell == INDEX_NONE)
		{
			continue;
		}

		Grid.SetMetaFlag(Grid.ToPoint(BestWorkCell), EDungeonCellFlags::Reserved, true);
		Task.WorkCell = BestWorkCell;
		Task.AssignedUnit = Units.MakeHandle(BestWorker);

		SetOrder(BestWorker, EUnitOrderType::Work, BestWorkCell, INDEX_NONE, FUnitHandle(), EOrderSource::TaskManager);
		Units.Brain[BestWorker].TaskID = TaskID;
	}
}

void FDungeonSimulation::UpdateTaskWork()
{
	for (int32 TaskID = 0; TaskID < Tasks.Num(); ++TaskID)
	{
		FDungeonTask& Task = Tasks[TaskID];
		if (!Task.bActive || !Units.IsValid(Task.AssignedUnit))
		{
			continue;
		}

		const int32 Slot = Task.AssignedUnit.Index;
		if (Units.Brain[Slot].Action != EUnitAction::Working)
		{
			continue;
		}

		const FDungeonUnitDefData* Def = GetDefinition(Units.Brain[Slot].DefIndex);
		Task.RemainingWork -= (Def ? Def->WorkRate : 0.f) * StepSeconds;
		if (Task.RemainingWork > 0.f)
		{
			continue;
		}

		// A wall cannot appear under a unit; wait until the cell is clear.
		if (Task.TaskType == EDungeonTaskType::Build)
		{
			FString Reason;
			if (!CanPlaceStructure(Task.Structure, Grid.ToPoint(Task.TargetCell), Reason))
			{
				Task.RemainingWork = 0.f;
				continue;
			}
		}

		CompleteTask(TaskID);
	}
}

// Adventurers

int32 FDungeonSimulation::CreateParty()
{
	int32 PartyID = INDEX_NONE;
	for (int32 Index = 0; Index < Parties.Num(); ++Index)
	{
		if (!Parties[Index].bActive)
		{
			PartyID = Index;
			break;
		}
	}
	if (PartyID == INDEX_NONE)
	{
		PartyID = Parties.AddDefaulted();
	}

	FAdventurerParty& Party = Parties[PartyID];
	Party = FAdventurerParty();
	Party.ID = PartyID;
	Party.bActive = true;
	Party.Objective = EPartyObjective::Relic;
	Party.TargetCell = Layout.RelicCell;
	return PartyID;
}

void FDungeonSimulation::UpdateParties()
{
	for (FAdventurerParty& Party : Parties)
	{
		if (!Party.bActive)
		{
			continue;
		}

		Party.Members.RemoveAll([this](const FUnitHandle& Handle)
		{
			return !Units.IsValid(Handle) || Units.Brain[Handle.Index].bDying;
		});
		if (Party.Members.Num() == 0)
		{
			Party.bActive = false;
			continue;
		}
		if (Party.Objective == EPartyObjective::Retreat)
		{
			continue;
		}

		float CourageSum = 0.f;
		float GreedSum = 0.f;
		FVector2f Center = FVector2f::ZeroVector;
		for (const FUnitHandle& Member : Party.Members)
		{
			CourageSum += Units.Brain[Member.Index].Courage;
			GreedSum += Units.Brain[Member.Index].Greed;
			Center += Units.Movement[Member.Index].Position;
		}
		const float Count = static_cast<float>(Party.Members.Num());
		const float AverageCourage = CourageSum / Count;
		const float AverageGreed = GreedSum / Count;
		Center /= Count;

		// A party that has lost too many members breaks off. Brave parties hold on longer.
		const float Strength = Count / static_cast<float>(FMath::Max(1, Party.InitialSize));
		const float RetreatBelow = 0.5f * (1.f - AverageCourage) + 0.1f;
		if (Party.Members.Num() < Party.InitialSize && Strength < RetreatBelow)
		{
			Party.Objective = EPartyObjective::Retreat;
			Party.TargetCell = Layout.EntranceCell;
			continue;
		}

		// Treasure utility = value * greed - travel cost. The relic is the baseline objective.
		const float RelicUtility = 0.9f;
		float BestUtility = RelicUtility;
		int32 BestTreasureCell = INDEX_NONE;
		for (const FDungeonStructure& Structure : Structures.Structures)
		{
			if (!Structure.bActive || Structure.Type != EDungeonStructureType::Treasure || Structure.Value <= 0)
			{
				continue;
			}

			const float TravelSeconds = FVector2f::Distance(Center, Grid.CellCenter(Structure.Cell)) / 300.f;
			const float Utility = (static_cast<float>(Structure.Value) / 100.f) * AverageGreed * 2.5f - TravelSeconds * 0.04f;
			if (Utility > BestUtility)
			{
				BestUtility = Utility;
				BestTreasureCell = Grid.ToIndex(Structure.Cell);
			}
		}

		if (BestTreasureCell != INDEX_NONE)
		{
			Party.Objective = EPartyObjective::Treasure;
			Party.TargetCell = BestTreasureCell;
		}
		else
		{
			Party.Objective = EPartyObjective::Relic;
			Party.TargetCell = Layout.RelicCell;
		}
	}
}

void FDungeonSimulation::TryLoot(int32 Slot)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	const FVector2f& Position = Units.Movement[Slot].Position;
	const float Reach = Grid.GetCellSize() * 1.2f;
	const bool bHero = Brain.Role == EDungeonUnitRole::Hero;
	if (Brain.CarriedGold > 0)
	{
		return;
	}

	for (FDungeonStructure& Structure : Structures.Structures)
	{
		if (!Structure.bActive || Structure.Type != EDungeonStructureType::Treasure || Structure.Value <= 0)
		{
			continue;
		}
		if (FVector2f::Distance(Position, Grid.CellCenter(Structure.Cell)) > Reach)
		{
			continue;
		}

		const int32 Taken = FMath::Min(Structure.Value, bHero ? Settings.LooterCarry : 60);
		Structure.Value -= Taken;
		Brain.CarriedGold += Taken;
		PublishEvent(EDungeonEventType::LootStolen, Units.MakeHandle(Slot), FUnitHandle(), Structure.Cell, static_cast<float>(Taken), Structure.Value);

		if (Structure.Value <= 0)
		{
			Structures.Destroy(Grid, Structure.ID);
		}
		return;
	}

	// With no chest in reach the hero raids the stockpile kept at the throne.
	if (bHero && GoldAmount > 0 && Layout.RelicCell != INDEX_NONE
		&& FVector2f::Distance(Position, Grid.CellCenter(Grid.ToPoint(Layout.RelicCell))) <= Reach)
	{
		const int32 Taken = FMath::Min(GoldAmount, Settings.LooterCarry);
		TrySpend(0, Taken);
		Brain.CarriedGold += Taken;
		PublishEvent(EDungeonEventType::LootStolen, Units.MakeHandle(Slot), FUnitHandle(), Grid.ToPoint(Layout.RelicCell), static_cast<float>(Taken), 0);
	}
}

void FDungeonSimulation::HandleEscape(int32 Slot)
{
	const FUnitHandle Handle = Units.MakeHandle(Slot);
	const FIntPoint Cell = Grid.ToPoint(FMath::Max(0, Units.Movement[Slot].CurrentCell));
	PublishEvent(EDungeonEventType::UnitEscaped, Handle, FUnitHandle(), Cell, static_cast<float>(Units.Brain[Slot].CarriedGold), 0);
	if (bLooterRaid)
	{
		LootEscaped += Units.Brain[Slot].CarriedGold;
		if (LootEscaped >= Settings.LooterGoldToLose && GameState != EDungeonGameState::Lost)
		{
			GameState = EDungeonGameState::Lost;
			PublishEvent(EDungeonEventType::GameLost, FUnitHandle(), FUnitHandle(), Cell, static_cast<float>(LootEscaped), WavesCleared);
		}
	}
	ReleaseUnitResources(Slot);
	Units.Release(Handle);
}

void FDungeonSimulation::UpdateAdventurerAI(int32 Slot)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitCombatData& Combat = Units.Combat[Slot];

	if (Brain.bDying || Combat.CurrentHealth <= 0.f)
	{
		return;
	}

	if (Brain.Role == EDungeonUnitRole::Thief && !Brain.bUsedSecondWind && Combat.CurrentHealth < Combat.MaxHealth * 0.6f)
	{
		static const FName LooterID(TEXT("Looter"));
		const FDungeonUnitDefData* Def = GetDefinition(Brain.DefIndex);
		if (Def && Def->ID == LooterID)
		{
			Brain.bUsedSecondWind = true;
			const float Heal = Combat.MaxHealth * 0.3f;
			Combat.CurrentHealth += Heal;
			PublishEvent(EDungeonEventType::SecondWindCast, Units.MakeHandle(Slot), FUnitHandle(), Grid.ToPoint(Move.CurrentCell), Heal, 0);
		}
	}

	const FAdventurerParty* Party = Parties.IsValidIndex(Brain.PartyID) && Parties[Brain.PartyID].bActive ? &Parties[Brain.PartyID] : nullptr;
	const float CellSize = Grid.GetCellSize();

	// Carrying loot or a broken party: head for the entrance. Reaching it removes the unit and the loot is gone.
	const bool bRetreating = (Party && Party->Objective == EPartyObjective::Retreat) || Brain.CarriedGold > 0;
	if (bRetreating && Layout.EntranceCell != INDEX_NONE)
	{
		const FVector2f Entrance = Grid.CellCenter(Grid.ToPoint(Layout.EntranceCell));
		if (FVector2f::Distance(Move.Position, Entrance) <= CellSize * 1.2f)
		{
			HandleEscape(Slot);
			return;
		}

		if (Brain.Action == EUnitAction::BreakingWall)
		{
			return;
		}
		if (Brain.Action != EUnitAction::Moving || Brain.NavGoalCell != Layout.EntranceCell)
		{
			if (Brain.RetryTimer <= 0.f)
			{
				SetOrder(Slot, EUnitOrderType::Retreat, Layout.EntranceCell, INDEX_NONE, FUnitHandle(), EOrderSource::PartyLeader);
				BeginMoveTo(Slot, Layout.EntranceCell, false, true);
			}
		}
		return;
	}

	if (Brain.Action == EUnitAction::BreakingWall)
	{
		return;
	}

	const bool bHero = Brain.Role == EDungeonUnitRole::Hero;
	if (bHero || Brain.Role == EDungeonUnitRole::Thief || (Party && Party->Objective == EPartyObjective::Treasure))
	{
		TryLoot(Slot);
		if (Brain.CarriedGold > 0)
		{
			return;
		}
	}

	if (TryEngage(Slot, DungeonUnlimitedLeash, Move.Position))
	{
		return;
	}

	// Objective: thieves chase treasure on their own, everyone else follows the party.
	int32 GoalCell = Layout.RelicCell;
	bool bGoalIsTarget = true;
	if (Party && Party->Objective == EPartyObjective::Treasure)
	{
		GoalCell = Party->TargetCell;
		bGoalIsTarget = false;
	}
	if (bHero)
	{
		GoalCell = Layout.RelicCell;
		bGoalIsTarget = true;
	}
	if (bHero || Brain.Role == EDungeonUnitRole::Thief)
	{
		int32 NearestTreasure = INDEX_NONE;
		float NearestDistance = TNumericLimits<float>::Max();
		for (const FDungeonStructure& Structure : Structures.Structures)
		{
			if (!Structure.bActive || Structure.Type != EDungeonStructureType::Treasure || Structure.Value <= 0)
			{
				continue;
			}
			const float Distance = FVector2f::DistSquared(Move.Position, Grid.CellCenter(Structure.Cell));
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				NearestTreasure = Grid.ToIndex(Structure.Cell);
			}
		}
		if (NearestTreasure != INDEX_NONE)
		{
			GoalCell = NearestTreasure;
			bGoalIsTarget = false;
		}
	}
	if (GoalCell == INDEX_NONE)
	{
		return;
	}

	if (Brain.Action == EUnitAction::Attacking && Brain.TargetStructure != INDEX_NONE)
	{
		return;
	}
	if (Brain.Action == EUnitAction::Moving && Brain.NavGoalCell == GoalCell)
	{
		return;
	}
	if (Brain.RetryTimer > 0.f)
	{
		return;
	}

	// Already at the relic: start hitting it. Otherwise follow the shared flow field toward the goal.
	// The hero only smashes the relic once there is no gold left to take.
	if (bGoalIsTarget && Layout.RelicStructureID != INDEX_NONE && !(bHero && GoldAmount > 0)
		&& GapToCell(Move.Position, Move.Radius, Grid.ToPoint(GoalCell)) <= Combat.AttackRange + 30.f)
	{
		StopMoving(Slot);
		Brain.TargetStructure = Layout.RelicStructureID;
		Brain.Action = EUnitAction::Attacking;
		return;
	}

	if (Brain.Action == EUnitAction::Moving)
	{
		StopMoving(Slot);
	}
	BeginMoveTo(Slot, GoalCell, bGoalIsTarget, true);
}

// Wave director

void FDungeonSimulation::SpawnWaveUnit(int32 DefIndex, int32 PartyID)
{
	if (Layout.EntranceCell == INDEX_NONE)
	{
		return;
	}

	const FVector2f Entrance = Grid.CellCenter(Grid.ToPoint(Layout.EntranceCell));
	const FVector2f Offset(Random.FRandRange(-50.f, 50.f), Random.FRandRange(-50.f, 50.f));
	const FUnitHandle Handle = SpawnUnit(DefIndex, Entrance + Offset, false);
	if (!Units.IsValid(Handle) || !Parties.IsValidIndex(PartyID))
	{
		return;
	}

	if (bLooterRaid)
	{
		// Each raid brings a tougher hero.
		FUnitCombatData& Combat = Units.Combat[Handle.Index];
		const float Scale = 1.f + 0.25f * static_cast<float>(FMath::Max(0, WaveNumber - 1));
		Combat.MaxHealth *= Scale;
		Combat.CurrentHealth = Combat.MaxHealth;
		Combat.AttackDamage *= Scale;
	}
	Units.Brain[Handle.Index].PartyID = PartyID;
	Parties[PartyID].Members.Add(Handle);
	++Parties[PartyID].InitialSize;
}

void FDungeonSimulation::StartWave()
{
	++WaveNumber;
	GameState = EDungeonGameState::Running;

	const int32 Total = Settings.WaveBaseSize + Settings.WaveSizeGrowth * (WaveNumber - 1);
	const int32 Thieves = WaveNumber >= 2 ? 1 + (WaveNumber - 2) / 3 : 0;
	const int32 Sappers = WaveNumber >= 3 ? 1 + (WaveNumber - 3) / 3 : 0;
	const int32 Archers = FMath::Max(0, (Total - Thieves - Sappers) / 3);
	const int32 Knights = FMath::Max(1, Total - Thieves - Sappers - Archers);

	const int32 KnightDef = FindDefinitionIndex(TEXT("Knight"));
	const int32 ArcherDef = FindDefinitionIndex(TEXT("HumanArcher"));
	const int32 SapperDef = FindDefinitionIndex(TEXT("Sapper"));
	const int32 ThiefDef = FindDefinitionIndex(TEXT("Thief"));
	const int32 LooterDef = FindDefinitionIndex(TEXT("Looter"));

	WaveSpawnQueue.Reset();
	for (int32 Index = 0; Index < Knights && KnightDef != INDEX_NONE; ++Index)
	{
		WaveSpawnQueue.Add(KnightDef);
	}
	for (int32 Index = 0; Index < Sappers && SapperDef != INDEX_NONE; ++Index)
	{
		WaveSpawnQueue.Add(SapperDef);
	}
	for (int32 Index = 0; Index < Archers && ArcherDef != INDEX_NONE; ++Index)
	{
		WaveSpawnQueue.Add(ArcherDef);
	}
	const bool bSpawnLooter = Thieves > 0 && LooterDef != INDEX_NONE;
	if (bSpawnLooter)
	{
		WaveSpawnQueue.Add(LooterDef);
	}
	for (int32 Index = bSpawnLooter ? 1 : 0; Index < Thieves && ThiefDef != INDEX_NONE; ++Index)
	{
		WaveSpawnQueue.Add(ThiefDef);
	}

	const int32 HeroDef = FindDefinitionIndex(TEXT("HeroLooter"));
	if (bLooterRaid && HeroDef != INDEX_NONE)
	{
		WaveSpawnQueue.Reset();
		WaveSpawnQueue.Add(HeroDef);
	}

	// Newest spawns come off the back, so reverse to spawn knights first.
	Algo::Reverse(WaveSpawnQueue);

	WavePartyID = CreateParty();
	bWaveActive = true;
	bWaveSpawningDone = WaveSpawnQueue.Num() == 0;
	WaveSpawnTimer = 0.f;

	PublishEvent(EDungeonEventType::WaveStarted, FUnitHandle(), FUnitHandle(), FIntPoint::ZeroValue, static_cast<float>(WaveSpawnQueue.Num()), WaveNumber);
}

void FDungeonSimulation::UpdateWaves()
{
	if (GameState == EDungeonGameState::Won || GameState == EDungeonGameState::Lost)
	{
		return;
	}

	if (!bWaveActive)
	{
		WaveCountdown -= StepSeconds;
		if (WaveCountdown <= 0.f)
		{
			StartWave();
		}
		return;
	}

	if (!bWaveSpawningDone)
	{
		WaveSpawnTimer -= StepSeconds;
		if (WaveSpawnTimer <= 0.f && WaveSpawnQueue.Num() > 0)
		{
			// Parties hold up to eight members so a big wave splits into groups that pick their own objectives.
			if (!Parties.IsValidIndex(WavePartyID) || Parties[WavePartyID].Members.Num() >= 8)
			{
				WavePartyID = CreateParty();
			}

			SpawnWaveUnit(WaveSpawnQueue.Pop(EAllowShrinking::No), WavePartyID);
			WaveSpawnTimer = Settings.WaveSpawnInterval;
			bWaveSpawningDone = WaveSpawnQueue.Num() == 0;
		}
		return;
	}

	if (Stats.StepCount % 10 != 0)
	{
		return;
	}

	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (Units.IsSlotActive(Slot) && Units.Brain[Slot].Faction == EDungeonFaction::Adventurer)
		{
			return;
		}
	}

	bWaveActive = false;
	++WavesCleared;
	AddResources(0, Settings.WaveClearGold + 5 * WaveNumber);

	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (Units.IsSlotActive(Slot))
		{
			if (FMonsterCharacterRecord* Record = Characters.Find(Units.Brain[Slot].CharacterIndex))
			{
				++Record->BattlesSurvived;
			}
		}
	}

	PublishEvent(EDungeonEventType::WaveCleared, FUnitHandle(), FUnitHandle(), FIntPoint::ZeroValue, 0.f, WaveNumber);
	if (WavesCleared >= Settings.WavesToWin)
	{
		GameState = EDungeonGameState::Won;
		PublishEvent(EDungeonEventType::GameWon, FUnitHandle(), FUnitHandle(), FIntPoint::ZeroValue, 0.f, WavesCleared);
		return;
	}
	WaveCountdown = Settings.WaveRestSeconds;
}
