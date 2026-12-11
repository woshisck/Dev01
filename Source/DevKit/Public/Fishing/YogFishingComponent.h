#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Fishing/YogFishingTypes.h"
#include "TimerManager.h"
#include "YogFishingComponent.generated.h"

class AYogFishableWater;
class AYogFishingRig;
class UYogFishingHudWidget;
class UTexture2D;
class AYogPlayerControllerBase;
class APlayerCharacterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogFishingStateChangedSignature, EYogFishingState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogFishingEndedSignature, EYogFishingResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogFishingCatchSignature, FName, Item, int32, Count);

/**
 * Runs fishing on the player: hold the left mouse button over water, cast, wait for a bite, react.
 *
 * AYogFishableWater adds this to the player the first time the player enters its shore zone (FindOrAdd),
 * so the player Blueprint needs no changes, and tells it which waters are nearby. While any water is
 * nearby the component owns AYogPlayerControllerBase::PrimaryActionHandler, so it sees every left click
 * before it becomes an attack. A press is only claimed when the cursor is over valid water within
 * reach; otherwise it falls through to normal combat input.
 *
 *   press over water -> Holding (CastHoldTime) -> Casting -> Waiting -> Bite
 *   release / cursor leaves water / player moves away while Holding -> back to Idle, no cast
 *   click (or interact key) during Waiting reels in early (Cancelled); during Bite it catches the fish
 *
 * The float lands where the cursor was when the hold completed. During a session game input is
 * blocked. A Caught session rolls the water's loot table and pays the result into the player's item
 * backpack. The rod, line and float are drawn by AYogFishingRig, and
 * the hint, cursor ring, status and toasts by UYogFishingHudWidget.
 */
UCLASS(ClassGroup = (Fishing), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogFishingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UYogFishingComponent();

	/** The player's fishing component, created and registered on first use. */
	static UYogFishingComponent* FindOrAdd(APlayerCharacterBase* Player);

	/** Called by a water when the player enters / leaves its shore zone. */
	void RegisterWater(AYogFishableWater* Water);
	void UnregisterWater(AYogFishableWater* Water);

	/** Locks input and starts casting towards CastPoint. False if a session is already running. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	bool StartFishing(AYogFishableWater* Water, const FVector& CastPoint, const FYogFishingSettings& InSettings);

	/** Drops an unfinished hold, or ends the running session as Cancelled. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	void CancelFishing();

	/** True while a session runs (Casting, Waiting or Bite). Holding the button is not a session. */
	UFUNCTION(BlueprintPure, Category = "Fishing")
	bool IsFishing() const { return State >= EYogFishingState::Casting; }

	UFUNCTION(BlueprintPure, Category = "Fishing")
	EYogFishingState GetFishingState() const { return State; }

	/** The water point the line was cast to, on the calm surface. While Holding: the point under the cursor. */
	UFUNCTION(BlueprintPure, Category = "Fishing")
	FVector GetCastPoint() const { return CastPoint; }

	/** 0..1 while Holding: how far the hold is towards casting. */
	UFUNCTION(BlueprintPure, Category = "Fishing")
	float GetHoldProgress() const { return HoldProgress; }

	/** Cast, bite and reaction timing of the current session. */
	const FYogFishingSettings& GetSettings() const { return Settings; }

	/** Where the bobber is right now: riding the waves, dipping on a bite. */
	UFUNCTION(BlueprintPure, Category = "Fishing")
	FVector GetBobberLocation() const;

	UPROPERTY(BlueprintAssignable, Category = "Fishing")
	FYogFishingStateChangedSignature OnFishingStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Fishing")
	FYogFishingEndedSignature OnFishingEnded;

	/** Fires after a Caught session once the reward is in the backpack (or on the ground when it did not fit). */
	UPROPERTY(BlueprintAssignable, Category = "Fishing")
	FYogFishingCatchSignature OnFishCaught;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	AYogPlayerControllerBase* GetPlayerController() const;

	/** The nearby water that accepts a cast to the cursor right now, and the point on its surface. */
	AYogFishableWater* ResolveCastTarget(FVector& OutPoint) const;

	/** Handler for AYogPlayerControllerBase::PrimaryActionHandler. True = the click was consumed. */
	bool HandlePrimaryAction(bool bPressed);

	/** Binds / unbinds PrimaryActionHandler: bound while a water is nearby or a session runs. */
	void RefreshInputHook();
	void UpdateTickEnabled();

	UYogFishingHudWidget* GetHud();
	void SetStatus(const FText& Text, const FLinearColor& Color);
	void ShowToast(const FText& Text, const FLinearColor& Color, UTexture2D* Icon = nullptr);
	void SpawnRigIfNeeded();

	void UpdatePreCast(float DeltaTime);
	void UpdateSession();
	void CancelHold();

	void SetState(EYogFishingState NewState);
	void BeginWaiting();
	void BeginBite();
	void EndSession(EYogFishingResult Result);

	/** Rolls the water's loot table and puts the catch in the item backpack; overflow lands at the player's feet. */
	void GrantCatch();

	/** Input is released one tick after a session ends, so the press that ended it cannot start anything else. */
	void ReleaseInputBlock();

	/** Click or interact key: reels in early while Waiting, catches the fish during Bite. */
	void React();

	EYogFishingState State = EYogFishingState::Idle;
	FYogFishingSettings Settings;
	FVector CastPoint = FVector::ZeroVector;
	FVector StartLocation = FVector::ZeroVector;
	float HoldTime = 0.f;
	float HoldProgress = 0.f;
	bool bInputBlocked = false;

	/** The last mouse press was claimed, so its release must be claimed too (it would be a stray attack release). */
	bool bPrimaryConsumed = false;

	TArray<TWeakObjectPtr<AYogFishableWater>> NearbyWaters;
	TWeakObjectPtr<AYogFishableWater> HoldWater;
	TWeakObjectPtr<AYogFishableWater> Water;
	TWeakObjectPtr<AYogFishingRig> Rig;

	UPROPERTY()
	TObjectPtr<UYogFishingHudWidget> Hud;
	TWeakObjectPtr<AYogPlayerControllerBase> Controller;

	FDelegateHandle InteractPressedHandle;
	FTimerHandle StateTimer;
};
