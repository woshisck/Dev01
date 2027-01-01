#include "DungeonRTS/DungeonGridSubsystem.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"

bool UDungeonGridSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UDungeonGridSubsystem::Deinitialize()
{
	Grid = FDungeonGrid();
	Super::Deinitialize();
}

void UDungeonGridSubsystem::InitializeGrid(const FDungeonSimSettings& Settings, const FVector& WorldOrigin)
{
	FloorZ = static_cast<float>(WorldOrigin.Z);
	FloorSections.Reset();
	BuildPlaneZ = FloorZ;
	Grid.Initialize(Settings.GridWidth, Settings.GridHeight, Settings.GridLayers, Settings.CellSize, FVector2D(WorldOrigin.X, WorldOrigin.Y), Settings.ChunkSize);
}

void UDungeonGridSubsystem::SetFloorSections(const TArray<FBox>& Sections)
{
	FloorSections = Sections;
	FloorSections.Sort([](const FBox& A, const FBox& B) { return A.Max.Z > B.Max.Z; });
}

float UDungeonGridSubsystem::FloorAt(const FVector2f& Position) const
{
	// Built rooms carry their own height, above or below the base floor.
	if (Grid.IsInitialized())
	{
		const float Height = Grid.NodeHeight(Grid.TopDeck(Grid.PosToCell(Position)));
		if (Height != 0.f)
		{
			return FloorZ + Height;
		}
	}
	for (const FBox& Section : FloorSections)
	{
		if (Position.X >= Section.Min.X && Position.X < Section.Max.X &&
			Position.Y >= Section.Min.Y && Position.Y < Section.Max.Y)
		{
			return Section.Max.Z;
		}
	}
	return FloorZ;
}

bool UDungeonGridSubsystem::WorldToCell(const FVector& WorldLocation, FIntPoint& OutCell) const
{
	OutCell = Grid.PosToCell(FVector2f(static_cast<float>(WorldLocation.X), static_cast<float>(WorldLocation.Y)));
	return Grid.IsInBounds(OutCell);
}

FVector UDungeonGridSubsystem::CellToWorld(const FIntPoint& Cell, float ZOffset) const
{
	const FVector2f Center = Grid.CellCenter(Cell);
	return FVector(Center.X, Center.Y, FloorAt(Center) + ZOffset);
}

bool UDungeonGridSubsystem::RayToFloor(const FVector& RayOrigin, const FVector& RayDirection, FVector& OutHit) const
{
	if (FMath::IsNearlyZero(RayDirection.Z))
	{
		return false;
	}

	if (FloorSections.IsEmpty() && Grid.IsInitialized())
	{
		const TArray<float>& Levels = Grid.GetHeightLevels();
		for (int32 Index = 0; Index < Levels.Num(); ++Index)
		{
			const float Level = Levels[RayDirection.Z < 0 ? Index : Levels.Num() - 1 - Index];
			const double Distance = (FloorZ + Level - RayOrigin.Z) / RayDirection.Z;
			const FVector Point = RayOrigin + RayDirection * Distance;
			const FIntPoint Cell = Grid.PosToCell(FVector2f(static_cast<float>(Point.X), static_cast<float>(Point.Y)));
			const int32 Node = Grid.DeckAt(Cell, Level);
			if (Distance >= 0 && Node != INDEX_NONE && Grid.IsWalkable(Node)
				&& (!Grid.HasDecks() || Grid.TopDeck(Cell) == Node))
			{
				OutHit = Point;
				return true;
			}
		}
	}

	// Top faces are sorted highest first, so downward camera rays hit the frontmost tread.
	for (int32 Index = 0; Index < FloorSections.Num(); ++Index)
	{
		const FBox& Section = FloorSections[RayDirection.Z < 0 ? Index : FloorSections.Num() - 1 - Index];
		const double Distance = (Section.Max.Z - RayOrigin.Z) / RayDirection.Z;
		const FVector Point = RayOrigin + RayDirection * Distance;
		if (Distance >= 0 && Section.IsInsideOrOnXY(Point))
		{
			OutHit = Point;
			return true;
		}
	}
	const double T = (BuildPlaneZ - RayOrigin.Z) / RayDirection.Z;
	if (T < 0.0)
	{
		return false;
	}

	OutHit = RayOrigin + RayDirection * T;
	return true;
}

void UDungeonGridSubsystem::DrawDebugGrid(const FIntPoint& CenterCell, int32 Radius) const
{
	UWorld* World = GetWorld();
	if (!World || !Grid.IsInitialized())
	{
		return;
	}

	const float CellSize = Grid.GetCellSize();
	for (int32 DY = -Radius; DY <= Radius; ++DY)
	{
		for (int32 DX = -Radius; DX <= Radius; ++DX)
		{
			const FIntPoint Cell(CenterCell.X + DX, CenterCell.Y + DY);
			if (!Grid.IsInBounds(Cell))
			{
				continue;
			}

			FColor Color = FColor(80, 80, 80);
			if (Grid.IsWalkable(Cell))
			{
				Color = FColor(60, 160, 60);
			}
			else if (Grid.GetCell(Grid.ToIndex(Cell)).HasFlag(EDungeonCellFlags::Destructible))
			{
				Color = FColor(200, 140, 40);
			}

			DrawDebugBox(World, CellToWorld(Cell, 2.f), FVector(CellSize * 0.5f, CellSize * 0.5f, 1.f), Color, false, -1.f, 0, 2.f);
		}
	}
}
