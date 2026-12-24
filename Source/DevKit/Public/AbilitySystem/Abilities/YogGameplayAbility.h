// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "YogAbilityTypes.h"
#include "Engine/DataTable.h"
#include "Data/AbilityData.h"


#include "YogGameplayAbility.generated.h"

struct FGameplayAbilityActivationInfo;
struct FGameplayAbilitySpec;
struct FGameplayAbilitySpecHandle;
struct FActionData;
struct FHitBoxData;


class AActor;
class AController;
class FText;
class UAnimMontage;
class UGameplayEffect;

struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayEffectSpec;
struct FGameplayEventData;


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAbilityEndedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAbilityStartSignature);


UCLASS()
class DEVKIT_API UYogGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()
public:
	UYogGameplayAbility(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	/**
	 * Refuse activation while the owner has Buff.Status.Stunned. On for player actions (attacks, weapon skills,
	 * dash, active skills); off for reactions and passives (death, hit react, knockback) that must still run.
	 * A flag rather than an ActivationBlockedTags entry because Blueprint children that saved their own
	 * ActivationBlockedTags would replace the C++ default and silently drop the stun block.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tags")
	bool bBlockedWhileStunned = false;


	/** Called when this ability is granted to the ability system component. */
	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnAbilityAdded")
	void K2_OnAbilityAdded();

	/** Called when this ability is removed from the ability system component. */
	UFUNCTION(BlueprintImplementableEvent, Category = Ability, DisplayName = "OnAbilityRemoved")
	void K2_OnAbilityRemoved();



	UPROPERTY(BlueprintAssignable)
	FAbilityEndedSignature EventOn_AbilityEnded;

	UPROPERTY(BlueprintAssignable)
	FAbilityStartSignature EventOn_AbilityStart;

	/**
	 * Applied to Self at the start of an attack activation (via ApplyStatBeforeATKGE).
	 * Automatically removed in EndAbility. Player attack GAs fill this; enemy GAs leave it empty.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack")
	TSubclassOf<UGameplayEffect> StatBeforeATKEffect;

	/**
	 * Applied to Self on normal EndAbility (not Cancel/Interrupt) via ApplyStatAfterATKGE.
	 * Has its own duration and auto-expires. Player attack GAs fill this; enemy GAs leave it empty.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack")
	TSubclassOf<UGameplayEffect> StatAfterATKEffect;


	/** Make gameplay effect container spec to be applied later, using the passed in container */
	UFUNCTION(BlueprintCallable, Category = Ability, meta = (AutoCreateRefTerm = "EventData"))
	virtual FYogGameplayEffectContainerSpec MakeEffectContainerSpecFromContainer(const FYogGameplayEffectContainer& Container, const FGameplayEventData& EventData, int32 OverrideGameplayLevel = -1);

	UFUNCTION(BlueprintCallable, Category = Ability, meta = (AutoCreateRefTerm = "EventData"))
	virtual FYogGameplayEffectContainerSpec MakeEffectContainerSpec(FGameplayTag ContainerTag, const FGameplayEventData& EventData, int32 OverrideGameplayLevel = -1);


	/** Applies a gameplay effect container spec that was previously created */
	UFUNCTION(BlueprintCallable, Category = Ability)
	virtual TArray<FActiveGameplayEffectHandle> ApplyEffectContainerSpec(const FYogGameplayEffectContainerSpec& ContainerSpec);

	/** Applies a gameplay effect container, by creating and then applying the spec */
	UFUNCTION(BlueprintCallable, Category = Ability, meta = (AutoCreateRefTerm = "EventData"))
	virtual TArray<FActiveGameplayEffectHandle> ApplyEffectContainer(FGameplayTag ContainerTag, const FGameplayEventData& EventData, int32 OverrideGameplayLevel = -1);

	FGameplayEffectSpecHandle AddGameplayCueParametersToSpec(const FGameplayEffectSpecHandle& OriginalSpec, const FGameplayCueParameters& CueParameters);


	// Get the remaining cooldown time for this ability
	float GetRemainingCooldownTime() const;

	// Optional: Get formatted time string (MM:SS)
	FString GetRemainingCooldownTimeString() const;

	// Optional: Check if ability is on cooldown
	bool IsOnCooldown() const;


    //UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability Data")
    //TObjectPtr<UDataTable> YogAbilityDataTable;


	//UPROPERTY()
	//FAbilityType AbilityTypeData;

public:
	UFUNCTION(BlueprintCallable)
	FGameplayTag GetFirstTagFromContainer(const FGameplayTagContainer& Container);
	
	UFUNCTION(BlueprintCallable)
	const FGameplayTagContainer& GetAbilityTags() const;

	/**
	 * Edit the ability's default asset tags (formerly AbilityTags). Intended for constructors; the engine
	 * only supports SetAssetTags there. UGA_WeaponSkill_THSwordCombo re-stamps its combo-stage tags per
	 * activation, which is why a runtime path exists.
	 */
	void AddDefaultAssetTag(const FGameplayTag& Tag);
	void RemoveDefaultAssetTag(const FGameplayTag& Tag);

private:
	void ApplyAssetTags(const FGameplayTagContainer& NewTags);

public:
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetCancelAbilitiesWithTag();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetBlockAbilitiesWithTag();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetActivationOwnedTags();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetActivationRequiredTags();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetActivationBlockedTags();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetSourceRequiredTags();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetSourceBlockedTags();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetTargetRequiredTags();
	UFUNCTION(BlueprintCallable)
	FGameplayTagContainer& GetTargetBlockedTags();

	//TODO: SET bRetriggerInstancedAbility for RetriggerAbility in notify

	//UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "DamageBox")
	//TArray<FHitBoxData> array_Hitbox;

	//UPROPERTY(BlueprintReadOnly)
	//FActionData AbilityActData;

	UFUNCTION(BlueprintCallable, Category = "Setting")
	void UpdateRetrigger(bool retriggerable);

	//UFUNCTION(BlueprintCallable, Category = "Ability Data")
	//FActionData GetActionData();

	UFUNCTION(BlueprintCallable, Category = Ability, meta = (AutoCreateRefTerm = "EventData"))
	AYogCharacterBase* GetOwnerCharacterInfo();


	UFUNCTION(BlueprintCallable, Category = "GameplayEffect")
	int GetCurrentGameplayEffect(FGameplayTag EffectTag);


	UPROPERTY(BlueprintReadOnly)
	TArray<FVector> array_hitbox_vector;






public:

	UFUNCTION(BlueprintCallable)
	FActionData GetRowData(FDataTableRowHandle action_row);

	/**
	 * 返回当前技能对应的 FActionData（命中框 + 攻击范围等）。
	 * C++ 基类返回默认值（ActRange=400，无命中框 → 全向球形检测）。
	 * Blueprint GA 子类实现此事件：调用 GetRowData(action_row) 后 Return 即可。
	 * UYogTargetType_Enemy / UYogTargetType_Player 通过此接口获取命中框参数。
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Combat")
	FActionData GetAbilityActionData() const;
	virtual FActionData GetAbilityActionData_Implementation() const;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite)
	//TSubclassOf<UYogGameplayAbility> Ability;


protected:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled);
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	FDelegateHandle CooldownEffectAddedHandle;
	FDelegateHandle CooldownEffectRemovedHandle;
	FGameplayTag CooldownTag; // The tag your cooldown GE grants
	FGameplayTag FinishedTag; // The custom tag to add when done

	void OnCooldownEffectAdded(UAbilitySystemComponent* TargetASC, const FGameplayEffectSpec& SpecApplied, FActiveGameplayEffectHandle ActiveHandle);
	void OnCooldownEffectRemoved(const FActiveGameplayEffect& EffectRemoved);

	/** Active handle for StatBeforeATKEffect; auto-removed in EndAbility. */
	FActiveGameplayEffectHandle StatBeforeATKHandle;

	/**
	 * Active handles for the NextAttackOnly Just Combo effects this activation spent;
	 * all auto-removed in EndAbility.
	 */
	TArray<FActiveGameplayEffectHandle> JustComboNextAttackHandles;

	/**
	 * Applies StatBeforeATKEffect to Self with SetByCaller magnitudes from GetAbilityActionData().
	 * Call after action data is resolved in ActivateAbility.
	 */
	void ApplyStatBeforeATKGE(const FGameplayAbilityActorInfo* ActorInfo);

	/**
	 * Applies StatAfterATKEffect to Self. No-ops if bWasCancelled or effect is unset.
	 * Call from EndAbility with the resolved FActionData for this activation.
	 */
	void ApplyStatAfterATKGE(const FGameplayAbilityActorInfo* ActorInfo, bool bWasCancelled, const FActionData& ActionData);

	/**
	 * Drains the NextAttackOnly effects queued on the ASC when the Just Combo window was procced
	 * and applies them to Self. Stores the handles in JustComboNextAttackHandles; EndAbility
	 * removes them automatically.
	 * Call only when a JustCombo bonus was confirmed (TryConsumeJustComboBonus returned true).
	 */
	void ApplyPendingJustComboEffects(const FGameplayAbilityActorInfo* ActorInfo);

};
