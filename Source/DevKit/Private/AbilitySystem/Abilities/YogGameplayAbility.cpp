// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/YogGameplayAbility.h"
#include "AbilitySystem/Abilities/YogTargetType.h"
#include "Character/YogCharacterBase.h"
#include "Character/PlayerCharacterBase.h"
#include "AbilitySystem/YogAbilitySystemComponent.h"
#include "AbilitySystem/GameplayEffect/YogGameplayEffect.h"
#include "Data/AbilityData.h"
#include "AbilitySystemComponent.h"
#include "Item/Weapon/WeaponDefinition.h"

UYogGameplayAbility::UYogGameplayAbility(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
}

bool UYogGameplayAbility::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (bBlockedWhileStunned && ActorInfo)
	{
		static const FGameplayTag TAG_Stunned = FGameplayTag::RequestGameplayTag(TEXT("Buff.Status.Stunned"), false);
		const UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
		if (ASC && TAG_Stunned.IsValid() && ASC->HasMatchingGameplayTag(TAG_Stunned))
		{
			if (OptionalRelevantTags)
			{
				OptionalRelevantTags->AddTag(TAG_Stunned);
			}
			return false;
		}
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UYogGameplayAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	K2_OnAbilityAdded();
}

void UYogGameplayAbility::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	//if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
	//{
	//	// Remove delegate
	//	this->OnCooldownChange.Remove(CooldownChangeDelegateHandle);
	//}

	// Clear timer if using polling approach

	Super::OnRemoveAbility(ActorInfo, Spec);
	K2_OnAbilityRemoved();


}

void UYogGameplayAbility::OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnAvatarSet(ActorInfo, Spec);


}



TArray<FActiveGameplayEffectHandle> UYogGameplayAbility::ApplyEffectContainer(FGameplayTag ContainerTag, const FGameplayEventData& EventData, int32 OverrideGameplayLevel )
{
	FYogGameplayEffectContainerSpec Spec = MakeEffectContainerSpec(ContainerTag, EventData, OverrideGameplayLevel);



	return ApplyEffectContainerSpec(Spec);
}

FGameplayEffectSpecHandle UYogGameplayAbility::AddGameplayCueParametersToSpec(const FGameplayEffectSpecHandle& OriginalSpec, const FGameplayCueParameters& CueParameters)
{
	if (!OriginalSpec.IsValid() || !OriginalSpec.Data.IsValid())
	{
		return OriginalSpec;
	}

	// Create a copy of the spec
	FGameplayEffectSpec* NewSpec = new FGameplayEffectSpec(*OriginalSpec.Data.Get());
	FGameplayEffectSpecHandle NewSpecHandle = FGameplayEffectSpecHandle(NewSpec);

	// Get the context and modify it
	FGameplayEffectContextHandle ContextHandle = NewSpec->GetContext();

	// Transfer CueParameters to the context
	if (CueParameters.EffectContext.IsValid())
	{
		ContextHandle = CueParameters.EffectContext;
	}
	else
	{
	}

	// Set the modified context back
	NewSpec->SetContext(ContextHandle);

	return NewSpecHandle;
}

float UYogGameplayAbility::GetRemainingCooldownTime() const
{
	// Check if the ability is active and has a valid actor info
	if (const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo())
	{
		if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
		{
			// Use the built-in GetCooldownTimeRemaining method
			return GetCooldownTimeRemaining();
		}
	}

	return 0.0f;
}

FString UYogGameplayAbility::GetRemainingCooldownTimeString() const
{
	float RemainingTime = GetRemainingCooldownTime();

	if (RemainingTime <= 0.0f)
	{
		return FString(TEXT("Ready"));
	}

	int32 Minutes = FMath::FloorToInt(RemainingTime / 60.0f);
	int32 Seconds = FMath::FloorToInt(FMath::Fmod(RemainingTime, 60.0f));

	return FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
}

bool UYogGameplayAbility::IsOnCooldown() const
{
	return GetRemainingCooldownTime() > 0.0f;
}


void UYogGameplayAbility::UpdateRetrigger(bool retriggerable)
{
	this->bRetriggerInstancedAbility = retriggerable;

}



AYogCharacterBase* UYogGameplayAbility::GetOwnerCharacterInfo()
{
	return Cast<AYogCharacterBase>(GetOwningActorFromActorInfo());
}


int UYogGameplayAbility::GetCurrentGameplayEffect(FGameplayTag EffectTag)
{
	int StackCount = 0;
	// Define the GameplayTag you want to check for active Gameplay Effects
	//FGameplayTag EffectTag = FGameplayTag::RequestGameplayTag(FName("Your.GameplayEffect.Tag"));

	// Prepare a container to hold the active effects
	TArray<FActiveGameplayEffectHandle> ActiveEffectHandles;

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	AYogCharacterBase* player = Cast<AYogCharacterBase>(AvatarActor);
	UYogAbilitySystemComponent* asc = player->GetASC();

	// Get active effects that have this tag
	TArray<FActiveGameplayEffectHandle> GameplayEffectHandles = asc->GetActiveEffectsWithAllTags(FGameplayTagContainer(EffectTag));

	for (const FActiveGameplayEffectHandle& Handle : GameplayEffectHandles)
	{
		if (const FActiveGameplayEffect* ActiveEffect = asc->GetActiveGameplayEffect(Handle))
		{
			// You can access effect properties like Spec and StackCount here
			StackCount = ActiveEffect->Spec.GetStackCount();

			// Do something with the active effect
		}
	}
	return StackCount;
}



FYogGameplayEffectContainerSpec UYogGameplayAbility::MakeEffectContainerSpecFromContainer(const FYogGameplayEffectContainer& Container, const FGameplayEventData& EventData, int32 OverrideGameplayLevel)
{
	//TargetType collect data from world
	FYogGameplayEffectContainerSpec ReturnSpec;
	AActor* OwningActor = GetOwningActorFromActorInfo();
	AYogCharacterBase* OwningCharacter = Cast<AYogCharacterBase>(OwningActor);
	if (!OwningCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("[MakeEffectContainerSpecFromContainer] OwningCharacter is null for ability %s"), *GetName());
		return ReturnSpec;
	}
	UYogAbilitySystemComponent* OwningASC = OwningCharacter->GetASC();

	if (OwningASC)
	{
		
		if (Container.TargetType.Get())
		{
			//@CAUTION GetTargets set HitResults and TargetActors from BP 
			TArray<FHitResult> HitResults;
			TArray<AActor*> TargetActors;


			const UYogTargetType* TargetTypeCDO = Container.TargetType.GetDefaultObject();
			AActor* AvatarActor = GetAvatarActorFromActorInfo();
			
			TargetTypeCDO->GetTargets(OwningCharacter, AvatarActor, EventData, HitResults, TargetActors);
			ReturnSpec.AddTargets(HitResults, TargetActors);
		}

		// If we don't have an override level, use the default on the ability itself
		if (OverrideGameplayLevel == INDEX_NONE)
		{
			OverrideGameplayLevel = this->GetAbilityLevel(); //OwningASC->GetDefaultAbilityLevel();
		}

		// Build GameplayEffectSpecs for each applied effect
		//for (const TSubclassOf<UGameplayEffect>& EffectClass : Container.EffectClasses)
		for (const FYogEffectPorperty& YogEffectProperty : Container.EffectClasses)
		{
			
			FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(YogEffectProperty.GameplayEffect, YogEffectProperty.EffectLevel);

			if (SpecHandle.IsValid() && SpecHandle.Data.IsValid())
			{
				FGameplayEffectContextHandle ContextHandle = SpecHandle.Data->GetContext();


				// OR: Create a modified context and set it back
				// FGameplayEffectContextHandle ContextHandle = SpecHandle.Data->GetContext();

				// Set context parameters
				ContextHandle.AddSourceObject(GetAvatarActorFromActorInfo());
				ContextHandle.AddInstigator(GetAvatarActorFromActorInfo(), GetAvatarActorFromActorInfo()->GetInstigatorController());
				ContextHandle.SetAbility(this);
				SpecHandle.Data->SetContext(ContextHandle);
			}

			ReturnSpec.TargetGameplayEffectSpecs.Add(SpecHandle);


		}
	}
	return ReturnSpec;
}


FYogGameplayEffectContainerSpec UYogGameplayAbility::MakeEffectContainerSpec(FGameplayTag ContainerTag, const FGameplayEventData& EventData, int32 OverrideGameplayLevel)
{
	AYogCharacterBase* OwningCharacter = GetOwnerCharacterInfo();

	// 使用角色基类的默认近战配置（DefaultMeleeTargetType + DefaultMeleeDamageEffect）
	if (OwningCharacter && OwningCharacter->DefaultMeleeDamageEffect)
	{
		FYogGameplayEffectContainer DefaultContainer;
		DefaultContainer.TargetType = OwningCharacter->DefaultMeleeTargetType;

		FYogEffectPorperty EffectProp;
		EffectProp.GameplayEffect = OwningCharacter->DefaultMeleeDamageEffect;
		EffectProp.EffectLevel    = 1;
		DefaultContainer.EffectClasses.Add(EffectProp);

		return MakeEffectContainerSpecFromContainer(DefaultContainer, EventData, OverrideGameplayLevel);
	}

	return FYogGameplayEffectContainerSpec();
}




TArray<FActiveGameplayEffectHandle> UYogGameplayAbility::ApplyEffectContainerSpec(const FYogGameplayEffectContainerSpec& ContainerSpec)
{
	TArray<FActiveGameplayEffectHandle> TargetEffects;

	// Iterate list of effect specs and apply them to their target data
	for (const FGameplayEffectSpecHandle& SpecHandle : ContainerSpec.TargetGameplayEffectSpecs)
	{
		if (SpecHandle.IsValid() && SpecHandle.Data.IsValid())
		{
			FGameplayEffectSpec* Spec = SpecHandle.Data.Get();
			const UGameplayEffect* EffectDef = Spec->Def;

			const UYogGameplayEffect* MyEffect = Cast<UYogGameplayEffect>(EffectDef);
			
			FGameplayCueParameters CueParameters;

			FGameplayEffectSpecHandle ModifiedSpecHandle = AddGameplayCueParametersToSpec(
				SpecHandle,
				CueParameters
			);

			if (MyEffect->EffectType == EGameEffectedOnActor::OnSelf)
			{
				TargetEffects.Add(K2_ApplyGameplayEffectSpecToOwner(SpecHandle));
			}
			else if(MyEffect->EffectType == EGameEffectedOnActor::OnTarget)
			{
				TargetEffects.Append(K2_ApplyGameplayEffectSpecToTarget(SpecHandle, ContainerSpec.TargetData));
			}

		}

		//TODO: ADD IF STATE FOR filter the gameplayeffect for apply for source and apply for target?
		//FActiveGameplayEffectHandle UGameplayAbility::K2_ApplyGameplayEffectSpecToOwner(const FGameplayEffectSpecHandle EffectSpecHandle)
		
		//TargetEffects.Add(K2_ApplyGameplayEffectSpecToOwner(SpecHandle));
		//
		//TargetEffects.Append(K2_ApplyGameplayEffectSpecToTarget(SpecHandle, ContainerSpec.TargetData));
	}
	return TargetEffects;
}


void UYogGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	EventOn_AbilityStart.Broadcast();
}

void UYogGameplayAbility::OnCooldownEffectAdded(UAbilitySystemComponent* TargetASC, const FGameplayEffectSpec& SpecApplied, FActiveGameplayEffectHandle ActiveHandle)
{
}

void UYogGameplayAbility::OnCooldownEffectRemoved(const FActiveGameplayEffect& EffectRemoved)
{
}




//TODO: NEED TO CHANGE FUNCTION NAME FOR FURTHER DIFFERENT 
FActionData UYogGameplayAbility::GetAbilityActionData_Implementation() const
{
	return FActionData();
}

FActionData UYogGameplayAbility::GetRowData(FDataTableRowHandle action_row)
{
	FActionData Result;
	if (!action_row.IsNull())
	{
		FActionData* actionData = action_row.GetRow<FActionData>(__func__);
		return *actionData;

	}
	return Result;
}

void UYogGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr)
	{
		if (StatBeforeATKHandle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(StatBeforeATKHandle);
			StatBeforeATKHandle = FActiveGameplayEffectHandle();
		}
		for (const FActiveGameplayEffectHandle& Handle : JustComboNextAttackHandles)
		{
			if (Handle.IsValid())
			{
				ASC->RemoveActiveGameplayEffect(Handle);
			}
		}
		JustComboNextAttackHandles.Reset();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	EventOn_AbilityEnded.Broadcast();
}

void UYogGameplayAbility::ApplyStatBeforeATKGE(const FGameplayAbilityActorInfo* ActorInfo)
{
	if (!StatBeforeATKEffect || !ActorInfo)
	{
		return;
	}
	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	if (!ASC)
	{
		return;
	}

	static const FGameplayTag TAG_ActDamage    = FGameplayTag::RequestGameplayTag("Attribute.ActDamage");
	static const FGameplayTag TAG_ActRange     = FGameplayTag::RequestGameplayTag("Attribute.ActRange");
	static const FGameplayTag TAG_ActRes       = FGameplayTag::RequestGameplayTag("Attribute.ActResilience");
	static const FGameplayTag TAG_ActDmgReduce = FGameplayTag::RequestGameplayTag("Attribute.ActDmgReduce");

	FGameplayEffectContextHandle CtxHandle = ASC->MakeEffectContext();
	CtxHandle.AddSourceObject(this);
	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(StatBeforeATKEffect, GetAbilityLevel(), CtxHandle);
	if (!SpecHandle.IsValid())
	{
		return;
	}

	const FActionData ActionData = GetAbilityActionData();
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActDamage,    ActionData.ActDamage);
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActRange,     ActionData.ActRange);
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActRes,       ActionData.ActResilience);
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActDmgReduce, ActionData.ActDmgReduce);
	StatBeforeATKHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}

void UYogGameplayAbility::ApplyStatAfterATKGE(const FGameplayAbilityActorInfo* ActorInfo, bool bWasCancelled, const FActionData& ActionData)
{
	if (bWasCancelled || !StatAfterATKEffect || !ActorInfo)
	{
		return;
	}
	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	if (!ASC)
	{
		return;
	}

	static const FGameplayTag TAG_ActDamage    = FGameplayTag::RequestGameplayTag("Attribute.ActDamage");
	static const FGameplayTag TAG_ActRange     = FGameplayTag::RequestGameplayTag("Attribute.ActRange");
	static const FGameplayTag TAG_ActRes       = FGameplayTag::RequestGameplayTag("Attribute.ActResilience");
	static const FGameplayTag TAG_ActDmgReduce = FGameplayTag::RequestGameplayTag("Attribute.ActDmgReduce");

	FGameplayEffectContextHandle CtxHandle = ASC->MakeEffectContext();
	CtxHandle.AddSourceObject(this);
	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(StatAfterATKEffect, GetAbilityLevel(), CtxHandle);
	if (!SpecHandle.IsValid())
	{
		return;
	}

	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActDamage,    ActionData.ActDamage);
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActRange,     ActionData.ActRange);
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActRes,       ActionData.ActResilience);
	SpecHandle.Data->SetSetByCallerMagnitude(TAG_ActDmgReduce, ActionData.ActDmgReduce);
	ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}

void UYogGameplayAbility::ApplyPendingJustComboEffects(const FGameplayAbilityActorInfo* ActorInfo)
{
	if (!ActorInfo)
	{
		return;
	}
	const APlayerCharacterBase* Player = Cast<APlayerCharacterBase>(ActorInfo->AvatarActor.Get());
	UYogAbilitySystemComponent* ASC = Cast<UYogAbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get());
	if (!Player || !ASC)
	{
		return;
	}

	// Sourced from the queue rather than the equipped weapon so a mid-combo weapon switch still
	// spends the effect authored on the weapon that earned it.
	const TArray<TSubclassOf<UYogGameplayEffect>> PendingEffects = ASC->ConsumeJustComboNextAttackEffects();
	for (const TSubclassOf<UYogGameplayEffect>& Effect : PendingEffects)
	{
		if (!Effect)
		{
			continue;
		}

		FGameplayEffectContextHandle Ctx = ASC->MakeEffectContext();
		Ctx.AddSourceObject(Player);
		const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(Effect, GetAbilityLevel(), Ctx);
		if (Spec.IsValid())
		{
			JustComboNextAttackHandles.Add(ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data));
		}
	}
}

FGameplayTag UYogGameplayAbility::GetFirstTagFromContainer(const FGameplayTagContainer& Container)
{
	if (Container.IsEmpty()) return FGameplayTag::EmptyTag;

	// Get the first tag (order may not be guaranteed)
	return *Container.CreateConstIterator();
}

const FGameplayTagContainer& UYogGameplayAbility::GetAbilityTags() const
{
	return GetAssetTags();
}

void UYogGameplayAbility::AddDefaultAssetTag(const FGameplayTag& Tag)
{
	FGameplayTagContainer Tags = GetAssetTags();
	Tags.AddTag(Tag);
	ApplyAssetTags(Tags);
}

void UYogGameplayAbility::RemoveDefaultAssetTag(const FGameplayTag& Tag)
{
	FGameplayTagContainer Tags = GetAssetTags();
	Tags.RemoveTag(Tag);
	ApplyAssetTags(Tags);
}

void UYogGameplayAbility::ApplyAssetTags(const FGameplayTagContainer& NewTags)
{
	if (HasAnyFlags(RF_NeedInitialization))
	{
		SetAssetTags(NewTags);
		return;
	}

	// SetAssetTags is construction-only and asserts afterwards. The only runtime caller is the stage-based
	// weapon skill combo, which swaps its stage tag on the instance before activation. This is the single
	// place that still touches the deprecated member; replace it when that ability moves to DynamicAbilityTags.
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	AbilityTags = NewTags;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

FGameplayTagContainer& UYogGameplayAbility::GetCancelAbilitiesWithTag()
{
	// TODO: insert return statement here
	return this->CancelAbilitiesWithTag;
}

FGameplayTagContainer& UYogGameplayAbility::GetBlockAbilitiesWithTag()
{
	// TODO: insert return statement here
	return this->BlockAbilitiesWithTag;
}

FGameplayTagContainer& UYogGameplayAbility::GetActivationOwnedTags()
{
	// TODO: insert return statement here
	return this->ActivationOwnedTags;
}

FGameplayTagContainer& UYogGameplayAbility::GetActivationRequiredTags()
{
	// TODO: insert return statement here
	return this->ActivationRequiredTags;
}

FGameplayTagContainer& UYogGameplayAbility::GetActivationBlockedTags()
{
	// TODO: insert return statement here
	return this->ActivationBlockedTags;
}

FGameplayTagContainer& UYogGameplayAbility::GetSourceRequiredTags()
{
	// TODO: insert return statement here
	return this->SourceRequiredTags;
}

FGameplayTagContainer& UYogGameplayAbility::GetSourceBlockedTags()
{
	// TODO: insert return statement here
	return this->SourceBlockedTags;
}

FGameplayTagContainer& UYogGameplayAbility::GetTargetRequiredTags()
{
	// TODO: insert return statement here
	return this->TargetRequiredTags;
}

FGameplayTagContainer& UYogGameplayAbility::GetTargetBlockedTags()
{
	// TODO: insert return statement here
	return TargetBlockedTags;
}
