#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Economy/YogEconomyTypes.h"
#include "YogProductionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogProductionSignature, FName, RecipeId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogProductionBlockedSignature, FName, RecipeId, EYogProductionResult, Reason);

/**
 * Runs recipes from the recipe table on its owner, in game time.
 *
 * On a building with ports, a cycle takes the recipe's inputs from the import port when it starts
 * and puts the outputs into the export port when it ends; it will not start while the export port
 * has no room for them. Without ports (port turned off, or not on a building) the player's backpack
 * is used instead and outputs that do not fit are dropped on the ground.
 *
 * With bRepeat the next cycle starts straight away; if it cannot (missing inputs, export full,
 * outside its hours) OnProductionBlocked fires and it retries as soon as a port's contents change,
 * and every RetryIntervalMinutes for the conditions that depend on time.
 *
 * On an AYogBuildingBase the recipe's Building column must equal the owner's BuildingId, and nothing
 * runs on the placement preview. DefaultRecipe starts by itself once the building is placed.
 */
UCLASS(ClassGroup = (Building), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogProductionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UYogProductionComponent();

	/** Started automatically when the owning building is placed. None = wait for StartRecipe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production")
	FName DefaultRecipe;

	/** Used by the automatic DefaultRecipe start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production")
	bool bRepeatDefaultRecipe = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production", meta = (ClampMin = "1.0", Units = "Minutes"))
	float RetryIntervalMinutes = 30.f;

	/** Give the current cycle's inputs back to the backpack when the building is removed mid-cycle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production")
	bool bRefundInputsOnRemove = true;

	/** Distance from the building at which outputs that do not fit in the backpack are dropped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production", meta = (ClampMin = "0.0", Units = "cm"))
	float OverflowDropRadius = 150.f;

	UFUNCTION(BlueprintCallable, Category = "Production")
	EYogProductionResult StartRecipe(FName RecipeId, bool bRepeat = true);

	/** Runs every check StartRecipe does without consuming anything. */
	UFUNCTION(BlueprintCallable, Category = "Production")
	EYogProductionResult CanStartRecipe(FName RecipeId) const;

	/** Stops the current cycle and any pending retry. */
	UFUNCTION(BlueprintCallable, Category = "Production")
	void StopProduction(bool bRefundInputs = true);

	UFUNCTION(BlueprintPure, Category = "Production")
	bool IsProducing() const { return CycleTimer > 0; }

	/** True while a repeating recipe is waiting for its inputs or hours. */
	UFUNCTION(BlueprintPure, Category = "Production")
	bool IsWaitingToRetry() const { return RetryTimer > 0; }

	UFUNCTION(BlueprintPure, Category = "Production")
	FName GetActiveRecipeId() const { return ActiveRecipeId; }

	/** 0..1 through the current cycle; 0 when idle. */
	UFUNCTION(BlueprintPure, Category = "Production")
	float GetCycleProgress() const;

	/** Game minutes left in the current cycle; 0 when idle. */
	UFUNCTION(BlueprintPure, Category = "Production")
	float GetCycleRemainingMinutes() const;

	UPROPERTY(BlueprintAssignable, Category = "Production")
	FYogProductionSignature OnProductionStarted;

	UPROPERTY(BlueprintAssignable, Category = "Production")
	FYogProductionSignature OnProductionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Production")
	FYogProductionBlockedSignature OnProductionBlocked;

	/** Called by AYogBuildingBase::NotifyPlaced. */
	void HandleOwnerPlaced();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	EYogProductionResult CheckRecipe(FName RecipeId, const FYogRecipe*& OutRecipe) const;
	void TryStartCycle();
	void ScheduleRetry();
	void ClearRetry();
	void DeliverItems(const TArray<FYogItemAmount>& Items, bool bIntoInputSide);
	class UYogItemContainerComponent* GetInputContainer() const;
	class UYogItemContainerComponent* GetOutputContainer() const;
	bool OutputsGoToPort() const;
	void BindPortStorage();
	void UnbindPortStorage();

	UFUNCTION()
	void HandlePortStorageChanged(int32 SlotIndex);

	UFUNCTION()
	void HandleCycleComplete();

	UFUNCTION()
	void HandleRetry();

	FName ActiveRecipeId;
	bool bRepeatActive = false;
	float ActiveDurationMinutes = 0.f;
	TArray<FYogItemAmount> ConsumedInputs;
	bool bConsumingInputs = false;
	int32 CycleTimer = 0;
	int32 RetryTimer = 0;
};
