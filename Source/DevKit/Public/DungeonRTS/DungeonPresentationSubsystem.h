#pragma once

#include "CoreMinimal.h"
#include "InstanceDataTypes.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "DungeonRTS/DungeonTypes.h"
#include "DungeonPresentationSubsystem.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UAnimSequenceBase;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMesh;
class UDungeonSimulationSubsystem;
class FDungeonSimulation;
struct FDungeonEvent;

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
	bool IsKeepClosed() const { return bKeepClosed; }
	void SetKeepClosed(bool bClosed, const FDungeonSimulation& Sim);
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
		Gate,
		GateOpen,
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

		// Skeletal units only; cylinder units use Group and Instance.
		TWeakObjectPtr<USkeletalMeshComponent> Skeletal;
		TWeakObjectPtr<UAnimSequenceBase> Playing;
		float LastCooldown = 0.f;
		float AttackElapsed = 0.f;
		float AttackDuration = 0.f;
		float LastHealth = 0.f;
		float HitElapsed = 0.f;
		float HitDuration = 0.f;
	};

	/** A dead skeletal unit, detached from its slot until the death clip has been seen. */
	struct FCorpseVisual
	{
		TWeakObjectPtr<USkeletalMeshComponent> Skeletal;
		float Remaining = 0.f;
	};

	/** Loaded art per definition index. Mesh is null for cylinder units. */
	struct FSkeletalArt
	{
		USkeletalMesh* Mesh = nullptr;
		UAnimSequenceBase* Idle = nullptr;
		UAnimSequenceBase* Move = nullptr;
		UAnimSequenceBase* Attack = nullptr;
		UAnimSequenceBase* Hit = nullptr;
		UAnimSequenceBase* Death = nullptr;
		UMaterialInterface* Material = nullptr;
		float YawOffset = 0.f;
		float ReferenceHeight = 0.f;
	};

	UMaterialInstanceDynamic* GetMaterial(const FName& Key, const FLinearColor& Color);
	UInstancedStaticMeshComponent* CreateInstancedComponent(const FName& Name, UStaticMesh* Mesh, UMaterialInterface* Material, bool bMovable);
	UInstancedStaticMeshComponent* GetChunkComponent(int32 ChunkIndex, EChunkLayer Layer);

	void RebuildChunk(int32 ChunkIndex);
	void UpdateUnits(float DeltaTime);
	void LoadSkeletalArt(const FDungeonSimulation& Sim);
	void UpdateSkeletalUnit(const FDungeonSimulation& Sim, int32 Slot, const FSkeletalArt& Art, float FloorZ, float DeltaTime, float TimeScale);
	void UpdateProjectiles();
	void UpdateCorpses(float DeltaTime, float TimeScale);
	void HandleDungeonEvent(const FDungeonEvent& Event);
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

	/** One draw call per side: [0] the player's arrows, [1] the invaders'. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> ArrowComponents[2];

	/** Instance transforms, reused every frame. Instances are never removed, only hidden at zero scale. */
	TArray<FTransform> ArrowTransforms[2];
	/** Instances that were visible last frame. */
	int32 VisibleArrows[2] = {0, 0};

	TArray<FUnitVisualGroup> UnitGroups;
	TArray<FSlotVisual> SlotVisuals;
	TArray<FSkeletalArt> SkeletalArt;
	TArray<FCorpseVisual> Corpses;

	/** Keeps the assets referenced by SkeletalArt alive. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> SkeletalAssets;
	TSet<int32> PendingChunks;
	int32 RenderedRooms = 0;
	struct FRoomPart
	{
		int32 Material;
		FPrimitiveInstanceId Id;
	};
	TArray<TArray<FRoomPart>> RoomParts;
	TArray<FRoomPart> SceneryParts;
	TArray<FRoomPart> GateParts;
	FIntPoint SceneryMin = FIntPoint::ZeroValue;
	FIntPoint SceneryMax = FIntPoint::ZeroValue;
	float SceneryGround = 0.f;
	void RemoveParts(TArray<FRoomPart>& Parts);
	bool bKeepClosed = false;
	void DrawKeep(const FDungeonSimulation& Sim, const FVector& Center, float Step, float Ground);
	void UpdateRooms(const FDungeonSimulation& Sim);
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> RoomMeshes;

	int32 StatInstanceCount = 0;
	bool bBuilt = false;
};
