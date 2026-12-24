#include "DungeonRTS/DungeonPresentationSubsystem.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"

// Placeholder proportions in centimetres.
static const float DungeonRockHeight = 260.f;
static const float DungeonWallHeight = 180.f;
static const float DungeonReinforcedWallHeight = 220.f;
static const int32 DungeonMaxChunkRebuildsPerFrame = 12;

ADungeonVisualRoot::ADungeonVisualRoot()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// Static chunk meshes refuse to attach to a movable parent. The root never moves; movable children are fine under it.
	RootComponent->SetMobility(EComponentMobility::Static);
}

bool UDungeonPresentationSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UDungeonPresentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// The simulation must tick before presentation so interpolation uses this frame's accumulator.
	Collection.InitializeDependency<UDungeonSimulationSubsystem>();
	Collection.InitializeDependency<UDungeonGridSubsystem>();
	Super::Initialize(Collection);
}

void UDungeonPresentationSubsystem::Deinitialize()
{
	ClearVisuals();
	Super::Deinitialize();
}

bool UDungeonPresentationSubsystem::IsTickable() const
{
	return bBuilt && Super::IsTickable();
}

TStatId UDungeonPresentationSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDungeonPresentationSubsystem, STATGROUP_Tickables);
}

UMaterialInstanceDynamic* UDungeonPresentationSubsystem::GetMaterial(const FName& Key, const FLinearColor& Color)
{
	if (TObjectPtr<UMaterialInstanceDynamic>* Existing = Materials.Find(Key))
	{
		return Existing->Get();
	}

	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, this);
	if (Instance)
	{
		// BasicShapeMaterial exposes "Color"; setting an unknown name is harmless, so cover the common alternative too.
		Instance->SetVectorParameterValue(TEXT("Color"), Color);
		Instance->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Materials.Add(Key, Instance);
	}
	return Instance;
}

UInstancedStaticMeshComponent* UDungeonPresentationSubsystem::CreateInstancedComponent(const FName& Name, UStaticMesh* Mesh, UMaterialInterface* Material, bool bMovable)
{
	if (!VisualRoot || !Mesh)
	{
		return nullptr;
	}

	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(VisualRoot, Name);
	Component->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
	Component->SetStaticMesh(Mesh);
	if (Material)
	{
		Component->SetMaterial(0, Material);
	}
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	Component->SetupAttachment(VisualRoot->GetRootComponent());
	Component->RegisterComponent();
	return Component;
}

bool UDungeonPresentationSubsystem::BuildVisuals()
{
	UWorld* World = GetWorld();
	UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
	UDungeonGridSubsystem* GridSubsystem = World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
	if (!World || !SimSubsystem || !SimSubsystem->IsRunning() || !GridSubsystem)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Cannot build dungeon visuals before the simulation is running"));
		return false;
	}

	ClearVisuals();

	CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!CubeMesh || !CylinderMesh || !SphereMesh)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Engine basic shapes are missing; dungeon visuals cannot be built"));
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	VisualRoot = World->SpawnActor<ADungeonVisualRoot>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!VisualRoot)
	{
		return false;
	}

	// Two opposed directional lights: a key light and a dim fill, so the view needs no lighting in the map.
	// Distinct ForwardShadingPriority values stop the renderer warning that several directional lights compete
	// for the single forward-shading slot.
	const auto AddLight = [this](const TCHAR* Name, const FRotator& Rotation, float Intensity, int32 ForwardPriority, bool bCastShadows)
	{
		UDirectionalLightComponent* Light = NewObject<UDirectionalLightComponent>(VisualRoot, Name);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensity(Intensity);
		Light->ForwardShadingPriority = ForwardPriority;
		Light->SetCastShadows(bCastShadows);
		Light->SetupAttachment(VisualRoot->GetRootComponent());
		Light->SetRelativeRotation(Rotation);
		Light->RegisterComponent();
	};
	AddLight(TEXT("KeyLight"), FRotator(-55.f, 35.f, 0.f), 7.f, 1, true);
	AddLight(TEXT("FillLight"), FRotator(-35.f, 215.f, 0.f), 2.f, 0, false);

	ProjectileComponent = CreateInstancedComponent(TEXT("Projectiles"), SphereMesh, GetMaterial(TEXT("Projectile"), FLinearColor(1.f, 0.9f, 0.4f)), true);
	ProjectileComponent->SetCastShadow(false);

	const FDungeonSimulation* Sim = SimSubsystem->GetSimulation();
	const int32 ChunkCount = Sim->Grid.GetChunkCount();
	ChunkComponents.Reset();
	ChunkComponents.SetNumZeroed(ChunkCount * static_cast<int32>(EChunkLayer::Count));

	UnitGroups.Reset();
	UnitGroups.SetNum(Sim->Definitions.Num());
	SlotVisuals.Reset();

	PendingChunks.Reset();
	for (int32 ChunkIndex = 0; ChunkIndex < ChunkCount; ++ChunkIndex)
	{
		PendingChunks.Add(ChunkIndex);
	}

	bBuilt = true;
	return true;
}

void UDungeonPresentationSubsystem::ClearVisuals()
{
	bBuilt = false;
	if (IsValid(VisualRoot))
	{
		VisualRoot->Destroy();
	}
	VisualRoot = nullptr;

	ChunkComponents.Reset();
	ProjectileComponent = nullptr;
	UnitGroups.Reset();
	SlotVisuals.Reset();
	PendingChunks.Reset();
	Materials.Reset();
}

UInstancedStaticMeshComponent* UDungeonPresentationSubsystem::GetChunkComponent(int32 ChunkIndex, EChunkLayer Layer)
{
	const int32 Index = ChunkIndex * static_cast<int32>(EChunkLayer::Count) + static_cast<int32>(Layer);
	if (!ChunkComponents.IsValidIndex(Index))
	{
		return nullptr;
	}
	if (ChunkComponents[Index])
	{
		return ChunkComponents[Index];
	}

	UStaticMesh* Mesh = CubeMesh;
	FLinearColor Color = FLinearColor::White;
	FName Key;
	switch (Layer)
	{
	case EChunkLayer::DirtFloor:
		Key = TEXT("DirtFloor");
		Color = FLinearColor(0.32f, 0.22f, 0.12f);
		break;
	case EChunkLayer::StoneFloor:
		Key = TEXT("StoneFloor");
		Color = FLinearColor(0.38f, 0.38f, 0.42f);
		break;
	case EChunkLayer::Rock:
		Key = TEXT("Rock");
		Color = FLinearColor(0.12f, 0.11f, 0.1f);
		break;
	case EChunkLayer::ReinforcedRock:
		Key = TEXT("ReinforcedRock");
		Color = FLinearColor(0.04f, 0.04f, 0.07f);
		break;
	case EChunkLayer::Designated:
		Key = TEXT("Designated");
		Color = FLinearColor(0.85f, 0.4f, 0.05f);
		break;
	case EChunkLayer::Wall:
		Key = TEXT("Wall");
		Color = FLinearColor(0.55f, 0.45f, 0.3f);
		break;
	case EChunkLayer::ReinforcedWall:
		Key = TEXT("ReinforcedWall");
		Color = FLinearColor(0.35f, 0.35f, 0.55f);
		break;
	case EChunkLayer::Trap:
		Key = TEXT("Trap");
		Color = FLinearColor(0.5f, 0.08f, 0.08f);
		break;
	case EChunkLayer::TrapRevealed:
		Key = TEXT("TrapRevealed");
		Color = FLinearColor(1.f, 0.2f, 0.1f);
		break;
	case EChunkLayer::Relic:
		Key = TEXT("Relic");
		Color = FLinearColor(0.2f, 0.8f, 1.f);
		Mesh = SphereMesh;
		break;
	case EChunkLayer::Treasure:
		Key = TEXT("Treasure");
		Color = FLinearColor(1.f, 0.85f, 0.1f);
		break;
	case EChunkLayer::Entrance:
		Key = TEXT("Entrance");
		Color = FLinearColor(0.1f, 0.9f, 0.2f);
		break;
	case EChunkLayer::Lair:
	default:
		Key = TEXT("Lair");
		Color = FLinearColor(0.2f, 0.3f, 1.f);
		break;
	}

	const FName ComponentName(*FString::Printf(TEXT("Chunk%d_%s"), ChunkIndex, *Key.ToString()));
	UInstancedStaticMeshComponent* Component = CreateInstancedComponent(ComponentName, Mesh, GetMaterial(Key, Color), false);
	ChunkComponents[Index] = Component;
	return Component;
}

void UDungeonPresentationSubsystem::RebuildChunk(int32 ChunkIndex)
{
	UWorld* World = GetWorld();
	UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	const UDungeonGridSubsystem* GridSubsystem = World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
	if (!Sim || !GridSubsystem)
	{
		return;
	}

	const FDungeonGrid& Grid = Sim->Grid;
	const float FloorZ = GridSubsystem->GetFloorZ();
	const float CellScale = Grid.GetCellSize() / 100.f;

	for (int32 Layer = 0; Layer < static_cast<int32>(EChunkLayer::Count); ++Layer)
	{
		const int32 Index = ChunkIndex * static_cast<int32>(EChunkLayer::Count) + Layer;
		if (ChunkComponents.IsValidIndex(Index) && ChunkComponents[Index])
		{
			ChunkComponents[Index]->ClearInstances();
		}
	}

	TArray<FTransform> Buckets[static_cast<int32>(EChunkLayer::Count)];

	FIntPoint Min;
	FIntPoint MaxExclusive;
	Grid.GetChunkCellRange(ChunkIndex, Min, MaxExclusive);

	const auto IsOpenAt = [&Grid](int32 X, int32 Y)
	{
		return Grid.IsInBounds(X, Y) && Grid.GetCell(Grid.ToIndex(X, Y)).HasFlag(EDungeonCellFlags::Walkable);
	};

	for (int32 Y = Min.Y; Y < MaxExclusive.Y; ++Y)
	{
		for (int32 X = Min.X; X < MaxExclusive.X; ++X)
		{
			const int32 CellIndex = Grid.ToIndex(X, Y);
			const FDungeonGridCell& Cell = Grid.GetCell(CellIndex);
			const FVector2f Center = Grid.CellCenter(FIntPoint(X, Y));
			const EDungeonTerrainType Terrain = Cell.GetTerrain();

			const auto Add = [&](EChunkLayer Layer, float Height, float WidthScale, float ZBottom)
			{
				const FVector Location(Center.X, Center.Y, FloorZ + ZBottom + Height * 0.5f);
				const FVector Scale(CellScale * WidthScale, CellScale * WidthScale, Height / 100.f);
				Buckets[static_cast<int32>(Layer)].Add(FTransform(FRotator::ZeroRotator, Location, Scale));
			};

			switch (Terrain)
			{
			case EDungeonTerrainType::DirtFloor:
			case EDungeonTerrainType::Bridge:
			case EDungeonTerrainType::Ramp:
				Add(EChunkLayer::DirtFloor, 10.f, 0.98f, -10.f);
				break;
			case EDungeonTerrainType::StoneFloor:
				Add(EChunkLayer::StoneFloor, 10.f, 0.98f, -10.f);
				break;
			case EDungeonTerrainType::SolidRock:
			case EDungeonTerrainType::ReinforcedRock:
			{
				// Buried rock is invisible from the camera, so only rock touching open floor gets an instance.
				bool bTouchesOpen = false;
				for (int32 DY = -1; DY <= 1 && !bTouchesOpen; ++DY)
				{
					for (int32 DX = -1; DX <= 1; ++DX)
					{
						if ((DX != 0 || DY != 0) && IsOpenAt(X + DX, Y + DY))
						{
							bTouchesOpen = true;
							break;
						}
					}
				}
				if (bTouchesOpen)
				{
					const EChunkLayer Layer = Terrain == EDungeonTerrainType::ReinforcedRock
						? EChunkLayer::ReinforcedRock
						: (Cell.HasFlag(EDungeonCellFlags::Claimed) ? EChunkLayer::Designated : EChunkLayer::Rock);
					Add(Layer, DungeonRockHeight, 1.f, 0.f);
				}
				break;
			}
			default:
				break;
			}

			if (const FDungeonStructure* Structure = Sim->Structures.Find(Cell.StructureID))
			{
				switch (Structure->Type)
				{
				case EDungeonStructureType::Wall:
					Add(EChunkLayer::Wall, DungeonWallHeight, 0.9f, 0.f);
					break;
				case EDungeonStructureType::ReinforcedWall:
					Add(EChunkLayer::ReinforcedWall, DungeonReinforcedWallHeight, 0.92f, 0.f);
					break;
				case EDungeonStructureType::Trap:
					Add(Structure->bRevealed ? EChunkLayer::TrapRevealed : EChunkLayer::Trap, 6.f, 0.6f, 0.f);
					break;
				case EDungeonStructureType::Relic:
				{
					const FVector Location(Center.X, Center.Y, FloorZ + 100.f);
					Buckets[static_cast<int32>(EChunkLayer::Relic)].Add(FTransform(FRotator::ZeroRotator, Location, FVector(1.1f, 1.1f, 1.1f)));
					break;
				}
				case EDungeonStructureType::Treasure:
					Add(EChunkLayer::Treasure, 45.f, 0.5f, 0.f);
					break;
				default:
					break;
				}
			}

			if (CellIndex == Sim->Layout.EntranceCell)
			{
				Add(EChunkLayer::Entrance, 4.f, 0.8f, 0.f);
			}
			else if (CellIndex == Sim->Layout.LairCell)
			{
				Add(EChunkLayer::Lair, 4.f, 0.8f, 0.f);
			}
		}
	}

	for (int32 Layer = 0; Layer < static_cast<int32>(EChunkLayer::Count); ++Layer)
	{
		if (Buckets[Layer].Num() == 0)
		{
			continue;
		}

		if (UInstancedStaticMeshComponent* Component = GetChunkComponent(ChunkIndex, static_cast<EChunkLayer>(Layer)))
		{
			Component->AddInstances(Buckets[Layer], false, true, false);
		}
	}
}

int32 UDungeonPresentationSubsystem::AcquireInstance(FUnitVisualGroup& Group, const FTransform& Initial)
{
	if (Group.FreeInstances.Num() > 0)
	{
		return Group.FreeInstances.Pop(EAllowShrinking::No);
	}

	Group.Mirror.Add(Initial);
	return Group.Component->AddInstance(Initial, true);
}

void UDungeonPresentationSubsystem::ReleaseSlotVisual(int32 Slot)
{
	FSlotVisual& Visual = SlotVisuals[Slot];
	if (Visual.Group == INDEX_NONE || !UnitGroups.IsValidIndex(Visual.Group))
	{
		Visual = FSlotVisual();
		return;
	}

	FUnitVisualGroup& Group = UnitGroups[Visual.Group];
	if (Group.Mirror.IsValidIndex(Visual.Instance))
	{
		// Zero scale hides the pooled instance until it is reused.
		Group.Mirror[Visual.Instance] = FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector::ZeroVector);
		Group.FreeInstances.Add(Visual.Instance);
		Group.bDirty = true;
	}
	Visual = FSlotVisual();
}

void UDungeonPresentationSubsystem::UpdateUnits()
{
	UWorld* World = GetWorld();
	UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
	const UDungeonGridSubsystem* GridSubsystem = World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim || !GridSubsystem)
	{
		return;
	}

	const float Alpha = Sim->GetInterpolationAlpha();
	const float FloorZ = GridSubsystem->GetFloorZ();
	const FDungeonUnitStorage& Units = Sim->Units;

	if (SlotVisuals.Num() < Units.GetCapacity())
	{
		SlotVisuals.SetNum(Units.GetCapacity());
	}

	StatInstanceCount = 0;
	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		FSlotVisual& Visual = SlotVisuals[Slot];
		const bool bActive = Units.IsSlotActive(Slot);
		const uint32 Generation = Units.MakeHandle(Slot).Generation;

		if (Visual.Group != INDEX_NONE && (!bActive || Visual.Generation != Generation))
		{
			ReleaseSlotVisual(Slot);
		}
		if (!bActive)
		{
			continue;
		}

		const int32 DefIndex = Units.Brain[Slot].DefIndex;
		if (!UnitGroups.IsValidIndex(DefIndex))
		{
			continue;
		}

		FUnitVisualGroup& Group = UnitGroups[DefIndex];
		if (!Group.Component.IsValid())
		{
			const FDungeonUnitDefData& Def = Sim->Definitions[DefIndex];
			const FName Key(*FString::Printf(TEXT("Unit_%s"), *Def.ID.ToString()));
			Group.Component = CreateInstancedComponent(Key, CylinderMesh, GetMaterial(Key, Def.Color), true);
			if (!Group.Component.IsValid())
			{
				continue;
			}
		}

		const FUnitMovementData& Move = Units.Movement[Slot];
		const FVector2f Position = FMath::Lerp(Move.PrevPosition, Move.Position, Alpha);
		const FDungeonUnitDefData& Def = Sim->Definitions[DefIndex];
		const FVector Location(Position.X, Position.Y, FloorZ + Def.VisualSize.Z * 0.5f);
		const FVector Scale(Def.VisualSize.X / 100.f, Def.VisualSize.Y / 100.f, Def.VisualSize.Z / 100.f);
		const FTransform Transform(FRotator(0.f, Move.FacingYaw, 0.f), Location, Scale);

		if (Visual.Group == INDEX_NONE)
		{
			Visual.Group = DefIndex;
			Visual.Generation = Generation;
			Visual.Instance = AcquireInstance(Group, Transform);
		}

		if (Group.Mirror.IsValidIndex(Visual.Instance))
		{
			Group.Mirror[Visual.Instance] = Transform;
			Group.bDirty = true;
		}
		++StatInstanceCount;
	}

	for (FUnitVisualGroup& Group : UnitGroups)
	{
		if (Group.bDirty && Group.Component.IsValid() && Group.Mirror.Num() > 0)
		{
			Group.Component->BatchUpdateInstancesTransforms(0, Group.Mirror, true, true, true);
		}
		Group.bDirty = false;
	}
}

void UDungeonPresentationSubsystem::UpdateProjectiles()
{
	UWorld* World = GetWorld();
	UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
	const UDungeonGridSubsystem* GridSubsystem = World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim || !GridSubsystem || !ProjectileComponent)
	{
		return;
	}

	const float Alpha = Sim->GetInterpolationAlpha();
	const float Z = GridSubsystem->GetFloorZ() + 90.f;

	TArray<FTransform> Transforms;
	for (const FDungeonProjectile& Projectile : Sim->Projectiles)
	{
		if (!Projectile.bActive)
		{
			continue;
		}
		const FVector2f Position = FMath::Lerp(Projectile.PrevPosition, Projectile.Position, Alpha);
		Transforms.Add(FTransform(FRotator::ZeroRotator, FVector(Position.X, Position.Y, Z), FVector(0.18f)));
	}

	ProjectileComponent->ClearInstances();
	if (Transforms.Num() > 0)
	{
		ProjectileComponent->AddInstances(Transforms, false, true, false);
	}
}

void UDungeonPresentationSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
	FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim)
	{
		return;
	}

	TArray<int32> Dirty;
	Sim->Grid.ConsumeDirtyVisualChunks(Dirty);
	for (const int32 ChunkIndex : Dirty)
	{
		PendingChunks.Add(ChunkIndex);
	}

	// Rebuilds are spread over frames so a large edit cannot cause a hitch.
	int32 Rebuilt = 0;
	for (auto It = PendingChunks.CreateIterator(); It && Rebuilt < DungeonMaxChunkRebuildsPerFrame; ++It)
	{
		RebuildChunk(*It);
		It.RemoveCurrent();
		++Rebuilt;
	}

	UpdateUnits();
	UpdateProjectiles();
}

bool UDungeonPresentationSubsystem::GetUnitRenderPosition(const FUnitHandle& Handle, FVector& OutPosition) const
{
	const UWorld* World = GetWorld();
	const UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr;
	const UDungeonGridSubsystem* GridSubsystem = World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim || !GridSubsystem || !Sim->Units.IsValid(Handle))
	{
		return false;
	}

	const FUnitMovementData& Move = Sim->Units.Movement[Handle.Index];
	const FVector2f Position = FMath::Lerp(Move.PrevPosition, Move.Position, Sim->GetInterpolationAlpha());
	OutPosition = FVector(Position.X, Position.Y, GridSubsystem->GetFloorZ());
	return true;
}
