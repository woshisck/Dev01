#include "Building/YogBuildGrid.h"

#include "Building/YogBuildingBase.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

AYogBuildGrid::AYogBuildGrid()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetMobility(EComponentMobility::Static);
	RootComponent = SceneRoot;
}

void AYogBuildGrid::BeginPlay()
{
	Super::BeginPlay();

	BlockedCellSet = TSet<FIntPoint>(BlockedCells);
	OccupiedCells.Reset();
	SetActorTickEnabled(bAlwaysDrawGridInGame);
}

bool AYogBuildGrid::ShouldTickIfViewportsOnly() const
{
	return bDrawGridInEditor;
}

void AYogBuildGrid::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const bool bDraw = World->IsGameWorld() ? bAlwaysDrawGridInGame : bDrawGridInEditor;
	if (bDraw)
	{
		DrawGrid();
	}
}

FVector AYogBuildGrid::LocalToWorld(const FVector& Local) const
{
	return GetActorTransform().TransformPositionNoScale(Local);
}

FIntPoint AYogBuildGrid::WorldToCell(const FVector& WorldLocation) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(WorldLocation);
	return FIntPoint(FMath::FloorToInt(Local.X / CellSize), FMath::FloorToInt(Local.Y / CellSize));
}

FVector AYogBuildGrid::CellToWorldCenter(const FIntPoint& Cell) const
{
	return GetAreaWorldCenter(Cell, FIntPoint(1, 1));
}

FVector AYogBuildGrid::GetAreaWorldCenter(const FIntPoint& Anchor, const FIntPoint& Size) const
{
	const FVector Local((Anchor.X + Size.X * 0.5f) * CellSize, (Anchor.Y + Size.Y * 0.5f) * CellSize, 0.f);
	return LocalToWorld(Local);
}

bool AYogBuildGrid::IsCellInBounds(const FIntPoint& Cell) const
{
	return Cell.X >= 0 && Cell.Y >= 0 && Cell.X < GridSize.X && Cell.Y < GridSize.Y;
}

bool AYogBuildGrid::IsAreaInBounds(const FIntPoint& Anchor, const FIntPoint& Size) const
{
	if (Size.X <= 0 || Size.Y <= 0)
	{
		return false;
	}
	return IsCellInBounds(Anchor) && IsCellInBounds(Anchor + Size - FIntPoint(1, 1));
}

bool AYogBuildGrid::ContainsWorldLocation(const FVector& WorldLocation) const
{
	return IsCellInBounds(WorldToCell(WorldLocation));
}

bool AYogBuildGrid::IsCellBlocked(const FIntPoint& Cell) const
{
	// BlockedCellSet is only built at BeginPlay; fall back to the authored array for editor-time calls.
	return HasActorBegunPlay() ? BlockedCellSet.Contains(Cell) : BlockedCells.Contains(Cell);
}

bool AYogBuildGrid::CanPlaceArea(const FIntPoint& Anchor, const FIntPoint& Size) const
{
	if (!IsAreaInBounds(Anchor, Size))
	{
		return false;
	}

	for (int32 X = Anchor.X; X < Anchor.X + Size.X; ++X)
	{
		for (int32 Y = Anchor.Y; Y < Anchor.Y + Size.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (IsCellBlocked(Cell))
			{
				return false;
			}
			if (const TWeakObjectPtr<AYogBuildingBase>* Occupant = OccupiedCells.Find(Cell))
			{
				if (Occupant->IsValid())
				{
					return false;
				}
			}
		}
	}

	if (bRejectOverlappingPawns)
	{
		const UWorld* World = GetWorld();
		if (World)
		{
			// Shrink by 1cm so a pawn standing exactly on a shared edge does not block the neighbour.
			const FVector HalfExtent(FMath::Max(Size.X * CellSize * 0.5f - 1.f, 1.f),
			                         FMath::Max(Size.Y * CellSize * 0.5f - 1.f, 1.f),
			                         PawnCheckHalfHeight);
			const FVector Center = GetAreaWorldCenter(Anchor, Size) + GetActorUpVector() * PawnCheckHalfHeight;
			const FCollisionObjectQueryParams ObjectParams(ECC_Pawn);
			FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(YogBuildGridPawnCheck), false, this);
			if (World->OverlapAnyTestByObjectType(Center, GetActorQuat(), ObjectParams, FCollisionShape::MakeBox(HalfExtent), QueryParams))
			{
				return false;
			}
		}
	}

	return true;
}

AYogBuildingBase* AYogBuildGrid::GetBuildingAtCell(const FIntPoint& Cell) const
{
	const TWeakObjectPtr<AYogBuildingBase>* Occupant = OccupiedCells.Find(Cell);
	return Occupant ? Occupant->Get() : nullptr;
}

bool AYogBuildGrid::IntersectRay(const FVector& RayOrigin, const FVector& RayDirection, FVector& OutHit) const
{
	const FVector PlaneNormal = GetActorUpVector();
	const float Denominator = FVector::DotProduct(RayDirection, PlaneNormal);
	if (FMath::Abs(Denominator) <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const float T = FVector::DotProduct(GetActorLocation() - RayOrigin, PlaneNormal) / Denominator;
	if (T < 0.f)
	{
		return false;
	}

	OutHit = RayOrigin + RayDirection * T;
	return true;
}

FRotator AYogBuildGrid::GetBuildingRotation(int32 RotationSteps) const
{
	return FRotator(0.f, GetActorRotation().Yaw + 90.f * RotationSteps, 0.f);
}

bool AYogBuildGrid::RegisterBuilding(AYogBuildingBase* Building, const FIntPoint& Anchor, const FIntPoint& Size)
{
	if (!IsValid(Building) || !CanPlaceArea(Anchor, Size))
	{
		return false;
	}

	for (int32 X = Anchor.X; X < Anchor.X + Size.X; ++X)
	{
		for (int32 Y = Anchor.Y; Y < Anchor.Y + Size.Y; ++Y)
		{
			OccupiedCells.Add(FIntPoint(X, Y), Building);
		}
	}
	return true;
}

void AYogBuildGrid::ReleaseBuilding(AYogBuildingBase* Building)
{
	for (auto It = OccupiedCells.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsValid() || It.Value().Get() == Building)
		{
			It.RemoveCurrent();
		}
	}
}

void AYogBuildGrid::DrawGrid(float Duration) const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	static const FColor LineColor(255, 255, 255, 96);
	const float Lift = 2.f;
	const float SizeX = GridSize.X * CellSize;
	const float SizeY = GridSize.Y * CellSize;

	for (int32 X = 0; X <= GridSize.X; ++X)
	{
		const float LocalX = X * CellSize;
		DrawDebugLine(World, LocalToWorld(FVector(LocalX, 0.f, Lift)), LocalToWorld(FVector(LocalX, SizeY, Lift)), LineColor, false, Duration);
	}
	for (int32 Y = 0; Y <= GridSize.Y; ++Y)
	{
		const float LocalY = Y * CellSize;
		DrawDebugLine(World, LocalToWorld(FVector(0.f, LocalY, Lift)), LocalToWorld(FVector(SizeX, LocalY, Lift)), LineColor, false, Duration);
	}

	for (const FIntPoint& Cell : BlockedCells)
	{
		DrawArea(Cell, FIntPoint(1, 1), FColor(40, 40, 40), Duration);
	}
#endif
}

void AYogBuildGrid::DrawArea(const FIntPoint& Anchor, const FIntPoint& Size, const FColor& Color, float Duration) const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector HalfExtent(Size.X * CellSize * 0.5f, Size.Y * CellSize * 0.5f, 1.f);
	const FVector Center = GetAreaWorldCenter(Anchor, Size) + GetActorUpVector() * 3.f;
	DrawDebugSolidBox(World, Center, HalfExtent, GetActorQuat(), Color.WithAlpha(64), false, Duration);
	DrawDebugBox(World, Center, HalfExtent, GetActorQuat(), Color, false, Duration);
#endif
}
