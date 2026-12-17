#include "Character/YogBuildPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Building/YogBuildingDataAsset.h"
#include "Building/YogBuildPlacementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameModes/YogBuildGameMode.h"
#include "InputMappingContext.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Time/YogGameClockSubsystem.h"
#include "UI/YogBuildMenuWidget.h"
#include "UI/YogBuildingPortWidget.h"
#include "UI/YogItemBackpackWidget.h"
#include "UI/YogMinigameWidget.h"

AYogBuildPlayerController::AYogBuildPlayerController()
{
	BuildPlacement = CreateDefaultSubobject<UYogBuildPlacementComponent>(TEXT("BuildPlacement"));
	ItemBackpack = CreateDefaultSubobject<UYogItemBackpackComponent>(TEXT("ItemBackpack"));
	ItemBackpackWidgetClass = UYogItemBackpackWidget::StaticClass();
	BuildingPortWidgetClass = UYogBuildingPortWidget::StaticClass();
}

void AYogBuildPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (BuildMappingContext)
		{
			Subsystem->AddMappingContext(BuildMappingContext, 0);
		}
	}

	if (BuildPlacement)
	{
		BuildPlacement->OnPlacementStarted.AddDynamic(this, &AYogBuildPlayerController::HandlePlacementStarted);
		BuildPlacement->OnPlacementEnded.AddDynamic(this, &AYogBuildPlayerController::HandlePlacementEnded);
	}
}

void AYogBuildPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->SetPauseSource(TEXT("BuildMenu"), false);
		Clock->SetPauseSource(TEXT("Minigame"), false);
	}
	if (BuildPlacement)
	{
		BuildPlacement->OnPlacementStarted.RemoveAll(this);
		BuildPlacement->OnPlacementEnded.RemoveAll(this);
	}
	if (IsMinigameOpen())
	{
		CloseMinigame(false, 0.f);
	}
	if (BuildMenuWidget)
	{
		BuildMenuWidget->RemoveFromParent();
		BuildMenuWidget = nullptr;
	}
	if (ItemBackpackWidget)
	{
		ItemBackpackWidget->RemoveFromParent();
		ItemBackpackWidget = nullptr;
	}
	if (BuildingPortWidget)
	{
		BuildingPortWidget->RemoveFromParent();
		BuildingPortWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AYogBuildPlayerController::SetupInputComponent()
{
	// The base class binds the combat rune grid to Input_OpenBackpack. On a building map the item
	// backpack takes that role, and IMC_YogPlayerBase (commandlet-owned) still maps Tab to it.
	if (Input_ToggleItemBackpack)
	{
		Input_OpenBackpack = nullptr;
	}

	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInputComp)
	{
		return;
	}

	// Started, not Triggered: a held key would otherwise rotate / place every frame.
	if (Input_ToggleBuildMenu)
	{
		EnhancedInputComp->BindAction(Input_ToggleBuildMenu, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleToggleBuildMenu);
	}
	if (Input_BuildConfirm)
	{
		EnhancedInputComp->BindAction(Input_BuildConfirm, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleBuildConfirm);
	}
	if (Input_BuildCancel)
	{
		EnhancedInputComp->BindAction(Input_BuildCancel, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleBuildCancel);
	}
	if (Input_BuildRotate)
	{
		EnhancedInputComp->BindAction(Input_BuildRotate, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleBuildRotate);
	}
	if (Input_ToggleItemBackpack)
	{
		EnhancedInputComp->BindAction(Input_ToggleItemBackpack, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleToggleItemBackpack);
	}
	if (Input_TimeScale)
	{
		EnhancedInputComp->BindAction(Input_TimeScale, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleTimeScale);
	}
	if (Input_ToggleClockPause)
	{
		EnhancedInputComp->BindAction(Input_ToggleClockPause, ETriggerEvent::Started, this, &AYogBuildPlayerController::HandleToggleClockPause);
	}
}

TArray<UYogBuildingDataAsset*> AYogBuildPlayerController::GetBuildCatalog() const
{
	const UWorld* World = GetWorld();
	const AYogBuildGameMode* GameMode = World ? World->GetAuthGameMode<AYogBuildGameMode>() : nullptr;
	if (!GameMode)
	{
		return {};
	}
	return GameMode->GetBuildCatalog();
}

bool AYogBuildPlayerController::IsBuildMenuOpen() const
{
	return BuildMenuWidget && BuildMenuWidget->IsInViewport();
}

bool AYogBuildPlayerController::IsMinigameOpen() const
{
	return MinigameWidget && MinigameWidget->IsInViewport();
}

bool AYogBuildPlayerController::OpenMinigame(AYogBuildingBase* Building, TSubclassOf<UYogMinigameWidget> WidgetClass, APlayerCharacterBase* InPlayer)
{
	if (!IsLocalController() || !IsValid(Building) || !WidgetClass || IsMinigameOpen() || IsBuildMenuOpen() || IsItemBackpackOpen())
	{
		return false;
	}

	UYogMinigameWidget* Widget = CreateWidget<UYogMinigameWidget>(this, WidgetClass);
	if (!Widget)
	{
		return false;
	}

	if (BuildPlacement)
	{
		BuildPlacement->CancelPlacement();
	}
	CloseAnyBuildingPort();

	MinigameWidget = Widget;
	MinigameBuilding = Building;

	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->SetPauseSource(TEXT("Minigame"), true);
	}
	EnterConversationMode();

	Widget->OnFinishedNative.AddUObject(this, &AYogBuildPlayerController::CloseMinigame);
	Widget->BeginMinigame(Building, InPlayer);

	// Centre the popup at its desired size. Do not call SetPositionInViewport here: it resets the
	// anchors to the top-left corner. The slot offsets are already zero, so anchor + alignment centre it.
	Widget->SetAnchorsInViewport(FAnchors(0.5f, 0.5f));
	Widget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
	Widget->AddToViewport(20);
	Widget->SetUserFocus(this);
	return true;
}

void AYogBuildPlayerController::CloseMinigame(bool bSuccess, float Score)
{
	if (!MinigameWidget)
	{
		return;
	}

	UYogMinigameWidget* Widget = MinigameWidget;
	MinigameWidget = nullptr;
	Widget->OnFinishedNative.RemoveAll(this);
	Widget->RemoveFromParent();

	ExitConversationMode();
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->SetPauseSource(TEXT("Minigame"), false);
	}
	ReopenPortUnderPawn();

	if (AYogBuildingBase* Building = MinigameBuilding.Get())
	{
		Building->NotifyMinigameFinished(bSuccess, Score);
	}
	MinigameBuilding.Reset();
}

void AYogBuildPlayerController::OpenBuildMenu()
{
	if (IsBuildMenuOpen() || !IsLocalController())
	{
		return;
	}
	if (!BuildMenuWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Build] %s has no BuildMenuWidgetClass set."), *GetNameSafe(this));
		return;
	}

	if (BuildPlacement)
	{
		BuildPlacement->CancelPlacement();
	}
	CloseItemBackpack();
	CloseAnyBuildingPort();

	if (!BuildMenuWidget)
	{
		BuildMenuWidget = CreateWidget<UYogBuildMenuWidget>(this, BuildMenuWidgetClass);
	}
	if (!BuildMenuWidget)
	{
		return;
	}

	BuildMenuWidget->AddToViewport(10);
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->SetPauseSource(TEXT("BuildMenu"), true);
	}
	SetBlockGameInput(true);
}

void AYogBuildPlayerController::CloseBuildMenu()
{
	if (!IsBuildMenuOpen())
	{
		return;
	}
	BuildMenuWidget->RemoveFromParent();
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->SetPauseSource(TEXT("BuildMenu"), false);
	}
	SetBlockGameInput(false);
	ReopenPortUnderPawn();
}

UYogItemBackpackComponent* AYogBuildPlayerController::GetActiveItemBackpack() const
{
	UYogItemBackpackComponent* Found = UYogItemBackpackComponent::FindOnPlayer(this, GetPawn());
	return Found ? Found : ItemBackpack.Get();
}

bool AYogBuildPlayerController::IsItemBackpackOpen() const
{
	return ItemBackpackWidget && ItemBackpackWidget->IsInViewport();
}

void AYogBuildPlayerController::OpenItemBackpack()
{
	if (IsItemBackpackOpen() || !IsLocalController())
	{
		return;
	}

	CloseBuildMenu();
	if (BuildPlacement)
	{
		BuildPlacement->CancelPlacement();
	}

	if (!ItemBackpackWidget)
	{
		UClass* WidgetClass = ItemBackpackWidgetClass ? ItemBackpackWidgetClass.Get() : UYogItemBackpackWidget::StaticClass();
		ItemBackpackWidget = CreateWidget<UYogItemBackpackWidget>(this, WidgetClass);
	}
	if (!ItemBackpackWidget)
	{
		return;
	}

	// The full backpack screen replaces the port screen; both show the same backpack.
	CloseAnyBuildingPort();

	ItemBackpackWidget->SetContainer(GetActiveItemBackpack());
	ItemBackpackWidget->AddToViewport(10);
	SetBlockGameInput(true);
}

void AYogBuildPlayerController::CloseItemBackpack()
{
	if (!IsItemBackpackOpen())
	{
		return;
	}
	ItemBackpackWidget->RemoveFromParent();
	SetBlockGameInput(false);
	ReopenPortUnderPawn();
}

void AYogBuildPlayerController::ToggleItemBackpack()
{
	if (IsItemBackpackOpen())
	{
		CloseItemBackpack();
	}
	else
	{
		OpenItemBackpack();
	}
}

bool AYogBuildPlayerController::IsBuildingPortOpen() const
{
	return BuildingPortWidget && BuildingPortWidget->IsInViewport();
}

void AYogBuildPlayerController::OpenBuildingPort(AYogBuildingBase* Building, EYogBuildingPort Port)
{
	if (!IsLocalController() || !IsValid(Building) || !Building->GetPortStorage(Port))
	{
		return;
	}
	// Full-screen menus own the screen; the player re-enters the port after closing them.
	if (IsBuildMenuOpen() || IsItemBackpackOpen() || IsMinigameOpen() || (BuildPlacement && BuildPlacement->IsPlacing()))
	{
		return;
	}

	if (!BuildingPortWidget)
	{
		UClass* WidgetClass = BuildingPortWidgetClass ? BuildingPortWidgetClass.Get() : UYogBuildingPortWidget::StaticClass();
		BuildingPortWidget = CreateWidget<UYogBuildingPortWidget>(this, WidgetClass);
	}
	if (!BuildingPortWidget)
	{
		return;
	}

	BuildingPortWidget->ShowPort(Building, Port, GetActiveItemBackpack());
	if (!BuildingPortWidget->IsInViewport())
	{
		BuildingPortWidget->AddToViewport(9);
	}
}

void AYogBuildPlayerController::CloseBuildingPort(AYogBuildingBase* Building, EYogBuildingPort Port)
{
	if (!IsBuildingPortOpen() || BuildingPortWidget->GetBuilding() != Building || BuildingPortWidget->GetPort() != Port)
	{
		return;
	}
	BuildingPortWidget->RemoveFromParent();
}

void AYogBuildPlayerController::CloseAnyBuildingPort()
{
	if (IsBuildingPortOpen())
	{
		BuildingPortWidget->RemoveFromParent();
	}
}

void AYogBuildPlayerController::ReopenPortUnderPawn()
{
	APawn* MyPawn = GetPawn();
	if (!MyPawn || IsBuildingPortOpen())
	{
		return;
	}
	// A menu closed while the player stood in a port: there will be no fresh begin-overlap.
	TArray<AActor*> Buildings;
	MyPawn->GetOverlappingActors(Buildings, AYogBuildingBase::StaticClass());
	for (AActor* Actor : Buildings)
	{
		AYogBuildingBase* Building = Cast<AYogBuildingBase>(Actor);
		for (const EYogBuildingPort Port : { EYogBuildingPort::Import, EYogBuildingPort::Export })
		{
			if (Building && Building->IsPlaced() && Building->IsPawnInPort(MyPawn, Port))
			{
				OpenBuildingPort(Building, Port);
				return;
			}
		}
	}
}

void AYogBuildPlayerController::HandleBuildingRemoved(AYogBuildingBase* Building)
{
	if (IsBuildingPortOpen() && BuildingPortWidget->GetBuilding() == Building)
	{
		BuildingPortWidget->RemoveFromParent();
	}
}

void AYogBuildPlayerController::HandleToggleItemBackpack(const FInputActionValue& Value)
{
	// Closing must still work while the backpack itself is what blocks gameplay input; any other
	// blocker (build menu, dialogue) keeps it shut.
	if (!IsItemBackpackOpen() && IsGameplayInputBlocked() && !IsBuildMenuOpen())
	{
		return;
	}
	ToggleItemBackpack();
}

void AYogBuildPlayerController::ToggleBuildMenu()
{
	if (IsBuildMenuOpen())
	{
		CloseBuildMenu();
	}
	else
	{
		OpenBuildMenu();
	}
}

bool AYogBuildPlayerController::SelectBuildingFromMenu(UYogBuildingDataAsset* Building)
{
	CloseBuildMenu();
	return BuildPlacement && BuildPlacement->BeginPlacement(Building);
}

void AYogBuildPlayerController::HandleToggleBuildMenu(const FInputActionValue& Value)
{
	// Closing must still work while the menu itself is what blocks gameplay input.
	if (!IsBuildMenuOpen() && IsGameplayInputBlocked())
	{
		return;
	}
	ToggleBuildMenu();
}

void AYogBuildPlayerController::HandleBuildConfirm(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked() || !BuildPlacement)
	{
		return;
	}
	BuildPlacement->ConfirmPlacement();
}

void AYogBuildPlayerController::HandleBuildCancel(const FInputActionValue& Value)
{
	if (BuildPlacement)
	{
		BuildPlacement->CancelPlacement();
	}
}

void AYogBuildPlayerController::HandleBuildRotate(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked() || !BuildPlacement)
	{
		return;
	}
	const float Axis = Value.Get<float>();
	BuildPlacement->RotatePreview(Axis < 0.f ? -1 : 1);
}

void AYogBuildPlayerController::HandleTimeScale(const FInputActionValue& Value)
{
	if (IsMinigameOpen())
	{
		return;
	}
	UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this);
	if (!Clock)
	{
		return;
	}
	const float Axis = Value.Get<float>();
	if (FMath::IsNearlyZero(Axis))
	{
		return;
	}
	Clock->StepTimeScale(Axis > 0.f ? 1 : -1);
}

void AYogBuildPlayerController::HandleToggleClockPause(const FInputActionValue& Value)
{
	if (IsMinigameOpen())
	{
		return;
	}
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->SetClockPaused(!Clock->HasPauseSource(TEXT("Manual")));
	}
}

void AYogBuildPlayerController::HandlePlacementStarted(UYogBuildingDataAsset* Building)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem && BuildPlacementMappingContext)
	{
		Subsystem->AddMappingContext(BuildPlacementMappingContext, BuildPlacementContextPriority);
	}
	CloseAnyBuildingPort();
}

void AYogBuildPlayerController::HandlePlacementEnded()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem && BuildPlacementMappingContext)
	{
		Subsystem->RemoveMappingContext(BuildPlacementMappingContext);
	}
	ReopenPortUnderPawn();
}
