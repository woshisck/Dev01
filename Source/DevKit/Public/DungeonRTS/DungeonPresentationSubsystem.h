#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "DungeonRTS/DungeonTypes.h"
#include "DungeonPresentationSubsystem.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UDungeonSimulationSubsystem;
class FDungeonSimulation;

/** Holder for every runtime-created visual component. Has no logic of its own. */
UCLASS(NotPlaceable)
class DEVKIT_API ADungeonVisualRoot : public AActor
{
	GENERATED_BODY()

public:
	ADungeonVisualRoot();
};

/**
 * Turns simulation state into pictures and never feeds anything back. Dungeon geometry is chunked
 * instanced meshes rebuilt only when the grid marks a chunk dirty; units are pooled instances whose
 * transforms are interpolated between the last two simulation steps. No actor per tile or per unit.
 *
 * Uses engine basic shapes with tinted dynamic materials as placeholder art.
 */
UCLASS()
class DEVKIT_API UDungeonPresentationSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual bool IsTickable() const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Spawns the visual root, lights and materials. Call after the simulation has started. */
	bool BuildVisuals();
	void ClearVisuals();

	/** Interpolated world position of a unit, at the height of its feet. False for stale handles. */
	bool GetUnitRenderPosition(const FUnitHandle& Handle, FVector& OutPosition) const;

	int32 GetVisibleInstanceCount() const { return StatInstanceCount; }

private:
	enum class EChunkLayer : uint8
	{
		DirtFloor,
		StoneFloor,
		Rock,
		ReinforcedRock,
		Designated,
		Wall,
		ReinforcedWall,
		Trap,
		TrapRevealed,
		Relic,
		Treasure,
		Entrance,
		Lair,
		Count
	};

	struct FUnitVisualGroup
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Component;
		TArray<FTransform> Mirror;
		TArray<int32> FreeInstances;
		bool bDirty = false;
	};

	struct FSlotVisual
	{
		int32 Group = INDEX_NONE;
		int32 Instance = INDEX_NONE;
		uint32 Generation = 0;
	};

	UMaterialInstanceDynamic* GetMaterial(const FName& Key, const FLinearColor& Color);
	UInstancedStaticMeshComponent* CreateInstancedComponent(const FName& Name, UStaticMesh* Mesh, UMaterialInterface* Material, bool bMovable);
	UInstancedStaticMeshComponent* GetChunkComponent(int32 ChunkIndex, EChunkLayer Layer);

	void RebuildChunk(int32 ChunkIndex);
	void UpdateUnits();
	void UpdateProjectiles();
	void ReleaseSlotVisual(int32 Slot);
	int32 AcquireInstance(FUnitVisualGroup& Group, const FTransform& Initial);

	UPROPERTY(Transient)
	TObjectPtr<ADungeonVisualRoot> VisualRoot;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UMaterialInstanceDynamic>> Materials;

	/** ChunkCount * EChunkLayer::Count entries, created on first use. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> ChunkComponents;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> ProjectileComponent;

	TArray<FUnitVisualGroup> UnitGroups;
	TArray<FSlotVisual> SlotVisuals;
	TSet<int32> PendingChunks;

	int32 StatInstanceCount = 0;
	bool bBuilt = false;
};
