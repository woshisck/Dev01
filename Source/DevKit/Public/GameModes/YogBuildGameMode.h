#pragma once

#include "CoreMinimal.h"
#include "GameModes/YogGameMode.h"
#include "YogBuildGameMode.generated.h"

class UYogBuildingDataAsset;

/**
 * Game mode for grid-building maps. Keeps everything AYogGameMode owns (spawn, death / revive,
 * enemy registry, transitions) and adds the list of structures the player may build here.
 * Grid layout is per map (AYogBuildGrid actors), not a game mode concern.
 */
UCLASS()
class DEVKIT_API AYogBuildGameMode : public AYogGameMode
{
	GENERATED_BODY()

public:
	AYogBuildGameMode(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Structures listed in the build menu, in display order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TArray<TObjectPtr<UYogBuildingDataAsset>> BuildCatalog;

	UFUNCTION(BlueprintPure, Category = "Building")
	const TArray<UYogBuildingDataAsset*>& GetBuildCatalog() const;

	virtual void StartPlay() override;
};
