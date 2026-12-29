#include "DungeonRTS/DungeonGameMode.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "DungeonRTS/DungeonCameraPawn.h"
#include "DungeonRTS/DungeonGridSubsystem.h"
#include "DungeonRTS/DungeonHUD.h"
#include "DungeonRTS/DungeonPlayerController.h"
#include "DungeonRTS/DungeonPresentationSubsystem.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"
#include "DungeonRTS/DungeonTypes.h"

ADungeonGameMode::ADungeonGameMode()
{
	DefaultPawnClass = ADungeonCameraPawn::StaticClass();
	PlayerControllerClass = ADungeonPlayerController::StaticClass();
	HUDClass = ADungeonHUD::StaticClass();
}

bool ADungeonGameMode::EnsureSimulationStarted()
{
	UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>();
	if (!SimSubsystem)
	{
		return false;
	}
	if (SimSubsystem->IsRunning())
	{
		return true;
	}
	if (!SimSubsystem->StartSimulation(GridWorldOrigin))
	{
		return false;
	}
	ConfigureSimulation(*SimSubsystem->GetSimulation());
	return true;
}

FVector ADungeonGameMode::GetFocusLocation() const
{
	const UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>();
	const UDungeonGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
	const FDungeonSimulation* Sim = SimSubsystem ? SimSubsystem->GetSimulation() : nullptr;
	if (!Sim || !GridSubsystem || !GridSubsystem->IsGridReady())
	{
		return GridWorldOrigin;
	}

	// Frame the throne room with the starting garrison in the foreground.
	if (Sim->Layout.bCastleInterior && Sim->Layout.RelicCell != INDEX_NONE)
	{
		return GridSubsystem->CellToWorld(GridSubsystem->GetGrid().ToPoint(Sim->Layout.RelicCell));
	}
	const int32 FocusCell = Sim->Layout.LairCell != INDEX_NONE ? Sim->Layout.LairCell : Sim->Layout.EntranceCell;
	if (FocusCell == INDEX_NONE)
	{
		return GridSubsystem->CellToWorld(FIntPoint(GridSubsystem->GetGrid().GetWidth() / 2, GridSubsystem->GetGrid().GetHeight() / 2));
	}
	return GridSubsystem->CellToWorld(GridSubsystem->GetGrid().ToPoint(FocusCell));
}

void ADungeonGameMode::ConfigureCamera(ADungeonCameraPawn* CameraPawn) const
{
	const UDungeonGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UDungeonGridSubsystem>();
	if (!CameraPawn || !GridSubsystem || !GridSubsystem->IsGridReady())
	{
		return;
	}

	const FDungeonGrid& Grid = GridSubsystem->GetGrid();
	const FVector2D Min = Grid.GetOrigin();
	const FVector2D Max = Min + FVector2D(Grid.GetWidth(), Grid.GetHeight()) * Grid.GetCellSize();
	CameraPawn->SetBounds(FBox2D(Min, Max));
	CameraPawn->SetFocus(GetFocusLocation());
}

AActor* ADungeonGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Players log in before BeginPlay, so the dungeon has to exist by now for the camera to have a place to start.
	if (!EnsureSimulationStarted())
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}

	const FVector Focus = GetFocusLocation();
	if (!IsValid(GeneratedPlayerStart))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.ObjectFlags |= RF_Transient;
		GeneratedPlayerStart = GetWorld()->SpawnActor<APlayerStart>(Focus, FRotator::ZeroRotator, Params);
	}
	else
	{
		GeneratedPlayerStart->SetActorLocation(Focus);
	}
	return GeneratedPlayerStart;
}

APawn* ADungeonGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	APawn* Pawn = Super::SpawnDefaultPawnAtTransform_Implementation(NewPlayer, SpawnTransform);
	ConfigureCamera(Cast<ADungeonCameraPawn>(Pawn));
	return Pawn;
}

void ADungeonGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!EnsureSimulationStarted())
	{
		UE_LOG(DevKitDungeon, Error, TEXT("ADungeonGameMode could not start the dungeon simulation"));
		return;
	}

	if (UDungeonPresentationSubsystem* Presentation = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>())
	{
		bVisualsBuilt = Presentation->BuildVisuals();
	}
}

void ADungeonGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UDungeonPresentationSubsystem* Presentation = World->GetSubsystem<UDungeonPresentationSubsystem>())
		{
			Presentation->ClearVisuals();
		}
		if (UDungeonSimulationSubsystem* SimSubsystem = World->GetSubsystem<UDungeonSimulationSubsystem>())
		{
			SimSubsystem->StopSimulation();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ADungeonGameMode::RestartDungeon()
{
	UDungeonSimulationSubsystem* SimSubsystem = GetWorld()->GetSubsystem<UDungeonSimulationSubsystem>();
	UDungeonPresentationSubsystem* Presentation = GetWorld()->GetSubsystem<UDungeonPresentationSubsystem>();
	if (!SimSubsystem || !Presentation)
	{
		return;
	}

	// The presentation reads the simulation every frame, so tear it down first and rebuild it last.
	Presentation->ClearVisuals();
	SimSubsystem->StopSimulation();

	if (!SimSubsystem->StartSimulation(GridWorldOrigin))
	{
		UE_LOG(DevKitDungeon, Error, TEXT("RestartDungeon failed: the simulation did not start"));
		return;
	}

	ConfigureSimulation(*SimSubsystem->GetSimulation());
	bVisualsBuilt = Presentation->BuildVisuals();

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APlayerController* Controller = It->Get())
		{
			ConfigureCamera(Cast<ADungeonCameraPawn>(Controller->GetPawn()));
		}
	}
}
