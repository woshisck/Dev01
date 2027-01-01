#include "DungeonRTS/DungeonPresentationSubsystem.h"
#include "DungeonRTS/DungeonCameraPawn.h"
#include "GameFramework/PlayerController.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "DungeonRTS/DungeonSettings.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"

// Placeholder proportions in centimetres.
static const float DungeonRockHeight = 260.f;
static const float DungeonWallHeight = 180.f;
static const float DungeonReinforcedWallHeight = 220.f;
static const int32 DungeonMaxChunkRebuildsPerFrame = 12;
static const float DungeonCorpseHoldSeconds = 2.f;
static const float DungeonMaxHitSeconds = 0.4f;
// A hit reaction may cut into an attack only once the strike itself has been shown.
static const float DungeonAttackUninterruptibleFraction = 0.5f;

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
	if (!SimSubsystem->GetSimulation()->Layout.bCastleInterior)
	{
		AddLight(TEXT("KeyLight"), FRotator(-55.f, 35.f, 0.f), 7.f, 1, true);
		AddLight(TEXT("FillLight"), FRotator(-35.f, 215.f, 0.f), 2.f, 0, false);
	}

	const FLinearColor ArrowColors[] = { FLinearColor(.55f, 1.f, .35f), FLinearColor(1.f, .5f, .15f) };
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FName Key = Side == 0 ? TEXT("ArrowsFriendly") : TEXT("ArrowsInvader");
		ArrowComponents[Side] = CreateInstancedComponent(Key, CubeMesh, GetMaterial(Key, ArrowColors[Side]), true);
		ArrowComponents[Side]->SetCastShadow(false);
		ArrowTransforms[Side].Reset();
		VisibleArrows[Side] = 0;
	}

	const FDungeonSimulation* Sim = SimSubsystem->GetSimulation();
	const int32 ChunkCount = Sim->Grid.GetChunkCount();
	ChunkComponents.Reset();
	ChunkComponents.SetNumZeroed(ChunkCount * static_cast<int32>(EChunkLayer::Count));

	UnitGroups.Reset();
	UnitGroups.SetNum(Sim->Definitions.Num());
	SlotVisuals.Reset();
	LoadSkeletalArt(*Sim);
	SimSubsystem->OnDungeonEvent.AddUObject(this, &UDungeonPresentationSubsystem::HandleDungeonEvent);

	PendingChunks.Reset();
	for (int32 ChunkIndex = 0; ChunkIndex < ChunkCount; ++ChunkIndex)
	{
		PendingChunks.Add(ChunkIndex);
	}

	bBuilt = true;
	if (!Sim->Layout.Rooms.IsEmpty())
		SetKeepClosed(!FParse::Param(FCommandLine::Get(), TEXT("CastleCutaway")), *Sim);
	return true;
}

void UDungeonPresentationSubsystem::ClearVisuals()
{
	bBuilt = false;
	UWorld* World = GetWorld();
	if (UDungeonSimulationSubsystem* SimSubsystem = World ? World->GetSubsystem<UDungeonSimulationSubsystem>() : nullptr)
	{
		SimSubsystem->OnDungeonEvent.RemoveAll(this);
	}
	Corpses.Reset();
	if (IsValid(VisualRoot))
	{
		VisualRoot->Destroy();
	}
	VisualRoot = nullptr;
	RenderedRooms = 0;
	bKeepClosed = false;
	RoomMeshes.Reset();
	RoomParts.Reset();
	SceneryParts.Reset();
	GateParts.Reset();

	ChunkComponents.Reset();
	ArrowComponents[0] = nullptr;
	ArrowComponents[1] = nullptr;
	UnitGroups.Reset();
	SlotVisuals.Reset();
	SkeletalArt.Reset();
	SkeletalAssets.Reset();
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
	case EChunkLayer::Gate:
		Key = TEXT("Gate");
		Color = FLinearColor(0.22f, 0.24f, 0.28f);
		break;
	case EChunkLayer::GateOpen:
		Key = TEXT("GateOpen");
		Color = FLinearColor(0.4f, 0.45f, 0.55f);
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
			const float FloorZ = GridSubsystem->FloorAt(Center);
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
				if (!Sim->Layout.bCastleInterior)
				{
					Add(EChunkLayer::StoneFloor, 10.f, 0.98f, -10.f);
				}
				break;
			case EDungeonTerrainType::SolidRock:
			case EDungeonTerrainType::ReinforcedRock:
			{
				if (Sim->Layout.bCastleInterior)
				{
					break;
				}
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
				case EDungeonStructureType::Gate:
					if (Structure->bOpen)
					{
						Add(EChunkLayer::GateOpen, 8.f, 0.95f, 0.f);
					}
					else
					{
						Add(EChunkLayer::Gate, 160.f, 0.95f, 0.f);
					}
					break;
				default:
					break;
				}
			}

			if (Sim->IsEntranceCell(CellIndex))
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
	if (USkeletalMeshComponent* Skeletal = Visual.Skeletal.Get())
	{
		Skeletal->DestroyComponent();
	}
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

void UDungeonPresentationSubsystem::LoadSkeletalArt(const FDungeonSimulation& Sim)
{
	SkeletalArt.Reset();
	SkeletalArt.SetNum(Sim.Definitions.Num());
	SkeletalAssets.Reset();

	const auto Load = [this](const auto& Soft)
	{
		auto* Asset = Soft.LoadSynchronous();
		if (Asset)
		{
			SkeletalAssets.AddUnique(Asset);
		}
		else if (!Soft.IsNull())
		{
			UE_LOG(DevKitDungeon, Warning, TEXT("Missing dungeon unit asset %s"), *Soft.ToString());
		}
		return Asset;
	};

	const UDungeonSettings* Settings = UDungeonSettings::Get();
	for (int32 DefIndex = 0; DefIndex < Sim.Definitions.Num(); ++DefIndex)
	{
		const FDungeonSkeletalVisual* Source = Settings->SkeletalVisuals.Find(Sim.Definitions[DefIndex].ID);
		if (!Source && Sim.Definitions[DefIndex].Role == EDungeonUnitRole::Hero)
		{
			// The hero borrows the knight's art until it has its own.
			Source = Settings->SkeletalVisuals.Find(TEXT("Knight"));
		}
		if (Source)
		{
			FSkeletalArt& Art = SkeletalArt[DefIndex];
			Art.Mesh = Load(Source->Mesh);
			Art.Idle = Load(Source->IdleAnim);
			Art.Move = Load(Source->MoveAnim);
			Art.Attack = Load(Source->AttackAnim);
			Art.Hit = Load(Source->HitAnim);
			Art.Death = Load(Source->DeathAnim);
			Art.Material = Load(Source->Material);
			Art.ReferenceHeight = Source->ReferenceHeight;
			Art.YawOffset = Source->YawOffset;
		}
	}
}

void UDungeonPresentationSubsystem::UpdateSkeletalUnit(const FDungeonSimulation& Sim, int32 Slot, const FSkeletalArt& Art, float FloorZ, float DeltaTime, float TimeScale)
{
	FSlotVisual& Visual = SlotVisuals[Slot];
	const FUnitMovementData& Move = Sim.Units.Movement[Slot];
	const FUnitCombatData& Combat = Sim.Units.Combat[Slot];
	const FUnitBrainData& Brain = Sim.Units.Brain[Slot];
	const FDungeonUnitDefData& Def = Sim.Definitions[Brain.DefIndex];

	USkeletalMeshComponent* Component = Visual.Skeletal.Get();
	if (!Component)
	{
		if (!VisualRoot)
		{
			return;
		}
		Component = NewObject<USkeletalMeshComponent>(VisualRoot);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetSkeletalMeshAsset(Art.Mesh);
		if (Art.Material)
		{
			Component->SetMaterial(0, Art.Material);
		}
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		Component->SetupAttachment(VisualRoot->GetRootComponent());
		Component->RegisterComponent();

		Visual.Skeletal = Component;
		Visual.Generation = Sim.Units.MakeHandle(Slot).Generation;
		Visual.LastCooldown = Combat.AttackCooldown;
		Visual.LastHealth = Combat.CurrentHealth;
	}

	// The cooldown only ever jumps upwards when an attack fires.
	const bool bAttackStarted = Combat.AttackCooldown > Visual.LastCooldown + KINDA_SMALL_NUMBER;
	Visual.LastCooldown = Combat.AttackCooldown;
	if (bAttackStarted)
	{
		const float ClipLength = Art.Attack ? Art.Attack->GetPlayLength() : 0.25f;
		Visual.AttackDuration = FMath::Max(0.05f, FMath::Min(ClipLength, Combat.AttackInterval));
		Visual.AttackElapsed = 0.f;
		Visual.HitDuration = 0.f;
		Visual.Playing = nullptr;
	}
	else
	{
		Visual.AttackElapsed += DeltaTime * TimeScale;
	}
	const bool bAttacking = Visual.AttackElapsed < Visual.AttackDuration;

	const bool bDamaged = Combat.CurrentHealth < Visual.LastHealth - KINDA_SMALL_NUMBER;
	Visual.LastHealth = Combat.CurrentHealth;
	Visual.HitElapsed += DeltaTime * TimeScale;
	if (bDamaged && Art.Hit && (!bAttacking || Visual.AttackElapsed >= Visual.AttackDuration * DungeonAttackUninterruptibleFraction))
	{
		Visual.HitDuration = FMath::Min(Art.Hit->GetPlayLength(), DungeonMaxHitSeconds);
		Visual.HitElapsed = 0.f;
		Visual.Playing = nullptr;
	}
	const bool bReacting = Visual.HitElapsed < Visual.HitDuration;

	const FVector2f Position = FMath::Lerp(Move.PrevPosition, Move.Position, Sim.GetInterpolationAlpha());
	float Yaw = Move.FacingYaw;
	if (Brain.Action == EUnitAction::Attacking && Sim.Units.IsValid(Brain.CombatTarget))
	{
		const FVector2f ToTarget = Sim.Units.Movement[Brain.CombatTarget.Index].Position - Move.Position;
		Yaw = FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Y, ToTarget.X));
	}

	const FBoxSphereBounds Bounds = Art.Mesh->GetBounds();
	const double MeshHeight = Art.ReferenceHeight > 0.f ? Art.ReferenceHeight : Bounds.BoxExtent.Z * 2.0;
	const float Scale = Def.VisualSize.Z / FMath::Max(1.0, MeshHeight);
	FVector Location(Position.X, Position.Y, FloorZ - (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale);
	if (bAttacking && !Art.Attack)
	{
		const float Lunge = FMath::Sin(PI * Visual.AttackElapsed / Visual.AttackDuration) * 45.f;
		Location += FRotator(0.f, Yaw, 0.f).Vector() * Lunge;
	}
	Component->SetWorldTransform(FTransform(FRotator(0.f, Yaw + Art.YawOffset, 0.f), Location, FVector(Scale)));

	const bool bMoving = !Move.Position.Equals(Move.PrevPosition, 0.5f);
	const bool bPlayAttack = !bReacting && bAttacking && Art.Attack;
	UAnimSequenceBase* Wanted = bMoving && Art.Move ? Art.Move : Art.Idle;
	float ClipRate = 1.f;
	if (bReacting)
	{
		Wanted = Art.Hit;
		ClipRate = Art.Hit->GetPlayLength() / Visual.HitDuration;
	}
	else if (bPlayAttack)
	{
		Wanted = Art.Attack;
		ClipRate = Art.Attack->GetPlayLength() / Visual.AttackDuration;
	}
	if (Wanted && Visual.Playing.Get() != Wanted)
	{
		Component->PlayAnimation(Wanted, !bReacting && !bPlayAttack);
		Visual.Playing = Wanted;
	}
	// Squeeze long one-shot clips into their window, and follow pause and game speed.
	Component->SetPlayRate(TimeScale * ClipRate);
}

void UDungeonPresentationSubsystem::HandleDungeonEvent(const FDungeonEvent& Event)
{
	if (Event.Type != EDungeonEventType::UnitDied || !SlotVisuals.IsValidIndex(Event.Unit.Index))
	{
		return;
	}

	// The slot is already released, so the definition index comes from the event.
	FSlotVisual& Visual = SlotVisuals[Event.Unit.Index];
	USkeletalMeshComponent* Component = Visual.Skeletal.Get();
	if (!Component || Visual.Generation != Event.Unit.Generation || !SkeletalArt.IsValidIndex(Event.Param))
	{
		return;
	}

	UAnimSequenceBase* Death = SkeletalArt[Event.Param].Death;
	if (!Death)
	{
		return;
	}

	Component->PlayAnimation(Death, false);
	Corpses.Add({ Component, Death->GetPlayLength() + DungeonCorpseHoldSeconds });
	Visual = FSlotVisual();
}

void UDungeonPresentationSubsystem::UpdateCorpses(float DeltaTime, float TimeScale)
{
	for (int32 Index = Corpses.Num() - 1; Index >= 0; --Index)
	{
		FCorpseVisual& Corpse = Corpses[Index];
		USkeletalMeshComponent* Component = Corpse.Skeletal.Get();
		Corpse.Remaining -= DeltaTime * TimeScale;
		if (Component && Corpse.Remaining > 0.f)
		{
			Component->SetPlayRate(TimeScale);
			continue;
		}
		if (Component)
		{
			Component->DestroyComponent();
		}
		Corpses.RemoveAtSwap(Index);
	}
}

void UDungeonPresentationSubsystem::UpdateUnits(float DeltaTime)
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

		if ((Visual.Group != INDEX_NONE || Visual.Skeletal.IsValid()) && (!bActive || Visual.Generation != Generation))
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

		const FUnitMovementData& Move = Units.Movement[Slot];
		const FVector2f Position = FMath::Lerp(Move.PrevPosition, Move.Position, Alpha);
		const float FloorZ = Sim->Grid.IsRoomNode(Move.CurrentCell)
			? GridSubsystem->GetBaseZ() + Sim->Grid.NodeHeight(Move.CurrentCell) : GridSubsystem->FloorAt(Position);
		if (SkeletalArt.IsValidIndex(DefIndex) && SkeletalArt[DefIndex].Mesh)
		{
			UpdateSkeletalUnit(*Sim, Slot, SkeletalArt[DefIndex], FloorZ, DeltaTime, SimSubsystem->GetTimeScale());
			++StatInstanceCount;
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
	if (!Sim || !GridSubsystem || !ArrowComponents[0] || !ArrowComponents[1])
	{
		return;
	}

	const float Alpha = Sim->GetInterpolationAlpha();
	// A 70 x 5 x 5 cm sliver of the 100 cm engine cube, long axis along the flight direction.
	const FVector ArrowScale(.7f, .05f, .05f);

	int32 Count[2] = {0, 0};
	for (const FDungeonProjectile& Projectile : Sim->Projectiles)
	{
		const int32 Side = Projectile.Faction == EDungeonFaction::Monster ? 0 : 1;
		const FVector2f Position = FMath::Lerp(Projectile.PrevPosition, Projectile.Position, Alpha);
		const float Z = (Sim->Grid.IsRoomNode(Projectile.FloorNode) ? GridSubsystem->GetBaseZ() + Sim->Grid.NodeHeight(Projectile.FloorNode) : GridSubsystem->FloorAt(Position)) + 90.f;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Projectile.Velocity.Y, Projectile.Velocity.X));
		const FTransform Transform(FRotator(0.f, Yaw, 0.f), FVector(Position.X, Position.Y, Z), ArrowScale);
		if (Count[Side] < ArrowTransforms[Side].Num())
		{
			ArrowTransforms[Side][Count[Side]] = Transform;
		}
		else
		{
			ArrowTransforms[Side].Add(Transform);
		}
		++Count[Side];
	}

	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Nothing flying now or last frame: leave the render data alone.
		if (Count[Side] == 0 && VisibleArrows[Side] == 0)
		{
			continue;
		}
		TArray<FTransform>& Transforms = ArrowTransforms[Side];
		for (int32 Index = Count[Side]; Index < VisibleArrows[Side]; ++Index)
		{
			Transforms[Index].SetScale3D(FVector::ZeroVector);
		}
		VisibleArrows[Side] = Count[Side];

		UInstancedStaticMeshComponent* Component = ArrowComponents[Side];
		while (Component->GetInstanceCount() < Transforms.Num())
		{
			Component->AddInstance(Transforms[Component->GetInstanceCount()], true);
		}
		Component->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	}
}

void UDungeonPresentationSubsystem::SetKeepClosed(bool bClosed, const FDungeonSimulation& Sim)
{
	if (Sim.Layout.Rooms.IsEmpty()) return;
	bKeepClosed = bClosed;
	RenderedRooms = 0;
}

void UDungeonPresentationSubsystem::RemoveParts(TArray<FRoomPart>& Parts)
{
	for (const auto& Part : Parts)
		RoomMeshes[Part.Material]->RemoveInstanceById(Part.Id);
	Parts.Reset();
}

void UDungeonPresentationSubsystem::DrawKeep(const FDungeonSimulation& Sim, const FVector& Center, float Step, float Ground)
{
	const FIntPoint Throne = Sim.Grid.ToPoint(Sim.Layout.RelicCell);
	const auto& Gate = Sim.Layout.OpenDoors[0];
	const FIntPoint Forward = Gate.Dir;
	const FIntPoint Across(-Forward.Y, Forward.X);
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(float(Across.Y),float(Across.X)));
	const FQuat Basis = FRotator(0,Yaw,0).Quaternion();
	// Project occupied columns into gate-local space. A one-cell curtain surrounds each wing.
	TMap<FIntPoint,float> Roof;
	float Left = -4.5f, Right = 4.5f, Front = -4.5f, Back = 4.5f, Top = 0.f;
	for (const auto& Room : Sim.Layout.Rooms)
	{
		const int32 Margin = Room.Kind == INDEX_NONE ? 2 : 1;
		for (int32 Y=-Margin; Y<Room.Size.Y+Margin; ++Y)
		for (int32 X=-Margin; X<Room.Size.X+Margin; ++X)
		{
			const FIntPoint Delta = Room.Min + FIntPoint(X,Y) - Throne;
			const FIntPoint P(Delta.X*Across.X + Delta.Y*Across.Y, -Delta.X*Forward.X - Delta.Y*Forward.Y);
			const float Level = FMath::Max(Room.Level,Room.Entry.Level)*Sim.StairRise/Step;
			float& Height = Roof.FindOrAdd(P);
			Height = FMath::Max(Height,Level);
			Left = FMath::Min(Left,P.X-.5f);
			Right = FMath::Max(Right,P.X+.5f);
			Front = FMath::Min(Front,P.Y-.5f);
			Back = FMath::Max(Back,P.Y+.5f);
			Top = FMath::Max(Top,Height);
		}
	}
	const float Mid = (Left+Right)/2, Depth = (Front+Back)/2;
	const float W = Right-Left, D = Back-Front;
	const float GateX = (Gate.Cell.X-Throne.X)*Across.X + (Gate.Cell.Y-Throne.Y)*Across.Y;
	const float Deck = 1.65f;
	const int32 GateRow = -(Gate.Cell.X-Throne.X)*Forward.X-(Gate.Cell.Y-Throne.Y)*Forward.Y;
	int32 GateFront = GateRow;
	while (Roof.Contains(FIntPoint(int32(GateX), GateFront-1))) --GateFront;
	const float FaceY = GateFront-.5f;
	const float EntryZ = Gate.Level*Sim.StairRise/Step;
	const float Crown = Deck + 2.8f + FMath::Max(0.f,EntryZ);
	const auto Part = [&](int32 Mat,float X,float Y,float Z,float SX,float SY,float SZ, float Turn = 0.f, float Tilt = 0.f)
	{
		const FVector Location = Center + Basis.RotateVector(FVector(X,Y,Z+SZ*.5f)*Step);
		const FTransform Transform(Basis * FRotator(Tilt,Turn,0).Quaternion(), Location, FVector(SX,SY,SZ)*(Step/100.f));
		GateParts.Add({Mat,RoomMeshes[Mat]->AddInstanceById(Transform,true)});
	};
	const auto Flag = [&](float X,float Y,float Z)
	{
		Part(24,X,Y,Z,.055f,.055f,1.35f);
		Part(3,X,Y,Z+1.35f,.095f,.095f,.095f);
		for (int32 I=0; I<10; ++I)
		{
			const float T = I*.1f;
			Part(25,X+.07f+T,Y+.08f*FMath::Sin(T*7),Z+.8f+.06f*FMath::Sin(T*5),.115f,.07f,.5f-.14f*T);
		}
	};
	const auto Tower = [&](float X,float Y,float H,float Radius,bool bRoof)
	{
		const float Dia = Radius*2;
		Part(26,X,Y,Ground-.2f,Dia,Dia,H-Ground+.2f);
		Part(28,X,Y,Ground-.2f,Dia+.28f,Dia+.28f,.7f);
		Part(27,X,Y,H-.42f,Dia+.17f,Dia+.17f,.16f);
		Part(28,X,Y,H-.26f,Dia+.27f,Dia+.27f,.12f);
		Part(27,X,Y,H-.14f,Dia+.35f,Dia+.35f,.18f);
		for (int32 I=0; I<12; ++I)
		{
			const float A = I*30.f, C=FMath::Cos(FMath::DegreesToRadians(A)), S=FMath::Sin(FMath::DegreesToRadians(A));
			if (!bRoof) Part(2,X+C*Radius,Y+S*Radius,H,.29f,.32f,.42f,A);
			if (I%2) continue;
			for (float Z=H-1.58f; Z>Ground+.7f; Z-=1.8f)
			{
				Part(23,X+C*Radius,Y+S*Radius,Z,.04f,.12f,.66f,A);
				Part(31,X+C*Radius,Y+S*Radius,Z-.06f,.13f,.25f,.07f,A);
			}
		}
		if (bRoof)
		{
			const float Roof = 2.65f*Radius;
			Part(29,X,Y,H,Dia+.64f,Dia+.64f,Roof);
			Part(30,X,Y,H+.22f,Dia+.34f,Dia+.34f,Roof-.12f);
			Part(3,X,Y,H+Roof,.14f,.14f,.22f);
		}
	};
	// The gate axis follows the end of the first branch, even after a turn.
	const float Span = FMath::Max(W,D);
	if (auto* PC = GetWorld()->GetFirstPlayerController())
	{
		if (auto* Pawn = Cast<ADungeonCameraPawn>(PC->GetPawn()))
		{
			if (bKeepClosed)
			{
				Pawn->CameraYaw = Yaw+68.f;
				Pawn->FrameKeep(Center+Basis.RotateVector(FVector(Mid,Depth-1.f,(Deck+2.8f+Ground+Top)*.5f+.9f)*Step),Span*Step,true);
			}
		}
	}
	// Bridge, timber rails and iron-studded gates remain visible in section.
	for (int32 I=0; I<12; ++I)
	{
		const float Y = FaceY-.45f-I*.38f;
		Part(I%2 ? 6 : 24,GateX,Y,EntryZ-.15f,2.25f,.37f,.15f);
		for (float Side : {-1.f,1.f})
		{
			if (I%3 == 0) Part(24,GateX+Side*1.06f,Y,EntryZ-.22f,.125f,.125f,.8f);
			Part(6,GateX+Side*1.06f,Y,EntryZ+.41f,.11f,.39f,.12f);
		}
	}
	Part(0,GateX,FaceY-4.9f,Ground-.15f,2.7f,.6f,EntryZ-Ground+.15f);
	for (int32 I=0; I<12; ++I)
	{
		const float Rise = (EntryZ-Ground)*(12-I)/12;
		Part(1,GateX,FaceY-5.35f-I*.28f,Ground-.1f,2.55f,.29f,Rise+.1f);
	}
	// Outside view is rebuilt on demand. During placement only the gate and affected rooms change.
	if (!bKeepClosed)
	{
		const float End = GateRow-.5f;
		if (End > FaceY) Part(1,GateX,(FaceY+End)*.5f,EntryZ-.2f,1.f,End-FaceY,.19f);
		for (float Side : {-1.f,1.f})
		{
			Part(1,GateX+Side*.76f,FaceY,Ground,.47f,.63f,EntryZ-Ground+.48f);
			Part(2,GateX+Side*.76f,FaceY,EntryZ+.48f,.58f,.73f,.12f);
		}
		return;
	}
	const FIntPoint Directions[] = {{0,-1},{1,0},{0,1},{-1,0}};
	for (const auto& Pair : Roof)
	{
		const FIntPoint P = Pair.Key;
		const float Surface = Deck+Pair.Value;
		const float Rim = Surface+2.8f;
		Part(22,P.X,P.Y,Ground-.12f,1.f,1.f,Surface-Ground+.12f);
		Part(21,P.X,P.Y,Surface,1.f,1.f,.13f);
		for (int32 I=0; I<4; ++I)
		{
			const FIntPoint N = Directions[I];
			const FIntPoint T = Directions[(I+1)%4];
			const float* Adjacent = Roof.Find(P+N);
			if (Adjacent && *Adjacent >= Pair.Value) continue;
			if (P.Y == GateFront && N.Y == -1 && FMath::Abs(P.X-GateX) <= 1.f) continue;
			const float X=P.X+.5f*N.X, Y=P.Y+.5f*N.Y;
			const float Start = Adjacent ? Deck+*Adjacent+.13f : Ground-.1f;
			const float End = Adjacent ? Surface+.14f : Rim;
			const float Angle = I*90.f;
			Part(1,X,Y,Start,1.f,.46f,End-Start,Angle);
			Part(2,X,Y,End,1.f,.57f,.13f,Angle);
			if (Adjacent) continue;
			for (float Offset : {-.25f,.25f})
				Part(1,X+Offset*T.X,Y+Offset*T.Y,Rim+.13f,.29f,.43f,.38f,Angle);
			for (float Z=Rim-1.4f; Z>Ground+.28f; Z-=1.62f)
			{
				Part(23,X+.235f*N.X,Y+.235f*N.Y,Z,.115f,.045f,.58f,Angle);
				Part(31,X+.25f*N.X,Y+.25f*N.Y,Z-.07f,.28f,.11f,.07f,Angle);
				Part(2,X,Y,Z-.27f,1.f,.49f,.07f,Angle);
			}
			const float CX=X+.5f*T.X, CY=Y+.5f*T.Y;
			const bool bConvex = !Roof.Contains(P+T) && !Roof.Contains(P+N+T);
			const bool bLongSides = Roof.Contains(P-T) && Roof.Contains(P-N)
				&& !Roof.Contains(P-T+N) && !Roof.Contains(P-N+T);
			if (bConvex && bLongSides && (FMath::Abs(CX-GateX)>3.f || FMath::Abs(CY-FaceY)>2.f))
				Tower(CX,CY,Rim+.8f,.76f,CY>0);
		}
	}
	for (int32 I=0; I<2; ++I)
	{
		const float Side=I ? 1.f : -1.f;
		const float X=GateX+Side*1.96f;
		Tower(X,FaceY-.35f,Crown+.82f,.93f,false);
		Flag(X,FaceY-.35f,Crown+.84f);
		Part(25,X,FaceY-1.29f,Crown-1.6f,.45f,.06f,1.7f);
		Part(3,X,FaceY-1.33f,Crown-1.32f,.07f,.04f,1.18f);
		Part(3,X,FaceY-1.34f,Crown-.64f,.33f,.04f,.08f);
	}
	// Recessed round arch, individual voussoirs, timber leaves and portcullis teeth.
	const float Face = FaceY-.58f;
	Part(0,GateX,FaceY,Ground-.15f,2.7f,1.1f,Crown-Ground+.15f);
	Part(23,GateX,Face,EntryZ,2.04f,.08f,1.76f);
	for (int32 I=0; I<20; ++I)
	{
		const float X=(I-9.5f)*.1f;
		const float Rise=FMath::Sqrt(1-X*X);
		Part(23,GateX+X,Face,EntryZ+1.72f,.105f,.09f,Rise+.06f);
		Part(24,GateX+X,Face-.07f,EntryZ,.092f,.06f,1.68f+Rise);
		if (I%2) Part(23,GateX+X,Face-.14f,EntryZ+1.45f+Rise,.055f,.07f,.38f);
	}
	for (int32 I=0; I<13; ++I)
	{
		const float A = (I+.5f)*PI/13;
		Part(I==6 ? 31 : 2,GateX+1.135f*FMath::Cos(A),Face-.12f,EntryZ+1.60f+1.135f*FMath::Sin(A),.29f,.32f,.27f,0,FMath::RadiansToDegrees(A)+90.f);
	}
	for (float Side : {-1.f,1.f})
	{
		for (int32 I=0; I<6; ++I) Part(2,GateX+Side*1.125f,Face-.12f,EntryZ+I*.29f,.26f,.32f,.28f);
		for (float Z : {.28f,1.34f}) Part(23,GateX+Side*.55f,Face-.12f,EntryZ+Z,.84f,.07f,.095f);
		Part(3,GateX+Side*.16f,Face-.16f,EntryZ+.88f,.075f,.08f,.16f);
	}
	// Great hall, steep slate roof and stacked rows of recessed windows.
	const float Hall = Deck+5.35f;
	Part(1,0.f,0.f,Deck,6.7f,5.8f,Hall-Deck);
	for (float Z : {Deck+1.82f,Deck+3.56f,Hall-.16f}) Part(31,0.f,0.f,Z,6.92f,5.98f,.16f);
	for (int32 Floor=0; Floor<3; ++Floor)
	for (int32 I=-2; I<=2; ++I)
	{
		const float X=0.f+I*1.14f, Z=Deck+.55f+Floor*1.73f;
		Part(23,X,0.f-2.92f,Z,.38f,.08f,.92f);
		Part(31,X,0.f-2.99f,Z-.07f,.55f,.2f,.09f);
		Part(2,X,0.f-2.98f,Z,.045f,.05f,.92f);
		Part(2,X,0.f-2.98f,Z+.58f,.38f,.05f,.055f);
	}
	for (int32 I=0; I<15; ++I)
		Part(I%3 ? 20 : 21,0.f,0.f,Hall+I*.17f,7.36f-I*.245f,6.54f-I*.41f,.2f);
	Part(0,0.f,0.f,Hall+2.55f,3.95f,.44f,.18f);
	for (float Side : {-1.f,1.f})
	{
		Tower(Side*3.24f,-2.74f,Hall+.37f,.83f,true);
		Tower(Side*3.24f,2.74f,Hall+1.f,.78f,true);
	}
	Flag(0.f,0.f,Hall+2.7f);
}

// Low-poly landscape is visual only. Reuse instanced geometry and rebuild only when a
// room is placed so trees never grow through the castle or occupy navigation cells.
void UDungeonPresentationSubsystem::UpdateRooms(const FDungeonSimulation& Sim)
{
	if (!VisualRoot) return;
	const FLinearColor Colors[] = {
		{.14f,.155f,.2f}, {.43f,.42f,.38f}, {.61f,.58f,.49f}, {.95f,.55f,.105f},
		{.24f,.012f,.027f}, {.025f,.18f,.19f}, {.34f,.16f,.07f}, {.68f,.59f,.45f},
		{.1f,.17f,.32f}, {.075f,.16f,.052f}, {.105f,.2f,.065f}, {.13f,.25f,.085f},
		{.025f,.23f,.32f}, {.05f,.34f,.4f}, {.035f,.16f,.105f}, {.065f,.24f,.135f},
		{.115f,.32f,.15f}, {.24f,.033f,.018f}, {.33f,.06f,.028f}, {.48f,.39f,.22f},
		{.045f,.075f,.12f}, {.095f,.135f,.19f}, {.26f,.23f,.19f}, {.014f,.009f,.008f},
		{.12f,.043f,.014f}, {.35f,.018f,.022f}, {.49f,.43f,.33f}, {.55f,.49f,.38f},
		{.18f,.16f,.14f}, {.035f,.055f,.085f}, {.069f,.096f,.14f}, {.68f,.57f,.4f}
	};
	if (RoomMeshes.IsEmpty())
	{
		auto* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
		auto* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		for (int32 I=0; I<UE_ARRAY_COUNT(Colors); ++I)
		{
			const FName Key(*FString::Printf(TEXT("CastlePart%d"), I));
			UStaticMesh* Shape = I >= 14 && I <= 18 ? Cone : I == 10 || I == 11 ? Sphere : CubeMesh.Get();
			if (I >= 26 && I <= 28) Shape = CylinderMesh.Get();
			if (I == 29 || I == 30) Shape = Cone;
			RoomMeshes.Add(CreateInstancedComponent(Key, Shape ? Shape : CubeMesh.Get(), GetMaterial(Key,Colors[I]),true));
		}
	}
	RemoveParts(GateParts);
	const float Step = Sim.Grid.GetCellSize();
	UDungeonGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
	const float BaseZ = GridSubsystem ? GridSubsystem->GetBaseZ() : 0.f;
	if (Sim.Layout.Rooms.IsEmpty()) return;
	const FVector2f Focus = Sim.Grid.CellCenter(Sim.Layout.Rooms[0].Min + FIntPoint(2,2));
	float Ground = -1.65f;
	FIntPoint BoundsMin = Sim.Layout.Rooms[0].Min-FIntPoint(4,4);
	FIntPoint BoundsMax = Sim.Layout.Rooms[0].Min+FIntPoint(8,8);
	for (const auto& Room : Sim.Layout.Rooms)
	{
		Ground = FMath::Min(Ground, FMath::Min(Room.Level, Room.Entry.Level)*Sim.StairRise/Step - 1.65f);
		BoundsMin = BoundsMin.ComponentMin(Room.Min-FIntPoint(3,3));
		BoundsMax = BoundsMax.ComponentMax(Room.Min+Room.Size+FIntPoint(3,3));
	}
	const auto NearKeep = [&](float X, float Y, float Margin)
	{
		const FIntPoint P = Sim.Grid.PosToCell(Focus + FVector2f(X,Y)*Step);
		return P.X >= BoundsMin.X-Margin && P.X <= BoundsMax.X+Margin &&
			P.Y >= BoundsMin.Y-Margin && P.Y <= BoundsMax.Y+Margin;
	};
	const bool bGroundChanged = Ground != SceneryGround;
	if (bGroundChanged || BoundsMin != SceneryMin || BoundsMax != SceneryMax || SceneryParts.IsEmpty())
	{
		RemoveParts(SceneryParts);
		SceneryMin = BoundsMin;
		SceneryMax = BoundsMax;
		SceneryGround = Ground;
		const auto Landscape = [&](int32 Color, float X, float Y, float Z, float W, float D, float H, float Yaw = 0.f)
		{
			const FVector Center(Focus.X+Step*X, Focus.Y+Step*Y, BaseZ+Step*(Ground+Z));
			const FTransform Transform(FRotator(0,Yaw,0),Center,FVector(W,D,H)*(Step/100.f));
			SceneryParts.Add({Color, RoomMeshes[Color]->AddInstanceById(Transform,true)});
		};
		Landscape(9,0,0,-.56f,1600,1600,1);
		FRandomStream Forest(9317);
		const auto RiverX = [](float Y) { return 7.f + 2.4f*FMath::Sin(.27f*Y) + 1.8f*FMath::Sin(.08f*Y); };
		for (int32 Y=-170; Y<=170; ++Y)
		{
			const float X = RiverX(Y);
			const float Yaw = -FMath::RadiansToDegrees(FMath::Atan((RiverX(Y+1)-RiverX(Y-1))*.5f));
			Landscape(19,X,Y,-.04f,3.8f,1.65f,.08f,Yaw);
			Landscape(13,X,Y,.008f,3.2f,1.6f,.06f,Yaw);
			Landscape(12,X,Y,.044f,2.6f,1.58f,.04f,Yaw);
			Landscape(13,X+Forest.FRandRange(-.95f,.95f),Y,.07f,.055f,.64f,.02f,Yaw);
		}
		const int32 Radius = FMath::Max(48,Sim.Grid.GetWidth()/2);
		for (int32 I=0; I<1200; ++I)
		{
			const float Span = I < 250 ? 24.f : Radius*1.5f;
			const float X = Forest.FRandRange(-Span,Span), Y = Forest.FRandRange(-Span,Span);
			const float Size = Forest.FRandRange(1.2f,4.8f);
			if (FMath::Abs(X-RiverX(Y)) < Size*.7f+2.f || NearKeep(X,Y,Size*.8f)) continue;
			Landscape(I%2 ? 10 : 11,X,Y,-.49f,Size*1.6f,Size*1.3f,1.1f+.13f*Size);
			for (int32 Tree=0; Tree<3; ++Tree)
			{
				const float U=X+Forest.FRandRange(-.4f,.4f)*Size, V=Y+Forest.FRandRange(-.35f,.35f)*Size;
				const float H=Forest.FRandRange(.65f,1.65f);
				const FIntPoint Cell=Sim.Grid.PosToCell(Focus+FVector2f(U,V)*Step);
				if (Sim.Grid.IsWalkable(Cell) || FMath::Abs(U-RiverX(V)) < 2.f || NearKeep(U,V,0.f) || (FMath::Abs(U) < 2 && V < 0 && V > -16)) continue;
				Landscape(6,U,V,.28f,.105f,.105f,.68f);
				Landscape(14,U,V,.39f+H*.26f,H*.57f,H*.57f,H*.73f);
				Landscape(15+Tree%2,U,V,.39f+H*.54f,H*.41f,H*.41f,H*.74f);
			}
		}
	}
	DrawKeep(Sim, FVector(Focus.X, Focus.Y, BaseZ), Step, Ground);
	if (bKeepClosed)
	{
		for (auto& Parts : RoomParts) RemoveParts(Parts);
		RoomParts.Reset();
		RenderedRooms = Sim.Layout.Rooms.Num();
		return;
	}
	// Construction only appends rooms. Rebuild touched neighbours as their edges or supports may change.
	RoomParts.SetNum(Sim.Layout.Rooms.Num());
	for (int32 Index=0; Index<Sim.Layout.Rooms.Num(); ++Index)
	{
		const FDungeonRoom& Room = Sim.Layout.Rooms[Index];
		bool bDirty = Index >= RenderedRooms || bGroundChanged;
		for (int32 Added=RenderedRooms; !bDirty && Added<Sim.Layout.Rooms.Num(); ++Added)
		{
			const auto& NewRoom = Sim.Layout.Rooms[Added];
			bDirty = Room.Min.X <= NewRoom.Min.X+NewRoom.Size.X && Room.Min.Y <= NewRoom.Min.Y+NewRoom.Size.Y
				&& NewRoom.Min.X <= Room.Min.X+Room.Size.X && NewRoom.Min.Y <= Room.Min.Y+Room.Size.Y;
		}
		if (!bDirty) continue;
		auto& Parts = RoomParts[Index];
		RemoveParts(Parts);
		const FVector2f Base = Sim.Grid.CellCenter(Room.Min);
		const FVector Origin(Base.X-Step*.5f, Base.Y-Step*.5f, BaseZ);
		const bool bStairs = Sim.RoomTypes().IsValidIndex(Room.Kind) && Sim.RoomTypes()[Room.Kind].StairStep != 0;
		// Floor height of whatever is being drawn, in cells.
		float Lift = 0.f;
		auto Block = [&](int32 Color, float X, float Y, float Z, float W, float D, float H)
		{
			const FVector Center = Origin + FVector(X,Y,Lift + Z + H*.5f)*Step;
			const FTransform Transform(FQuat::Identity, Center, FVector(W,D,H)*(Step/100.f));
			Parts.Add({Color,RoomMeshes[Color]->AddInstanceById(Transform,true)});
		};
		const float W = Room.Size.X, D = Room.Size.Y;
		for (int32 Y=0; Y<Room.Size.Y; ++Y)
		{
			for (int32 X=0; X<Room.Size.X; ++X)
			{
				const FIntPoint P = Room.Min + FIntPoint(X,Y);
				const float Height = Sim.RoomFloorHeight(Room, P);
				Lift = Height / Step;
				bool bCovered = false;
				for (float Z : Sim.Grid.GetHeightLevels())
				{
					if (Z < Height && Sim.Grid.DeckAt(P,Z) != INDEX_NONE)
					{
						bCovered = true;
						break;
					}
				}
				// Extend the lowest masonry to the hillside. Higher decks only need a slab.
				const float Depth = bCovered ? .18f : Lift - Ground + .12f;
				Block(0,X+.5f,Y+.5f,-Depth,1.f,1.f,Depth-.08f);
				Block(1+(X+Y)%2,X+.5f,Y+.5f,-.09f,.986f,.986f,.09f);
				if (bStairs)
				{
					for (const FIntPoint Dir : {FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)})
					{
						const int32 Next = Sim.Grid.NextNode(Sim.Grid.DeckAt(P,Height), P+Dir);
						if (Next == INDEX_NONE || Sim.Grid.NodeHeight(Next) >= Height) continue;
						const float Drop = (Height-Sim.Grid.NodeHeight(Next))/Step;
						for (int32 I=0; I<4; ++I)
						{
							const float T = .5f + (I+.5f)*.125f;
							Block(I%2 ? 2 : 1,X+.5f+Dir.X*T,Y+.5f+Dir.Y*T,-Drop,
								Dir.X ? .126f : .98f,Dir.Y ? .126f : .98f,Drop*(4-I)/5.f);
						}
					}
				}
				for (FIntPoint Dir : {FIntPoint(0,1),FIntPoint(0,-1),FIntPoint(1,0),FIntPoint(-1,0)})
				{
					const ECastleEdge Edge = Sim.RoomEdge(Room,P,Dir);
					if (Edge == ECastleEdge::Open) continue;
					const float U=X+.5f+.5f*Dir.X, V=Y+.5f+.5f*Dir.Y;
					auto EdgeBlock = [&](int32 Mat,float Along,float Z,float Length,float Thickness,float H)
					{
						Block(Mat,U+Along*Dir.Y,V+Along*Dir.X,Z,Dir.X ? Thickness : Length,Dir.Y ? Thickness : Length,H);
					};
					if (Edge == ECastleEdge::Gate || Edge == ECastleEdge::Door)
					{
						// Only the child owns the door frame. Leave its centre clear for movement.
						if (Edge == ECastleEdge::Door && (P != Room.Exit.Cell || Dir != Room.Exit.Dir)) continue;
						EdgeBlock(Edge == ECastleEdge::Gate ? 4 : 5,0,.008f,.82f,.22f,.022f);
						for (float Side : {-.45f,.45f})
						{
							EdgeBlock(24,Side,0,.1f,.18f,.55f);
							EdgeBlock(3,Side,.55f,.13f,.21f,.06f);
						}
						continue;
					}
					const bool bOuter = Edge == ECastleEdge::Exterior;
					if (!bOuter && (Dir.X < 0 || Dir.Y < 0))
					{
						// Same-level shared partitions are emitted once. Stair risers keep their own lip.
						if (Sim.Grid.IsRoomNode(Sim.Grid.DeckAt(P+Dir,Height))) continue;
					}
					const bool bNear = Dir.Y < 0 || Dir.X < 0;
					const float WallH = bOuter ? (bNear ? .36f : 1.05f) : .32f;
					const float Thickness = bOuter ? .23f : .095f;
					EdgeBlock(bOuter ? 1 : 22,0,-.08f,1.f,Thickness,WallH+.08f);
					EdgeBlock(bOuter ? 2 : 6,0,WallH,1.f,Thickness+.04f,.065f);
					if (!bOuter) continue;
					for (float Offset : {-.25f,.25f})
						EdgeBlock(1,Offset,WallH+.065f,.27f,Thickness,.17f);
					if (!bNear)
					{
						EdgeBlock(23,0,.25f,.18f,Thickness+.02f,.53f);
						EdgeBlock(3,0,.29f,.09f,Thickness+.03f,.43f);
						EdgeBlock(2,0,.2f,.27f,Thickness+.07f,.06f);
					}
					if (!bCovered && Height > 0.f)
					{
						EdgeBlock(22,0,-Depth,.3f,.42f,Depth);
						EdgeBlock(2,0,-.3f,.42f,.51f,.18f);
					}
				}
			}
		}
		Lift = Room.Level * FDungeonSimulation::StairRise / Step;
		if (bStairs) continue;
		// Rugs and low furnishings keep the entire playable footprint passable.
		const int32 Rugs[] = {5,6,5,8,4,6,1};
		const int32 Rug = Room.Kind==INDEX_NONE ? 4 : Rugs[Room.Kind];
		const float Inset = Room.Kind == INDEX_NONE ? 1.75f : .62f;
		Block(3,W/2,D/2,0,W-Inset,D-Inset,.008f);
		Block(Rug,W/2,D/2,.008f,W-Inset-.13f,D-Inset-.13f,.009f);
		switch (Room.Kind)
		{
		case INDEX_NONE:
			// The throne is an indoor hall. The towers belong to the enclosing walls.
			for (float X : {.36f,W-.36f})
			for (float Y : {.36f,D-.36f})
			{
				Block(22,X,Y,.015f,.43f,.43f,.14f);
				Block(2,X,Y,.155f,.3f,.3f,.78f);
				Block(31,X,Y,.935f,.43f,.43f,.15f);
			}
			break;
		case 0:
			for (float X : {.23f,W-.23f}) Block(3,X,D/2,.01f,.04f,D-.3f,.018f);
			break;
		case 1:
			for (int32 I=0; I<4; ++I)
			{
				Block(6,.56f+.55f*I,D-.4f,.02f,.47f,.42f,.22f);
				Block(3,.56f+.55f*I,D-.4f,.24f,.43f,.4f,.08f);
			}
			break;
		case 2:
			Block(6,W/2,D-.32f,.02f,W-.5f,.42f,.36f);
			Block(7,W/2,D-.32f,.38f,W-.46f,.45f,.05f);
			for (float X : {.65f,W-.65f}) Block(0,X,D-.32f,.43f,.32f,.32f,.15f);
			break;
		case 3:
			for (float X : {.48f,W-.48f})
			{
				Block(6,X,D-.94f,.02f,.66f,1.48f,.18f);
				Block(8,X,D-1.09f,.2f,.63f,1.15f,.09f);
				Block(7,X,D-.36f,.2f,.56f,.29f,.12f);
			}
			break;
		case 4:
			Block(6,W/2,D-.26f,0,2.7f,.24f,.38f);
			for (int32 I=0; I<6; ++I)
			{
				Block(7,.84f+.46f*I,D-.26f,.38f,.07f,.07f,.68f);
				Block(3,.84f+.46f*I,D-.26f,.56f,.3f,.12f,.06f);
			}
			break;
		case 6:
			// Stacked stone blocks along the back edge, leaving the center clear.
			for (float X : {.65f, W-.65f})
			{
				Block(0,X,D-.48f,.02f,.94f,.66f,.08f);
				for (float Offset : {-.22f,.22f}) Block(2,X+Offset,D-.48f,.1f,.41f,.56f,.2f);
				Block(1,X,D-.48f,.3f,.52f,.5f,.2f);
			}
			break;
		case 5:
			// Ore crates topped with gold.
			for (float X : {.6f,W/2,W-.6f})
			{
				Block(6,X,D-.5f,.02f,.6f,.6f,.34f);
				Block(3,X,D-.5f,.36f,.36f,.36f,.14f);
			}
			break;
		}
	}
	if (GridSubsystem && Sim.Layout.bCastleInterior && !Sim.Layout.Rooms.IsEmpty())
	{
		GridSubsystem->SetBuildPlaneZ(BaseZ);
	}
	RenderedRooms = Sim.Layout.Rooms.Num();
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

	if (RenderedRooms != Sim->Layout.Rooms.Num()) UpdateRooms(*Sim);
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

	UpdateUnits(DeltaTime);
	UpdateCorpses(DeltaTime, SimSubsystem->GetTimeScale());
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
	OutPosition = FVector(Position.X, Position.Y, Sim->Grid.IsRoomNode(Move.CurrentCell)
		? GridSubsystem->GetBaseZ()+Sim->Grid.NodeHeight(Move.CurrentCell) : GridSubsystem->FloorAt(Position));
	return true;
}
