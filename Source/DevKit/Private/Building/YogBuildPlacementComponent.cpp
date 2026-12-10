#include "Building/YogBuildPlacementComponent.h"

#include "Building/YogBuildGrid.h"
#include "Building/YogBuildingBase.h"
#include "Building/YogBuildingDataAsset.h"
#include "Components/MeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogBuild, Log, All);

UYogBuildPlacementComponent::UYogBuildPlacementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	// Read the cursor after the camera has moved this frame, or the preview lags one frame behind.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

APlayerController* UYogBuildPlacementComponent::GetOwningPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

FIntPoint UYogBuildPlacementComponent::GetCurrentFootprint() const
{
	if (!ActiveBuilding)
	{
		return FIntPoint::ZeroValue;
	}
	return AYogBuildingBase::RotateFootprint(ActiveBuilding->GetFootprint(), RotationSteps);
}

bool UYogBuildPlacementComponent::BeginPlacement(UYogBuildingDataAsset* Building)
{
	if (!Building || !Building->BuildingClass)
	{
		UE_LOG(LogYogBuild, Warning, TEXT("BeginPlacement: %s has no BuildingClass."), *GetNameSafe(Building));
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (IsPlacing())
	{
		DestroyPreview();
	}

	ActiveBuilding = Building;
	RotationSteps = 0;
	bHasHover = false;
	bHoverValid = false;
	AppliedTintState = -1;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.bDeferConstruction = true;
	Params.ObjectFlags |= RF_Transient;

	AYogBuildingBase* Preview = World->SpawnActor<AYogBuildingBase>(Building->BuildingClass, FTransform::Identity, Params);
	if (!Preview)
	{
		ActiveBuilding = nullptr;
		return false;
	}
	Preview->InitAsPlacementPreview(RotationSteps);
	Preview->FinishSpawning(FTransform::Identity);
	Preview->SetActorHiddenInGame(true);
	PreviewActor = Preview;

	SetComponentTickEnabled(true);
	UpdatePreview();

	OnPlacementStarted.Broadcast(Building);
	return true;
}

void UYogBuildPlacementComponent::CancelPlacement()
{
	if (!IsPlacing())
	{
		return;
	}
	EndPlacementInternal();
}

void UYogBuildPlacementComponent::EndPlacementInternal()
{
	DestroyPreview();
	ActiveBuilding = nullptr;
	HoverGrid.Reset();
	bHasHover = false;
	bHoverValid = false;
	SetComponentTickEnabled(false);

	OnPlacementEnded.Broadcast();
}

void UYogBuildPlacementComponent::DestroyPreview()
{
	if (IsValid(PreviewActor))
	{
		PreviewActor->Destroy();
	}
	PreviewActor = nullptr;
}

bool UYogBuildPlacementComponent::ConfirmPlacement()
{
	if (!IsPlacing())
	{
		return false;
	}

	// Re-evaluate now: the cursor or a pawn may have moved since the last tick.
	UpdatePreview();

	AYogBuildGrid* Grid = HoverGrid.Get();
	if (!bHasHover || !bHoverValid || !IsValid(Grid))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FIntPoint Footprint = GetCurrentFootprint();
	const FTransform SpawnTransform(Grid->GetBuildingRotation(RotationSteps), Grid->GetAreaWorldCenter(HoverAnchor, Footprint));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.bDeferConstruction = true;
	Params.Owner = GetOwner();

	AYogBuildingBase* Building = World->SpawnActor<AYogBuildingBase>(ActiveBuilding->BuildingClass, SpawnTransform, Params);
	if (!Building)
	{
		return false;
	}

	Building->InitPlacement(Grid, HoverAnchor, RotationSteps);
	if (!Grid->RegisterBuilding(Building, HoverAnchor, Footprint))
	{
		Building->Destroy();
		return false;
	}
	Building->FinishSpawning(SpawnTransform);
	Building->NotifyPlaced();

	UYogBuildingDataAsset* PlacedData = ActiveBuilding;
	OnBuildingPlaced.Broadcast(Building, PlacedData);

	if (!bKeepPlacingAfterConfirm)
	{
		EndPlacementInternal();
	}
	return true;
}

void UYogBuildPlacementComponent::RotatePreview(int32 Direction)
{
	if (!IsPlacing() || Direction == 0)
	{
		return;
	}
	RotationSteps = (RotationSteps + (Direction > 0 ? 1 : 3)) % 4;
	if (IsValid(PreviewActor))
	{
		PreviewActor->SetPreviewRotationSteps(RotationSteps);
	}
	UpdatePreview();
}

void UYogBuildPlacementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsPlacing())
	{
		SetComponentTickEnabled(false);
		return;
	}
	UpdatePreview();
}

void UYogBuildPlacementComponent::UpdatePreview()
{
	bHasHover = false;
	bHoverValid = false;

	APlayerController* PC = GetOwningPlayerController();
	UWorld* World = GetWorld();
	if (!PC || !World || !IsValid(PreviewActor))
	{
		return;
	}

	FVector RayOrigin;
	FVector RayDirection;
	if (!PC->DeprojectMousePositionToWorld(RayOrigin, RayDirection))
	{
		PreviewActor->SetActorHiddenInGame(true);
		return;
	}

	// Several grids may overlap in screen space; the nearest plane hit that lands inside a grid wins.
	AYogBuildGrid* BestGrid = nullptr;
	FVector BestHit = FVector::ZeroVector;
	float BestDistSq = TNumericLimits<float>::Max();
	for (TActorIterator<AYogBuildGrid> It(World); It; ++It)
	{
		AYogBuildGrid* Grid = *It;
		FVector Hit;
		if (!IsValid(Grid) || !Grid->IntersectRay(RayOrigin, RayDirection, Hit) || !Grid->ContainsWorldLocation(Hit))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(RayOrigin, Hit);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestGrid = Grid;
			BestHit = Hit;
		}
	}

	HoverGrid = BestGrid;
	if (!BestGrid)
	{
		PreviewActor->SetActorHiddenInGame(true);
		return;
	}

	const FIntPoint Footprint = GetCurrentFootprint();
	// Centre the footprint on the hovered cell; even sizes lean towards the lower index.
	HoverAnchor = BestGrid->WorldToCell(BestHit) - (Footprint - FIntPoint(1, 1)) / 2;
	bHasHover = true;
	bHoverValid = BestGrid->CanPlaceArea(HoverAnchor, Footprint);

	PreviewActor->SetActorLocationAndRotation(BestGrid->GetAreaWorldCenter(HoverAnchor, Footprint),
	                                          BestGrid->GetBuildingRotation(RotationSteps));
	PreviewActor->SetActorHiddenInGame(false);
	ApplyPreviewTint(bHoverValid);

	if (bDrawGridWhilePlacing)
	{
		BestGrid->DrawGrid();
		BestGrid->DrawArea(HoverAnchor, Footprint, bHoverValid ? FColor::Green : FColor::Red);
	}
}

void UYogBuildPlacementComponent::ApplyPreviewTint(bool bValid)
{
	const int8 NewState = bValid ? 1 : 0;
	if (AppliedTintState == NewState || !IsValid(PreviewActor))
	{
		return;
	}
	AppliedTintState = NewState;

	UMaterialInterface* Material = bValid ? ValidPreviewMaterial.Get() : InvalidPreviewMaterial.Get();
	TInlineComponentArray<UMeshComponent*> Meshes(PreviewActor.Get());
	for (UMeshComponent* Mesh : Meshes)
	{
		Mesh->SetOverlayMaterial(Material);
	}
}

void UYogBuildPlacementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyPreview();
	ActiveBuilding = nullptr;
	Super::EndPlay(EndPlayReason);
}
