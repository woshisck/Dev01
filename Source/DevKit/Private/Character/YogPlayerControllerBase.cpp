// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/YogPlayerControllerBase.h"
#include <AbilitySystemGlobals.h>
#include "AbilitySystem/Abilities/GA_MeleeAttack.h"
#include "CommonInputSubsystem.h"
#include "Character/YogCharacterBase.h"
#include "UI/BackpackScreenWidget.h"
#include "UI/LootSelectionWidget.h"
#include "UI/YogHUD.h"
#include "UI/YogCursorStyleDataAsset.h"
#include "DevAssetManager.h"
#include "Engine/GameViewportClient.h"
#include "Blueprint/UserWidget.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/YogCameraPawn.h"
#include "Camera/YogPlayerCameraManager.h"
#include "Character/PlayerCharacterBase.h"

#include "Character/YogCharacterBase.h"
#include "Character/YogInteractable.h"
#include <EnhancedInputSubsystems.h>
#include "InputTriggers.h"
#include "Item/ItemSpawner.h"
#include "Map/RewardPickup.h"
#include "Map/AltarActor.h"
#include "Map/ShopActor.h"
#include "Map/Portal.h"
#include "World/HubFacilityActor.h"
#include "Item/Weapon/WeaponSpawner.h"
#include "SaveGame/YogSaveSubsystem.h"
#include "System/YogGameInstanceBase.h"
#include "System/YogRuntimeGMSubsystem.h"
#include "GameModes/YogGameMode.h"
#include "UI/YogInputKeyUtils.h"
#include "Kismet/KismetMathLibrary.h"
#include "HAL/PlatformMisc.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameplayTagContainer.h"

#include "Controller/YogAIController.h"
#include "EngineUtils.h"

#include "Component/BufferComponent.h"
#include "Component/CombatDeckComponent.h"
#include "Component/CombatItemComponent.h"
#include "Component/CharacterDataComponent.h"
#include "Component/PlayerActiveSkillComponent.h"
#include "Data/AbilityData.h"
#include "Data/CharacterData.h"
#include "AbilitySystem/YogAbilitySystemComponent.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "MotionWarpingComponent.h"

#if !UE_BUILD_SHIPPING || DEVKIT_ENABLE_SHIPPING_CHEATS
#include "Cheater/Cheater.h"
#endif

static const FName AttackMotionWarpTargetName(TEXT("AttackTarget"));

static bool TryActivateAbilityByExactTag(
	UAbilitySystemComponent* ASC,
	const FGameplayTag& ExactTag,
	bool bAllowRemoteActivation = true)
{
	if (!ASC || !ExactTag.IsValid())
	{
		return false;
	}

	TArray<FGameplayAbilitySpecHandle> MatchingHandles;
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.Ability->GetAssetTags().HasTagExact(ExactTag))
		{
			MatchingHandles.Add(Spec.Handle);
		}
	}

	for (const FGameplayAbilitySpecHandle& Handle : MatchingHandles)
	{
		if (ASC->TryActivateAbility(Handle, bAllowRemoteActivation))
		{
			return true;
		}
	}

	return false;
}

static bool TryActivateAbilityByExactTagName(
	UAbilitySystemComponent* ASC,
	const TCHAR* TagName,
	bool bAllowRemoteActivation = true)
{
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(TagName), false);
	return TryActivateAbilityByExactTag(ASC, Tag, bAllowRemoteActivation);
}

static bool HasConfiguredAbilityData(APlayerCharacterBase* Player, const TCHAR* TagName)
{
	if (!Player || !TagName)
	{
		return false;
	}

	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(TagName), false);
	if (!Tag.IsValid())
	{
		return false;
	}

	UCharacterDataComponent* CharacterDataComponent = Player->GetCharacterDataComponent();
	UCharacterData* CharacterData = CharacterDataComponent ? CharacterDataComponent->GetCharacterData() : nullptr;
	return CharacterData && CharacterData->AbilityData && CharacterData->AbilityData->HasAbility(Tag);
}

static bool TryActivateAbilitiesByPrimaryThenFallback(
	UAbilitySystemComponent* ASC,
	const TCHAR* PrimaryTagName,
	const TCHAR* FallbackTagName)
{
	if (!ASC)
	{
		return false;
	}

	auto TryActivateBySingleTag = [ASC](const TCHAR* TagName) -> bool
	{
		return TryActivateAbilityByExactTagName(ASC, TagName, true);
	};

	return TryActivateBySingleTag(PrimaryTagName) || TryActivateBySingleTag(FallbackTagName);
}

static bool TryActivateComboStarterThenFallback(
	APlayerCharacterBase* Player,
	const TCHAR* Combo1TagName,
	const TCHAR* PrimaryTagName,
	const TCHAR* FallbackTagName)
{
	UAbilitySystemComponent* ASC = Player ? Player->GetASC() : nullptr;
	if (!ASC)
	{
		return false;
	}

	if (HasConfiguredAbilityData(Player, Combo1TagName))
	{
		if (TryActivateAbilityByExactTagName(ASC, Combo1TagName, true))
		{
			return true;
		}
	}

	return TryActivateAbilitiesByPrimaryThenFallback(ASC, PrimaryTagName, FallbackTagName);
}



AYogPlayerControllerBase::AYogPlayerControllerBase()
{
	PlayerCameraManagerClass = AYogPlayerCameraManager::StaticClass();

#if !UE_BUILD_SHIPPING || DEVKIT_ENABLE_SHIPPING_CHEATS
	CheatClass = UYogCheatManager::StaticClass();
#endif
}

void AYogPlayerControllerBase::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	SetBlockGameInput(false);

	if (APlayerCharacterBase* PossessedPlayer = Cast<APlayerCharacterBase>(InPawn))
	{
		TWeakObjectPtr<APlayerCharacterBase> WeakPlayer(PossessedPlayer);
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([WeakPlayer]()
		{
			if (APlayerCharacterBase* DeferredPlayer = WeakPlayer.Get())
			{
				DeferredPlayer->RestoreRunStateFromGI();
			}
		}));
	}

	//UYogGameInstanceBase* GI = Cast<UYogGameInstanceBase>(GetGameInstance());

	//UGameInstance* GameInstancePtr = Cast<UGameInstance>(GetWorld()->GetGameInstance());
	//UYogSaveSubsystem* SaveSubsystem = GI->GetSubsystem<UYogSaveSubsystem>();

	//if (SaveSubsystem->CurrentSaveGame)
	//{
	//	SaveSubsystem->LoadSaveGame(SaveSubsystem->CurrentSaveGame);
	//}

#if !UE_BUILD_SHIPPING
	MaybeScheduleRuntimeGMSmokeTest();
#endif
}

void AYogPlayerControllerBase::OnUnPossess()
{
	Super::OnUnPossess();
}

UYogAbilitySystemComponent* AYogPlayerControllerBase::GetYogAbilitySystemComponent() const
{
	APawn* PossessdPawn = GetPawn();
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PossessdPawn);
	return Cast<UYogAbilitySystemComponent>(ASC) ? Cast<UYogAbilitySystemComponent>(ASC) : nullptr;


}

void AYogPlayerControllerBase::SetEnableRotationRate(FRotator RotationRate, bool isEnable)
{
	if (isEnable)
	{
		
		AYogCharacterBase* OwnedCharacter =Cast<AYogCharacterBase>(this->GetPawn());
		OwnedCharacter->GetCharacterMovement()->RotationRate = RotationRate;
	}
	else
	{

	}
}


void AYogPlayerControllerBase::SpawnCameraPawn(AYogCharacterBase* TargetCharacter) {
	//Get possessed character and spawn camera pawn attached on it
	if (IsValid(TargetCharacter))
	{
		FVector Location = TargetCharacter->GetActorLocation();
		FRotator Rotation = FRotator::ZeroRotator;
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		AYogCameraPawn* CameraActorPawn = GetWorld()->SpawnActor<AYogCameraPawn>(CameraPawnClass, Location, Rotation, SpawnParams);
		CameraActorPawn->SetOwner(TargetCharacter);
		if (APlayerCharacterBase* PlayerChar = Cast<APlayerCharacterBase>(TargetCharacter))
		{
			PlayerChar->SetOwnCamera(CameraActorPawn);
		}
		this->SetViewTargetWithBlend(CameraActorPawn, 0.0f, EViewTargetBlendFunction::VTBlend_Linear, 0.0f, false);
	}


}

void AYogPlayerControllerBase::SetPlayerState(EYogCharacterState newState)
{

}

void AYogPlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING || DEVKIT_ENABLE_SHIPPING_CHEATS
	if (IsLocalController() && CheatManager == nullptr)
	{
		AddCheats(/*bForce=*/true);
	}
#endif

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}

	// UI widget creation is owned by AYogHUD and UYogUIManagerSubsystem.

	if (UCommonInputSubsystem* CommonInput = ULocalPlayer::GetSubsystem<UCommonInputSubsystem>(GetLocalPlayer()))
	{
		bGameplayCursorUsesMouse = CommonInput->GetCurrentInputType() != ECommonInputType::Gamepad;
		CommonInput->OnInputMethodChangedNative.AddUObject(
			this, &AYogPlayerControllerBase::HandleCommonInputMethodChanged);
	}

	SetGameplayCursorControlActive(true);

	ApplyHardwareCursorStyle();

#if !UE_BUILD_SHIPPING
	MaybeScheduleRuntimeGMSmokeTest();
#endif

	//AYogCharacterBase* TargetCharacter = Cast<AYogCharacterBase>(UGameplayStatics::GetPlayerCharacter(this, 0));
	
	// 相机已切换为 AYogPlayerCameraManager + SpringArm + CameraComponent 方案
	// SpawnCameraPawn 已废弃，PlayerCameraManagerClass 在构造函数中设置

}

void AYogPlayerControllerBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCommonInputSubsystem* CommonInput = ULocalPlayer::GetSubsystem<UCommonInputSubsystem>(GetLocalPlayer()))
	{
		CommonInput->OnInputMethodChangedNative.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AYogPlayerControllerBase::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (Input_MoveAction)
		{
			const FEnhancedInputActionEventBinding& moveBinding = EnhancedInputComp->BindAction(Input_MoveAction, ETriggerEvent::Triggered, this, &AYogPlayerControllerBase::Move);
			MoveInputHandle = moveBinding.GetHandle();
		}
		UInputAction* AttackAction = Input_Attack.Get();
		if (AttackAction)
		{
			const FEnhancedInputActionEventBinding& attackBinding = EnhancedInputComp->BindAction(AttackAction, ETriggerEvent::Started, this, &AYogPlayerControllerBase::Attack);
			AttackInputHandle = attackBinding.GetHandle();
			EnhancedInputComp->BindAction(AttackAction, ETriggerEvent::Completed, this, &AYogPlayerControllerBase::AttackReleased);
		}
		UInputAction* WeaponSkillAction = Input_WeaponSkill.Get();
		if (WeaponSkillAction)
		{
			const FEnhancedInputActionEventBinding& weaponSkillBinding = EnhancedInputComp->BindAction(WeaponSkillAction, ETriggerEvent::Started, this, &AYogPlayerControllerBase::WeaponSkill);
			WeaponSkillInputHandle = weaponSkillBinding.GetHandle();
			EnhancedInputComp->BindAction(WeaponSkillAction, ETriggerEvent::Completed, this, &AYogPlayerControllerBase::WeaponSkillReleased);
		}
		if (Input_Reload)
		{
			const FEnhancedInputActionEventBinding& reloadBinding = EnhancedInputComp->BindAction(Input_Reload, ETriggerEvent::Triggered, this, &AYogPlayerControllerBase::MusketReload);
			ReloadInputHandle = reloadBinding.GetHandle();
		}
		if (Input_UseCombatItem)
		{
			const FEnhancedInputActionEventBinding& itemBinding = EnhancedInputComp->BindAction(Input_UseCombatItem, ETriggerEvent::Started, this, &AYogPlayerControllerBase::UseCombatItem);
			UseCombatItemInputHandle = itemBinding.GetHandle();
		}
		if (Input_SwitchCombatItem)
		{
			const FEnhancedInputActionEventBinding& switchItemBinding = EnhancedInputComp->BindAction(Input_SwitchCombatItem, ETriggerEvent::Started, this, &AYogPlayerControllerBase::SwitchCombatItem);
			SwitchCombatItemInputHandle = switchItemBinding.GetHandle();
		}
		if (Input_SwitchCombatItemPrevious)
		{
			const FEnhancedInputActionEventBinding& switchPrevItemBinding = EnhancedInputComp->BindAction(Input_SwitchCombatItemPrevious, ETriggerEvent::Started, this, &AYogPlayerControllerBase::SwitchCombatItemPrevious);
			SwitchCombatItemPreviousInputHandle = switchPrevItemBinding.GetHandle();
		}
		if (Input_UseActiveSkill)
		{
			const FEnhancedInputActionEventBinding& activeSkillBinding = EnhancedInputComp->BindAction(Input_UseActiveSkill, ETriggerEvent::Started, this, &AYogPlayerControllerBase::UseActiveSkill);
			UseActiveSkillInputHandle = activeSkillBinding.GetHandle();
		}
		if (Input_SwitchActiveSkill)
		{
			const FEnhancedInputActionEventBinding& switchActiveSkillBinding = EnhancedInputComp->BindAction(Input_SwitchActiveSkill, ETriggerEvent::Started, this, &AYogPlayerControllerBase::SwitchActiveSkill);
			SwitchActiveSkillInputHandle = switchActiveSkillBinding.GetHandle();
		}
		if (Input_SwitchWeapon)
		{
			const FEnhancedInputActionEventBinding& switchWeaponBinding = EnhancedInputComp->BindAction(Input_SwitchWeapon, ETriggerEvent::Started, this, &AYogPlayerControllerBase::SwitchWeapon);
			SwitchWeaponInputHandle = switchWeaponBinding.GetHandle();
		}
		if (Input_Dash)
		{
			const FEnhancedInputActionEventBinding& dashBinding = EnhancedInputComp->BindAction(Input_Dash, ETriggerEvent::Started, this, &AYogPlayerControllerBase::Dash);
			DashInputHandle = dashBinding.GetHandle();
		}
		if (Input_Interact)
		{
			// The hold duration lives on IA_Interact's UInputTriggerHold so designers can retune it
			// without a recompile. Mirror it here only to draw the fill; the trigger owns the commit.
			InteractHoldThreshold = 0.f;
			for (const UInputTrigger* Trigger : Input_Interact->Triggers)
			{
				if (const UInputTriggerHold* HoldTrigger = Cast<UInputTriggerHold>(Trigger))
				{
					InteractHoldThreshold = HoldTrigger->HoldTimeThreshold;
					break;
				}
			}

			if (InteractHoldThreshold <= 0.f)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Interact] %s has no Hold trigger; interaction will commit instantly."),
					*GetNameSafe(Input_Interact));
			}

			const FEnhancedInputActionEventBinding& interactBinding = EnhancedInputComp->BindAction(Input_Interact, ETriggerEvent::Started, this, &AYogPlayerControllerBase::InteractPressed);
			InteractInputHandle = interactBinding.GetHandle();
			EnhancedInputComp->BindAction(Input_Interact, ETriggerEvent::Ongoing, this, &AYogPlayerControllerBase::InteractOngoing);
			EnhancedInputComp->BindAction(Input_Interact, ETriggerEvent::Triggered, this, &AYogPlayerControllerBase::InteractTriggered);
			// Canceled = released before the threshold. Completed = the frame after a one-shot
			// trigger fires, by which point the hold is already cleared and this is a no-op.
			EnhancedInputComp->BindAction(Input_Interact, ETriggerEvent::Canceled, this, &AYogPlayerControllerBase::InteractReleased);
			EnhancedInputComp->BindAction(Input_Interact, ETriggerEvent::Completed, this, &AYogPlayerControllerBase::InteractReleased);
		}
		if (Input_OpenBackpack)
		{
			const FEnhancedInputActionEventBinding& backpackBinding = EnhancedInputComp->BindAction(Input_OpenBackpack, ETriggerEvent::Started, this, &AYogPlayerControllerBase::ToggleBackpack);
			OpenBackpackInputHandle = backpackBinding.GetHandle();
		}
		if (Input_PauseAction)
		{
			const FEnhancedInputActionEventBinding& pauseBinding = EnhancedInputComp->BindAction(Input_PauseAction, ETriggerEvent::Started, this, &AYogPlayerControllerBase::HandlePauseInput);
			PauseInputHandle = pauseBinding.GetHandle();
		}
		if (Input_CameraLook)
		{
			// Triggered: 右摇杆拨动时持续更新轴值
			const FEnhancedInputActionEventBinding& lookBinding = EnhancedInputComp->BindAction(Input_CameraLook, ETriggerEvent::Triggered, this, &AYogPlayerControllerBase::CameraLook);
			CameraLookInputHandle = lookBinding.GetHandle();
			// Completed: 右摇杆回中时将轴值重置为零
			EnhancedInputComp->BindAction(Input_CameraLook, ETriggerEvent::Completed, this, &AYogPlayerControllerBase::CameraLookReleased);
		}

	}

	auto BindPausedMenuKey = [this](const FKey& Key)
	{
		FInputKeyBinding Binding(FInputChord(Key), IE_Pressed);
		Binding.bConsumeInput = false;
		Binding.bExecuteWhenPaused = true;
		Binding.KeyDelegate.GetDelegateForManualSet().BindLambda([this, Key]()
		{
			HandleMenuBackInput(Key);
		});
		InputComponent->KeyBindings.Add(Binding);
	};
	BindPausedMenuKey(EKeys::Escape);
	BindPausedMenuKey(EKeys::Virtual_Back);
	BindPausedMenuKey(EKeys::Gamepad_Special_Right);
	BindPausedMenuKey(EKeys::Gamepad_FaceButton_Right);

}

bool AYogPlayerControllerBase::InputKey(const FInputKeyEventArgs& Params)
{
#if !UE_BUILD_SHIPPING
	if (Params.Event == IE_Pressed && Params.Key == EKeys::F12)
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UYogRuntimeGMSubsystem* RuntimeGM = GameInstance->GetSubsystem<UYogRuntimeGMSubsystem>())
			{
				return RuntimeGM->ToggleGMPanel(this);
			}
		}
	}
#endif

	if (Params.IsGamepad() || Params.Key.IsGamepadKey())
	{
		SetGameplayCursorUsesMouse(false);
	}
	else if (Params.Key.IsMouseButton() || (Params.Event == IE_Axis && !FMath::IsNearlyZero(Params.AmountDepressed)
		&& (Params.Key == EKeys::MouseX || Params.Key == EKeys::MouseY || Params.Key == EKeys::Mouse2D))
		|| Params.Key == EKeys::MouseX || Params.Key == EKeys::MouseY
		|| Params.Key == EKeys::Mouse2D || Params.Key == EKeys::MouseWheelAxis
		|| Params.Key == EKeys::MouseScrollUp || Params.Key == EKeys::MouseScrollDown)
	{
		SetGameplayCursorUsesMouse(true);
	}

	if (Params.Event == IE_Pressed && HandleMenuBackInput(Params.Key))
	{
		return true;
	}

	if (!IsGameplayInputBlocked())
	{
		float WeaponFloatScrollDirection = 0.f;
		if (Params.Key == EKeys::MouseWheelAxis && !FMath::IsNearlyZero(Params.AmountDepressed))
		{
			WeaponFloatScrollDirection = -FMath::Sign(Params.AmountDepressed);
		}
		else if (Params.Event == IE_Pressed && Params.Key == EKeys::MouseScrollUp)
		{
			WeaponFloatScrollDirection = -1.f;
		}
		else if (Params.Event == IE_Pressed && Params.Key == EKeys::MouseScrollDown)
		{
			WeaponFloatScrollDirection = 1.f;
		}

		if (!FMath::IsNearlyZero(WeaponFloatScrollDirection))
		{
			if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
			{
				if (HUD->ScrollWeaponFloatCards(WeaponFloatScrollDirection))
				{
					return true;
				}
			}
		}
	}

	if ((Params.Event == IE_Pressed || Params.Event == IE_Repeat) && !IsGameplayInputBlocked())
	{
		if (Params.Key == EKeys::Gamepad_DPad_Up || Params.Key == EKeys::Gamepad_LeftStick_Up)
		{
			if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
			{
				if (HUD->ScrollWeaponFloatCards(-1.f))
				{
					return true;
				}
			}
		}
		else if (Params.Key == EKeys::Gamepad_DPad_Down || Params.Key == EKeys::Gamepad_LeftStick_Down)
		{
			if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
			{
				if (HUD->ScrollWeaponFloatCards(1.f))
				{
					return true;
				}
			}
		}
	}

	return Super::InputKey(Params);
}

#if !UE_BUILD_SHIPPING
void AYogPlayerControllerBase::MaybeScheduleRuntimeGMSmokeTest()
{
	if (bRuntimeGMSmokeScheduled || !IsLocalController())
	{
		return;
	}

	if (!FParse::Param(FCommandLine::Get(), TEXT("RuntimeGMSmokeTest")))
	{
		return;
	}

	bRuntimeGMSmokeScheduled = true;
	RuntimeGMSmokeAttempts = 0;

	float Delay = 1.0f;
	FParse::Value(FCommandLine::Get(), TEXT("RuntimeGMSmokeDelay="), Delay);
	Delay = FMath::Clamp(Delay, 0.1f, 30.f);

	UE_LOG(LogTemp, Display, TEXT("[RuntimeGM][Smoke] Scheduled. Delay=%.2fs"), Delay);
	GetWorldTimerManager().SetTimer(RuntimeGMSmokeTimerHandle, this, &AYogPlayerControllerBase::RunRuntimeGMSmokeTest, Delay, false);
}

void AYogPlayerControllerBase::RunRuntimeGMSmokeTest()
{
	++RuntimeGMSmokeAttempts;

	APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn());
	UGameInstance* GameInstance = GetGameInstance();
	UYogRuntimeGMSubsystem* RuntimeGM = GameInstance ? GameInstance->GetSubsystem<UYogRuntimeGMSubsystem>() : nullptr;

	if (!PlayerCharacter || !RuntimeGM)
	{
		if (RuntimeGMSmokeAttempts < 40)
		{
			UE_LOG(LogTemp, Display, TEXT("[RuntimeGM][Smoke] Waiting for playable pawn/subsystem. Attempt=%d Pawn=%s RuntimeGM=%s"),
				RuntimeGMSmokeAttempts,
				*GetNameSafe(GetPawn()),
				RuntimeGM ? TEXT("valid") : TEXT("null"));
			GetWorldTimerManager().SetTimer(RuntimeGMSmokeTimerHandle, this, &AYogPlayerControllerBase::RunRuntimeGMSmokeTest, 0.5f, false);
			return;
		}

		UE_LOG(LogTemp, Error, TEXT("[RuntimeGM][Smoke] FAILED: playable pawn or RuntimeGM subsystem not ready. Pawn=%s RuntimeGM=%s"),
			*GetNameSafe(GetPawn()),
			RuntimeGM ? TEXT("valid") : TEXT("null"));
		if (FParse::Param(FCommandLine::Get(), TEXT("RuntimeGMSmokeExit")))
		{
			FPlatformMisc::RequestExit(false);
		}
		return;
	}

	int32 SpawnCount = 1;
	FParse::Value(FCommandLine::Get(), TEXT("RuntimeGMSmokeSpawnCount="), SpawnCount);
	SpawnCount = FMath::Clamp(SpawnCount, 1, 50);

	float SpawnRadius = 1200.f;
	FParse::Value(FCommandLine::Get(), TEXT("RuntimeGMSmokeSpawnRadius="), SpawnRadius);
	SpawnRadius = FMath::Max(100.f, SpawnRadius);

	RuntimeGM->SetRuntimeSpawnCount(SpawnCount);
	RuntimeGM->SetRuntimeSpawnRadius(SpawnRadius);

	bool bPauseOpenedByEscape = false;
	bool bPauseOpen = false;
	bool bPauseClosed = false;
	if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
	{
		bPauseOpenedByEscape = InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape, IE_Pressed, 1.0f));
		bPauseOpen = HUD->IsPauseMenuOpen();
		if (bPauseOpen)
		{
			HUD->ClosePauseMenu();
		}
		bPauseClosed = !HUD->IsPauseMenuOpen();
	}

	const bool bPanelOpenedByF12 = InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F12, IE_Pressed, 1.0f));
	const bool bPanelOpen = RuntimeGM->IsGMPanelOpen();
	if (bPanelOpen)
	{
		RuntimeGM->CloseGMPanel(this);
	}
	const bool bPanelClosed = !RuntimeGM->IsGMPanelOpen();

	ConsoleCommand(TEXT("Yog.GM"));
	const bool bPanelOpenedByConsoleCommand = RuntimeGM->IsGMPanelOpen();
	if (bPanelOpenedByConsoleCommand)
	{
		RuntimeGM->CloseGMPanel(this);
	}
	const bool bConsolePanelClosed = !RuntimeGM->IsGMPanelOpen();

	const bool bGaveWeapon = RuntimeGM->GiveConfiguredWeapon(this);
	const bool bCombatAbilityActivated = bGaveWeapon && TryActivateComboStarterThenFallback(
		PlayerCharacter,
		TEXT("Character.State.Skill.Attack.Combo1"),
		TEXT("Character.State.Skill.Attack"),
		TEXT("PlayerState.AbilityCast.Attack"));
	const int32 SpawnedEnemies = RuntimeGM->SpawnConfiguredEnemies(this, SpawnCount);
	const int32 ResetCharacters = RuntimeGM->ResetPlayerAndEnemies(this);
	const bool bSuccess = bPauseOpenedByEscape && bPauseOpen && bPauseClosed && bPanelOpenedByF12 && bPanelOpen && bPanelClosed && bPanelOpenedByConsoleCommand && bConsolePanelClosed && bGaveWeapon && bCombatAbilityActivated && SpawnedEnemies > 0 && ResetCharacters > 0;

	if (bSuccess)
	{
		UE_LOG(LogTemp, Display,
			TEXT("[RuntimeGM][Smoke] PASSED PauseOpenedByEscape=%s PauseOpen=%s PauseClosed=%s PanelOpenedByF12=%s PanelOpen=%s PanelClosed=%s PanelOpenedByConsoleCommand=%s ConsolePanelClosed=%s GiveWeapon=%s CombatAbilityActivated=%s SpawnedEnemies=%d RequestedEnemies=%d ResetCharacters=%d SpawnRadius=%.1f Player=%s"),
			bPauseOpenedByEscape ? TEXT("true") : TEXT("false"),
			bPauseOpen ? TEXT("true") : TEXT("false"),
			bPauseClosed ? TEXT("true") : TEXT("false"),
			bPanelOpenedByF12 ? TEXT("true") : TEXT("false"),
			bPanelOpen ? TEXT("true") : TEXT("false"),
			bPanelClosed ? TEXT("true") : TEXT("false"),
			bPanelOpenedByConsoleCommand ? TEXT("true") : TEXT("false"),
			bConsolePanelClosed ? TEXT("true") : TEXT("false"),
			bGaveWeapon ? TEXT("true") : TEXT("false"),
			bCombatAbilityActivated ? TEXT("true") : TEXT("false"),
			SpawnedEnemies,
			SpawnCount,
			ResetCharacters,
			SpawnRadius,
			*GetNameSafe(PlayerCharacter));
	}
	else
	{
		UE_LOG(LogTemp, Error,
			TEXT("[RuntimeGM][Smoke] FAILED PauseOpenedByEscape=%s PauseOpen=%s PauseClosed=%s PanelOpenedByF12=%s PanelOpen=%s PanelClosed=%s PanelOpenedByConsoleCommand=%s ConsolePanelClosed=%s GiveWeapon=%s CombatAbilityActivated=%s SpawnedEnemies=%d RequestedEnemies=%d ResetCharacters=%d SpawnRadius=%.1f Player=%s"),
			bPauseOpenedByEscape ? TEXT("true") : TEXT("false"),
			bPauseOpen ? TEXT("true") : TEXT("false"),
			bPauseClosed ? TEXT("true") : TEXT("false"),
			bPanelOpenedByF12 ? TEXT("true") : TEXT("false"),
			bPanelOpen ? TEXT("true") : TEXT("false"),
			bPanelClosed ? TEXT("true") : TEXT("false"),
			bPanelOpenedByConsoleCommand ? TEXT("true") : TEXT("false"),
			bConsolePanelClosed ? TEXT("true") : TEXT("false"),
			bGaveWeapon ? TEXT("true") : TEXT("false"),
			bCombatAbilityActivated ? TEXT("true") : TEXT("false"),
			SpawnedEnemies,
			SpawnCount,
			ResetCharacters,
			SpawnRadius,
			*GetNameSafe(PlayerCharacter));
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("RuntimeGMSmokeExit")))
	{
		FTimerHandle ExitTimerHandle;
		GetWorldTimerManager().SetTimer(ExitTimerHandle, []()
		{
			FPlatformMisc::RequestExit(false);
		}, 1.0f, false);
	}
}
#endif

bool AYogPlayerControllerBase::HandleMenuBackInput(const FKey& Key)
{
	const bool bBackKey = YogInputKeys::IsBackKey(Key);
	const bool bMenuKey = YogInputKeys::IsMenuKey(Key);
	if (!bBackKey && !bMenuKey)
	{
		return false;
	}

	if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
	{
		if (HUD->CloseTopMostOverlay())
		{
			return true;
		}
	}

	if (Key == EKeys::Escape || bMenuKey)
	{
		if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
		{
			HUD->OpenPauseMenu();
			return true;
		}
	}

	return false;
}

bool AYogPlayerControllerBase::IsGameplayInputBlocked() const
{
	if (bBlockGameInput)
	{
		return true;
	}

	const APlayerCharacterBase* PlayerPawn = Cast<APlayerCharacterBase>(GetPawn());
	if (PlayerPawn && (PlayerPawn->bIsDead || PlayerPawn->IsWaitingForDeathReviveChoice() || PlayerPawn->IsStunned()))
	{
		return true;
	}

	if (const AYogGameMode* GM = GetWorld() ? Cast<AYogGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		return GM->IsPlayerDeathPending();
	}

	return false;
}

bool AYogPlayerControllerBase::TryGetAttackMotionWarpRedirectMoveDirection(FVector& OutDirection, const float MaxAge) const
{
	OutDirection = FVector::ZeroVector;

	const ACharacter* ControlledCharacter = Cast<ACharacter>(GetPawn());
	const UCharacterMovementComponent* MovementComponent = ControlledCharacter ? ControlledCharacter->GetCharacterMovement() : nullptr;
	if (MovementComponent)
	{
		FVector AccelerationDirection = MovementComponent->GetCurrentAcceleration();
		AccelerationDirection.Z = 0.f;
		if (!AccelerationDirection.IsNearlyZero())
		{
			OutDirection = AccelerationDirection.GetSafeNormal();
			return true;
		}

		FVector VelocityDirection = MovementComponent->Velocity;
		VelocityDirection.Z = 0.f;
		if (!VelocityDirection.IsNearlyZero(10.f))
		{
			OutDirection = VelocityDirection.GetSafeNormal();
			return true;
		}
	}

	const UWorld* World = GetWorld();
	const float EffectiveMaxAge = MaxAge >= 0.f ? MaxAge : AttackMotionWarpRedirectInputGraceTime;
	if (!World || World->GetTimeSeconds() - LastAttackRedirectMoveInputTime > EffectiveMaxAge)
	{
		return false;
	}

	FVector CachedDirection = LastAttackRedirectMoveDirection;
	CachedDirection.Z = 0.f;
	if (CachedDirection.IsNearlyZero())
	{
		return false;
	}

	OutDirection = CachedDirection.GetSafeNormal();
	return true;
}

bool AYogPlayerControllerBase::CanUseAttackMotionWarpRedirect(const FVector& AttackDirection) const
{
	if (!bEnableAttackMotionWarpRedirect || AttackMotionWarpRedirectDistance <= 0.f)
	{
		return false;
	}

	FVector MoveDirection = FVector::ZeroVector;
	if (!TryGetAttackMotionWarpRedirectMoveDirection(MoveDirection))
	{
		return false;
	}

	const float DirectionDot = FVector::DotProduct(MoveDirection, AttackDirection.GetSafeNormal2D());
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(AttackMotionWarpRedirectMaxAngleDegrees, 0.f, 180.f)));
	return DirectionDot >= MinDot;
}

bool AYogPlayerControllerBase::SetupAttackMotionWarpTarget(APlayerCharacterBase* PlayerCharacter)
{
	if (!PlayerCharacter)
	{
		return false;
	}

	FVector MouseWorldLocation = FVector::ZeroVector;
	FVector MouseWorldDirection = FVector::ZeroVector;
	if (!DeprojectMousePositionToWorld(MouseWorldLocation, MouseWorldDirection))
	{
		return false;
	}

	const FVector PlayerLocation = PlayerCharacter->GetActorLocation();
	if (FMath::IsNearlyZero(MouseWorldDirection.Z))
	{
		return false;
	}

	const float PlaneIntersectT = (PlayerLocation.Z - MouseWorldLocation.Z) / MouseWorldDirection.Z;
	const FVector MousePointOnPlayerPlane = MouseWorldLocation + MouseWorldDirection * PlaneIntersectT;

	FVector FacingDirection = MousePointOnPlayerPlane - PlayerLocation;
	FacingDirection.Z = 0.f;
	if (FacingDirection.IsNearlyZero())
	{
		return false;
	}

	FacingDirection.Normalize();
	const FRotator TargetRotation(0.f, FacingDirection.Rotation().Yaw, 0.f);
	FVector TargetLocation = PlayerLocation;

	if (CanUseAttackMotionWarpRedirect(FacingDirection))
	{
		TargetLocation += FacingDirection * AttackMotionWarpRedirectDistance;
	}

	PlayerCharacter->LastInputDirection = FacingDirection;

	if (UMotionWarpingComponent* MotionWarping = PlayerCharacter->MotionWarpingComponent)
	{
		MotionWarping->AddOrUpdateWarpTargetFromTransform(
			AttackMotionWarpTargetName,
			FTransform(TargetRotation, TargetLocation));
		return true;
	}

	return false;
}

AYogCharacterBase* AYogPlayerControllerBase::GetControlledCharacter()
{
	AYogCharacterBase* MyCharacter = Cast<AYogCharacterBase>(GetPawn());
	return MyCharacter;
}

void AYogPlayerControllerBase::OnInteractTriggered(const AItemSpawner* item)
{
	APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn());

	UE_LOG(LogTemp, Warning, TEXT("OnInteractTriggered::item is triggered"));
}

//--------------------------------------------
// Controller Input
//--------------------------------------------

void AYogPlayerControllerBase::SetBlockGameInput(bool bBlock, bool bUIOnly)
{
	bBlockGameInput = bBlock;
	if (bBlock)
	{
		SetGameplayCursorControlActive(false);
		SetShowMouseCursor(true);
		// Always use GameAndUI for in-game UI. UIOnly broke D-pad navigation by killing
		// CommonUI's focus routing. Attacks are blocked by widget-side DisableInput, not by mode.
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
	}
	else
	{
		SetGameplayCursorControlActive(true);
	}
}

void AYogPlayerControllerBase::EnterConversationMode()
{
	if (bConversationModeActive)
	{
		return;
	}
	bConversationModeActive = true;

	// Player side: block move/attack/dash/etc. without hard-pausing the world.
	SetBlockGameInput(true);

	// Enemy side: pause each AI brain so no new attack/move decisions fire and
	// in-flight pathing stops. Meshes keep ticking, so anims and VFX play on.
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AYogAIController> It(World); It; ++It)
	{
		if (AYogAIController* AIController = *It)
		{
			AIController->SetConversationHold(true);
		}
	}
}

void AYogPlayerControllerBase::ExitConversationMode()
{
	if (!bConversationModeActive)
	{
		return;
	}
	bConversationModeActive = false;

	SetBlockGameInput(false);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AYogAIController> It(World); It; ++It)
	{
		if (AYogAIController* AIController = *It)
		{
			AIController->SetConversationHold(false);
		}
	}
}

void AYogPlayerControllerBase::SetGameplayCursorControlActive(bool bActive)
{
	bGameplayCursorControlActive = bActive && !bBlockGameInput;
	if (bGameplayCursorControlActive)
	{
		ApplyGameplayInputModeForCurrentInputType();
	}
}

void AYogPlayerControllerBase::ApplyGameplayInputModeForCurrentInputType()
{
	if (!bGameplayCursorControlActive)
	{
		return;
	}

	if (bGameplayCursorUsesMouse)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
		bEnableClickEvents = true;
		bEnableMouseOverEvents = true;
	}
	else
	{
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
		SetShowMouseCursor(false);
		bEnableClickEvents = false;
		bEnableMouseOverEvents = false;
	}
}

void AYogPlayerControllerBase::HandleCommonInputMethodChanged(ECommonInputType NewInputType)
{
	SetGameplayCursorUsesMouse(NewInputType != ECommonInputType::Gamepad);
}

void AYogPlayerControllerBase::ApplyHardwareCursorStyle()
{
	if (!IsLocalController())
	{
		return;
	}

	// Guarantee no software cursor widget is left registered, otherwise Slate paints it
	// during its own tick and the cursor visibly trails the real pointer.
	SetMouseCursorWidget(EMouseCursor::Default, nullptr);

	const UYogCursorStyleDataAsset* CursorStyle = UDevAssetManager::Get().GetCursorStyle();
	if (!CursorStyle)
	{
		return;
	}

	UGameViewportClient* ViewportClient = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!ViewportClient)
	{
		return;
	}

	for (const TPair<EYogCursorState, FYogCursorArt>& Entry : CursorStyle->CursorArt)
	{
		if (Entry.Value.CursorPath.IsNone())
		{
			continue;
		}

		const EMouseCursor::Type Slot = UYogCursorStyleDataAsset::StateToSlot(Entry.Key);
		if (!ViewportClient->SetHardwareCursor(Slot, Entry.Value.CursorPath, Entry.Value.HotSpot))
		{
			// Silent failure otherwise: the file is missing, misnamed, or has an extension in the path.
			UE_LOG(LogTemp, Warning,
				TEXT("[YogCursor] Failed to load hardware cursor '%s'. Expected a loose .png/.cur/.ani under Content/, with no extension in the path."),
				*Entry.Value.CursorPath.ToString());
		}
	}
}

void AYogPlayerControllerBase::SetCursorState(EYogCursorState NewState)
{
	CurrentMouseCursor = UYogCursorStyleDataAsset::StateToSlot(NewState);
}

void AYogPlayerControllerBase::SetGameplayCursorUsesMouse(bool bUsesMouse)
{
	if (bGameplayCursorUsesMouse == bUsesMouse)
	{
		return;
	}

	bGameplayCursorUsesMouse = bUsesMouse;
	ApplyGameplayInputModeForCurrentInputType();
}

void AYogPlayerControllerBase::Attack(const FInputActionValue& Value)
{
	if (PrimaryActionHandler.IsBound() && PrimaryActionHandler.Execute(true)) return;
	if (IsGameplayInputBlocked()) return;
	CancelInteractHold();
	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		if (UBufferComponent* Buffer = player->GetInputBufferComponent())
		{
			Buffer->RecordAttack();
		}

		UYogAbilitySystemComponent* PlayerASC = Cast<UYogAbilitySystemComponent>(player->GetASC());
		UGA_MeleeAttack::TryQueueJustComboSpeedBonus(PlayerASC);

		if (PlayerASC && PlayerASC->IsPlayerActionMontageLocked())
		{
			return;
		}

		SetupAttackMotionWarpTarget(player);

		if (UGA_MeleeAttack::TryActivateBroadAttackComboContinuation(PlayerASC))
		{
			return;
		}

		if (PlayerASC && PlayerASC->HasActiveAttackComboAbilityTag())
		{
			if (PlayerASC->TryActivateNextAttackComboAbility(true, true))
			{
				return;
			}
		}

		TryActivateAbilitiesByPrimaryThenFallback(
			player->GetASC(),
			TEXT("Character.State.Skill.Attack"),
			TEXT("PlayerState.AbilityCast.Attack"));
	}
}

void AYogPlayerControllerBase::AttackReleased(const FInputActionValue& Value)
{
	if (PrimaryActionHandler.IsBound() && PrimaryActionHandler.Execute(false)) return;
	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		UAbilitySystemComponent* ASC = player->GetASC();
		if (!ASC) return;

		FGameplayEventData EventData;
		EventData.Instigator = player;
		EventData.Target = player;
		ASC->HandleGameplayEvent(
			FGameplayTag::RequestGameplayTag(FName("GameplayEvent.Attack.Release")),
			&EventData);
	}
}

void AYogPlayerControllerBase::WeaponSkill(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	CancelInteractHold();
	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		if (UBufferComponent* Buffer = player->GetInputBufferComponent())
		{
			Buffer->RecordWeaponSkill();
		}

		if (UYogAbilitySystemComponent* PlayerASC = Cast<UYogAbilitySystemComponent>(player->GetASC()))
		{
			if (PlayerASC->IsPlayerActionMontageLocked())
			{
				return;
			}

			// New weapon-skill architecture: activate the exact GA granted by the
			// equipped skill DA. A failed activation is still handled here and must
			// not fall through to legacy generic WeaponSkill abilities.
			if (player->HasEquippedWeaponSkill())
			{
				player->TryActivateEquippedWeaponSkill();
				return;
			}

			if (PlayerASC->HasActiveWeaponSkillComboAbilityTag())
			{
				if (PlayerASC->TryActivateNextWeaponSkillComboAbility(true, true))
				{
					return;
				}
			}
		}

		TryActivateComboStarterThenFallback(
			player,
			TEXT("Character.State.Skill.WeaponSkill.Combo1"),
			TEXT("Character.State.Skill.WeaponSkill"),
			TEXT("PlayerState.AbilityCast.WeaponSkill"));
	}
}

void AYogPlayerControllerBase::WeaponSkillReleased(const FInputActionValue& Value)
{
	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		UAbilitySystemComponent* ASC = player->GetASC();
		if (!ASC) return;

		FGameplayEventData EventData;
		EventData.Instigator = player;
		EventData.Target = player;
		ASC->HandleGameplayEvent(
			FGameplayTag::RequestGameplayTag(FName("GameplayEvent.WeaponSkill.Release")),
			&EventData);
	}
}

void AYogPlayerControllerBase::Dash(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	CancelInteractHold();
	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		if (UBufferComponent* Buffer = player->GetInputBufferComponent())
		{
			Buffer->RecordDash();
		}

		if (!player->LastInputDirection.IsNearlyZero())
		{
			const FRotator DashFacing(0.f, player->LastInputDirection.Rotation().Yaw, 0.f);
			player->SetActorRotation(DashFacing);
		}

		TryActivateAbilitiesByPrimaryThenFallback(
			player->GetASC(),
			TEXT("Character.State.Movement.Dash"),
			TEXT("PlayerState.AbilityCast.Dash"));
	}
}

void AYogPlayerControllerBase::MusketReload(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		TryActivateAbilitiesByPrimaryThenFallback(
			player->GetASC(),
			TEXT("Character.State.Skill.Reload"),
			TEXT("PlayerState.AbilityCast.Reload"));
	}
}

void AYogPlayerControllerBase::UseCombatItem(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	CancelInteractHold();
	if (APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn()))
	{
		if (PlayerCharacter->CombatItemComponent)
		{
			PlayerCharacter->CombatItemComponent->UseActiveItem();
		}
	}
}

void AYogPlayerControllerBase::SwitchCombatItem(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	if (APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn()))
	{
		if (PlayerCharacter->CombatItemComponent)
		{
			PlayerCharacter->CombatItemComponent->SelectNextItem();
		}
	}
}

void AYogPlayerControllerBase::SwitchCombatItemPrevious(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	if (APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn()))
	{
		if (PlayerCharacter->CombatItemComponent)
		{
			PlayerCharacter->CombatItemComponent->SelectPreviousItem();
		}
	}
}

void AYogPlayerControllerBase::UseActiveSkill(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	CancelInteractHold();
	if (APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn()))
	{
		if (UBufferComponent* Buffer = PlayerCharacter->GetInputBufferComponent())
		{
			Buffer->RecordSkill();
		}

		if (PlayerCharacter->ActiveSkillComponent)
		{
			PlayerCharacter->ActiveSkillComponent->UseActiveSkill();
		}
	}
}

void AYogPlayerControllerBase::SwitchActiveSkill(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	if (APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn()))
	{
		if (PlayerCharacter->ActiveSkillComponent)
		{
			PlayerCharacter->ActiveSkillComponent->SelectNextSkill();
		}
	}
}

void AYogPlayerControllerBase::SwitchWeapon(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	if (APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn()))
	{
		if (!PlayerCharacter->CanSwitchWeapon())
		{
			return;
		}

		if (UAbilitySystemComponent* ASC = PlayerCharacter->GetASC())
		{
			TryActivateAbilitiesByPrimaryThenFallback(
				ASC,
				TEXT("Character.State.Equipment.SwitchWeapon"),
				TEXT("PlayerState.AbilityCast.SwitchWeapon"));
		}
	}
}

void AYogPlayerControllerBase::HandlePauseInput(const FInputActionValue& Value)
{
	HandleMenuBackInput(EKeys::Gamepad_Special_Right);
}

void AYogPlayerControllerBase::Move(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;
	if (const AYogCharacterBase* YogPawn = Cast<AYogCharacterBase>(GetPawn()))
	{
		if (!YogPawn->bMovable)
		{
			return;
		}
	}
	// Get the movement vector (2D: X = forward/back, Y = right/left)
	FVector2D Input = Value.Get<FVector2D>();
	FVector2D Rotated = Input.GetRotated(-45.0f);


	FVector MoveDir(Rotated.X, Rotated.Y, 0.0f);

	if (!MoveDir.IsNearlyZero())
	{
		CancelInteractHold();

		LastAttackRedirectMoveDirection = MoveDir.GetSafeNormal();
		LastAttackRedirectMoveInputTime = GetWorld() ? GetWorld()->GetTimeSeconds() : -BIG_NUMBER;

		// Get yaw-only rotation from the vector
		FRotator DesiredRotation = MoveDir.Rotation();

		if (APawn* ControlledPawn = GetPawn())
		{
			// Option A: snap instantly
			//ControlledPawn->SetActorRotation(DesiredRotation);

			 //Option B: smooth interpolation
			 //FRotator Current = ControlledPawn->GetActorRotation();
			 //FRotator NewRotation = FMath::RInterpTo(Current, DesiredRotation, GetWorld()->GetDeltaSeconds(), 10.0f);
			 //ControlledPawn->SetActorRotation(NewRotation);

			// Apply movement
			ControlledPawn->AddMovementInput(MoveDir.GetSafeNormal(), 1.0f);
		}
	}

	if (APlayerCharacterBase* player = Cast<APlayerCharacterBase>(this->GetPawn()))
	{
		player->GetInputBufferComponent()->RecordMove(Input);

		// 记录最后一次非零输入方向，供冲刺朝向使用
		if (!MoveDir.IsNearlyZero())
		{
			player->LastInputDirection = MoveDir.GetSafeNormal();
		}
	}

	//const FRotator playerTowards = UKismetMathLibrary::Conv_VectorToRotator(FVector(Rotated, 0));

	//SetControlRotation(playerTowards);

	////FRotator UKismetMathLibrary::Conv_VectorToRotator(FVector InVec)
	//if (APawn* ControlledPawn = GetPawn())
	//{
	//	
	//	//void AController::SetControlRotation(const FRotator & NewRotation)
	//	// Add movement input (forward/right)
	//	ControlledPawn->AddMovementInput(ControlledPawn->GetActorForwardVector(), Rotated.X);
	//	ControlledPawn->AddMovementInput(ControlledPawn->GetActorRightVector(), Rotated.Y);
	//}
	//UE_LOG(LogTemp, Log, TEXT("Move"));
}

float AYogPlayerControllerBase::ComputeHoldProgress(float ElapsedSeconds, float DurationSeconds)
{
	if (DurationSeconds <= KINDA_SMALL_NUMBER)
	{
		return 1.f;
	}

	return FMath::Clamp(ElapsedSeconds / DurationSeconds, 0.f, 1.f);
}

AActor* AYogPlayerControllerBase::ResolveInteractTarget(APlayerCharacterBase* PlayerCharacter) const
{
	return PlayerCharacter ? PlayerCharacter->GetBestInteractable() : nullptr;
}

void AYogPlayerControllerBase::CommitInteract(APlayerCharacterBase* PlayerCharacter, AActor* Target)
{
	if (!PlayerCharacter || !Target)
	{
		return;
	}

	if (IYogInteractable* Interactable = Cast<IYogInteractable>(Target))
	{
		Interactable->TryInteract(PlayerCharacter);
	}
}

void AYogPlayerControllerBase::PushInteractHoldProgress(AActor* Target, float Normalized) const
{
	if (IYogInteractable* Interactable = Cast<IYogInteractable>(Target))
	{
		Interactable->SetInteractHoldProgress(Normalized);
	}
}

AActor* AYogPlayerControllerBase::ValidateActiveHoldTarget()
{
	if (!bInteractHoldActive)
	{
		return nullptr;
	}

	if (IsGameplayInputBlocked())
	{
		CancelInteractHold();
		return nullptr;
	}

	AActor* Target = InteractHoldTarget.Get();

	// Every interactable clears its own Pending* pointer on overlap end, so re-resolving each
	// frame is what makes "walk out of the volume" cancel without touching the target classes.
	if (!Target || ResolveInteractTarget(Cast<APlayerCharacterBase>(GetPawn())) != Target)
	{
		CancelInteractHold();
		return nullptr;
	}

	return Target;
}

void AYogPlayerControllerBase::InteractPressed(const FInputActionInstance& Instance)
{
	// Broadcast before the block check: conversation mode sets bBlockGameInput, so a dialogue
	// system waiting on "advance" would never hear the press if this sat below the guard.
	OnInteractPressedRaw.Broadcast();

	if (IsGameplayInputBlocked()) return;

	APlayerCharacterBase* PlayerCharacter = Cast<APlayerCharacterBase>(GetPawn());
	AActor* Target = ResolveInteractTarget(PlayerCharacter);
	if (!Target)
	{
		return;
	}

	bInteractHoldActive = true;
	InteractHoldTarget = Target;
	PushInteractHoldProgress(Target, 0.f);
}

void AYogPlayerControllerBase::InteractOngoing(const FInputActionInstance& Instance)
{
	AActor* Target = ValidateActiveHoldTarget();
	if (!Target)
	{
		return;
	}

	PushInteractHoldProgress(Target, ComputeHoldProgress(Instance.GetElapsedTime(), InteractHoldThreshold));
}

void AYogPlayerControllerBase::InteractTriggered(const FInputActionInstance& Instance)
{
	// The Hold trigger keeps counting even after we abandoned the hold (walked out of the volume,
	// input got blocked), so it will still fire here. Only commit if the hold survived.
	AActor* Target = ValidateActiveHoldTarget();
	if (!Target)
	{
		return;
	}

	// Clear the hold before committing: TryPickup and friends can destroy the target or
	// open UI that blocks input, and both would re-enter CancelInteractHold on a stale target.
	bInteractHoldActive = false;
	InteractHoldTarget = nullptr;
	PushInteractHoldProgress(Target, 0.f);

	CommitInteract(Cast<APlayerCharacterBase>(GetPawn()), Target);
}

void AYogPlayerControllerBase::InteractReleased(const FInputActionInstance& Instance)
{
	CancelInteractHold();
}

void AYogPlayerControllerBase::CancelInteractHold()
{
	if (!bInteractHoldActive)
	{
		return;
	}

	PushInteractHoldProgress(InteractHoldTarget.Get(), 0.f);

	bInteractHoldActive = false;
	InteractHoldTarget = nullptr;
}




void AYogPlayerControllerBase::ToggleBackpack(const FInputActionValue& Value)
{
	if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
	{
		if (HUD->CloseTopMostOverlay())
		{
			return;
		}

		if (IsGameplayInputBlocked())
		{
			return;
		}

		const APlayerCharacterBase* PC = Cast<APlayerCharacterBase>(GetPawn());
		if (!PC || !PC->EquippedWeaponInstance)
		{
			UE_LOG(LogTemp, Verbose, TEXT("[YogPlayerController] Backpack input ignored: no weapon equipped."));
			return;
		}

		HUD->OpenBackpack();
	}
}

void AYogPlayerControllerBase::OpenBackpack()
{
	const APlayerCharacterBase* PC = Cast<APlayerCharacterBase>(GetPawn());
	if (!PC || !PC->EquippedWeaponInstance)
	{
		UE_LOG(LogTemp, Verbose, TEXT("[YogPlayerController] OpenBackpack ignored: no weapon equipped."));
		return;
	}

	if (AYogHUD* HUD = Cast<AYogHUD>(GetHUD()))
	{
		HUD->OpenBackpack();
	}
}

void AYogPlayerControllerBase::OnMenuWidgetActivated()
{
	ActiveMenuCount++;
	bBlockGameInput = true;
	if (CombatHUDWidget && ActiveMenuCount == 1)
		CombatHUDWidget->SetVisibility(ESlateVisibility::Hidden);
}

void AYogPlayerControllerBase::OnMenuWidgetDeactivated()
{
	ActiveMenuCount = FMath::Max(0, ActiveMenuCount - 1);
	if (ActiveMenuCount == 0)
	{
		bBlockGameInput = false;
		if (CombatHUDWidget)
			CombatHUDWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void AYogPlayerControllerBase::CameraLook(const FInputActionValue& Value)
{
	if (IsGameplayInputBlocked()) return;

	if (AYogPlayerCameraManager* CM = Cast<AYogPlayerCameraManager>(PlayerCameraManager))
	{
		CM->SetCameraInputAxis(Value.Get<FVector2D>());
	}
}

void AYogPlayerControllerBase::CameraLookReleased(const FInputActionValue& Value)
{
	if (AYogPlayerCameraManager* CM = Cast<AYogPlayerCameraManager>(PlayerCameraManager))
	{
		CM->SetCameraInputAxis(FVector2D::ZeroVector);
	}
}

void AYogPlayerControllerBase::ToggleInput(bool bEnable)
{
	if (bEnable)
	{
		// Enable input
		EnableInput(this); // Re-enables input if disabled
		SetIgnoreMoveInput(false);
		SetIgnoreLookInput(false);
	}
	else
	{
		// Disable input
		DisableInput(this); // Disables all input
		// (Optional) Explicitly ignore move/look input
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
	}

}

