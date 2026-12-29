#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DungeonGameMode.generated.h"

class ADungeonCameraPawn;
class APlayerStart;
class FDungeonSimulation;

/**
 * Entry point for the dungeon defence mode. Works on any map: open it with
 * "?game=/Script/DevKit.DungeonGameMode" or set it as the world's GameMode Override.
 * The map only needs to exist; the dungeon is generated and rendered at runtime.
 */
UCLASS()
class DEVKIT_API ADungeonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADungeonGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;

	/** Discards the current run and generates a fresh dungeon. */
	void RestartDungeon();

	/** Outer corner of grid cell (0,0). Z is the floor height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FVector GridWorldOrigin = FVector::ZeroVector;

protected:
	/** Applies mode rules to a freshly started simulation, before its first step. */
	virtual void ConfigureSimulation(FDungeonSimulation& Sim) const {}

private:
	/** Starts the simulation once. Safe to call repeatedly. */
	bool EnsureSimulationStarted();

	void ConfigureCamera(ADungeonCameraPawn* CameraPawn) const;
	FVector GetFocusLocation() const;

	UPROPERTY(Transient)
	TObjectPtr<APlayerStart> GeneratedPlayerStart;

	bool bVisualsBuilt = false;
};
