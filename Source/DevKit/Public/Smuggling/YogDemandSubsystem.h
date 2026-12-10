#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Smuggling/YogSmugglingTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "YogDemandSubsystem.generated.h"

class UDataTable;
class UYogGameClockSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogDemandStateChangedSignature, FName, DemandId, EYogDemandState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FYogDemandOffersRefreshedSignature);

/**
 * NPC demand lists: what each NPC wants delivered today, what the player has taken on, and the
 * outcome. Demands come from the demand table (Project Settings > Yog > Smuggling).
 *
 * Offers re-roll at the start of every game day (UYogGameClockSubsystem::OnDayStarted): each NPC
 * posts up to MaxOffers eligible demands, picked by Weight. Accepted demands with a deadline fail
 * at the first day start past it. Delivery always happens at the NPC who posted the demand.
 */
UCLASS()
class DEVKIT_API UYogDemandSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Demand", meta = (WorldContext = "WorldContextObject"))
	static UYogDemandSubsystem* GetDemandSubsystem(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Demand")
	void ReloadTables();

	/** Forgets every offer, active demand and completion count. */
	UFUNCTION(BlueprintCallable, Category = "Demand")
	void ResetDemands();

	// ---- Queries ----

	UFUNCTION(BlueprintCallable, Category = "Demand")
	bool FindDemand(FName DemandId, FYogDemand& OutDemand) const;

	const FYogDemand* FindDemand(FName DemandId) const { return Demands.Find(DemandId); }

	UFUNCTION(BlueprintPure, Category = "Demand")
	EYogDemandState GetDemandState(FName DemandId) const;

	UFUNCTION(BlueprintCallable, Category = "Demand")
	bool GetDemandStatus(FName DemandId, FYogDemandStatus& OutStatus) const;

	UFUNCTION(BlueprintPure, Category = "Demand")
	int32 GetTimesCompleted(FName DemandId) const;

	/** Demands Npc is currently offering, in table order. */
	UFUNCTION(BlueprintPure, Category = "Demand")
	TArray<FYogDemand> GetOffers(FName Npc) const;

	/** Every accepted demand, or only Npc's when Npc is set. */
	UFUNCTION(BlueprintPure, Category = "Demand")
	TArray<FYogDemand> GetActiveDemands(FName Npc = NAME_None) const;

	UFUNCTION(BlueprintPure, Category = "Demand")
	int32 GetActiveDemandCount() const;

	UFUNCTION(BlueprintPure, Category = "Demand")
	int32 GetMaxActiveDemands() const;

	/** Active, and the item backpack holds everything it wants. */
	UFUNCTION(BlueprintPure, Category = "Demand")
	bool CanDeliver(FName DemandId) const;

	/** Any of Npc's active demands can be delivered right now. */
	UFUNCTION(BlueprintPure, Category = "Demand")
	bool HasDeliverable(FName Npc) const;

	// ---- Changes ----

	/**
	 * Posts a demand on its NPC's board regardless of Weight and the daily roll (story hooks).
	 * Pinned: it stays until accepted. Fails for an active demand or a finished one-shot.
	 */
	UFUNCTION(BlueprintCallable, Category = "Demand")
	bool OfferDemand(FName DemandId);

	/** Takes the demand on. Respects MaxActiveDemands; works on offered and story-only demands alike. */
	UFUNCTION(BlueprintCallable, Category = "Demand")
	bool AcceptDemand(FName DemandId);

	/** Takes the wanted items, pays the reward and the rep / trust. */
	UFUNCTION(BlueprintCallable, Category = "Demand")
	EYogDeliverResult DeliverDemand(FName DemandId);

	/** Delivers every active demand of Npc that can be delivered. Returns how many were. */
	UFUNCTION(BlueprintCallable, Category = "Demand")
	int32 DeliverAllFor(FName Npc);

	/** Drops an active demand; costs the same rep / trust as letting it expire. */
	UFUNCTION(BlueprintCallable, Category = "Demand")
	bool AbandonDemand(FName DemandId);

	/** Re-rolls every NPC's offers now, as a new day would. */
	UFUNCTION(BlueprintCallable, Category = "Demand|Debug")
	void RefreshOffers();

	UPROPERTY(BlueprintAssignable, Category = "Demand")
	FYogDemandStateChangedSignature OnDemandStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Demand")
	FYogDemandOffersRefreshedSignature OnOffersRefreshed;

private:
	void HandleWorldActorsInitialized(const UWorld::FActorsInitializedParams& Params);

	UFUNCTION()
	void HandleDayStarted(int32 Day);

	UWorld* GetCurrentWorld() const;
	int32 GetCurrentDay() const;

	void RollOffers(int32 Day);
	void ExpireOverdue(int32 Day);
	void FailDemand(FName DemandId);
	bool IsEligibleForOffer(const FYogDemand& Demand) const;
	bool CanTakeAgain(const FYogDemand& Demand, const FYogDemandStatus* Status) const;
	void SetState(FYogDemandStatus& Status, EYogDemandState NewState);

	/** Table order; TMap iteration is not guaranteed to keep it once entries are removed. */
	TArray<FName> DemandOrder;
	TMap<FName, FYogDemand> Demands;
	TMap<FName, FYogDemandStatus> Statuses;

	TWeakObjectPtr<UYogGameClockSubsystem> BoundClock;
	FDelegateHandle WorldInitHandle;
	int32 LastRolledDay = 0;
};
