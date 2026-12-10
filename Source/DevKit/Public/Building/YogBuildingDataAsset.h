#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "YogBuildingDataAsset.generated.h"

class AYogBuildingBase;
class UTexture2D;

/** One entry in the build menu. The footprint is read from BuildingClass, not duplicated here. */
UCLASS(BlueprintType)
class DEVKIT_API UYogBuildingDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	TSubclassOf<AYogBuildingBase> BuildingClass;

	/** Unrotated footprint from the BuildingClass defaults; (0,0) when no class is set. */
	UFUNCTION(BlueprintPure, Category = "Building")
	FIntPoint GetFootprint() const;
};
