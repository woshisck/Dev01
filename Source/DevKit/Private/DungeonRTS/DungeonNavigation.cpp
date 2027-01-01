#include "DungeonRTS/DungeonNavigation.h"

#include "Algo/Reverse.h"
#include "DungeonRTS/DungeonGrid.h"
#include "DungeonRTS/DungeonStructures.h"

static const int32 NavDirX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
static const int32 NavDirY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
static const float NavDiagonalCost = 1.41421356f;

void FDungeonNavigation::Initialize(const FDungeonGrid* InGrid, const FDungeonStructureStore* InStructures)
{
	Grid = InGrid;
	Structures = InStructures;

	Profiles.Reset();
	PathPool.Reset();
	FreePaths.Reset();
	ActivePaths = 0;
	RequestQueue.Reset();
	RequestHead = 0;
	FlowFields.Reset();

	const int32 CellCount = Grid ? Grid->GetCellCount() : 0;
	ScratchG.SetNumZeroed(CellCount);
	ScratchParent.SetNumZeroed(CellCount);
	ScratchOpenStamp.SetNumZeroed(CellCount);
	ScratchClosedStamp.SetNumZeroed(CellCount);
	SearchStamp = 0;

	StatFlowFieldBuilds = 0;
	StatPathsSolved = 0;
	StatPathsFailed = 0;
}

int32 FDungeonNavigation::RegisterProfile(const FDungeonNavProfile& Profile)
{
	return Profiles.Add(Profile);
}

const FDungeonNavProfile& FDungeonNavigation::GetProfile(int32 ProfileID) const
{
	static const FDungeonNavProfile FallbackProfile;
	return Profiles.IsValidIndex(ProfileID) ? Profiles[ProfileID] : FallbackProfile;
}

FDungeonNavCost FDungeonNavigation::GetCellCost(int32 Cell, const FDungeonNavProfile& Profile) const
{
	FDungeonNavCost Cost;
	const FDungeonGridCell& GridCell = Grid->GetCell(Cell);
	if (!GridCell.HasFlag(EDungeonCellFlags::Walkable))
	{
		return Cost;
	}

	Cost.MoveSeconds = Grid->GetCellSize() * (static_cast<float>(GridCell.BaseMovementCost) / 100.f) / FMath::Max(1.f, Profile.MoveSpeed);

	if (GridCell.HasFlag(EDungeonCellFlags::BlocksMovement))
	{
		const FDungeonStructure* Structure = Structures ? Structures->Find(GridCell.StructureID) : nullptr;
		const float BreachDPS = !Structure ? 0.f : (Structure->IsWall() ? Profile.SiegeDPS : (Structure->IsGate() ? Profile.GateDPS : 0.f));
		if (BreachDPS > KINDA_SMALL_NUMBER)
		{
			Cost.Class = ENavCellClass::Breach;
			Cost.BreachSeconds = Structure->Health / BreachDPS;
		}
		return Cost;
	}

	Cost.Class = ENavCellClass::Open;
	if (GridCell.HasFlag(EDungeonCellFlags::HasTrap))
	{
		const FDungeonStructure* Structure = Structures ? Structures->Find(GridCell.StructureID) : nullptr;
		if (Structure && Structure->bRevealed)
		{
			Cost.MoveSeconds += Profile.DangerPenalty;
		}
	}
	return Cost;
}

bool FDungeonNavigation::CanStepDiagonal(int32 FromX, int32 FromY, int32 DX, int32 DY) const
{
	const int32 SideAX = FromX + DX;
	const int32 SideBY = FromY + DY;
	if (!Grid->IsInBounds(SideAX, FromY) || !Grid->IsInBounds(FromX, SideBY))
	{
		return false;
	}
	return !Grid->BlocksMovement(Grid->ToIndex(SideAX, FromY)) && !Grid->BlocksMovement(Grid->ToIndex(FromX, SideBY));
}

bool FDungeonNavigation::IsCorridorClear(const FVector2f& From, const FVector2f& To, float Radius) const
{
	const FVector2f Delta = To - From;
	const float Distance = Delta.Size();
	if (Distance < 1.f)
	{
		return true;
	}

	const FVector2f Dir = Delta / Distance;
	const FVector2f Perp(-Dir.Y, Dir.X);
	const float StepLength = Grid->GetCellSize() * 0.25f;

	FIntPoint Previous[3];
	for (float T = 0.f;; T += StepLength)
	{
		const float Clamped = FMath::Min(T, Distance);
		const FVector2f Point = From + Dir * Clamped;
		for (int32 Side = -1; Side <= 1; ++Side)
		{
			const FIntPoint Cell = Grid->PosToCell(Point + Perp * (Radius * static_cast<float>(Side)));
			if (!Grid->IsWalkable(Cell) || (T > 0.f && !Grid->CanStep(Previous[Side + 1], Cell)))
			{
				return false;
			}
			Previous[Side + 1] = Cell;
		}
		if (Clamped >= Distance)
		{
			break;
		}
	}
	return true;
}

void FDungeonNavigation::SmoothPath(FDungeonPath& Path, int32 StartCell, float Radius) const
{
	const int32 StepCount = Path.Steps.Num();
	if (StepCount < 3 || Grid->HasDecks())
	{
		return;
	}

	TArray<FDungeonNavStep> Result;
	Result.Reserve(StepCount);

	FVector2f AnchorPos = Grid->CellCenter(Grid->ToPoint(StartCell));
	int32 Next = 0;
	while (Next < StepCount)
	{
		int32 Best = Next;
		const int32 Limit = FMath::Min(StepCount - 1, Next + 24);
		for (int32 Candidate = Limit; Candidate > Next; --Candidate)
		{
			bool bAllMove = true;
			for (int32 K = Next; K <= Candidate; ++K)
			{
				if (Path.Steps[K].Action != ENavigationAction::Move)
				{
					bAllMove = false;
					break;
				}
			}
			if (!bAllMove)
			{
				continue;
			}

			if (IsCorridorClear(AnchorPos, Grid->CellCenter(Grid->ToPoint(Path.Steps[Candidate].Cell)), Radius))
			{
				Best = Candidate;
				break;
			}
		}

		Result.Add(Path.Steps[Best]);
		AnchorPos = Grid->CellCenter(Grid->ToPoint(Path.Steps[Best].Cell));
		Next = Best + 1;
	}

	Path.Steps = MoveTemp(Result);
}

bool FDungeonNavigation::FindPath(int32 StartCell, int32 GoalCell, int32 ProfileID, bool bGoalIsTarget, FDungeonPath& OutPath)
{
	OutPath.Steps.Reset();
	OutPath.GoalCell = GoalCell;

	if (!Grid || !Profiles.IsValidIndex(ProfileID))
	{
		return false;
	}

	OutPath.Revision = Grid->GetNavigationRevision();

	const int32 CellCount = Grid->GetCellCount();
	if (StartCell < 0 || StartCell >= CellCount || GoalCell < 0 || GoalCell >= CellCount)
	{
		return false;
	}
	if (StartCell == GoalCell)
	{
		return true;
	}

	const FDungeonNavProfile& Profile = Profiles[ProfileID];
	if (!bGoalIsTarget && GetCellCost(GoalCell, Profile).Class == ENavCellClass::Blocked)
	{
		return false;
	}

	if (ScratchG.Num() < CellCount)
	{
		ScratchG.SetNumZeroed(CellCount);
		ScratchParent.SetNumZeroed(CellCount);
		ScratchOpenStamp.SetNumZeroed(CellCount);
		ScratchClosedStamp.SetNumZeroed(CellCount);
	}
	++SearchStamp;

	const float CellSize = Grid->GetCellSize();
	const float Speed = FMath::Max(1.f, Profile.MoveSpeed);
	const float MinStepSeconds = CellSize * 0.9f / Speed;
	const int32 GoalX = Grid->ToPoint(GoalCell).X;
	const int32 GoalY = Grid->ToPoint(GoalCell).Y;

	const auto Heuristic = [&](int32 Cell)
	{
		const int32 DX = FMath::Abs(Grid->ToPoint(Cell).X - GoalX);
		const int32 DY = FMath::Abs(Grid->ToPoint(Cell).Y - GoalY);
		const int32 Straight = FMath::Abs(DX - DY);
		return (static_cast<float>(Straight) + NavDiagonalCost * static_cast<float>(FMath::Min(DX, DY))) * MinStepSeconds;
	};

	ScratchHeap.Reset();
	ScratchG[StartCell] = 0.f;
	ScratchParent[StartCell] = INDEX_NONE;
	ScratchOpenStamp[StartCell] = SearchStamp;

	FHeapNode StartNode;
	StartNode.Priority = Heuristic(StartCell);
	StartNode.Cell = StartCell;
	ScratchHeap.HeapPush(StartNode);

	int32 Expanded = 0;
	bool bFound = false;
	while (ScratchHeap.Num() > 0)
	{
		FHeapNode Node;
		ScratchHeap.HeapPop(Node, EAllowShrinking::No);

		const int32 Cell = Node.Cell;
		if (ScratchClosedStamp[Cell] == SearchStamp)
		{
			continue;
		}
		ScratchClosedStamp[Cell] = SearchStamp;

		if (Cell == GoalCell)
		{
			bFound = true;
			break;
		}
		if (++Expanded > MaxSearchNodes)
		{
			break;
		}

		const int32 CX = Grid->ToPoint(Cell).X;
		const int32 CY = Grid->ToPoint(Cell).Y;
		for (int32 Dir = 0; Dir < 8; ++Dir)
		{
			const int32 NX = CX + NavDirX[Dir];
			const int32 NY = CY + NavDirY[Dir];
			if (!Grid->IsInBounds(NX, NY))
			{
				continue;
			}

			const bool bDiagonal = Dir >= 4;
			const int32 Neighbor = Grid->NextNode(Cell, FIntPoint(NX, NY));
			if (Neighbor == INDEX_NONE || (bDiagonal && !CanStepDiagonal(CX, CY, NavDirX[Dir], NavDirY[Dir])))
			{
				continue;
			}
			if (ScratchClosedStamp[Neighbor] == SearchStamp)
			{
				continue;
			}

			FDungeonNavCost Cost;
			if (Neighbor == GoalCell && bGoalIsTarget)
			{
				Cost.Class = ENavCellClass::Open;
				Cost.MoveSeconds = CellSize / Speed;
			}
			else
			{
				Cost = GetCellCost(Neighbor, Profile);
			}
			if (Cost.Class == ENavCellClass::Blocked)
			{
				continue;
			}

			const float NewG = ScratchG[Cell] + Cost.MoveSeconds * (bDiagonal ? NavDiagonalCost : 1.f) + Cost.BreachSeconds;
			if (ScratchOpenStamp[Neighbor] != SearchStamp || NewG < ScratchG[Neighbor])
			{
				ScratchOpenStamp[Neighbor] = SearchStamp;
				ScratchG[Neighbor] = NewG;
				ScratchParent[Neighbor] = Cell;

				FHeapNode Push;
				Push.Priority = NewG + Heuristic(Neighbor);
				Push.Cell = Neighbor;
				ScratchHeap.HeapPush(Push);
			}
		}
	}

	if (!bFound)
	{
		return false;
	}

	for (int32 Cell = GoalCell; Cell != StartCell && Cell != INDEX_NONE; Cell = ScratchParent[Cell])
	{
		FDungeonNavStep Step;
		Step.Cell = Cell;
		const bool bIsTargetCell = bGoalIsTarget && Cell == GoalCell;
		Step.Action = (!bIsTargetCell && GetCellCost(Cell, Profile).Class == ENavCellClass::Breach)
			? ENavigationAction::BreakWall
			: ENavigationAction::Move;
		OutPath.Steps.Add(Step);
	}
	Algo::Reverse(OutPath.Steps);

	SmoothPath(OutPath, StartCell, Profile.Radius);
	return true;
}

int32 FDungeonNavigation::AllocatePath()
{
	int32 PathID = INDEX_NONE;
	if (FreePaths.Num() > 0)
	{
		PathID = FreePaths.Pop(EAllowShrinking::No);
	}
	else
	{
		PathID = PathPool.AddDefaulted();
	}

	PathPool[PathID].Steps.Reset();
	PathPool[PathID].bInUse = true;
	++ActivePaths;
	return PathID;
}

FDungeonPath* FDungeonNavigation::GetPath(int32 PathID)
{
	if (PathPool.IsValidIndex(PathID) && PathPool[PathID].bInUse)
	{
		return &PathPool[PathID];
	}
	return nullptr;
}

void FDungeonNavigation::FreePath(int32 PathID)
{
	if (PathPool.IsValidIndex(PathID) && PathPool[PathID].bInUse)
	{
		PathPool[PathID].bInUse = false;
		PathPool[PathID].Steps.Reset();
		FreePaths.Add(PathID);
		--ActivePaths;
	}
}

void FDungeonNavigation::EnqueueRequest(const FDungeonPathRequest& Request)
{
	RequestQueue.Add(Request);
}

int32 FDungeonNavigation::ProcessRequests(double BudgetSeconds, TFunctionRef<void(const FDungeonPathRequest&, bool, FDungeonPath&)> OnResult)
{
	const double StartTime = FPlatformTime::Seconds();
	int32 Served = 0;

	// Always serve one request so a tiny budget cannot starve the queue.
	while (RequestHead < RequestQueue.Num())
	{
		if (Served > 0 && FPlatformTime::Seconds() - StartTime >= BudgetSeconds)
		{
			break;
		}

		const FDungeonPathRequest Request = RequestQueue[RequestHead++];
		const bool bFound = FindPath(Request.StartCell, Request.GoalCell, Request.ProfileID, Request.bGoalIsTarget, ScratchPath);
		if (bFound)
		{
			++StatPathsSolved;
		}
		else
		{
			++StatPathsFailed;
		}

		OnResult(Request, bFound, ScratchPath);
		++Served;
	}

	if (RequestHead >= RequestQueue.Num())
	{
		RequestQueue.Reset();
		RequestHead = 0;
	}
	else if (RequestHead > 256)
	{
		RequestQueue.RemoveAt(0, RequestHead, EAllowShrinking::No);
		RequestHead = 0;
	}
	return Served;
}

const FDungeonFlowField* FDungeonNavigation::GetFlowField(int32 TargetCell, int32 ProfileID, double SimTime)
{
	if (!Grid || !Profiles.IsValidIndex(ProfileID) || TargetCell < 0 || TargetCell >= Grid->GetCellCount())
	{
		return nullptr;
	}

	const uint32 Revision = Grid->GetNavigationRevision();
	for (const TUniquePtr<FDungeonFlowField>& Existing : FlowFields)
	{
		if (Existing->TargetCell != TargetCell || Existing->ProfileID != ProfileID)
		{
			continue;
		}

		Existing->LastUsedTime = SimTime;
		if (Existing->Revision != Revision && (Existing->Integration.Num() != Grid->GetCellCount() || SimTime - Existing->BuiltAtTime >= FlowFieldMinRebuildSeconds))
		{
			Existing->Revision = Revision;
			Existing->BuiltAtTime = SimTime;
			BuildFlowField(*Existing);
		}
		return Existing.Get();
	}

	if (FlowFields.Num() >= MaxFlowFields)
	{
		int32 Oldest = 0;
		for (int32 Index = 1; Index < FlowFields.Num(); ++Index)
		{
			if (FlowFields[Index]->LastUsedTime < FlowFields[Oldest]->LastUsedTime)
			{
				Oldest = Index;
			}
		}
		FlowFields.RemoveAtSwap(Oldest);
	}

	TUniquePtr<FDungeonFlowField> Field = MakeUnique<FDungeonFlowField>();
	Field->TargetCell = TargetCell;
	Field->ProfileID = ProfileID;
	Field->Revision = Revision;
	Field->BuiltAtTime = SimTime;
	Field->LastUsedTime = SimTime;
	BuildFlowField(*Field);

	FDungeonFlowField* Result = Field.Get();
	FlowFields.Add(MoveTemp(Field));
	return Result;
}

void FDungeonNavigation::BuildFlowField(FDungeonFlowField& Field)
{
	++StatFlowFieldBuilds;

	const int32 CellCount = Grid->GetCellCount();
	const FDungeonNavProfile& Profile = Profiles[Field.ProfileID];

	Field.Integration.Init(TNumericLimits<float>::Max(), CellCount);
	Field.NextCell.Init(INDEX_NONE, CellCount);
	Field.NextAction.Init(ENavigationAction::None, CellCount);

	TArray<uint8> Done;
	Done.SetNumZeroed(CellCount);

	TArray<FHeapNode> Heap;
	Heap.Reserve(CellCount / 4);

	Field.Integration[Field.TargetCell] = 0.f;
	FHeapNode First;
	First.Priority = 0.f;
	First.Cell = Field.TargetCell;
	Heap.HeapPush(First);

	while (Heap.Num() > 0)
	{
		FHeapNode Node;
		Heap.HeapPop(Node, EAllowShrinking::No);

		const int32 Cell = Node.Cell;
		if (Done[Cell])
		{
			continue;
		}
		Done[Cell] = 1;

		FDungeonNavCost CellCost;
		if (Cell == Field.TargetCell)
		{
			// The target itself may be a relic or wall; reaching its range is enough.
			CellCost.Class = ENavCellClass::Open;
		}
		else
		{
			CellCost = GetCellCost(Cell, Profile);
			if (CellCost.Class == ENavCellClass::Blocked)
			{
				continue;
			}
		}

		const float CostToGo = Field.Integration[Cell];
		const int32 CX = Grid->ToPoint(Cell).X;
		const int32 CY = Grid->ToPoint(Cell).Y;
		for (int32 Dir = 0; Dir < 8; ++Dir)
		{
			const int32 PX = CX + NavDirX[Dir];
			const int32 PY = CY + NavDirY[Dir];
			if (!Grid->IsInBounds(PX, PY))
			{
				continue;
			}

			const bool bDiagonal = Dir >= 4;
			const int32 Predecessor = Grid->NextNode(Cell, FIntPoint(PX, PY));
			if (Predecessor == INDEX_NONE || (bDiagonal && !CanStepDiagonal(CX, CY, NavDirX[Dir], NavDirY[Dir])))
			{
				continue;
			}
			if (Done[Predecessor])
			{
				continue;
			}

			const FDungeonNavCost PredecessorCost = GetCellCost(Predecessor, Profile);
			if (PredecessorCost.Class == ENavCellClass::Blocked)
			{
				continue;
			}

			const float Candidate = CostToGo + CellCost.MoveSeconds * (bDiagonal ? NavDiagonalCost : 1.f) + CellCost.BreachSeconds;
			if (Candidate < Field.Integration[Predecessor])
			{
				Field.Integration[Predecessor] = Candidate;
				Field.NextCell[Predecessor] = Cell;
				Field.NextAction[Predecessor] = CellCost.Class == ENavCellClass::Breach ? ENavigationAction::BreakWall : ENavigationAction::Move;

				FHeapNode Push;
				Push.Priority = Candidate;
				Push.Cell = Predecessor;
				Heap.HeapPush(Push);
			}
		}
	}
}

bool FDungeonNavigation::FlowStep(const FDungeonFlowField& Field, int32 FromCell, int32& OutNextCell, ENavigationAction& OutAction) const
{
	if (!Field.NextCell.IsValidIndex(FromCell) || Field.NextCell[FromCell] == INDEX_NONE)
	{
		return false;
	}

	OutNextCell = Field.NextCell[FromCell];
	OutAction = Field.NextAction[FromCell];
	return true;
}

void FDungeonNavigation::CollectOpenCellsNear(int32 CenterCell, int32 Count, TArray<int32>& OutCells) const
{
	OutCells.Reset();
	if (!Grid || CenterCell < 0 || CenterCell >= Grid->GetCellCount() || Count <= 0)
	{
		return;
	}

	TSet<int32> Visited;
	TArray<int32> Queue;
	Queue.Add(CenterCell);
	Visited.Add(CenterCell);

	int32 Head = 0;
	while (Head < Queue.Num() && OutCells.Num() < Count && Visited.Num() < 6000)
	{
		const int32 Cell = Queue[Head++];
		if (!Grid->IsWalkable(Cell))
		{
			continue;
		}
		OutCells.Add(Cell);

		const int32 CX = Grid->ToPoint(Cell).X;
		const int32 CY = Grid->ToPoint(Cell).Y;
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const int32 NX = CX + NavDirX[Dir];
			const int32 NY = CY + NavDirY[Dir];
			const int32 Neighbor = Grid->NextNode(Cell, FIntPoint(NX, NY));
			if (Neighbor == INDEX_NONE)
			{
				continue;
			}

			if (!Visited.Contains(Neighbor))
			{
				Visited.Add(Neighbor);
				Queue.Add(Neighbor);
			}
		}
	}
}
