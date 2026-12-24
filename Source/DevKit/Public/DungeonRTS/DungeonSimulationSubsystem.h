#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DungeonRTS/DungeonSimulation.h"
#include "DungeonSimulationSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnDungeonEvent, const FDungeonEvent&);

/**
 * Unreal-facing owner of the dungeon simulation. Idle until a game mode calls StartSimulation, so other
 * maps pay nothing. Ticks the fixed-step simulation, then publishes its events to listeners.
 */
UCLASS()
class DEVKIT_API UDungeonSimulationSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual bool IsTickable() const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Builds the grid, the simulation and the starter dungeon. False when the setup failed. */
	bool StartSimulation(const FVector& WorldOrigin);
	void StopSimulation();

	bool IsRunning() const { return Simulation.IsValid(); }

	FDungeonSimulation* GetSimulation() { return Simulation.Get(); }
	const FDungeonSimulation* GetSimulation() const { return Simulation.Get(); }

	/** 0 pauses the simulation, 1 is normal speed. Presentation and input keep running. */
	void SetTimeScale(float NewTimeScale);
	float GetTimeScale() const { return TimeScale; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetStone() const { return Simulation.IsValid() ? Simulation->GetStone() : 0; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetGold() const { return Simulation.IsValid() ? Simulation->GetGold() : 0; }

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	int32 GetWaveNumber() const { return Simulation.IsValid() ? Simulation->WaveNumber : 0; }

	/** Called on the game thread after each frame's steps, once per event. */
	FOnDungeonEvent OnDungeonEvent;

private:
	TUniquePtr<FDungeonSimulation> Simulation;
	float TimeScale = 1.f;
};
