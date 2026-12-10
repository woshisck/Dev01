#include "Inventory/YogGroundItemSubsystem.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "System/YogSettings.h"

// Spatial hash cell edge. Larger than the pickup radius so a pawn only ever scans its 3x3 neighbourhood.
static constexpr float YogGroundItems_CellSize = 250.f;

// Pickup checks per second. Walking speed covers well under the pickup radius between checks.
static constexpr float YogGroundItems_CheckInterval = 0.05f;

// Vertical tolerance, so an item on a balcony is not collected from the floor below.
static constexpr float YogGroundItems_MaxHeightDelta = 200.f;

static int32 GYogGroundItemsDebug = 0;
static FAutoConsoleVariableRef CVarYogGroundItemsDebug(
	TEXT("yog.GroundItems.Debug"),
	GYogGroundItemsDebug,
	TEXT("1 = draw every ground item's pickup radius and its item / count."));

UYogGroundItemSubsystem* UYogGroundItemSubsystem::GetGroundItems(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UYogGroundItemSubsystem>() : nullptr;
}

bool UYogGroundItemSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UYogGroundItemSubsystem::Deinitialize()
{
	Items.Reset();
	CellIndex.Reset();
	ItemsIgnoringAPawn.Reset();
	Visuals.Reset();
	VisualHost = nullptr;
	Super::Deinitialize();
}

TStatId UYogGroundItemSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UYogGroundItemSubsystem, STATGROUP_Tickables);
}

FIntPoint UYogGroundItemSubsystem::CellOf(const FVector& Location) const
{
	return FIntPoint(FMath::FloorToInt32(Location.X / YogGroundItems_CellSize),
	                 FMath::FloorToInt32(Location.Y / YogGroundItems_CellSize));
}

FVector UYogGroundItemSubsystem::SnapToFloor(const FVector& Location) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return Location;
	}
	// World static only: the floor, never the pawn that dropped the item or another ground item.
	FHitResult Hit;
	const FVector Start = Location + FVector(0.f, 0.f, 150.f);
	const FVector End = Location - FVector(0.f, 0.f, 1000.f);
	if (World->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		return Hit.ImpactPoint;
	}
	return Location;
}

UInstancedStaticMeshComponent* UYogGroundItemSubsystem::GetVisualFor(FName Item, float& OutScale, float& OutLift)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	UStaticMesh* Mesh = nullptr;
	OutScale = 1.f;
	if (const UYogRecipeSubsystem* Db = UYogRecipeSubsystem::GetRecipeSubsystem(this))
	{
		FYogItemRow Row;
		if (Db->FindItem(Item, Row))
		{
			Mesh = Row.PickupMesh.LoadSynchronous();
			OutScale = FMath::Max(0.01f, Row.PickupScale);
		}
	}
	if (!Mesh)
	{
		const UYogSettings* Settings = UYogSettings::Get();
		Mesh = Settings ? Settings->DefaultPickupMesh.LoadSynchronous() : nullptr;
	}
	if (!Mesh)
	{
		// Placeholder until art exists: the engine cube is 1 m, so shrink it to a small crate.
		Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		OutScale *= 0.3f;
	}
	if (!Mesh)
	{
		return nullptr;
	}

	// Rest the mesh on the floor whatever its pivot is.
	OutLift = -Mesh->GetBoundingBox().Min.Z * OutScale;

	for (UInstancedStaticMeshComponent* Visual : Visuals)
	{
		if (Visual && Visual->GetStaticMesh() == Mesh)
		{
			return Visual;
		}
	}

	if (!VisualHost)
	{
		FActorSpawnParameters Params;
		Params.Name = MakeUniqueObjectName(World, AActor::StaticClass(), TEXT("YogGroundItems"));
		Params.ObjectFlags |= RF_Transient;
		VisualHost = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
		if (!VisualHost)
		{
			return nullptr;
		}
		USceneComponent* Root = NewObject<USceneComponent>(VisualHost, TEXT("Root"));
		VisualHost->SetRootComponent(Root);
		Root->RegisterComponent();
	}

	UInstancedStaticMeshComponent* Visual = NewObject<UInstancedStaticMeshComponent>(VisualHost);
	Visual->SetStaticMesh(Mesh);
	Visual->SetMobility(EComponentMobility::Movable);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCanEverAffectNavigation(false);
	Visual->SetupAttachment(VisualHost->GetRootComponent());
	Visual->RegisterComponent();
	Visuals.Add(Visual);
	return Visual;
}

int32 UYogGroundItemSubsystem::DropItem(FName Item, int32 Count, FVector Location, APawn* IgnoredUntilLeft)
{
	const UWorld* World = GetWorld();
	if (!World || Item.IsNone() || Count <= 0)
	{
		return 0;
	}

	FGroundItem NewItem;
	NewItem.Id = NextId++;
	NewItem.Item = Item;
	NewItem.Count = Count;
	NewItem.Location = SnapToFloor(Location);
	NewItem.Cell = CellOf(NewItem.Location);
	NewItem.IgnoredPawn = IgnoredUntilLeft;

	const UYogSettings* Settings = UYogSettings::Get();
	NewItem.CollectableAt = World->GetTimeSeconds() + (Settings ? Settings->GroundItemPickupDelay : 0.4f);

	float Scale = 1.f;
	float Lift = 0.f;
	if (UInstancedStaticMeshComponent* Visual = GetVisualFor(Item, Scale, Lift))
	{
		const FRotator Yaw(0.f, FMath::FRandRange(0.f, 360.f), 0.f);
		const FTransform Instance(Yaw, NewItem.Location + FVector(0.f, 0.f, Lift), FVector(Scale));
		NewItem.Visual = Visual;
		NewItem.InstanceId = Visual->AddInstanceById(Instance, true);
	}

	CellIndex.FindOrAdd(NewItem.Cell).Add(NewItem.Id);
	if (IgnoredUntilLeft)
	{
		ItemsIgnoringAPawn.Add(NewItem.Id);
	}
	const int32 Id = NewItem.Id;
	Items.Add(Id, MoveTemp(NewItem));
	return Id;
}

bool UYogGroundItemSubsystem::RemoveGroundItem(int32 GroundItemId)
{
	if (!Items.Contains(GroundItemId))
	{
		return false;
	}
	RemoveInternal(GroundItemId);
	return true;
}

void UYogGroundItemSubsystem::RemoveInternal(int32 Id)
{
	FGroundItem* Found = Items.Find(Id);
	if (!Found)
	{
		return;
	}
	if (UInstancedStaticMeshComponent* Visual = Found->Visual.Get())
	{
		if (Found->InstanceId.IsValid())
		{
			Visual->RemoveInstanceById(Found->InstanceId);
		}
	}
	if (TArray<int32>* CellItems = CellIndex.Find(Found->Cell))
	{
		CellItems->RemoveSwap(Id);
		if (CellItems->IsEmpty())
		{
			CellIndex.Remove(Found->Cell);
		}
	}
	ItemsIgnoringAPawn.Remove(Id);
	Items.Remove(Id);
}

UYogItemBackpackComponent* UYogGroundItemSubsystem::FindBackpack(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	if (const AController* Controller = Pawn->GetController())
	{
		if (UYogItemBackpackComponent* Found = Controller->FindComponentByClass<UYogItemBackpackComponent>())
		{
			return Found;
		}
	}
	if (UYogItemBackpackComponent* Found = Pawn->FindComponentByClass<UYogItemBackpackComponent>())
	{
		return Found;
	}
	const APlayerState* PlayerState = Pawn->GetPlayerState();
	return PlayerState ? PlayerState->FindComponentByClass<UYogItemBackpackComponent>() : nullptr;
}

void UYogGroundItemSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GYogGroundItemsDebug > 0)
	{
		DrawDebug();
	}

	CheckAccumulator += DeltaTime;
	if (CheckAccumulator < YogGroundItems_CheckInterval || Items.IsEmpty())
	{
		return;
	}
	CheckAccumulator = 0.f;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ReleaseIgnoredPawns();

	const double Now = World->GetTimeSeconds();
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (APawn* Pawn = PC ? PC->GetPawn() : nullptr)
		{
			CollectNear(Pawn, Now);
		}
	}
}

void UYogGroundItemSubsystem::ReleaseIgnoredPawns()
{
	const UYogSettings* Settings = UYogSettings::Get();
	const float Radius = Settings ? Settings->GroundItemPickupRadius : 100.f;

	// Checked every pass rather than only near the pawn: a player who drops a stack and walks far away
	// must still be able to collect it on return.
	for (auto It = ItemsIgnoringAPawn.CreateIterator(); It; ++It)
	{
		FGroundItem* Item = Items.Find(*It);
		const APawn* Pawn = Item ? Item->IgnoredPawn.Get() : nullptr;
		if (!Item || !Pawn || FVector::DistSquared2D(Pawn->GetActorLocation(), Item->Location) > FMath::Square(Radius))
		{
			if (Item)
			{
				Item->IgnoredPawn.Reset();
			}
			It.RemoveCurrent();
		}
	}
}

void UYogGroundItemSubsystem::CollectNear(APawn* Pawn, double Now)
{
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	const UYogSettings* Settings = UYogSettings::Get();
	const float Radius = Settings ? Settings->GroundItemPickupRadius : 100.f;
	const FVector PawnLocation = Pawn->GetActorLocation();
	const FIntPoint Center = CellOf(PawnLocation);
	const int32 Reach = FMath::Max(1, FMath::CeilToInt32(Radius / YogGroundItems_CellSize));

	// Gather first: collecting removes entries from the very cell arrays being walked.
	TArray<int32, TInlineAllocator<16>> InRange;
	for (int32 DX = -Reach; DX <= Reach; ++DX)
	{
		for (int32 DY = -Reach; DY <= Reach; ++DY)
		{
			const TArray<int32>* CellItems = CellIndex.Find(Center + FIntPoint(DX, DY));
			if (!CellItems)
			{
				continue;
			}
			for (const int32 Id : *CellItems)
			{
				const FGroundItem& Item = Items[Id];
				if (Item.CollectableAt > Now || Item.IgnoredPawn.Get() == Pawn)
				{
					continue;
				}
				if (FVector::DistSquared2D(PawnLocation, Item.Location) > FMath::Square(Radius)
					|| FMath::Abs(PawnLocation.Z - Item.Location.Z) > YogGroundItems_MaxHeightDelta)
				{
					continue;
				}
				InRange.Add(Id);
			}
		}
	}
	if (InRange.IsEmpty())
	{
		return;
	}

	UYogItemBackpackComponent* Backpack = FindBackpack(Pawn);
	if (!Backpack)
	{
		return;
	}

	for (const int32 Id : InRange)
	{
		FGroundItem* Item = Items.Find(Id);
		if (!Item)
		{
			continue;
		}
		const FName ItemName = Item->Item;
		const int32 Leftover = Backpack->AddItem(ItemName, Item->Count);
		const int32 Collected = Item->Count - Leftover;
		if (Collected <= 0)
		{
			continue;
		}

		if (Leftover <= 0)
		{
			RemoveInternal(Id);
		}
		else
		{
			Item->Count = Leftover;
		}
		OnGroundItemCollected.Broadcast(ItemName, Collected, Pawn);
	}
}

void UYogGroundItemSubsystem::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const UYogSettings* Settings = UYogSettings::Get();
	const float Radius = Settings ? Settings->GroundItemPickupRadius : 100.f;
	const double Now = World->GetTimeSeconds();

	for (const TPair<int32, FGroundItem>& Pair : Items)
	{
		const FGroundItem& Item = Pair.Value;
		const bool bWaiting = Item.CollectableAt > Now || Item.IgnoredPawn.IsValid();
		const FColor Color = bWaiting ? FColor::Orange : FColor::Green;
		DrawDebugCircle(World, Item.Location + FVector(0.f, 0.f, 2.f), Radius, 24, Color, false, -1.f, 0, 1.5f,
			FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);
		DrawDebugString(World, Item.Location + FVector(0.f, 0.f, 60.f),
			FString::Printf(TEXT("%s x%d"), *Item.Item.ToString(), Item.Count), nullptr, Color, 0.f, true);
	}
#endif
}
