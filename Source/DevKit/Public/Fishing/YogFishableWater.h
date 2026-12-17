#pragma once

#include "CoreMinimal.h"
#include "Economy/YogEconomyTypes.h"
#include "Engine/EngineTypes.h"
#include "Fishing/YogFishingTypes.h"
#include "SantiagoWaterVolume.h"
#include "UnLuaInterface.h"
#include "YogFishableWater.generated.h"

class APlayerCharacterBase;
class UBoxComponent;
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
 *
 * What a bite yields is decided by the Lua module named by LuaModule (default "Fishing.Default"),
 * which draws from the item table. C++ only forwards the result to the backpack.
 */
UCLASS(Blueprintable)
class DEVKIT_API AYogFishableWater : public ASantiagoWaterVolume, public IUnLuaInterface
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

	/** Asks the Lua module what was caught. False when there is no module, or it returned nothing. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	bool RollCatch(FYogItemAmount& OutCatch) const;

	/** Implemented in Lua. Item == None (the default when unbound) means nothing was caught. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Fishing")
	FYogItemAmount RollCatchLua() const;

	virtual FString GetModuleName_Implementation() const override;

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

	/**
	 * Module path relative to Content/Script, dot separated. Copy Fishing/Default.lua and point a
	 * water at the copy to give it its own loot. Empty = fish bite but nothing is caught.
	 * On a Blueprint subclass set it in the class defaults.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing|Loot")
	FString LuaModule = TEXT("Fishing.Default");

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
