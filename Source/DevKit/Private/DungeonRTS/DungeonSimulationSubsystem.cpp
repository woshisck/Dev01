#include "DungeonRTS/DungeonSimulationSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "DungeonRTS/DungeonDefinitionSubsystem.h"
#include "DungeonRTS/DungeonGenerator.h"
#include "DungeonRTS/DungeonGridSubsystem.h"

bool UDungeonSimulationSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UDungeonSimulationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UDungeonGridSubsystem>();
	Super::Initialize(Collection);
}

void UDungeonSimulationSubsystem::Deinitialize()
{
	Simulation.Reset();
	Super::Deinitialize();
}

bool UDungeonSimulationSubsystem::IsTickable() const
{
	return Simulation.IsValid() && Super::IsTickable();
}

TStatId UDungeonSimulationSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDungeonSimulationSubsystem, STATGROUP_Tickables);
}

bool UDungeonSimulationSubsystem::StartSimulation(const FVector& WorldOrigin)
{
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UDungeonGridSubsystem* GridSubsystem = World ? World->GetSubsystem<UDungeonGridSubsystem>() : nullptr;
	UDungeonDefinitionSubsystem* Definitions = GameInstance ? GameInstance->GetSubsystem<UDungeonDefinitionSubsystem>() : nullptr;
	const UDungeonSettings* Settings = UDungeonSettings::Get();
	if (!GridSubsystem || !Definitions || !Settings)
	{
		UE_LOG(DevKitDungeon, Error, TEXT("Cannot start the dungeon simulation: missing grid or definition subsystem"));
		return false;
	}

	FDungeonSimSettings SimSettings = Settings->Simulation;
	SimSettings.GridWidth = FMath::Max(SimSettings.GridWidth, FDungeonGenerator::MinWidth);
	SimSettings.GridHeight = FMath::Max(SimSettings.GridHeight, FDungeonGenerator::MinHeight);

	// Without workers nothing would ever carry out a dig or build order.
	SimSettings.bInstantConstruction |= !SimSettings.bWorkersEnabled;

	TArray<FBox> CastleFloors;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("DungeonCastleFloor")))
		{
			CastleFloors.Add(It->GetStaticMeshComponent()->Bounds.GetBox());
		}
	}
	const bool bBuilder = World->GetMapName().EndsWith(TEXT("RTS_Castle"));
	if (bBuilder || !CastleFloors.IsEmpty())
	{
		// The castle's floor boundaries and encounter anchors use two-metre spacing.
		SimSettings.CellSize = 200.f;
		UE_LOG(DevKitDungeon, Log, TEXT("Castle interior: %d floor sections"), CastleFloors.Num());
	}
	GridSubsystem->InitializeGrid(SimSettings, WorldOrigin);
	GridSubsystem->SetFloorSections(CastleFloors);

	Simulation = MakeUnique<FDungeonSimulation>(GridSubsystem->GetGrid());
	Simulation->Initialize(SimSettings, Definitions->GetUnitDefinitions());
	if (bBuilder)
	{
		if (!Simulation->StartCastle())
		{
			Simulation.Reset();
			return false;
		}
	}
	else
	{
		FDungeonGenerator::GenerateStarterDungeon(*Simulation, CastleFloors);
	}

	TimeScale = !Simulation->Layout.Rooms.IsEmpty() && !FParse::Param(FCommandLine::Get(), TEXT("CastleCutaway")) ? 0.f : 1.f;
	UE_LOG(DevKitDungeon, Log, TEXT("Dungeon simulation started: %dx%d grid, %d units, %d structures"),
		SimSettings.GridWidth, SimSettings.GridHeight, Simulation->Units.GetActiveCount(), Simulation->Structures.GetActiveCount());
	return true;
}

void UDungeonSimulationSubsystem::StopSimulation()
{
	Simulation.Reset();
}

void UDungeonSimulationSubsystem::SetTimeScale(float NewTimeScale)
{
	TimeScale = FMath::Clamp(NewTimeScale, 0.f, 5.f);
}

void UDungeonSimulationSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Simulation.IsValid())
	{
		return;
	}

	// Clamp hitches so a long frame cannot ask for a burst of steps; the simulation limits steps per frame as well.
	Simulation->Update(FMath::Min(DeltaTime, 0.25f), TimeScale);

	TArray<FDungeonEvent> Events;
	Simulation->DrainEvents(Events);
	for (const FDungeonEvent& Event : Events)
	{
		OnDungeonEvent.Broadcast(Event);
	}
}
