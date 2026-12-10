#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "YogBuildPlacementComponent.generated.h"

class AYogBuildGrid;
class AYogBuildingBase;
class APlayerController;
class UMaterialInterface;
class UYogBuildingDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogBuildPlacementStartedSignature, UYogBuildingDataAsset*, Building);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FYogBuildPlacementEndedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogBuildingPlacedSignature, AYogBuildingBase*, Building, UYogBuildingDataAsset*, Data);

/**
 * Mouse-driven building placement. Lives on a PlayerController.
 *
 * While placing, a collision-less preview of the building follows the cursor, snapped to the
 * AYogBuildGrid under it, tinted with ValidPreviewMaterial / InvalidPreviewMaterial as an overlay.
 * The cursor is projected onto the grid plane rather than traced, so the preview, the player
 * and props never steal the hit.
 */
UCLASS(ClassGroup = (Building), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogBuildPlacementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UYogBuildPlacementComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building|Preview")
	TObjectPtr<UMaterialInterface> ValidPreviewMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building|Preview")
	TObjectPtr<UMaterialInterface> InvalidPreviewMaterial;

	/** Stay in placement mode after a successful confirm, for building several in a row. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Building")
	bool bKeepPlacingAfterConfirm = false;

	UPROPERTY(EditDefaultsOnly, Category = "Building|Debug")
	bool bDrawGridWhilePlacing = true;

	UFUNCTION(BlueprintCallable, Category = "Building")
	bool BeginPlacement(UYogBuildingDataAsset* Building);

	UFUNCTION(BlueprintCallable, Category = "Building")
	void CancelPlacement();

	/** Spawns the building at the current preview cell. False when the spot is invalid. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	bool ConfirmPlacement();

	/** Direction > 0 turns clockwise by 90 degrees, < 0 counter-clockwise. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	void RotatePreview(int32 Direction = 1);

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsPlacing() const { return ActiveBuilding != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Building")
	UYogBuildingDataAsset* GetActiveBuilding() const { return ActiveBuilding; }

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsCurrentPlacementValid() const { return bHasHover && bHoverValid; }

	UPROPERTY(BlueprintAssignable, Category = "Building")
	FYogBuildPlacementStartedSignature OnPlacementStarted;

	UPROPERTY(BlueprintAssignable, Category = "Building")
	FYogBuildPlacementEndedSignature OnPlacementEnded;

	UPROPERTY(BlueprintAssignable, Category = "Building")
	FYogBuildingPlacedSignature OnBuildingPlaced;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	APlayerController* GetOwningPlayerController() const;
	void UpdatePreview();
	void ApplyPreviewTint(bool bValid);
	void DestroyPreview();
	void EndPlacementInternal();
	FIntPoint GetCurrentFootprint() const;

	UPROPERTY()
	TObjectPtr<UYogBuildingDataAsset> ActiveBuilding;

	UPROPERTY()
	TObjectPtr<AYogBuildingBase> PreviewActor;

	TWeakObjectPtr<AYogBuildGrid> HoverGrid;
	FIntPoint HoverAnchor = FIntPoint::ZeroValue;
	int32 RotationSteps = 0;
	bool bHasHover = false;
	bool bHoverValid = false;
	/** -1 = no tint applied yet, so the first update always writes the overlay. */
	int8 AppliedTintState = -1;
};
