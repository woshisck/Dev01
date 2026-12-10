#include "GameModes/YogBuildGameMode.h"

#include "Building/YogBuildingDataAsset.h"
#include "Character/YogBuildPlayerController.h"
#include "Time/YogGameClockSubsystem.h"

AYogBuildGameMode::AYogBuildGameMode(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PlayerControllerClass = AYogBuildPlayerController::StaticClass();
}

const TArray<UYogBuildingDataAsset*>& AYogBuildGameMode::GetBuildCatalog() const
{
	return ObjectPtrDecay(BuildCatalog);
}

void AYogBuildGameMode::StartPlay()
{
	Super::StartPlay();

	// Only building maps count days; combat rooms leave the clock idle.
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->StartClock();
	}
}
