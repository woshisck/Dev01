// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ModularPlayerController.h"
#include "AbilitySystem/YogAbilitySystemComponent.h"

#include "CommonInputTypeEnum.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "UI/YogCursorStyleDataAsset.h"

#include "YogPlayerControllerBase.generated.h"


class AYogCameraPawn;
class AYogCharacterBase;
class AYogPlayerCameraManager;
class APlayerCharacterBase;
struct FInputKeyEventArgs;
class UInputMappingContext;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPlayerHasInput, const FVector, Velocity);

UCLASS()
class DEVKIT_API AYogPlayerControllerBase : public AModularPlayerController
{
	GENERATED_BODY()

public:
	AYogPlayerControllerBase();


	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;


	//UFUNCTION(BlueprintCallable)
	//AYogCharacterBase* GetPossCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Setting")
	TSubclassOf<AYogCameraPawn> CameraPawnClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MotionWarping")
	bool bEnableAttackMotionWarpRedirect = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MotionWarping", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float AttackMotionWarpRedirectDistance = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MotionWarping", meta = (ClampMin = "0.0", ClampMax = "180.0", UIMin = "0.0", UIMax = "90.0"))
	float AttackMotionWarpRedirectMaxAngleDegrees = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|MotionWarping", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float AttackMotionWarpRedirectInputGraceTime = 0.2f;


	void Attack(const FInputActionValue& Value);
	void AttackReleased(const FInputActionValue& Value);
	void WeaponSkill(const FInputActionValue& Value);
	void WeaponSkillReleased(const FInputActionValue& Value);
	void Dash(const FInputActionValue& Value);
	void MusketReload(const FInputActionValue& Value);
	void UseCombatItem(const FInputActionValue& Value);
	void SwitchCombatItem(const FInputActionValue& Value);
	void SwitchCombatItemPrevious(const FInputActionValue& Value);
	void UseActiveSkill(const FInputActionValue& Value);
	void SwitchActiveSkill(const FInputActionValue& Value);
	void SwitchWeapon(const FInputActionValue& Value);
	void HandlePauseInput(const FInputActionValue& Value);
	void Move(const FInputActionValue& Value);
	void InteractPressed(const FInputActionInstance& Instance);
	void InteractOngoing(const FInputActionInstance& Instance);
	void InteractTriggered(const FInputActionInstance& Instance);
	void InteractReleased(const FInputActionInstance& Instance);

	/** Zeroes any in-progress interact hold. Safe to call when no hold is active. */
	void CancelInteractHold();

	/**
	 * Clamped 0..1 hold fill.
	 * A non-positive duration returns 1 so a target can opt back into instant interaction.
	 */
	static float ComputeHoldProgress(float ElapsedSeconds, float DurationSeconds);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_Attack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_WeaponSkill;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_Dash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_Interact;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_OpenBackpack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_PauseAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_Reload;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_UseCombatItem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_SwitchCombatItem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_SwitchCombatItemPrevious;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_UseActiveSkill;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_SwitchActiveSkill;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_SwitchWeapon;

	/** 手柄右摇杆 — 驱动相机微偏移（Vector2D InputAction） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	TObjectPtr<UInputAction> Input_CameraLook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<class UBackpackScreenWidget> BackpackWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<class ULootSelectionWidget> LootSelectionWidgetClass;

	/** 战斗 HUD Widget 类（Details 面板里填入，如 WBP_CombatHUD）
	 *  有 MenuWidget 激活时自动隐藏，全部关闭后恢复显示 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> CombatHUDClass;

	/** Switches the visible hardware cursor to the shape registered for this state. */
	UFUNCTION(BlueprintCallable, Category = "UI|Cursor")
	void SetCursorState(EYogCursorState NewState);

	UFUNCTION(BlueprintCallable)
	void OnInteractTriggered(const AItemSpawner* item);

	/////////////////////////////////////////// INPUT ACTION ///////////////////////////////////////////

	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category = "Character|Movement")
	FPlayerHasInput OnPlayerHasInput;



	UFUNCTION(BlueprintCallable)
	void ToggleInput(bool bEnable);


	UFUNCTION(BlueprintCallable, Category = "ASC")
	UYogAbilitySystemComponent* GetYogAbilitySystemComponent() const;


	UFUNCTION(BlueprintCallable, Category = "ASC")
	void SetEnableRotationRate(FRotator RotationRate, bool isEnable);

	UFUNCTION(BlueprintCallable, Category = "ASC")
	void SpawnCameraPawn(AYogCharacterBase* PossessedCharacter);

	UFUNCTION(BlueprintCallable, Category = "ASC")
	AYogCharacterBase* GetControlledCharacter();

	UFUNCTION(BlueprintCallable, Category = "Character")
	void SetPlayerState(EYogCharacterState newState);

	void ToggleBackpack(const FInputActionValue& Value);

	// 由 TutorialManager 调用：强制打开背包（未激活时才打开）
	UFUNCTION(BlueprintCallable, Category = "UI")
	void OpenBackpack();

	void CameraLook(const FInputActionValue& Value);
	void CameraLookReleased(const FInputActionValue& Value);

	/**
	 * 当任何 UI（背包/三选一）打开时调用 true，关闭时调用 false
	 * 蓝图可通过 "Get Owning Player → Cast → SetBlockGameInput" 调用
	 */
	/**
	 * bBlock=true 时屏蔽游戏输入并切换输入模式
	 * bUIOnly=true  → UIOnly 模式（三选一：LMB 不被攻击消耗，按钮可点击）
	 * bUIOnly=false → GameAndUI 模式（背包：Tab 键仍可关闭）
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetBlockGameInput(bool bBlock, bool bUIOnly = false);

	// ── Conversation mode ──────────────────────────────────────────────
	// Soft cinematic hold for NPC/enemy dialogue. Enter blocks the player's
	// move/attack/dash input and pauses every enemy AI brain (no new attacks
	// or movement) while leaving the world, animations and VFX running; Exit
	// restores both. Composes SetBlockGameInput + per-AI SetConversationHold.
	// Safe to call repeatedly — re-entry / double-exit is a no-op.
	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void EnterConversationMode();

	UFUNCTION(BlueprintCallable, Category = "Conversation")
	void ExitConversationMode();

	/** True between EnterConversationMode and ExitConversationMode. */
	UFUNCTION(BlueprintPure, Category = "Conversation")
	bool IsConversationModeActive() const { return bConversationModeActive; }

	/**
	 * Fires on every interact press, ahead of the IsGameplayInputBlocked() gate that stops the
	 * normal interact pipeline. Conversation mode blocks game input by design, so this is the only
	 * way a dialogue system can still read "advance" while it holds the player.
	 *
	 * Listeners must gate themselves — this fires during regular gameplay too.
	 */
	FSimpleMulticastDelegate OnInteractPressedRaw;

	/**
	 * First refusal on the attack input (LMB) press and release, before either becomes combat input.
	 * Return true to consume the event. Runs ahead of the IsGameplayInputBlocked() gate, so the owner
	 * must check that itself. Single owner: whoever binds it must unbind it when done.
	 */
	DECLARE_DELEGATE_RetVal_OneParam(bool, FPrimaryActionHandler, bool /*bPressed*/);
	FPrimaryActionHandler PrimaryActionHandler;

	void SetGameplayCursorControlActive(bool bActive);
	void ApplyGameplayInputModeForCurrentInputType();

	// ── Push/Pull 菜单计数 ──────────────────────────────────────────
	/** 当前有几个菜单层 widget 处于激活状态；归零时显示 CombatHUDWidget */
	void OnMenuWidgetActivated();
	void OnMenuWidgetDeactivated();

	bool TryGetAttackMotionWarpRedirectMoveDirection(FVector& OutDirection, float MaxAge = -1.f) const;

	/** True while UI, conversation mode, stun or death blocks gameplay input. */
	bool IsGameplayInputBlocked() const;

private:
	/** UI 打开期间为 true，屏蔽移动/攻击/冲刺输入 */
	bool HandleMenuBackInput(const FKey& Key);
	bool CanUseAttackMotionWarpRedirect(const FVector& AttackDirection) const;
	bool SetupAttackMotionWarpTarget(APlayerCharacterBase* PlayerCharacter);
	void HandleCommonInputMethodChanged(ECommonInputType NewInputType);
	void SetGameplayCursorUsesMouse(bool bUsesMouse);
	void ApplyHardwareCursorStyle();

	/** First non-null Pending* on the pawn, in the documented interact priority order. */
	AActor* ResolveInteractTarget(APlayerCharacterBase* PlayerCharacter) const;
	void CommitInteract(APlayerCharacterBase* PlayerCharacter, AActor* Target);
	void PushInteractHoldProgress(AActor* Target, float Normalized) const;
	/** Target the hold is still valid for, or null if it should be abandoned this frame. */
	AActor* ValidateActiveHoldTarget();
#if !UE_BUILD_SHIPPING
	void MaybeScheduleRuntimeGMSmokeTest();
	void RunRuntimeGMSmokeTest();
#endif

	bool bBlockGameInput = false;
	bool bConversationModeActive = false;
	bool bGameplayCursorControlActive = false;
	bool bGameplayCursorUsesMouse = true;
#if !UE_BUILD_SHIPPING
	bool bRuntimeGMSmokeScheduled = false;
	int32 RuntimeGMSmokeAttempts = 0;
	FTimerHandle RuntimeGMSmokeTimerHandle;
#endif

	int32 ActiveMenuCount = 0;
	FVector LastAttackRedirectMoveDirection = FVector::ZeroVector;
	float LastAttackRedirectMoveInputTime = -BIG_NUMBER;

	bool bInteractHoldActive = false;
	/** Mirrors the Hold trigger on Input_Interact so the fill matches when the trigger fires. */
	float InteractHoldThreshold = 0.f;
	TWeakObjectPtr<AActor> InteractHoldTarget;

	UPROPERTY()
	TObjectPtr<UUserWidget> CombatHUDWidget;

	UPROPERTY()
	TObjectPtr<class ULootSelectionWidget> LootSelectionWidget;

	uint32 MoveInputHandle = INDEX_NONE;
	uint32 AttackInputHandle = INDEX_NONE;
	uint32 ReloadInputHandle = INDEX_NONE;
	uint32 UseCombatItemInputHandle = INDEX_NONE;
	uint32 SwitchCombatItemInputHandle = INDEX_NONE;
	uint32 SwitchCombatItemPreviousInputHandle = INDEX_NONE;
	uint32 UseActiveSkillInputHandle = INDEX_NONE;
	uint32 SwitchActiveSkillInputHandle = INDEX_NONE;
	uint32 SwitchWeaponInputHandle = INDEX_NONE;
	uint32 PauseInputHandle = INDEX_NONE;
	uint32 WeaponSkillInputHandle = INDEX_NONE;
	uint32 DashInputHandle = INDEX_NONE;
	uint32 InteractInputHandle = INDEX_NONE;
	uint32 OpenBackpackInputHandle = INDEX_NONE;
	uint32 CameraLookInputHandle = INDEX_NONE;

	UPROPERTY()
	TObjectPtr<class UBackpackScreenWidget> BackpackWidget;
};
