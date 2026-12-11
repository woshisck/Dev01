#include "Fishing/YogFishingRig.h"

#include "Character/PlayerCharacterBase.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Economy/YogEconomyTypes.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Fishing/YogFishingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "System/YogSettings.h"

static constexpr int32 YogFishingRig_RodSegments = 6;
static constexpr int32 YogFishingRig_LineSegments = 10;
// How long the float flies back to the rod tip after a session ends.
static constexpr float YogFishingRig_ReelDuration = 0.6f;
// Longer when a fish is on the line, so it can be seen.
static constexpr float YogFishingRig_CaughtReelDuration = 1.1f;
// Flapping of the fish while it is reeled in.
static constexpr float YogFishingRig_FishFlapDegrees = 18.f;
static constexpr float YogFishingRig_FishFlapSpeed = 22.f;
// Fraction of the rod length the tip is offset by at Bend = 1.
static constexpr float YogFishingRig_BendReach = 0.35f;

static const FName YogFishingRig_ColorParam(TEXT("Color"));

AYogFishingRig::AYogFishingRig()
{
	PrimaryActorTick.bCanEverTick = true;
	SetCanBeDamaged(false);

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AYogFishingRig::BuildSegments(FSegmentSet& Set, UStaticMesh* Mesh, int32 Count, const FLinearColor& Color)
{
	if (!Mesh)
	{
		return;
	}

	Set.MeshWidth = FMath::Max(static_cast<float>(Mesh->GetBounds().BoxExtent.X) * 2.f, 1.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		USplineMeshComponent* Segment = NewObject<USplineMeshComponent>(this);
		Segment->SetMobility(EComponentMobility::Movable);
		Segment->SetupAttachment(GetRootComponent());
		Segment->SetStaticMesh(Mesh);
		Segment->SetForwardAxis(ESplineMeshAxis::Z, false);
		Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Segment->SetCastShadow(false);
		Segment->SetCanEverAffectNavigation(false);
		Segment->RegisterComponent();

		if (UMaterialInstanceDynamic* Material = Segment->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(YogFishingRig_ColorParam, Color);
		}
		Set.Segments.Add(Segment);
	}
}

void AYogFishingRig::Init(UYogFishingComponent* InFishing, APlayerCharacterBase* InPlayer)
{
	Fishing = InFishing;
	Player = InPlayer;

	const UYogSettings* Settings = UYogSettings::Get();
	BuildSegments(Rod, Settings->RodSegmentMesh.LoadSynchronous(), YogFishingRig_RodSegments, Settings->RodColor);
	BuildSegments(Line, Settings->LineSegmentMesh.LoadSynchronous(), YogFishingRig_LineSegments, Settings->LineColor);

	if (UStaticMesh* FloatMesh = Settings->FloatMesh.LoadSynchronous())
	{
		FloatMeshWidth = FMath::Max(static_cast<float>(FloatMesh->GetBounds().BoxExtent.X) * 2.f, 1.f);

		FloatComponent = NewObject<UStaticMeshComponent>(this);
		FloatComponent->SetMobility(EComponentMobility::Movable);
		FloatComponent->SetupAttachment(GetRootComponent());
		FloatComponent->SetStaticMesh(FloatMesh);
		FloatComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FloatComponent->SetCastShadow(false);
		FloatComponent->SetCanEverAffectNavigation(false);
		FloatComponent->SetWorldScale3D(FVector(Settings->FloatRadius * 2.f / FloatMeshWidth));
		FloatComponent->SetVisibility(false);
		FloatComponent->RegisterComponent();

		if (UMaterialInstanceDynamic* Material = FloatComponent->CreateDynamicMaterialInstance(0))
		{
			Material->SetVectorParameterValue(YogFishingRig_ColorParam, Settings->FloatColor);
		}
	}

	if (InFishing)
	{
		InFishing->OnFishingEnded.AddDynamic(this, &AYogFishingRig::HandleFishingEnded);
		InFishing->OnFishCaught.AddDynamic(this, &AYogFishingRig::HandleFishCaught);
	}

	// The rod grows from an animated socket, so read it after the player's mesh has updated this frame.
	if (InPlayer)
	{
		AddTickPrerequisiteActor(InPlayer);
	}
}

void AYogFishingRig::SetSegmentScale(USplineMeshComponent* Segment, float StartRadius, float EndRadius, float MeshWidth) const
{
	Segment->SetStartScale(FVector2D(StartRadius * 2.f / MeshWidth), false);
	Segment->SetEndScale(FVector2D(EndRadius * 2.f / MeshWidth), false);
}

void AYogFishingRig::HandleFishCaught(FName Item, int32 Count)
{
	PendingCatchItem = Item;
}

void AYogFishingRig::ShowCaughtFish(FName Item)
{
	const UYogRecipeSubsystem* Recipes = UYogRecipeSubsystem::GetRecipeSubsystem(this);
	FYogItemRow Row;
	if (!Recipes || !Recipes->FindItem(Item, Row))
	{
		return;
	}

	UStaticMesh* FishMesh = Row.PickupMesh.LoadSynchronous();
	if (!FishMesh)
	{
		return;
	}

	const float Scale = FMath::Max(0.01f, Row.PickupScale);
	const FBox Bounds = FishMesh->GetBoundingBox();
	CaughtFishCenterOffset = Bounds.GetCenter() * Scale;
	CaughtFishHalfHeight = Bounds.GetExtent().Z * Scale;

	if (!CaughtFishComponent)
	{
		CaughtFishComponent = NewObject<UStaticMeshComponent>(this);
		CaughtFishComponent->SetMobility(EComponentMobility::Movable);
		CaughtFishComponent->SetupAttachment(GetRootComponent());
		CaughtFishComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CaughtFishComponent->SetCastShadow(false);
		CaughtFishComponent->SetCanEverAffectNavigation(false);
		CaughtFishComponent->SetVisibility(false);
		CaughtFishComponent->RegisterComponent();
	}
	CaughtFishComponent->SetStaticMesh(FishMesh);
	CaughtFishComponent->SetWorldScale3D(FVector(Scale));
	bFishShown = true;
}

void AYogFishingRig::HandleFishingEnded(EYogFishingResult Result)
{
	bLingerCaught = Result == EYogFishingResult::Caught;
	bFishShown = false;
	LingerDuration = bLingerCaught ? YogFishingRig_CaughtReelDuration : YogFishingRig_ReelDuration;
	LingerLeft = Result == EYogFishingResult::Interrupted ? 0.f : LingerDuration;

	const FName CaughtItem = PendingCatchItem;
	PendingCatchItem = NAME_None;

	if (!bLingerCaught)
	{
		return;
	}

	if (!CaughtItem.IsNone())
	{
		ShowCaughtFish(CaughtItem);
	}

	const UYogSettings* Settings = UYogSettings::Get();
	if (UNiagaraSystem* Effect = Settings->CatchSplashVFX.LoadSynchronous())
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, LastFloatLocation);
	}
	if (USoundBase* Sound = Settings->CatchSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, LastFloatLocation);
	}
}

void AYogFishingRig::EnterState(EYogFishingState NewState, const UYogFishingComponent& FishingComponent)
{
	LastState = NewState;
	StateTime = 0.f;

	const UYogSettings* Settings = UYogSettings::Get();
	const APlayerCharacterBase* PlayerPawn = Player.Get();
	const FVector Landing = FishingComponent.GetBobberLocation();

	switch (NewState)
	{
	case EYogFishingState::Casting:
		if (USoundBase* Sound = Settings->CastSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, PlayerPawn ? PlayerPawn->GetActorLocation() : Landing);
		}
		break;
	case EYogFishingState::Waiting:
		if (UNiagaraSystem* Effect = Settings->LandSplashVFX.LoadSynchronous())
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Landing);
		}
		if (USoundBase* Sound = Settings->LandSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, Landing);
		}
		break;
	case EYogFishingState::Bite:
		if (UNiagaraSystem* Effect = Settings->BiteSplashVFX.LoadSynchronous())
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Landing);
		}
		if (USoundBase* Sound = Settings->BiteSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, Landing);
		}
		break;
	default:
		break;
	}
}

void AYogFishingRig::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UYogFishingComponent* FishingComponent = Fishing.Get();
	APlayerCharacterBase* PlayerPawn = Player.Get();
	if (!FishingComponent || !PlayerPawn)
	{
		Destroy();
		return;
	}

	const EYogFishingState State = FishingComponent->GetFishingState();
	if (State != LastState)
	{
		EnterState(State, *FishingComponent);
	}
	StateTime += DeltaSeconds;

	const bool bSessionActive = FishingComponent->IsFishing();
	const bool bReeling = !bSessionActive && State == EYogFishingState::Idle && LingerLeft > 0.f;
	if (bReeling)
	{
		LingerLeft -= DeltaSeconds;
	}
	if (State == EYogFishingState::Idle && !bReeling)
	{
		Destroy();
		return;
	}

	const UYogSettings* Settings = UYogSettings::Get();
	const FYogFishingSettings& Session = FishingComponent->GetSettings();

	// Rod base: the hand socket, or the chest when the skeleton has no such socket.
	FVector Base = PlayerPawn->GetActorLocation() + PlayerPawn->GetActorForwardVector() * 20.0 + FVector(0.0, 0.0, 20.0);
	if (const USkeletalMeshComponent* Mesh = PlayerPawn->GetMesh())
	{
		if (Mesh->DoesSocketExist(Settings->RodSocketName))
		{
			Base = Mesh->GetSocketLocation(Settings->RodSocketName);
		}
	}

	// Target: the cursor point while holding, the cast point afterwards.
	const FVector Target = bSessionActive || bReeling ? FishingComponent->GetBobberLocation() : FishingComponent->GetCastPoint();

	FVector Flat = Target - Base;
	Flat.Z = 0.0;
	if (!Flat.Normalize())
	{
		Flat = PlayerPawn->GetActorForwardVector().GetSafeNormal2D();
	}
	const float Pitch = FMath::DegreesToRadians(Settings->RodPitchDegrees);
	const FVector Direction = Flat * FMath::Cos(Pitch) + FVector::UpVector * FMath::Sin(Pitch);
	const float Length = Settings->RodLength;
	const FVector TipStraight = Base + Direction * Length;

	// The tip bends towards the water, which is also towards the float.
	FVector BendDirection = Target - TipStraight;
	BendDirection -= Direction * FVector::DotProduct(BendDirection, Direction);
	if (!BendDirection.Normalize())
	{
		BendDirection = -FVector::UpVector;
	}

	const double Time = GetWorld()->GetTimeSeconds();
	float BendTarget = 0.1f;
	float BendSpeed = 10.f;
	float LineSag = 0.f;
	bool bFloatVisible = false;
	FVector FloatLocation = Target;

	switch (State)
	{
	case EYogFishingState::Holding:
		BendTarget = 0.1f + 0.3f * FishingComponent->GetHoldProgress();
		break;
	case EYogFishingState::Casting:
	{
		const float Alpha = FMath::Clamp(StateTime / FMath::Max(Session.CastDuration, KINDA_SMALL_NUMBER), 0.f, 1.f);
		// Wind back first (negative bend), then whip forward.
		BendTarget = Alpha < 0.4f ? FMath::Lerp(0.1f, -0.55f, Alpha / 0.4f)
		                          : FMath::Lerp(-0.55f, 0.45f, FMath::SmoothStep(0.f, 1.f, (Alpha - 0.4f) / 0.6f));
		BendSpeed = 25.f;

		const float Flight = FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f);
		const float Arc = FMath::Min(100.f, static_cast<float>(FVector::Dist(TipStraight, Target)) * 0.25f);
		FloatLocation = FMath::Lerp(TipStraight, Target, static_cast<double>(Flight)) + FVector::UpVector * (Arc * FMath::Sin(Alpha * UE_PI));
		LineSag = 10.f;
		bFloatVisible = true;
		break;
	}
	case EYogFishingState::Waiting:
		BendTarget = 0.32f + 0.04f * FMath::Sin(Time * 1.7);
		LineSag = 25.f + 4.f * FMath::Sin(Time * 1.1);
		bFloatVisible = true;
		break;
	case EYogFishingState::Bite:
		BendTarget = 0.5f + 0.22f * FMath::Sin(Time * 38.0);
		BendSpeed = 40.f;
		LineSag = 3.f;
		bFloatVisible = true;
		break;
	default:
		if (bReeling)
		{
			const float Progress = 1.f - FMath::Clamp(LingerLeft / LingerDuration, 0.f, 1.f);
			BendTarget = bLingerCaught ? FMath::Lerp(0.85f, 0.1f, Progress) : 0.1f;
			FloatLocation = FMath::Lerp(Target, TipStraight, static_cast<double>(FMath::InterpEaseIn(0.f, 1.f, Progress, 2.f)));
			LineSag = 5.f;
			bFloatVisible = Progress < 1.f;
		}
		break;
	}
	Bend = FMath::FInterpTo(Bend, BendTarget, DeltaSeconds, BendSpeed);
	LastFloatLocation = FloatLocation;

	// Rod: a parabola along the rod axis, bent sideways towards BendDirection, most strongly at the tip.
	const float TipOffset = Bend * Length * YogFishingRig_BendReach;
	auto RodPoint = [&](float S) { return Base + Direction * (Length * S) + BendDirection * (TipOffset * S * S); };
	auto RodSlope = [&](float S) { return Direction * Length + BendDirection * (2.f * TipOffset * S); };

	const int32 RodCount = Rod.Segments.Num();
	for (int32 Index = 0; Index < RodCount; ++Index)
	{
		const float S0 = static_cast<float>(Index) / RodCount;
		const float S1 = static_cast<float>(Index + 1) / RodCount;
		const float Step = S1 - S0;
		USplineMeshComponent* Segment = Rod.Segments[Index];
		Segment->SetStartAndEnd(RodPoint(S0), RodSlope(S0) * Step, RodPoint(S1), RodSlope(S1) * Step, false);
		SetSegmentScale(Segment, FMath::Lerp(Settings->RodBaseRadius, Settings->RodTipRadius, S0),
		                FMath::Lerp(Settings->RodBaseRadius, Settings->RodTipRadius, S1), Rod.MeshWidth);
		Segment->UpdateMesh();
	}

	// Line: rod tip to float with a downward sag that tightens on a bite.
	const FVector LineStart = RodPoint(1.f);
	const FVector Span = FloatLocation - LineStart;
	auto LinePoint = [&](float U) { return LineStart + Span * U + FVector(0.0, 0.0, -LineSag * 4.f * U * (1.f - U)); };
	auto LineSlope = [&](float U) { return Span + FVector(0.0, 0.0, -LineSag * 4.f * (1.f - 2.f * U)); };

	const int32 LineCount = Line.Segments.Num();
	for (int32 Index = 0; Index < LineCount; ++Index)
	{
		const float U0 = static_cast<float>(Index) / LineCount;
		const float U1 = static_cast<float>(Index + 1) / LineCount;
		const float Step = U1 - U0;
		USplineMeshComponent* Segment = Line.Segments[Index];
		Segment->SetVisibility(bFloatVisible);
		if (!bFloatVisible)
		{
			continue;
		}
		Segment->SetStartAndEnd(LinePoint(U0), LineSlope(U0) * Step, LinePoint(U1), LineSlope(U1) * Step, false);
		SetSegmentScale(Segment, Settings->LineRadius, Settings->LineRadius, Line.MeshWidth);
		Segment->UpdateMesh();
	}

	if (FloatComponent)
	{
		FloatComponent->SetVisibility(bFloatVisible);
		FloatComponent->SetWorldLocation(FloatLocation);
	}

	if (CaughtFishComponent)
	{
		const bool bShowFish = bFishShown && bReeling && bFloatVisible;
		CaughtFishComponent->SetVisibility(bShowFish);
		if (bShowFish)
		{
			// Head towards the rod tip; the pivot is corrected so the fish sits on top of the float by its bounds center.
			FVector ToTip = TipStraight - FloatLocation;
			ToTip.Z = 0.0;
			const float Yaw = ToTip.IsNearlyZero() ? 0.f : static_cast<float>(ToTip.Rotation().Yaw);
			const float Flap = FMath::Sin(static_cast<float>(Time) * YogFishingRig_FishFlapSpeed) * YogFishingRig_FishFlapDegrees;
			const FRotator FishRotation(0.f, Yaw + Settings->CaughtFishYawOffset, Flap);
			const FVector Anchor = FloatLocation + FVector(0.0, 0.0, Settings->FloatRadius + CaughtFishHalfHeight);
			CaughtFishComponent->SetWorldLocationAndRotation(Anchor - FishRotation.RotateVector(CaughtFishCenterOffset), FishRotation);
		}
	}
}
