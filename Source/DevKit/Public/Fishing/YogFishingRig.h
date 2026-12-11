#pragma once

#include "CoreMinimal.h"
#include "Fishing/YogFishingTypes.h"
#include "GameFramework/Actor.h"
#include "YogFishingRig.generated.h"

class APlayerCharacterBase;
class UStaticMesh;
class UStaticMeshComponent;
class USplineMeshComponent;
class UYogFishingComponent;

/**
 * The visible fishing tackle: rod, line and float. Spawned by UYogFishingComponent when the player
 * starts holding the mouse over water, and destroys itself shortly after the session ends.
 *
 * Nothing here is a skeletal mesh. The rod is a short chain of spline-deformed tubes laid along a
 * curve, and the bend is just that curve's offset: it eases per fishing state (flexes while the hold
 * charges, whips on the cast, sags while waiting, twitches on a bite, bows when reeling a catch in).
 * The tip bends towards the float, so the bend reads from a top-down camera.
 *
 * All components sit at the world origin with identity transform, so spline positions are world positions.
 */
UCLASS(NotBlueprintable)
class DEVKIT_API AYogFishingRig : public AActor
{
	GENERATED_BODY()

public:
	AYogFishingRig();

	void Init(UYogFishingComponent* InFishing, APlayerCharacterBase* InPlayer);

	virtual void Tick(float DeltaSeconds) override;

private:
	struct FSegmentSet
	{
		TArray<TObjectPtr<USplineMeshComponent>> Segments;
		float MeshWidth = 100.f;
	};

	void BuildSegments(FSegmentSet& Set, UStaticMesh* Mesh, int32 Count, const FLinearColor& Color);
	void SetSegmentScale(USplineMeshComponent* Segment, float StartRadius, float EndRadius, float MeshWidth) const;
	void EnterState(EYogFishingState NewState, const UYogFishingComponent& Fishing);

	UFUNCTION()
	void HandleFishingEnded(EYogFishingResult Result);

	UFUNCTION()
	void HandleFishCaught(FName Item, int32 Count);

	void ShowCaughtFish(FName Item);

	TWeakObjectPtr<UYogFishingComponent> Fishing;
	TWeakObjectPtr<APlayerCharacterBase> Player;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FloatComponent;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> CaughtFishComponent;

	FSegmentSet Rod;
	FSegmentSet Line;
	float FloatMeshWidth = 100.f;

	// OnFishCaught fires just before OnFishingEnded, so the item is parked here until the reel-in starts.
	FName PendingCatchItem;
	// Offset from the fish mesh's pivot to its bounds center, and its half height, both already scaled.
	FVector CaughtFishCenterOffset = FVector::ZeroVector;
	float CaughtFishHalfHeight = 0.f;

	EYogFishingState LastState = EYogFishingState::Idle;
	float StateTime = 0.f;
	float Bend = 0.f;
	float LingerLeft = 0.f;
	float LingerDuration = 0.f;
	bool bLingerCaught = false;
	bool bFishShown = false;
	FVector LastFloatLocation = FVector::ZeroVector;
};
