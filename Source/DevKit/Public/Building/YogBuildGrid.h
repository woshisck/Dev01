#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YogBuildGrid.generated.h"

class AYogBuildingBase;

/**
 * Map-placed build area. The actor location is the outer corner of cell (0,0); cells extend
 * along the actor's local +X / +Y. Yaw is supported, pitch/roll and scale are ignored.
 *
 * Owns cell occupancy only. Spawning, previews and input live in UYogBuildPlacementComponent.
 * Several grids may exist in one map; the placement component picks the one under the cursor.
 */
UCLASS()
class DEVKIT_API AYogBuildGrid : public AActor
{
	GENERATED_BODY()

public:
	AYogBuildGrid();

	/** Cell count along local X (columns) and local Y (rows). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1", UIMin = "1"))
	FIntPoint GridSize = FIntPoint(20, 20);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "10.0", UIMin = "10.0", Units = "cm"))
	float CellSize = 100.f;

	/** Cells nothing may be built on (props, paths, holes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	TArray<FIntPoint> BlockedCells;

	/** Reject placements whose footprint overlaps a pawn (player or enemy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Validation")
	bool bRejectOverlappingPawns = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid|Validation", meta = (ClampMin = "1.0", EditCondition = "bRejectOverlappingPawns", Units = "cm"))
	float PawnCheckHalfHeight = 100.f;

	UPROPERTY(EditAnywhere, Category = "Grid|Debug")
	bool bDrawGridInEditor = true;

	/** The placement component draws the grid while placing; this keeps it visible all the time. */
	UPROPERTY(EditAnywhere, Category = "Grid|Debug")
	bool bAlwaysDrawGridInGame = false;

	UFUNCTION(BlueprintPure, Category = "Grid")
	FIntPoint WorldToCell(const FVector& WorldLocation) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector CellToWorldCenter(const FIntPoint& Cell) const;

	/** World centre of the Size block whose minimum cell is Anchor. */
	UFUNCTION(BlueprintPure, Category = "Grid")
	FVector GetAreaWorldCenter(const FIntPoint& Anchor, const FIntPoint& Size) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	bool IsCellInBounds(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	bool IsAreaInBounds(const FIntPoint& Anchor, const FIntPoint& Size) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	bool ContainsWorldLocation(const FVector& WorldLocation) const;

	/** Bounds, blocked cells, occupied cells and (optionally) pawn overlap. */
	UFUNCTION(BlueprintPure, Category = "Grid")
	bool CanPlaceArea(const FIntPoint& Anchor, const FIntPoint& Size) const;

	UFUNCTION(BlueprintPure, Category = "Grid")
	AYogBuildingBase* GetBuildingAtCell(const FIntPoint& Cell) const;

	/** Intersects a world ray with the grid plane. False when parallel or behind the origin. */
	bool IntersectRay(const FVector& RayOrigin, const FVector& RayDirection, FVector& OutHit) const;

	/** Rotation a building should take for the given 90-degree step count. */
	FRotator GetBuildingRotation(int32 RotationSteps) const;

	/** Claims the cells. Fails without side effects if any cell is unavailable. */
	bool RegisterBuilding(AYogBuildingBase* Building, const FIntPoint& Anchor, const FIntPoint& Size);

	void ReleaseBuilding(AYogBuildingBase* Building);

	void DrawGrid(float Duration = 0.f) const;
	void DrawArea(const FIntPoint& Anchor, const FIntPoint& Size, const FColor& Color, float Duration = 0.f) const;

	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Grid")
	TObjectPtr<USceneComponent> SceneRoot;

private:
	bool IsCellBlocked(const FIntPoint& Cell) const;
	FVector LocalToWorld(const FVector& Local) const;

	TSet<FIntPoint> BlockedCellSet;
	TMap<FIntPoint, TWeakObjectPtr<AYogBuildingBase>> OccupiedCells;
};
