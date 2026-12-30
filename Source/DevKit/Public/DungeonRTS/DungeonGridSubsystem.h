#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DungeonRTS/DungeonGrid.h"
#include "DungeonRTS/DungeonSettings.h"
#include "DungeonGridSubsystem.generated.h"

/**
 * Owns the dungeon grid for a world: lifetime, initialisation, world/cell conversion and debug drawing.
 * Mutation goes through FDungeonGrid's controlled API (normally via simulation commands), never directly
 * from gameplay code.
 */
UCLASS()
class DEVKIT_API UDungeonGridSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;

	/** (Re)creates an empty grid. WorldOrigin is the outer corner of cell (0,0) and sets the floor height. */
	void InitializeGrid(const FDungeonSimSettings& Settings, const FVector& WorldOrigin);

	FDungeonGrid& GetGrid() { return Grid; }
	const FDungeonGrid& GetGrid() const { return Grid; }

	UFUNCTION(BlueprintPure, Category = "Dungeon|Grid")
	bool IsGridReady() const { return Grid.IsInitialized(); }

	UFUNCTION(BlueprintPure, Category = "Dungeon|Grid")
	float GetFloorZ() const { return FloorZ; }

	void SetFloorSections(const TArray<FBox>& Sections);
	float GetBaseZ() const { return FloorZ; }

	/** Plane the cursor lands on over empty rock, so building on a raised level lines up. */
	void SetBuildPlaneZ(float Z) { BuildPlaneZ = Z; }

	float FloorAt(const FVector2f& Position) const;

	UFUNCTION(BlueprintPure, Category = "Dungeon|Grid")
	bool WorldToCell(const FVector& WorldLocation, FIntPoint& OutCell) const;

	UFUNCTION(BlueprintPure, Category = "Dungeon|Grid")
	FVector CellToWorld(const FIntPoint& Cell, float ZOffset = 0.f) const;

	/** Pick the nearest slab or stair tread, falling back to the base plane outside the layout. */
	bool RayToFloor(const FVector& RayOrigin, const FVector& RayDirection, FVector& OutHit) const;

	/** Draws grid lines and walkability around a centre cell. Cheap enough to call every frame while debugging. */
	void DrawDebugGrid(const FIntPoint& CenterCell, int32 Radius) const;

private:
	FDungeonGrid Grid;
	TArray<FBox> FloorSections;
	float BuildPlaneZ = 0.f;
	float FloorZ = 0.f;
};
