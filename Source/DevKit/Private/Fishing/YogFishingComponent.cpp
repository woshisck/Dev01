#include "Fishing/YogFishingComponent.h"

#include "Character/PlayerCharacterBase.h"
#include "Character/YogPlayerControllerBase.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fishing/YogFishableWater.h"
#include "Fishing/YogFishingRig.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Inventory/YogGroundItemSubsystem.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "System/YogSettings.h"
#include "UI/YogFishingHudWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogFishingSession, Log, All);

// How far (uu) the player may be pushed from the cast spot before the line snaps.
static constexpr float YogFishing_MaxDisplacement = 80.f;

UYogFishingComponent::UYogFishingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

UYogFishingComponent* UYogFishingComponent::FindOrAdd(APlayerCharacterBase* Player)
{
	if (!Player)
	{
		return nullptr;
	}

	if (UYogFishingComponent* Existing = Player->FindComponentByClass<UYogFishingComponent>())
	{
		return Existing;
	}

	UYogFishingComponent* Created = NewObject<UYogFishingComponent>(Player);
	Created->RegisterComponent();
	return Created;
}

AYogPlayerControllerBase* UYogFishingComponent::GetPlayerController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<AYogPlayerControllerBase>(Pawn->GetController()) : nullptr;
}

UYogFishingHudWidget* UYogFishingComponent::GetHud()
{
	if (Hud)
	{
		return Hud;
	}

	APlayerController* PlayerController = GetPlayerController();
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return nullptr;
	}

	TSubclassOf<UYogFishingHudWidget> HudClass = UYogSettings::Get()->FishingHudWidgetClass.LoadSynchronous();
	if (!HudClass)
	{
		HudClass = UYogFishingHudWidget::StaticClass();
	}
	Hud = CreateWidget<UYogFishingHudWidget>(PlayerController, HudClass);
	if (Hud)
	{
		Hud->AddToViewport(5);
	}
	return Hud;
}

void UYogFishingComponent::SetStatus(const FText& Text, const FLinearColor& Color)
{
	if (UYogFishingHudWidget* Widget = Text.IsEmpty() ? Hud.Get() : GetHud())
	{
		Widget->SetStatus(Text, Color);
	}
}

void UYogFishingComponent::ShowToast(const FText& Text, const FLinearColor& Color, UTexture2D* Icon)
{
	if (UYogFishingHudWidget* Widget = GetHud())
	{
		Widget->ShowToast(Text, Color, Icon);
	}
}

void UYogFishingComponent::SpawnRigIfNeeded()
{
	if (Rig.IsValid())
	{
		return;
	}

	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!Player || !World)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AYogFishingRig* NewRig = World->SpawnActor<AYogFishingRig>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters))
	{
		NewRig->Init(this, Player);
		Rig = NewRig;
	}
}

void UYogFishingComponent::RegisterWater(AYogFishableWater* InWater)
{
	if (!InWater)
	{
		return;
	}

	NearbyWaters.AddUnique(InWater);
	UpdateTickEnabled();
	RefreshInputHook();
}

void UYogFishingComponent::UnregisterWater(AYogFishableWater* InWater)
{
	NearbyWaters.RemoveAll([InWater](const TWeakObjectPtr<AYogFishableWater>& Candidate)
	{
		return !Candidate.IsValid() || Candidate.Get() == InWater;
	});

	if (HoldWater.Get() == InWater)
	{
		CancelHold();
	}
	UpdateTickEnabled();
	RefreshInputHook();
}

void UYogFishingComponent::RefreshInputHook()
{
	AYogPlayerControllerBase* PlayerController = GetPlayerController();
	if (!PlayerController)
	{
		return;
	}

	const bool bWanted = !NearbyWaters.IsEmpty() || IsFishing();
	const bool bBound = PlayerController->PrimaryActionHandler.IsBoundToObject(this);
	if (bWanted && !bBound)
	{
		PlayerController->PrimaryActionHandler.BindUObject(this, &UYogFishingComponent::HandlePrimaryAction);
	}
	else if (!bWanted && bBound)
	{
		PlayerController->PrimaryActionHandler.Unbind();
	}
}

void UYogFishingComponent::UpdateTickEnabled()
{
	const bool bShouldTick = !NearbyWaters.IsEmpty() || State != EYogFishingState::Idle;
	if (!bShouldTick && Hud)
	{
		// No tick left to hide the cursor ring and hint, so do it before stopping.
		Hud->SetCursorRing(false, 0.f);
		Hud->SetHintVisible(false);
	}
	SetComponentTickEnabled(bShouldTick);
}

AYogFishableWater* UYogFishingComponent::ResolveCastTarget(FVector& OutPoint) const
{
	const APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(GetOwner());
	const AYogPlayerControllerBase* PlayerController = GetPlayerController();

	FVector RayOrigin;
	FVector RayDirection;
	if (!Player || !PlayerController || !PlayerController->DeprojectMousePositionToWorld(RayOrigin, RayDirection))
	{
		return nullptr;
	}

	for (const TWeakObjectPtr<AYogFishableWater>& Candidate : NearbyWaters)
	{
		AYogFishableWater* CandidateWater = Candidate.Get();
		if (CandidateWater && CandidateWater->ResolveCastPoint(Player, RayOrigin, RayDirection, OutPoint))
		{
			return CandidateWater;
		}
	}
	return nullptr;
}

bool UYogFishingComponent::HandlePrimaryAction(bool bPressed)
{
	if (!bPressed)
	{
		const bool bWasConsumed = bPrimaryConsumed;
		bPrimaryConsumed = false;
		CancelHold();
		return bWasConsumed;
	}

	if (IsFishing())
	{
		React();
		bPrimaryConsumed = true;
		return true;
	}

	const AYogPlayerControllerBase* PlayerController = GetPlayerController();
	if (!PlayerController || PlayerController->IsGameplayInputBlocked())
	{
		return false;
	}

	FVector Point;
	AYogFishableWater* Target = ResolveCastTarget(Point);
	if (!Target)
	{
		return false;
	}

	HoldWater = Target;
	HoldTime = 0.f;
	CastPoint = Point;
	bPrimaryConsumed = true;
	SetState(EYogFishingState::Holding);
	return true;
}

void UYogFishingComponent::CancelHold()
{
	if (State != EYogFishingState::Holding)
	{
		return;
	}

	HoldWater.Reset();
	HoldTime = 0.f;
	HoldProgress = 0.f;
	SetState(EYogFishingState::Idle);
}

bool UYogFishingComponent::StartFishing(AYogFishableWater* InWater, const FVector& InCastPoint, const FYogFishingSettings& InSettings)
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(GetOwner());
	AYogPlayerControllerBase* PlayerController = GetPlayerController();
	if (IsFishing() || !InWater || !Player || !PlayerController)
	{
		return false;
	}

	Water = InWater;
	Controller = PlayerController;
	Settings = InSettings;
	CastPoint = InCastPoint;
	StartLocation = Player->GetActorLocation();
	HoldWater.Reset();

	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	FVector ToCast = CastPoint - StartLocation;
	ToCast.Z = 0.0;
	if (!ToCast.IsNearlyZero())
	{
		Player->SetActorRotation(ToCast.Rotation());
	}

	PlayerController->SetBlockGameInput(true);
	bInputBlocked = true;
	InteractPressedHandle = PlayerController->OnInteractPressedRaw.AddUObject(this, &UYogFishingComponent::React);

	SetState(EYogFishingState::Casting);
	UpdateTickEnabled();
	RefreshInputHook();
	GetWorld()->GetTimerManager().SetTimer(StateTimer, this, &UYogFishingComponent::BeginWaiting,
	                                       FMath::Max(Settings.CastDuration, KINDA_SMALL_NUMBER), false);
	return true;
}

void UYogFishingComponent::CancelFishing()
{
	if (State == EYogFishingState::Holding)
	{
		CancelHold();
		return;
	}
	EndSession(EYogFishingResult::Cancelled);
}

FVector UYogFishingComponent::GetBobberLocation() const
{
	FVector Bobber = CastPoint;
	if (const AYogFishableWater* WaterActor = Water.Get())
	{
		Bobber.Z = WaterActor->GetSurfaceZ() + WaterActor->GetWaveHeightAt(CastPoint);
	}

	if (State == EYogFishingState::Bite)
	{
		const double Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		Bobber.Z -= 5.0 + 15.0 * FMath::Abs(FMath::Sin(Time * 18.0));
	}
	return Bobber;
}

void UYogFishingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelHold();
	EndSession(EYogFishingResult::Interrupted);
	// A pending next-tick release would never run once the component is gone.
	ReleaseInputBlock();

	NearbyWaters.Reset();
	RefreshInputHook();

	if (Hud)
	{
		Hud->RemoveFromParent();
		Hud = nullptr;
	}
	if (AYogFishingRig* ActiveRig = Rig.Get())
	{
		ActiveRig->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}

void UYogFishingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	NearbyWaters.RemoveAll([](const TWeakObjectPtr<AYogFishableWater>& Candidate)
	{
		return !Candidate.IsValid();
	});

	if (IsFishing())
	{
		UpdateSession();
	}
	else
	{
		UpdatePreCast(DeltaTime);
	}

	if (NearbyWaters.IsEmpty() && State == EYogFishingState::Idle)
	{
		UpdateTickEnabled();
		RefreshInputHook();
	}
}

void UYogFishingComponent::UpdatePreCast(float DeltaTime)
{
	// The controller can change after a repossess; keep the hook on whoever drives the pawn now.
	RefreshInputHook();

	const AYogPlayerControllerBase* PlayerController = GetPlayerController();
	FVector Point = FVector::ZeroVector;
	AYogFishableWater* Target = nullptr;
	if (PlayerController && !PlayerController->IsGameplayInputBlocked())
	{
		Target = ResolveCastTarget(Point);
	}

	if (State == EYogFishingState::Holding)
	{
		if (!Target || Target != HoldWater.Get())
		{
			CancelHold();
			return;
		}

		HoldTime += DeltaTime;
		CastPoint = Point;

		const FYogFishingSettings TargetSettings = Target->FishingSettings;
		const float Needed = FMath::Max(TargetSettings.CastHoldTime, KINDA_SMALL_NUMBER);
		HoldProgress = FMath::Clamp(HoldTime / Needed, 0.f, 1.f);
		if (UYogFishingHudWidget* Widget = GetHud())
		{
			Widget->SetCursorRing(true, HoldProgress);
			Widget->SetHintVisible(false);
		}

		if (HoldTime >= Needed && !StartFishing(Target, Point, TargetSettings))
		{
			CancelHold();
		}
		return;
	}

	// Idle: show the ring and hint only while the cursor is over castable water. The widget is not
	// created until there is something to show.
	if (UYogFishingHudWidget* Widget = Target ? GetHud() : Hud.Get())
	{
		Widget->SetCursorRing(Target != nullptr, 0.f);
		Widget->SetHintVisible(Target != nullptr);
	}
}

void UYogFishingComponent::UpdateSession()
{
	const APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(GetOwner());
	const bool bLineBroken = !Player || !Water.IsValid() || Player->bIsDead || Player->IsStunned()
		|| FVector::DistSquared(Player->GetActorLocation(), StartLocation) > FMath::Square(YogFishing_MaxDisplacement);
	if (bLineBroken)
	{
		EndSession(EYogFishingResult::Interrupted);
		return;
	}
}

void UYogFishingComponent::SetState(EYogFishingState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;

	switch (State)
	{
	case EYogFishingState::Holding:
		SpawnRigIfNeeded();
		break;
	case EYogFishingState::Casting:
		SpawnRigIfNeeded();
		if (UYogFishingHudWidget* Widget = GetHud())
		{
			Widget->SetCursorRing(false, 0.f);
			Widget->SetHintVisible(false);
		}
		SetStatus(NSLOCTEXT("YogFishing", "Casting", "Casting..."), FLinearColor::White);
		break;
	case EYogFishingState::Waiting:
		SetStatus(NSLOCTEXT("YogFishing", "Waiting", "Waiting for a bite..."), FLinearColor(1.f, 0.9f, 0.3f));
		break;
	case EYogFishingState::Bite:
		SetStatus(NSLOCTEXT("YogFishing", "Bite", "BITE!  Click now!"), FLinearColor(1.f, 0.2f, 0.15f));
		break;
	default:
		SetStatus(FText::GetEmpty(), FLinearColor::White);
		break;
	}

	UE_LOG(LogYogFishingSession, Log, TEXT("%s: state -> %s"), *GetNameSafe(GetOwner()),
	       *StaticEnum<EYogFishingState>()->GetNameStringByValue(static_cast<int64>(State)));
	OnFishingStateChanged.Broadcast(State);
}

void UYogFishingComponent::BeginWaiting()
{
	SetState(EYogFishingState::Waiting);

	const float Delay = FMath::FRandRange(Settings.BiteDelayMin, FMath::Max(Settings.BiteDelayMin, Settings.BiteDelayMax));
	GetWorld()->GetTimerManager().SetTimer(StateTimer, this, &UYogFishingComponent::BeginBite,
	                                       FMath::Max(Delay, KINDA_SMALL_NUMBER), false);
}

void UYogFishingComponent::BeginBite()
{
	SetState(EYogFishingState::Bite);

	GetWorld()->GetTimerManager().SetTimer(StateTimer, FTimerDelegate::CreateUObject(this, &UYogFishingComponent::EndSession, EYogFishingResult::Escaped),
	                                       FMath::Max(Settings.BiteWindow, KINDA_SMALL_NUMBER), false);
}

void UYogFishingComponent::EndSession(EYogFishingResult Result)
{
	if (!IsFishing())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StateTimer);
	}

	if (AYogPlayerControllerBase* PlayerController = Controller.Get())
	{
		PlayerController->OnInteractPressedRaw.Remove(InteractPressedHandle);
	}
	InteractPressedHandle.Reset();

	SetState(EYogFishingState::Idle);
	UpdateTickEnabled();
	RefreshInputHook();

	switch (Result)
	{
	case EYogFishingResult::Caught:
		GrantCatch();
		break;
	case EYogFishingResult::Escaped:
		ShowToast(NSLOCTEXT("YogFishing", "Escaped", "Too slow, it got away."), FLinearColor(1.f, 0.6f, 0.2f));
		break;
	case EYogFishingResult::Cancelled:
		ShowToast(NSLOCTEXT("YogFishing", "Cancelled", "Reeled in."), FLinearColor::White);
		break;
	case EYogFishingResult::Interrupted:
		ShowToast(NSLOCTEXT("YogFishing", "Interrupted", "The line snapped."), FLinearColor(1.f, 0.6f, 0.2f));
		break;
	}
	UE_LOG(LogYogFishingSession, Log, TEXT("%s: ended (%s)"), *GetNameSafe(GetOwner()),
	       *StaticEnum<EYogFishingResult>()->GetNameStringByValue(static_cast<int64>(Result)));

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &UYogFishingComponent::ReleaseInputBlock);
	}

	OnFishingEnded.Broadcast(Result);
}

void UYogFishingComponent::GrantCatch()
{
	APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(GetOwner());
	const AYogFishableWater* WaterActor = Water.Get();

	FYogItemAmount Catch;
	if (!Player || !WaterActor || !WaterActor->RollCatch(Catch))
	{
		ShowToast(NSLOCTEXT("YogFishing", "Empty", "Something bit, but the line came up empty."), FLinearColor(1.f, 0.6f, 0.2f));
		return;
	}

	int32 Leftover = Catch.Count;
	if (UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this))
	{
		Leftover = Backpack->AddItem(Catch.Item, Catch.Count);
	}
	if (Leftover > 0)
	{
		if (UYogGroundItemSubsystem* GroundItems = UYogGroundItemSubsystem::GetGroundItems(this))
		{
			GroundItems->DropItem(Catch.Item, Leftover, Player->GetActorLocation(), Player);
		}
	}

	FString ItemName = Catch.Item.ToString();
	FYogItemRow ItemRow;
	if (const UYogRecipeSubsystem* Recipes = UYogRecipeSubsystem::GetRecipeSubsystem(this))
	{
		if (Recipes->FindItem(Catch.Item, ItemRow) && !ItemRow.DisplayName.IsEmpty())
		{
			ItemName = ItemRow.DisplayName.ToString();
		}
	}

	FString Message = FString::Printf(TEXT("Caught %s x%d"), *ItemName, Catch.Count);
	if (Leftover > 0)
	{
		Message += FString::Printf(TEXT(" (backpack full, %d dropped at your feet)"), Leftover);
	}
	ShowToast(FText::FromString(Message), FLinearColor(0.4f, 1.f, 0.4f), ItemRow.Icon.LoadSynchronous());
	UE_LOG(LogYogFishingSession, Log, TEXT("%s: %s"), *GetNameSafe(GetOwner()), *Message);

	OnFishCaught.Broadcast(Catch.Item, Catch.Count);
}

void UYogFishingComponent::ReleaseInputBlock()
{
	// A new session may have started in between; it owns the block now.
	if (!bInputBlocked || IsFishing())
	{
		return;
	}
	bInputBlocked = false;

	if (AYogPlayerControllerBase* PlayerController = Controller.Get())
	{
		PlayerController->SetBlockGameInput(false);
	}
}

void UYogFishingComponent::React()
{
	switch (State)
	{
	case EYogFishingState::Waiting:
		EndSession(EYogFishingResult::Cancelled);
		break;
	case EYogFishingState::Bite:
		EndSession(EYogFishingResult::Caught);
		break;
	default:
		break;
	}
}
