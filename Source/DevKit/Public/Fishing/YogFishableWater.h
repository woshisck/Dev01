#pragma once

#include "CoreMinimal.h"
#include "Economy/YogEconomyTypes.h"
#include "Engine/EngineTypes.h"
#include "Fishing/YogFishingTypes.h"
#include "SantiagoWaterVolume.h"
#include "YogFishableWater.generated.h"

class APlayerCharacterBase;
class UBoxComponent;
class UDataTable;
class UPrimitiveComponent;

/**
 * A Santiago water volume the player can fish in from the bank.
 *
 * Interaction model: a ShoreZone box (the water footprint plus a margin of at least MaxCastDistance)
 * tells the player's UYogFishingComponent that this water is nearby. That component owns the input:
 * holding the left mouse button over water casts the line to where the cursor is. This actor only
 * answers "may the player cast to this mouse ray?" (ResolveCastPoint) and rolls the catch.
 *
 * The cursor point is the mouse ray hitting the calm surface plane. It must lie inside the water
 * footprint, within reach of the player, and over terrain that is really below the surface, so a
 * beach that pokes through the water box does not count as water.
 */
UCLASS(Blueprintable)
class DEVKIT_API AYogFishableWater : public ASantiagoWaterVolume
{
	GENERATED_BODY()

public:
	AYogFishableWater();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Turns fishing on or off, e.g. from a Lua map script. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	void SetFishingEnabled(bool bEnabled);

	/**
	 * True when the player may cast to where the mouse ray points: standing on ground (or wading),
	 * the ray's hit on the calm surface is inside the water footprint and within
	 * [MinCastDistance, MaxCastDistance] of the player, and the terrain there is deep enough.
	 * OutCastPoint is that point on the calm surface.
	 */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	bool ResolveCastPoint(const APlayerCharacterBase* Player, const FVector& RayOrigin, const FVector& RayDirection, FVector& OutCastPoint) const;

	/**
	 * Picks one eligible row by weight: Pool matches and the water's current Roughness is inside the
	 * row's range. False when nothing is eligible.
	 */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	bool RollCatch(FYogItemAmount& OutCatch) const;

	/** Fishing can be switched off without removing the actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing")
	bool bFishingEnabled = true;

	/** Extra distance (uu) the shore zone extends past the water footprint. The zone always reaches at least MaxCastDistance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "0", Units = "cm"))
	float ShoreMargin = 300.f;

	/** Half height (uu) of the shore zone around the surface. The player's capsule must overlap it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "1", Units = "cm"))
	float ShoreZoneHalfHeight = 500.f;

	/** Farthest (uu) from the player the float can be cast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "10", Units = "cm"))
	float MaxCastDistance = 500.f;

	/** Closest (uu) to the player the float can land, so it is not dropped at their feet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "0", Units = "cm"))
	float MinCastDistance = 60.f;

	/** Ground must lie at least this far (uu) below the calm surface for the cursor point to count as water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "0", Units = "cm"))
	float MinWaterDepth = 40.f;

	/** The player may stand up to this far (uu) below the calm surface, i.e. wading in the shallows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "0", Units = "cm"))
	float MaxWadeDepth = 30.f;

	/** The ground trace starts this far (uu) above the higher of the player's feet and the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore", meta = (ClampMin = "0", Units = "cm"))
	float ProbeStartHeight = 300.f;

	/** Channel the ground trace runs against. Must hit terrain and bank meshes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Shore")
	TEnumAsByte<ECollisionChannel> ProbeChannel = ECC_Visibility;

	/** Cast hold, bite and reaction timing for sessions on this water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Session")
	FYogFishingSettings FishingSettings;

	/** DataTable of FYogFishingLootRow this water rolls its catch from. Empty = fish bite but nothing is caught. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Loot",
	          meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogFishingLootRow"))
	TSoftObjectPtr<UDataTable> LootTable;

	/** Rows with this Pool, and rows with no Pool, are eligible. None = only the rows with no Pool. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Loot")
	FName LootPool;

	/** Draws the ground trace under the cursor while the player is in the shore zone: green = water, red = ground. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing|Debug")
	bool bDebugProbe = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Overlap-only box around the water footprint, widened by the shore margin; registers the player's fishing component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fishing")
	TObjectPtr<UBoxComponent> ShoreZone;

	UFUNCTION()
	void OnShoreZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                             bool bFromSweep, const FHitResult& SweepHitResult);

	UFUNCTION()
	void OnShoreZoneEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                           UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	void UpdateShoreZoneExtent();

	TWeakObjectPtr<APlayerCharacterBase> NearbyPlayer;
};
