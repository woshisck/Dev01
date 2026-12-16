#pragma once

#include "CoreMinimal.h"
#include "Building/YogBuildingBase.h"
#include "Character/YogPlayerControllerBase.h"
#include "YogBuildPlayerController.generated.h"

class UYogBuildingPortWidget;
class UInputAction;
class UInputMappingContext;
class UYogBuildingDataAsset;
class UYogBuildMenuWidget;
class UYogBuildPlacementComponent;
class UYogItemBackpackComponent;
class UYogItemBackpackWidget;
class UYogMinigameWidget;
class APlayerCharacterBase;

/**
 * Player controller for grid-building maps. Movement, camera and interact come from
 * AYogPlayerControllerBase unchanged; this adds the build menu and mouse placement.
 *
 * Input layering: BuildMappingContext (menu key) is always on. BuildPlacementMappingContext is
 * pushed only while placing, at a higher priority than the default context, so its actions
 * (consume input) take LMB / RMB / Esc / R away from attack, pause and reload for that time.
 * Neither touches IMC_YogPlayerBase, which GamepadInputSetupCommandlet regenerates.
 */
UCLASS()
class DEVKIT_API AYogBuildPlayerController : public AYogPlayerControllerBase
{
	GENERATED_BODY()

public:
	AYogBuildPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UYogBuildPlacementComponent> BuildPlacement;

	/** The controller's own default bag. Prefer GetActiveItemBackpack(): a bag on the pawn replaces this one. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Backpack")
	TObjectPtr<UYogItemBackpackComponent> ItemBackpack;

	/** The bag the Tab panel and building ports use: the pawn's player-backpack component if it has one, else ItemBackpack. */
	UYogItemBackpackComponent* GetActiveItemBackpack() const;

	/**
	 * Opens / closes the item backpack. When set, the inherited Input_OpenBackpack (combat rune grid)
	 * is not bound on this controller, so both can share the same key without opening twice.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backpack|Input")
	TObjectPtr<UInputAction> Input_ToggleItemBackpack;

	/** Defaults to the code-built UYogItemBackpackWidget; set a WBP subclass to restyle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backpack|UI")
	TSubclassOf<UYogItemBackpackWidget> ItemBackpackWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	TObjectPtr<UInputMappingContext> BuildMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	TObjectPtr<UInputMappingContext> BuildPlacementMappingContext;

	/** Must be higher than the default context (0) so placement keys win over attack / pause. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	int32 BuildPlacementContextPriority = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	TObjectPtr<UInputAction> Input_ToggleBuildMenu;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	TObjectPtr<UInputAction> Input_BuildConfirm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	TObjectPtr<UInputAction> Input_BuildCancel;

	/** Axis1D: positive = clockwise, negative = counter-clockwise (e.g. R / mouse wheel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Input")
	TObjectPtr<UInputAction> Input_BuildRotate;

	/** Axis1D: positive = faster, negative = slower, stepping through 1x .. MaxTimeScale x. Lives in BuildMappingContext. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Input")
	TObjectPtr<UInputAction> Input_TimeScale;

	/** Toggles the game clock between paused and running. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Input")
	TObjectPtr<UInputAction> Input_ToggleClockPause;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|UI")
	TSubclassOf<UYogBuildMenuWidget> BuildMenuWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void OpenItemBackpack();

	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void CloseItemBackpack();

	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void ToggleItemBackpack();

	UFUNCTION(BlueprintPure, Category = "Backpack")
	bool IsItemBackpackOpen() const;

	/** Defaults to the code-built UYogBuildingPortWidget; set a WBP subclass to restyle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|UI")
	TSubclassOf<UYogBuildingPortWidget> BuildingPortWidgetClass;

	/**
	 * Shows Building's Port storage next to the backpack. Called by the building when the pawn
	 * enters a port box; gameplay input stays on so walking out (which closes it) still works.
	 */
	UFUNCTION(BlueprintCallable, Category = "Building|Ports")
	void OpenBuildingPort(AYogBuildingBase* Building, EYogBuildingPort Port);

	/** Closes the port screen if it is showing that building's Port. */
	UFUNCTION(BlueprintCallable, Category = "Building|Ports")
	void CloseBuildingPort(AYogBuildingBase* Building, EYogBuildingPort Port);

	UFUNCTION(BlueprintCallable, Category = "Building|Ports")
	void CloseAnyBuildingPort();

	UFUNCTION(BlueprintPure, Category = "Building|Ports")
	bool IsBuildingPortOpen() const;

	/** Closes the port screen when the building it shows is removed. */
	void HandleBuildingRemoved(AYogBuildingBase* Building);

	/**
	 * Shows WidgetClass centred on screen as a building's close-up minigame. While it is up the game
	 * clock is paused, gameplay input is blocked and enemy AI is held (EnterConversationMode); the
	 * player's own pause / time-scale keys are ignored. The widget ends it through FinishMinigame,
	 * which lands in CloseMinigame. Returns false when another full-screen UI already owns the screen.
	 */
	UFUNCTION(BlueprintCallable, Category = "Building|Minigame")
	bool OpenMinigame(AYogBuildingBase* Building, TSubclassOf<UYogMinigameWidget> WidgetClass, APlayerCharacterBase* InPlayer);

	/** Tears the minigame down, restores the clock and input, and reports the result to the building. */
	UFUNCTION(BlueprintCallable, Category = "Building|Minigame")
	void CloseMinigame(bool bSuccess, float Score);

	UFUNCTION(BlueprintPure, Category = "Building|Minigame")
	bool IsMinigameOpen() const;

	UFUNCTION(BlueprintCallable, Category = "Building")
	void OpenBuildMenu();

	UFUNCTION(BlueprintCallable, Category = "Building")
	void CloseBuildMenu();

	UFUNCTION(BlueprintCallable, Category = "Building")
	void ToggleBuildMenu();

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsBuildMenuOpen() const;

	/** Closes the menu and starts placing Building under the mouse. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	bool SelectBuildingFromMenu(UYogBuildingDataAsset* Building);

	/** The build game mode's catalog; empty on any other game mode. */
	UFUNCTION(BlueprintPure, Category = "Building")
	TArray<UYogBuildingDataAsset*> GetBuildCatalog() const;

private:
	void HandleToggleBuildMenu(const FInputActionValue& Value);
	void HandleBuildConfirm(const FInputActionValue& Value);
	void HandleBuildCancel(const FInputActionValue& Value);
	void HandleBuildRotate(const FInputActionValue& Value);
	void HandleTimeScale(const FInputActionValue& Value);
	void HandleToggleItemBackpack(const FInputActionValue& Value);
	void HandleToggleClockPause(const FInputActionValue& Value);
	void ReopenPortUnderPawn();

	UFUNCTION()
	void HandlePlacementStarted(UYogBuildingDataAsset* Building);

	UFUNCTION()
	void HandlePlacementEnded();

	UPROPERTY()
	TObjectPtr<UYogBuildMenuWidget> BuildMenuWidget;

	UPROPERTY()
	TObjectPtr<UYogItemBackpackWidget> ItemBackpackWidget;

	UPROPERTY()
	TObjectPtr<UYogBuildingPortWidget> BuildingPortWidget;

	UPROPERTY()
	TObjectPtr<UYogMinigameWidget> MinigameWidget;

	TWeakObjectPtr<AYogBuildingBase> MinigameBuilding;

	/** The clock may already be paused by the player when the minigame opens; keep it paused afterwards. */
	bool bClockWasPausedBeforeMinigame = false;
};
