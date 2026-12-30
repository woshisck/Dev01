#include "DungeonRTS/DungeonPresentationSubsystem.h"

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
	RoomMeshes.Reset();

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
		const float FloorZ = GridSubsystem->FloorAt(Position);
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
		const float Z = GridSubsystem->FloorAt(Position) + 90.f;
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

void UDungeonPresentationSubsystem::UpdateRooms(const FDungeonSimulation& Sim)
{
	if (!VisualRoot) return;
	const FLinearColor Colors[] = {
		{.055f,.054f,.092f}, {.23f,.24f,.32f}, {.31f,.32f,.4f}, {.82f,.48f,.12f},
		{.38f,.045f,.085f}, {.07f,.28f,.29f}, {.34f,.16f,.07f}, {.68f,.59f,.45f},
		{.1f,.17f,.32f}
	};
	if (RoomMeshes.IsEmpty())
	{
		for (int32 I=0; I<UE_ARRAY_COUNT(Colors); ++I)
		{
			const FName Key(*FString::Printf(TEXT("CastlePart%d"), I));
			RoomMeshes.Add(CreateInstancedComponent(Key, CubeMesh, GetMaterial(Key,Colors[I]),true));
		}
	}
	for (auto& Mesh : RoomMeshes) Mesh->ClearInstances();
	const float Step = Sim.Grid.GetCellSize();
	UDungeonGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
	const float BaseZ = GridSubsystem ? GridSubsystem->GetBaseZ() : 0.f;
	for (const FDungeonRoom& Room : Sim.Layout.Rooms)
	{
		const FVector2f Base = Sim.Grid.CellCenter(Room.Min);
		const FVector Origin(Base.X-Step*.5f, Base.Y-Step*.5f, 0);
		const bool bStairs = Sim.RoomTypes().IsValidIndex(Room.Kind) && Sim.RoomTypes()[Room.Kind].StairStep != 0;
		// Floor height of whatever is being drawn, in cells.
		float Lift = 0.f;
		auto Block = [&](int32 Color, float X, float Y, float Z, float W, float D, float H)
		{
			const FVector Center = Origin + FVector(X,Y,Lift + Z + H*.5f)*Step;
			RoomMeshes[Color]->AddInstance(FTransform(FQuat::Identity,Center,FVector(W,D,H)*(Step/100.f)),true);
		};
		const float W = Room.Size.X, D = Room.Size.Y;
		for (int32 Y=0; Y<Room.Size.Y; ++Y)
		{
			for (int32 X=0; X<Room.Size.X; ++X)
			{
				const FIntPoint P = Room.Min + FIntPoint(X,Y);
				const float Height = Sim.RoomFloorHeight(Room, P);
				Lift = Height / Step;
				Block(0,X+.5f,Y+.5f,-1.5f,1.f,1.f,1.42f);
				// Solid fill under a raised tile.
				if (Height > 0.f) Block(0,X+.5f,Y+.5f,-Lift-.09f,1.f,1.f,Lift);
				Block(1+(X+Y)%2,X+.5f,Y+.5f,-.09f,.986f,.986f,.09f);
				for (FIntPoint Dir : {FIntPoint(0,1),FIntPoint(0,-1),FIntPoint(1,0),FIntPoint(-1,0)})
				{
					const auto* Other = Sim.Grid.FindCell(P+Dir);
					// Doorways: red where invaders come in, teal where they leave toward the throne.
					const bool bEntry = (Room.Kind!=INDEX_NONE && P==Room.Entry.Cell && Dir==Room.Entry.Dir)
						|| Sim.Layout.OpenDoors.ContainsByPredicate([&](const FDungeonDoor& Door) { return Door.Cell==P && Door.Dir==Dir; });
					const bool bExit = P==Room.Exit.Cell && Dir==Room.Exit.Dir;
					if (bEntry || bExit)
					{
						Block(bEntry ? 4 : 5,X+.5f+.4f*Dir.X,Y+.5f+.4f*Dir.Y,.002f,Dir.X ? .16f : .8f,Dir.Y ? .16f : .8f,.02f);
						continue;
					}
					if (Other && Other->GetTerrain()==EDungeonTerrainType::StoneFloor && !Sim.Grid.HasWall(P,Dir)) continue;
					const float U=X+.5f+.47f*Dir.X, V=Y+.5f+.47f*Dir.Y;
					const float A=Dir.X ? .1f : 1.f, B=Dir.Y ? .1f : 1.f;
					Block(0,U,V,-.12f,A,B,.46f);
					Block(2,U,V,.34f,A+.02f,B+.02f,.08f);
					Block(1,U,V,.42f,A*.68f,B*.68f,.17f);
				}
			}
		}
		Lift = Room.Level * FDungeonSimulation::StairRise / Step;
		if (bStairs) continue;
		// Rugs and low furnishings keep the entire playable footprint passable.
		const int32 Rugs[] = {5,6,5,8,4,6,1};
		const int32 Rug = Room.Kind==INDEX_NONE ? 4 : Rugs[Room.Kind];
		Block(3,W/2,D/2,0,W-.62f,D-.62f,.008f);
		Block(Rug,W/2,D/2,.008f,W-.72f,D-.72f,.009f);
		switch (Room.Kind)
		{
		case INDEX_NONE:
			// Banners in the back corners, clear of the four doorways.
			for (float X : {.7f, W-.7f}) Block(4,X,D-.16f,0,.64f,.08f,1.04f);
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
	OutPosition = FVector(Position.X, Position.Y, GridSubsystem->FloorAt(Position));
	return true;
}
