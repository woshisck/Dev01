#include "DungeonRTS/DungeonSimulation.h"

#include "ProfilingDebugging/CpuProfilerTrace.h"

// Reach used when a melee unit starts breaching a wall it is standing next to.
static const float DungeonBreachReach = 45.f;

void FDungeonSimulation::ProcessPathRequests()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(DungeonSimulation_Paths);

	const double Budget = static_cast<double>(Settings.PathBudgetMs) / 1000.0;
	Navigation.ProcessRequests(Budget, [this](const FDungeonPathRequest& Request, bool bFound, FDungeonPath& Scratch)
	{
		if (!Units.IsValid(Request.Unit))
		{
			return;
		}

		const int32 Slot = Request.Unit.Index;
		FUnitBrainData& Brain = Units.Brain[Slot];
		FUnitMovementData& Move = Units.Movement[Slot];

		const bool bAcceptsResult = Brain.NavState == EUnitNavState::Pending || Brain.NavState == EUnitNavState::Following;
		if (!bAcceptsResult || Brain.NavSerial != Request.Serial || Brain.bUseFlowField)
		{
			return;
		}

		if (!bFound)
		{
			// A failed re-path keeps the old route; only a failed first path stops the unit.
			if (Brain.NavState == EUnitNavState::Pending)
			{
				Brain.NavState = EUnitNavState::Failed;
				Brain.RetryTimer = 1.5f;
				Brain.PathFailures = static_cast<uint8>(FMath::Min(255, Brain.PathFailures + 1));
			}
			return;
		}

		if (Move.PathID != INDEX_NONE)
		{
			Navigation.FreePath(Move.PathID);
			Move.PathID = INDEX_NONE;
		}

		const int32 PathID = Navigation.AllocatePath();
		FDungeonPath* Path = Navigation.GetPath(PathID);
		Path->Steps = MoveTemp(Scratch.Steps);
		// A same-cell path has no grid steps but can still require a formation adjustment.
		if (Path->Steps.IsEmpty() && Brain.Action == EUnitAction::Moving && Brain.OrderCell == Scratch.GoalCell)
		{
			Path->Steps.AddDefaulted_GetRef().Cell = Brain.OrderCell;
		}
		Path->Revision = Scratch.Revision;
		Path->GoalCell = Scratch.GoalCell;

		Move.PathID = PathID;
		Move.PathStep = 0;
		Brain.NavState = EUnitNavState::Following;
		Brain.PathFailures = 0;
	});
}

void FDungeonSimulation::RequestPathForUnit(int32 Slot)
{
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitBrainData& Brain = Units.Brain[Slot];
	if (Move.CurrentCell == INDEX_NONE || Brain.NavGoalCell == INDEX_NONE)
	{
		Brain.NavState = EUnitNavState::Failed;
		Brain.RetryTimer = 1.5f;
		return;
	}

	if (Brain.NavState != EUnitNavState::Following)
	{
		Brain.NavState = EUnitNavState::Pending;
	}

	++Brain.NavSerial;

	FDungeonPathRequest Request;
	Request.Unit = Units.MakeHandle(Slot);
	Request.StartCell = Move.CurrentCell;
	Request.GoalCell = Brain.NavGoalCell;
	Request.ProfileID = Brain.NavProfile;
	Request.bGoalIsTarget = Brain.bGoalIsTarget;
	Request.Serial = Brain.NavSerial;
	Navigation.EnqueueRequest(Request);
}

void FDungeonSimulation::StopMoving(int32 Slot)
{
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitBrainData& Brain = Units.Brain[Slot];

	if (Move.PathID != INDEX_NONE)
	{
		Navigation.FreePath(Move.PathID);
		Move.PathID = INDEX_NONE;
	}
	Move.PathStep = 0;
	Move.DesiredVelocity = FVector2f::ZeroVector;
	Brain.NavState = EUnitNavState::None;
	Brain.bUseFlowField = false;
	Brain.bGoalIsTarget = false;
	Brain.NavGoalCell = INDEX_NONE;
	if (Brain.Action == EUnitAction::Moving)
	{
		Brain.Action = EUnitAction::Idle;
	}
}

float FDungeonSimulation::GapToCell(const FVector2f& Position, float Radius, const FIntPoint& Cell) const
{
	const FVector2f Min = Grid.CellMin(Cell);
	const float Size = Grid.GetCellSize();
	const float DX = FMath::Max(FMath::Max(Min.X - Position.X, 0.f), Position.X - (Min.X + Size));
	const float DY = FMath::Max(FMath::Max(Min.Y - Position.Y, 0.f), Position.Y - (Min.Y + Size));
	return FMath::Sqrt(DX * DX + DY * DY) - Radius;
}

void FDungeonSimulation::SteerToward(int32 Slot, const FVector2f& Target, float SpeedScale)
{
	FUnitMovementData& Move = Units.Movement[Slot];
	const FVector2f Delta = Target - Move.Position;
	const float Distance = Delta.Size();
	if (Distance < 1.f)
	{
		return;
	}
	Move.DesiredVelocity = (Delta / Distance) * (Move.MovementSpeed * SpeedScale);
}

bool FDungeonSimulation::BeginBreach(int32 Slot, int32 StructureID)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	Units.Movement[Slot].DesiredVelocity = FVector2f::ZeroVector;
	Brain.TargetStructure = StructureID;
	Brain.Action = EUnitAction::BreakingWall;
	return true;
}

bool FDungeonSimulation::FollowNavigation(int32 Slot)
{
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitBrainData& Brain = Units.Brain[Slot];
	const FUnitCombatData& Combat = Units.Combat[Slot];

	if (Brain.NavState == EUnitNavState::Pending)
	{
		return false;
	}
	if (Brain.NavState == EUnitNavState::Failed)
	{
		StopMoving(Slot);
		return true;
	}
	if (Brain.NavState == EUnitNavState::None)
	{
		// A breach just finished or the path was dropped: plan again from where the unit stands.
		if (Brain.bUseFlowField)
		{
			Brain.NavState = EUnitNavState::Following;
		}
		else
		{
			RequestPathForUnit(Slot);
		}
		return false;
	}

	if (Brain.bUseFlowField)
	{
		const FDungeonFlowField* Field = Navigation.GetFlowField(Brain.NavGoalCell, Brain.NavProfile, SimTime);
		if (!Field || Move.CurrentCell == INDEX_NONE)
		{
			Brain.RetryTimer = 1.f;
			StopMoving(Slot);
			return true;
		}

		if (Field->Integration[Move.CurrentCell] >= TNumericLimits<float>::Max() * 0.5f)
		{
			// Cut off from the goal. Wait and let a navigation change make it reachable again.
			Brain.RetryTimer = 1.f;
			StopMoving(Slot);
			return true;
		}

		int32 NextCell = INDEX_NONE;
		ENavigationAction NextAction = ENavigationAction::None;
		if (!Navigation.FlowStep(*Field, Move.CurrentCell, NextCell, NextAction))
		{
			StopMoving(Slot);
			return true;
		}

		const FIntPoint NextPoint = Grid.ToPoint(NextCell);
		if (Brain.bGoalIsTarget && NextCell == Brain.NavGoalCell && GapToCell(Move.Position, Move.Radius, NextPoint) <= Combat.AttackRange + 30.f)
		{
			StopMoving(Slot);
			return true;
		}

		if (NextAction == ENavigationAction::BreakWall)
		{
			const int32 StructureID = Structures.FindAtCell(Grid, NextPoint);
			const FDungeonStructure* Structure = Structures.Find(StructureID);
			// The field can be older than the gate state, so an opened gate is simply walked through.
			if (Structure && Structure->IsBarrier())
			{
				if (GapToCell(Move.Position, Move.Radius, NextPoint) <= DungeonBreachReach)
				{
					BeginBreach(Slot, StructureID);
					return false;
				}
			}
		}

		SteerToward(Slot, Grid.CellCenter(NextPoint), 1.f);
		return false;
	}

	FDungeonPath* Path = Navigation.GetPath(Move.PathID);
	if (!Path)
	{
		Brain.NavState = EUnitNavState::None;
		return false;
	}

	// The dungeon changed since this path was solved. Keep walking the old route while a new one is queued.
	if (Path->Revision != Grid.GetNavigationRevision() && Brain.RetryTimer <= 0.f)
	{
		Brain.RetryTimer = 1.f + static_cast<float>(Slot % 10) * 0.1f;
		RequestPathForUnit(Slot);
	}

	while (Move.PathStep < Path->Steps.Num())
	{
		const FDungeonNavStep& Step = Path->Steps[Move.PathStep];
		const FIntPoint StepCell = Grid.ToPoint(Step.Cell);
		const bool bIsLast = Move.PathStep == Path->Steps.Num() - 1;

		if (bIsLast && Brain.bGoalIsTarget && GapToCell(Move.Position, Move.Radius, StepCell) <= Combat.AttackRange + 30.f)
		{
			StopMoving(Slot);
			return true;
		}

		const int32 BarrierID = Step.Action == ENavigationAction::BreakWall ? Structures.FindAtCell(Grid, StepCell) : INDEX_NONE;
		const FDungeonStructure* Barrier = Structures.Find(BarrierID);
		if (Barrier && Barrier->IsBarrier())
		{
			if (GapToCell(Move.Position, Move.Radius, StepCell) <= DungeonBreachReach)
			{
				BeginBreach(Slot, BarrierID);
				return false;
			}
			SteerToward(Slot, Grid.CellCenter(StepCell), 1.f);
			return false;
		}

		const bool bFormation = bIsLast && Brain.Action == EUnitAction::Moving && Step.Cell == Brain.OrderCell
			&& !Brain.OrderOffset.IsNearlyZero();
		const FVector2f StepPosition = Grid.CellCenter(StepCell) + (bFormation ? Brain.OrderOffset : FVector2f::ZeroVector);
		const float ArriveDistance = bFormation ? 10.f :
			(bIsLast ? FMath::Max(25.f, Move.Radius * 0.5f) : FMath::Max(40.f, Move.Radius));
		if (FVector2f::Distance(Move.Position, StepPosition) <= ArriveDistance)
		{
			++Move.PathStep;
			continue;
		}

		SteerToward(Slot, StepPosition, 1.f);
		if (bFormation)
		{
			Move.DesiredVelocity = Move.DesiredVelocity.GetClampedToMaxSize(FVector2f::Distance(Move.Position, StepPosition) / StepSeconds);
		}
		return false;
	}

	StopMoving(Slot);
	return true;
}

void FDungeonSimulation::CalculateDesiredMovement()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(DungeonSimulation_Movement);

	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot))
		{
			continue;
		}

		FUnitMovementData& Move = Units.Movement[Slot];
		FUnitBrainData& Brain = Units.Brain[Slot];
		FUnitCombatData& Combat = Units.Combat[Slot];

		Move.DesiredVelocity = FVector2f::ZeroVector;
		Brain.RetryTimer = FMath::Max(0.f, Brain.RetryTimer - StepSeconds);
		if (Brain.bDying)
		{
			continue;
		}

		switch (Brain.Action)
		{
		case EUnitAction::Moving:
			FollowNavigation(Slot);
			break;

		case EUnitAction::Attacking:
		{
			if (Units.IsValid(Brain.CombatTarget))
			{
				const int32 TargetSlot = Brain.CombatTarget.Index;
				const FUnitMovementData& TargetMove = Units.Movement[TargetSlot];
				const float Gap = GapBetween(Slot, TargetSlot);
				const bool bInRange = Gap <= Combat.AttackRange * 0.9f;
				const bool bHasSight = Combat.ProjectileSpeed <= 0.f || Grid.HasLineOfSight(Move.Position, TargetMove.Position);

				const FVector2f ToTarget = TargetMove.Position - Move.Position;
				if (ToTarget.SizeSquared() > 1.f)
				{
					Move.FacingYaw = FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Y, ToTarget.X));
				}

				if (bInRange && bHasSight)
				{
					// Hold position and let combat resolve the hit.
					if (Brain.NavState != EUnitNavState::None)
					{
						StopMoving(Slot);
					}
					break;
				}

				const bool bDirect = ToTarget.Size() < Grid.GetCellSize() * 3.f && Grid.HasLineOfSight(Move.Position, TargetMove.Position);
				if (bDirect)
				{
					if (Brain.NavState != EUnitNavState::None)
					{
						StopMoving(Slot);
					}
					SteerToward(Slot, TargetMove.Position, 1.f);
					break;
				}

				const int32 TargetCell = TargetMove.CurrentCell;
				if (TargetCell != INDEX_NONE && Brain.RetryTimer <= 0.f && (Brain.NavState == EUnitNavState::None || Brain.NavGoalCell != TargetCell))
				{
					Brain.NavGoalCell = TargetCell;
					Brain.bGoalIsTarget = true;
					Brain.bUseFlowField = false;
					Brain.RetryTimer = 0.6f;
					RequestPathForUnit(Slot);
				}

				FollowNavigation(Slot);
			}
			else if (Brain.TargetStructure != INDEX_NONE)
			{
				const FDungeonStructure* Structure = Structures.Find(Brain.TargetStructure);
				if (!Structure)
				{
					Brain.TargetStructure = INDEX_NONE;
					Brain.Action = EUnitAction::Idle;
					break;
				}

				const FVector2f ToStructure = Grid.CellCenter(Structure->Cell) - Move.Position;
				if (ToStructure.SizeSquared() > 1.f)
				{
					Move.FacingYaw = FMath::RadiansToDegrees(FMath::Atan2(ToStructure.Y, ToStructure.X));
				}
				if (GapToCell(Move.Position, Move.Radius, Structure->Cell) > Combat.AttackRange * 0.9f)
				{
					SteerToward(Slot, Grid.CellCenter(Structure->Cell), 1.f);
				}
			}
			else
			{
				Brain.Action = EUnitAction::Idle;
			}
			break;
		}

		default:
			break;
		}
	}
}

void FDungeonSimulation::ResolveLocalAvoidance()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(DungeonSimulation_Avoidance);

	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot))
		{
			continue;
		}

		FUnitMovementData& Move = Units.Movement[Slot];
		FVector2f Push = FVector2f::ZeroVector;

		Spatial.ForEachNear(Move.Position, Move.Radius * 2.f + 30.f, [&](int32 Other)
		{
			if (Other == Slot || !Units.IsSlotActive(Other))
			{
				return;
			}

			const FUnitMovementData& OtherMove = Units.Movement[Other];
			FVector2f Away = Move.Position - OtherMove.Position;
			const float Combined = Move.Radius + OtherMove.Radius + 8.f;
			const float DistanceSquared = Away.SizeSquared();
			if (DistanceSquared >= Combined * Combined)
			{
				return;
			}

			float Distance = FMath::Sqrt(DistanceSquared);
			if (Distance < 0.01f)
			{
				// Perfectly stacked units need a deterministic direction to separate.
				Away = Slot < Other ? FVector2f(1.f, 0.3f) : FVector2f(-1.f, -0.3f);
				Distance = Away.Size();
			}
			Away /= Distance;

			Push += Away * ((Combined - FMath::Min(Distance, Combined)) / Combined);
		});

		if (!Push.IsNearlyZero(0.01f))
		{
			Move.DesiredVelocity += Push * (Move.MovementSpeed * 1.5f);
			Move.DesiredVelocity = Move.DesiredVelocity.GetClampedToMaxSize(Move.MovementSpeed * 1.3f);
		}
	}
}

void FDungeonSimulation::ResolveStaticCollision(FUnitMovementData& Move) const
{
	const float CellSize = Grid.GetCellSize();
	for (int32 Iteration = 0; Iteration < 2; ++Iteration)
	{
		const FIntPoint Center = Grid.PosToCell(Move.Position);
		for (int32 DY = -1; DY <= 1; ++DY)
		{
			for (int32 DX = -1; DX <= 1; ++DX)
			{
				const FIntPoint Cell(Center.X + DX, Center.Y + DY);
				if (Grid.IsInBounds(Cell) && Grid.IsWalkable(Grid.ToIndex(Cell)))
				{
					continue;
				}

				const FVector2f Min = Grid.CellMin(Cell);
				const FVector2f Max(Min.X + CellSize, Min.Y + CellSize);
				const FVector2f Closest(FMath::Clamp(Move.Position.X, Min.X, Max.X), FMath::Clamp(Move.Position.Y, Min.Y, Max.Y));
				const FVector2f Delta = Move.Position - Closest;
				const float DistanceSquared = Delta.SizeSquared();
				if (DistanceSquared >= Move.Radius * Move.Radius)
				{
					continue;
				}

				if (DistanceSquared > 0.0001f)
				{
					const float Distance = FMath::Sqrt(DistanceSquared);
					Move.Position = Closest + (Delta / Distance) * Move.Radius;
					continue;
				}

				// Centre is inside the box: leave through the nearest face.
				const float ToLeft = Move.Position.X - Min.X;
				const float ToRight = Max.X - Move.Position.X;
				const float ToBottom = Move.Position.Y - Min.Y;
				const float ToTop = Max.Y - Move.Position.Y;
				const float Smallest = FMath::Min(FMath::Min(ToLeft, ToRight), FMath::Min(ToBottom, ToTop));
				if (Smallest == ToLeft)
				{
					Move.Position.X = Min.X - Move.Radius;
				}
				else if (Smallest == ToRight)
				{
					Move.Position.X = Max.X + Move.Radius;
				}
				else if (Smallest == ToBottom)
				{
					Move.Position.Y = Min.Y - Move.Radius;
				}
				else
				{
					Move.Position.Y = Max.Y + Move.Radius;
				}
			}
		}
	}
}

void FDungeonSimulation::IntegrateMovement()
{
	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot))
		{
			continue;
		}

		FUnitMovementData& Move = Units.Movement[Slot];
		Move.PrevPosition = Move.Position;
		Move.Velocity = Move.DesiredVelocity;

		if (!Move.Velocity.IsNearlyZero(0.5f))
		{
			Move.Position += Move.Velocity * StepSeconds;
			ResolveStaticCollision(Move);

			if (Units.Brain[Slot].Action != EUnitAction::Attacking && Move.Velocity.SizeSquared() > 100.f)
			{
				Move.FacingYaw = FMath::RadiansToDegrees(FMath::Atan2(Move.Velocity.Y, Move.Velocity.X));
			}
		}

		const FIntPoint Cell = Grid.PosToCell(Move.Position);
		Move.CurrentCell = Grid.IsInBounds(Cell) ? Grid.ToIndex(Cell) : INDEX_NONE;
	}
}
