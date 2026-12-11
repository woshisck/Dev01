#include "Fishing/YogFishableWater.h"

#include "Character/PlayerCharacterBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Fishing/YogFishingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogFishing, Log, All);

AYogFishableWater::AYogFishableWater()
{
	ShoreZone = CreateDefaultSubobject<UBoxComponent>(TEXT("ShoreZone"));
	ShoreZone->SetupAttachment(SurfaceRoot);
	ShoreZone->SetMobility(EComponentMobility::Static);
	ShoreZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ShoreZone->SetCollisionObjectType(ECC_WorldDynamic);
	ShoreZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	ShoreZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ShoreZone->SetGenerateOverlapEvents(true);
	ShoreZone->SetCanEverAffectNavigation(false);
}

void AYogFishableWater::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateShoreZoneExtent();
}

void AYogFishableWater::BeginPlay()
{
	Super::BeginPlay();

	// The box is static and serialized from the editor; resizing here only matters if a property changed after that.
	UpdateShoreZoneExtent();

	ShoreZone->OnComponentBeginOverlap.AddDynamic(this, &AYogFishableWater::OnShoreZoneBeginOverlap);
	ShoreZone->OnComponentEndOverlap.AddDynamic(this, &AYogFishableWater::OnShoreZoneEndOverlap);
}

void AYogFishableWater::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const APlayerCharacterBase* Player = NearbyPlayer.Get())
	{
		if (UYogFishingComponent* Fishing = Player->FindComponentByClass<UYogFishingComponent>())
		{
			Fishing->UnregisterWater(this);
		}
	}
	NearbyPlayer.Reset();

	Super::EndPlay(EndPlayReason);
}

void AYogFishableWater::UpdateShoreZoneExtent()
{
	if (!ShoreZone)
	{
		return;
	}

	const float Margin = FMath::Max(ShoreMargin, MaxCastDistance);
	const FVector Extent(SurfaceSize.X * 0.5 + Margin, SurfaceSize.Y * 0.5 + Margin, ShoreZoneHalfHeight);
	if (!ShoreZone->GetUnscaledBoxExtent().Equals(Extent))
	{
		ShoreZone->SetBoxExtent(Extent);
	}
}

void AYogFishableWater::SetFishingEnabled(bool bEnabled)
{
	bFishingEnabled = bEnabled;
}

bool AYogFishableWater::ResolveCastPoint(const APlayerCharacterBase* Player, const FVector& RayOrigin, const FVector& RayDirection,
                                         FVector& OutCastPoint) const
{
	const UWorld* World = GetWorld();
	if (!bFishingEnabled || !Player || !World)
	{
		return false;
	}

	const UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
	if (!Movement || !Capsule || !Movement->IsMovingOnGround())
	{
		return false;
	}

	const FVector PlayerLocation = Player->GetActorLocation();
	const float FootZ = PlayerLocation.Z - Capsule->GetScaledCapsuleHalfHeight();
	const float SurfaceZ = GetSurfaceZ();
	if (FootZ < SurfaceZ - MaxWadeDepth)
	{
		return false;
	}

	// The cursor point is where the mouse ray meets the calm surface plane. Waves move the drawn surface by
	// a few tens of uu at most, which is well inside what a cast needs.
	if (FMath::Abs(RayDirection.Z) <= KINDA_SMALL_NUMBER)
	{
		return false;
	}
	const double RayLength = (SurfaceZ - RayOrigin.Z) / RayDirection.Z;
	if (RayLength < 0.0)
	{
		return false;
	}
	const FVector Target = RayOrigin + RayDirection * RayLength;

	if (!ContainsXY(Target))
	{
		return false;
	}

	const double Distance = FVector::Dist2D(PlayerLocation, Target);
	if (Distance > MaxCastDistance || Distance < MinCastDistance)
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(YogFishingProbe), false);
	QueryParams.AddIgnoredActor(Player);
	QueryParams.AddIgnoredActor(this);

	const float TraceTopZ = FMath::Max(FootZ, SurfaceZ) + ProbeStartHeight;
	const float TraceBottomZ = SurfaceZ - WaterDepth;
	const FVector Start(Target.X, Target.Y, TraceTopZ);
	const FVector End(Target.X, Target.Y, TraceBottomZ);
	FHitResult Hit;
	const bool bHitGround = World->LineTraceSingleByChannel(Hit, Start, End, ProbeChannel, QueryParams);

	// No ground hit means the water is deeper than the probe can see, which is still water.
	const float GroundZ = bHitGround ? static_cast<float>(Hit.ImpactPoint.Z) : TraceBottomZ;
	const bool bIsWater = GroundZ <= SurfaceZ - MinWaterDepth;

#if ENABLE_DRAW_DEBUG
	if (bDebugProbe)
	{
		const FColor Color = bIsWater ? FColor::Green : FColor::Red;
		DrawDebugLine(World, Start, FVector(Target.X, Target.Y, GroundZ), Color, false, 0.f);
		DrawDebugSphere(World, FVector(Target.X, Target.Y, GroundZ), 8.f, 6, Color, false, 0.f);
	}
#endif

	if (!bIsWater)
	{
		return false;
	}

	OutCastPoint = FVector(Target.X, Target.Y, SurfaceZ);
	return true;
}

bool AYogFishableWater::RollCatch(FYogItemAmount& OutCatch) const
{
	const UDataTable* Table = LootTable.LoadSynchronous();
	if (!Table)
	{
		UE_LOG(LogYogFishing, Warning, TEXT("%s has no LootTable; nothing to catch."), *GetNameSafe(this));
		return false;
	}

	if (Table->GetRowStruct() != FYogFishingLootRow::StaticStruct())
	{
		UE_LOG(LogYogFishing, Error, TEXT("%s: LootTable %s does not use FYogFishingLootRow."), *GetNameSafe(this), *GetNameSafe(Table));
		return false;
	}

	TArray<const FYogFishingLootRow*> Eligible;
	double TotalWeight = 0.0;
	Table->ForeachRow<FYogFishingLootRow>(TEXT("AYogFishableWater::RollCatch"),
		[this, &Eligible, &TotalWeight](const FName& RowName, const FYogFishingLootRow& Row)
		{
			const bool bPoolMatches = Row.Pool.IsNone() || Row.Pool == LootPool;
			const bool bRoughnessMatches = Roughness >= Row.MinRoughness && Roughness <= Row.MaxRoughness;
			if (bPoolMatches && bRoughnessMatches && !Row.Item.IsNone() && Row.Weight > 0.f)
			{
				Eligible.Add(&Row);
				TotalWeight += Row.Weight;
			}
		});

	if (Eligible.IsEmpty())
	{
		UE_LOG(LogYogFishing, Warning, TEXT("%s: no loot row is eligible (pool '%s', roughness %.2f)."),
		       *GetNameSafe(this), *LootPool.ToString(), Roughness);
		return false;
	}

	double Roll = FMath::FRand() * TotalWeight;
	const FYogFishingLootRow* Picked = Eligible.Last();
	for (const FYogFishingLootRow* Row : Eligible)
	{
		Roll -= Row->Weight;
		if (Roll <= 0.0)
		{
			Picked = Row;
			break;
		}
	}

	OutCatch.Item = Picked->Item;
	OutCatch.Count = FMath::RandRange(FMath::Max(Picked->MinCount, 1), FMath::Max(Picked->MinCount, Picked->MaxCount));
	return true;
}

void AYogFishableWater::OnShoreZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                                bool bFromSweep, const FHitResult& SweepHitResult)
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(OtherActor);
	if (!Player)
	{
		return;
	}

	NearbyPlayer = Player;
	if (UYogFishingComponent* Fishing = UYogFishingComponent::FindOrAdd(Player))
	{
		Fishing->RegisterWater(this);
	}
}

void AYogFishableWater::OnShoreZoneEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(OtherActor);
	if (!Player)
	{
		return;
	}

	if (UYogFishingComponent* Fishing = Player->FindComponentByClass<UYogFishingComponent>())
	{
		Fishing->UnregisterWater(this);
	}
	if (NearbyPlayer.Get() == Player)
	{
		NearbyPlayer.Reset();
	}
}
