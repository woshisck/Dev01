#include "DungeonRTS/DungeonGrid.h"

DEFINE_LOG_CATEGORY(DevKitDungeon);

void FDungeonGrid::Initialize(int32 InWidth, int32 InHeight, int32 InLayers, float InCellSize, const FVector2D& InOrigin, int32 InChunkSize)
{
	ExtraPoints.Reset();
	ExtraNodes.Reset();
	DeckLinks.Reset();
	Heights.Reset();
	Heights.SetNumZeroed(FMath::Max(1, InWidth) * FMath::Max(1, InHeight));
	HeightLevels = { 0.f };
	Walls.Reset();
	Walls.SetNumZeroed(FMath::Max(1, InWidth) * FMath::Max(1, InHeight));
	Width = FMath::Max(1, InWidth);
	Height = FMath::Max(1, InHeight);
	Layers = FMath::Max(1, InLayers);
	ChunkSize = FMath::Max(1, InChunkSize);
	CellSize = FMath::Max(10.f, InCellSize);
	Origin = InOrigin;

	ChunkCountX = FMath::DivideAndRoundUp(Width, ChunkSize);
	ChunkCountY = FMath::DivideAndRoundUp(Height, ChunkSize);

	GridRevision = 0;
	NavigationRevision = 0;

	FDungeonGridCell VoidCell;
	VoidCell.TerrainType = static_cast<uint8>(EDungeonTerrainType::Void);
	VoidCell.Flags = BaseFlagsForTerrain(EDungeonTerrainType::Void);
	Cells.Init(VoidCell, Width * Height * Layers);
	Heights.SetNumZeroed(Cells.Num());

	Chunks.Reset();
	Chunks.SetNum(ChunkCountX * ChunkCountY);
	PendingChangedCells.Reset();
	MarkAllChunksVisualDirty();
}

const FDungeonGridCell* FDungeonGrid::FindCell(const FIntPoint& Cell) const
{
	return IsInBounds(Cell) ? &Cells[ToIndex(Cell)] : nullptr;
}

FVector2f FDungeonGrid::CellCenter(const FIntPoint& Cell) const
{
	return FVector2f(
		static_cast<float>(Origin.X + (Cell.X + 0.5) * CellSize),
		static_cast<float>(Origin.Y + (Cell.Y + 0.5) * CellSize));
}

FVector2f FDungeonGrid::CellMin(const FIntPoint& Cell) const
{
	return FVector2f(
		static_cast<float>(Origin.X + Cell.X * CellSize),
		static_cast<float>(Origin.Y + Cell.Y * CellSize));
}

FIntPoint FDungeonGrid::PosToCell(const FVector2f& Pos) const
{
	return FIntPoint(
		FMath::FloorToInt((Pos.X - static_cast<float>(Origin.X)) / CellSize),
		FMath::FloorToInt((Pos.Y - static_cast<float>(Origin.Y)) / CellSize));
}

bool FDungeonGrid::IsWalkable(int32 Index) const
{
	const FDungeonGridCell& Cell = Cells[Index];
	return Cell.HasFlag(EDungeonCellFlags::Walkable) && !Cell.HasFlag(EDungeonCellFlags::BlocksMovement);
}

bool FDungeonGrid::IsWalkable(const FIntPoint& Cell) const
{
	return IsInBounds(Cell) && IsWalkable(ToIndex(Cell));
}

bool FDungeonGrid::BlocksMovement(int32 Index) const
{
	return Cells[Index].HasFlag(EDungeonCellFlags::BlocksMovement);
}

bool FDungeonGrid::BlocksVision(int32 Index) const
{
	return Cells[Index].HasFlag(EDungeonCellFlags::BlocksVision);
}

void FDungeonGrid::SetFloorHeight(const FIntPoint& Cell, float InHeight)
{
	if (!IsInBounds(Cell))
	{
		return;
	}
	Heights[ToIndex(Cell)] = InHeight;
	if (!HeightLevels.Contains(InHeight))
	{
		HeightLevels.Add(InHeight);
		HeightLevels.Sort(TGreater<float>());
	}
}

static uint8 DungeonWallBit(const FIntPoint& Dir)
{
	return static_cast<uint8>(1 << (Dir.X > 0 ? 0 : Dir.X < 0 ? 1 : Dir.Y > 0 ? 2 : 3));
}

bool FDungeonGrid::HasWall(const FIntPoint& Cell, const FIntPoint& Dir) const
{
	return IsInBounds(Cell) && (Walls[ToIndex(Cell)] & DungeonWallBit(Dir)) != 0;
}

void FDungeonGrid::SetWall(const FIntPoint& Cell, const FIntPoint& Dir, bool bWall)
{
	const FIntPoint Sides[2] = { Cell, Cell + Dir };
	const FIntPoint Dirs[2] = { Dir, FIntPoint(-Dir.X, -Dir.Y) };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (!IsInBounds(Sides[Index]))
		{
			continue;
		}
		const int32 CellIndex = ToIndex(Sides[Index]);
		const uint8 Bit = DungeonWallBit(Dirs[Index]);
		const uint8 NewMask = bWall ? (Walls[CellIndex] | Bit) : (Walls[CellIndex] & ~Bit);
		if (NewMask != Walls[CellIndex])
		{
			Walls[CellIndex] = NewMask;
			MarkCellChanged(CellIndex, true);
		}
	}
}

int32 FDungeonGrid::AddDeck(FIntPoint Point, float Z)
{
	const int32 Base = ToIndex(Point);
	int32 Node = Base;
	if (Cells[Base].GetTerrain() == EDungeonTerrainType::StoneFloor)
	{
		FDungeonGridCell Floor = Cells[Base];
		Floor.StructureID = INDEX_NONE;
		Floor.Flags = BaseFlagsForTerrain(EDungeonTerrainType::StoneFloor);
		Node = Cells.Add(Floor);
		ExtraPoints.Add(Point);
		ExtraNodes.Add(Base, Node);
		Heights.Add(Z);
		HeightLevels.AddUnique(Z);
		HeightLevels.Sort(TGreater<float>());
		MarkCellChanged(Base, true);
	}
	else
	{
		SetTerrain(Point, EDungeonTerrainType::StoneFloor);
		SetFloorHeight(Point, Z);
	}
	DeckLinks.Add(Node);
	return Node;
}

int32 FDungeonGrid::DeckAt(FIntPoint Point, float Z) const
{
	if (!IsInBounds(Point)) return INDEX_NONE;
	const int32 Base = ToIndex(Point);
	if (Heights[Base] == Z) return Base;
	for (auto It = ExtraNodes.CreateConstKeyIterator(Base); It; ++It)
		if (Heights[It.Value()] == Z) return It.Value();
	return INDEX_NONE;
}

int32 FDungeonGrid::TopDeck(FIntPoint Point) const
{
	if (!IsInBounds(Point)) return INDEX_NONE;
	const int32 Base = ToIndex(Point);
	int32 Top = Base;
	for (auto It = ExtraNodes.CreateConstKeyIterator(Base); It; ++It)
		if (Heights[It.Value()] > Heights[Top]) Top = It.Value();
	return Top;
}

bool FDungeonGrid::HasClearance(FIntPoint Point, float Z, float Clearance) const
{
	if (!IsInBounds(Point)) return false;
	const int32 Base = ToIndex(Point);
	if (Cells[Base].StructureID != INDEX_NONE) return false;
	if (Cells[Base].GetTerrain() == EDungeonTerrainType::ReinforcedRock) return true;
	if (!DeckLinks.Contains(Base) || FMath::Abs(Heights[Base]-Z) < Clearance) return false;
	for (auto It = ExtraNodes.CreateConstKeyIterator(Base); It; ++It)
		if (FMath::Abs(Heights[It.Value()]-Z) < Clearance) return false;
	return true;
}

void FDungeonGrid::LinkDecks(int32 A, int32 B)
{
	DeckLinks.FindChecked(A).AddUnique(B);
	DeckLinks.FindChecked(B).AddUnique(A);
}

int32 FDungeonGrid::NextNode(int32 From, FIntPoint To) const
{
	if (!IsInBounds(To) || From == INDEX_NONE) return INDEX_NONE;
	const FIntPoint P = ToPoint(From);
	if (P == To) return From;
	if (const auto* Links = DeckLinks.Find(From))
	{
		if (From == ToIndex(P) && HasWall(P, To-P)) return INDEX_NONE;
		for (int32 Node : *Links)
			if (ToPoint(Node) == To) return Node;
		const FIntPoint D = To - P;
		if (FMath::Abs(D.X) == 1 && FMath::Abs(D.Y) == 1)
		{
			const int32 X = NextNode(From, {To.X, P.Y});
			const int32 Y = NextNode(From, {P.X, To.Y});
			if (X != INDEX_NONE && Y != INDEX_NONE)
			{
				const int32 A = NextNode(X, To);
				if (A == NextNode(Y, To)) return A;
			}
		}
		return INDEX_NONE;
	}
	if (DeckLinks.Contains(ToIndex(To))) return INDEX_NONE;
	return CanStep(P, To) ? ToIndex(To) : INDEX_NONE;
}

bool FDungeonGrid::CanStep(const FIntPoint& From, const FIntPoint& To) const
{
	if (IsInBounds(From) && IsInBounds(To) && DeckLinks.Contains(ToIndex(From)))
		return NextNode(ToIndex(From), To) != INDEX_NONE;
	const FIntPoint Delta = To - From;
	if (Delta.X != 0 && Delta.Y != 0)
	{
		const FIntPoint ViaX(To.X, From.Y);
		const FIntPoint ViaY(From.X, To.Y);
		return CanStep(From, ViaX) && CanStep(ViaX, To) && CanStep(From, ViaY) && CanStep(ViaY, To);
	}
	return Delta == FIntPoint::ZeroValue || !HasWall(From, Delta);
}

bool FDungeonGrid::HasLineOfSight(const FVector2f& From, const FVector2f& To, int32 StartNode, int32 EndNode) const
{
	FIntPoint Cell = PosToCell(From);
	const FIntPoint EndCell = PosToCell(To);
	int32 Node = IsInBounds(Cell) ? ToIndex(Cell) : INDEX_NONE;
	if (StartNode != INDEX_NONE && ToPoint(StartNode) == Cell) Node = StartNode;
	if (Cell == EndCell)
	{
		return EndNode == INDEX_NONE || Node == EndNode;
	}

	const FVector2f Delta = To - From;
	const int32 StepX = Delta.X > 0.f ? 1 : -1;
	const int32 StepY = Delta.Y > 0.f ? 1 : -1;

	const float LocalX = From.X - static_cast<float>(Origin.X);
	const float LocalY = From.Y - static_cast<float>(Origin.Y);

	float TMaxX = TNumericLimits<float>::Max();
	float TMaxY = TNumericLimits<float>::Max();
	float TDeltaX = TNumericLimits<float>::Max();
	float TDeltaY = TNumericLimits<float>::Max();

	if (!FMath::IsNearlyZero(Delta.X))
	{
		const float NextBoundaryX = (Cell.X + (StepX > 0 ? 1 : 0)) * CellSize;
		TMaxX = (NextBoundaryX - LocalX) / Delta.X;
		TDeltaX = CellSize / FMath::Abs(Delta.X);
	}
	if (!FMath::IsNearlyZero(Delta.Y))
	{
		const float NextBoundaryY = (Cell.Y + (StepY > 0 ? 1 : 0)) * CellSize;
		TMaxY = (NextBoundaryY - LocalY) / Delta.Y;
		TDeltaY = CellSize / FMath::Abs(Delta.Y);
	}

	const int32 MaxSteps = FMath::Abs(EndCell.X - Cell.X) + FMath::Abs(EndCell.Y - Cell.Y) + 2;
	for (int32 Step = 0; Step < MaxSteps; ++Step)
	{
		if (TMaxX < TMaxY)
		{
			Cell.X += StepX;
			TMaxX += TDeltaX;
		}
		else
		{
			Cell.Y += StepY;
			TMaxY += TDeltaY;
		}

		Node = NextNode(Node, Cell);
		if (Node == INDEX_NONE)
		{
			return false;
		}
		if (Cell == EndCell)
		{
			return EndNode == INDEX_NONE || Node == EndNode;
		}
		if (BlocksVision(Node))
		{
			return false;
		}
	}
	return true;
}

bool FDungeonGrid::SetTerrain(const FIntPoint& Cell, EDungeonTerrainType Type, uint16 Durability)
{
	if (!IsInBounds(Cell))
	{
		return false;
	}

	const int32 Index = ToIndex(Cell);
	FDungeonGridCell& Target = Cells[Index];
	if (Target.StructureID != INDEX_NONE)
	{
		return false;
	}

	const uint8 NewType = static_cast<uint8>(Type);
	if (Target.TerrainType == NewType && Target.TerrainDurability == Durability)
	{
		return true;
	}

	Target.TerrainType = NewType;
	Target.TerrainDurability = Durability;
	Target.BaseMovementCost = BaseMoveCostForTerrain(Type);
	Target.Flags = BaseFlagsForTerrain(Type) | (Target.Flags & MetaFlagMask);
	MarkCellChanged(Index, true);
	return true;
}

bool FDungeonGrid::SetStructure(const FIntPoint& Cell, int32 StructureID, EDungeonCellFlags AddFlags)
{
	if (!IsInBounds(Cell))
	{
		return false;
	}

	const int32 Index = ToIndex(Cell);
	FDungeonGridCell& Target = Cells[Index];
	if (Target.StructureID != INDEX_NONE)
	{
		return false;
	}

	const uint16 OldFlags = Target.Flags;
	Target.StructureID = StructureID;
	Target.Flags |= static_cast<uint16>(AddFlags);

	const uint16 NavMask = static_cast<uint16>(EDungeonCellFlags::Walkable | EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::Destructible | EDungeonCellFlags::HasTrap);
	MarkCellChanged(Index, ((OldFlags ^ Target.Flags) & NavMask) != 0);
	return true;
}

bool FDungeonGrid::ClearStructure(const FIntPoint& Cell)
{
	if (!IsInBounds(Cell))
	{
		return false;
	}

	const int32 Index = ToIndex(Cell);
	FDungeonGridCell& Target = Cells[Index];
	if (Target.StructureID == INDEX_NONE)
	{
		return false;
	}

	const uint16 OldFlags = Target.Flags;
	Target.StructureID = INDEX_NONE;
	Target.Flags = BaseFlagsForTerrain(Target.GetTerrain()) | (OldFlags & MetaFlagMask);

	const uint16 NavMask = static_cast<uint16>(EDungeonCellFlags::Walkable | EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::Destructible | EDungeonCellFlags::HasTrap);
	MarkCellChanged(Index, ((OldFlags ^ Target.Flags) & NavMask) != 0);
	return true;
}

void FDungeonGrid::SetMetaFlag(const FIntPoint& Cell, EDungeonCellFlags Flag, bool bSet)
{
	if (!IsInBounds(Cell) || (static_cast<uint16>(Flag) & MetaFlagMask) == 0)
	{
		return;
	}

	FDungeonGridCell& Target = Cells[ToIndex(Cell)];
	if (bSet)
	{
		Target.Flags |= static_cast<uint16>(Flag);
	}
	else
	{
		Target.Flags &= ~static_cast<uint16>(Flag);
	}
}

void FDungeonGrid::SetOwner(const FIntPoint& Cell, uint8 OwnerID)
{
	if (IsInBounds(Cell))
	{
		Cells[ToIndex(Cell)].OwnerID = OwnerID;
	}
}

void FDungeonGrid::InvalidateNavigation(const FIntPoint& Cell)
{
	if (IsInBounds(Cell))
	{
		MarkCellChanged(ToIndex(Cell), true);
	}
}

int32 FDungeonGrid::GetChunkIndexForCell(const FIntPoint& Cell) const
{
	return (Cell.X / ChunkSize) + (Cell.Y / ChunkSize) * ChunkCountX;
}

void FDungeonGrid::GetChunkCellRange(int32 ChunkIndex, FIntPoint& OutMin, FIntPoint& OutMaxExclusive) const
{
	const int32 ChunkX = ChunkIndex % ChunkCountX;
	const int32 ChunkY = ChunkIndex / ChunkCountX;
	OutMin = FIntPoint(ChunkX * ChunkSize, ChunkY * ChunkSize);
	OutMaxExclusive = FIntPoint(FMath::Min(Width, OutMin.X + ChunkSize), FMath::Min(Height, OutMin.Y + ChunkSize));
}

void FDungeonGrid::ConsumeDirtyVisualChunks(TArray<int32>& OutChunks)
{
	for (int32 ChunkIndex = 0; ChunkIndex < Chunks.Num(); ++ChunkIndex)
	{
		if (Chunks[ChunkIndex].bVisualDirty)
		{
			Chunks[ChunkIndex].bVisualDirty = false;
			OutChunks.Add(ChunkIndex);
		}
	}
}

void FDungeonGrid::MarkAllChunksVisualDirty()
{
	for (FDungeonChunk& Chunk : Chunks)
	{
		Chunk.bVisualDirty = true;
		++Chunk.VisualRevision;
	}
}

void FDungeonGrid::DrainChangedCells(TArray<int32>& OutCells)
{
	OutCells.Append(PendingChangedCells);
	PendingChangedCells.Reset();
}

void FDungeonGrid::MarkCellChanged(int32 Index, bool bNavigationRelevant)
{
	++GridRevision;
	PendingChangedCells.Add(Index);

	const FIntPoint Cell = ToPoint(Index);
	const int32 OwnChunk = GetChunkIndexForCell(Cell);
	Chunks[OwnChunk].OccupancyRevision = GridRevision;

	if (bNavigationRelevant)
	{
		++NavigationRevision;
		Chunks[OwnChunk].NavigationRevision = NavigationRevision;
		Chunks[OwnChunk].bNavigationDirty = true;
	}

	// Wall culling looks at neighbours, so a change on a chunk border dirties the adjacent chunks too.
	int32 Touched[4];
	int32 TouchedCount = 0;
	for (int32 DY = -1; DY <= 1; ++DY)
	{
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			const FIntPoint Neighbor(Cell.X + DX, Cell.Y + DY);
			if (!IsInBounds(Neighbor))
			{
				continue;
			}

			const int32 ChunkIndex = GetChunkIndexForCell(Neighbor);
			bool bAlreadyTouched = false;
			for (int32 I = 0; I < TouchedCount; ++I)
			{
				if (Touched[I] == ChunkIndex)
				{
					bAlreadyTouched = true;
					break;
				}
			}
			if (bAlreadyTouched || TouchedCount >= 4)
			{
				continue;
			}

			Touched[TouchedCount++] = ChunkIndex;
			Chunks[ChunkIndex].bVisualDirty = true;
			++Chunks[ChunkIndex].VisualRevision;
		}
	}
}

uint16 FDungeonGrid::BaseFlagsForTerrain(EDungeonTerrainType Type)
{
	switch (Type)
	{
	case EDungeonTerrainType::SolidRock:
		return static_cast<uint16>(EDungeonCellFlags::Diggable | EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::BlocksVision);
	case EDungeonTerrainType::ReinforcedRock:
		return static_cast<uint16>(EDungeonCellFlags::BlocksMovement | EDungeonCellFlags::BlocksVision);
	case EDungeonTerrainType::DirtFloor:
	case EDungeonTerrainType::StoneFloor:
		return static_cast<uint16>(EDungeonCellFlags::Walkable | EDungeonCellFlags::Buildable);
	case EDungeonTerrainType::Bridge:
	case EDungeonTerrainType::Ramp:
		return static_cast<uint16>(EDungeonCellFlags::Walkable);
	case EDungeonTerrainType::Water:
	case EDungeonTerrainType::Lava:
	case EDungeonTerrainType::Void:
	default:
		return static_cast<uint16>(EDungeonCellFlags::BlocksMovement);
	}
}

uint16 FDungeonGrid::BaseMoveCostForTerrain(EDungeonTerrainType Type)
{
	switch (Type)
	{
	case EDungeonTerrainType::StoneFloor:
		return 90;
	case EDungeonTerrainType::Ramp:
		return 120;
	default:
		return 100;
	}
}
