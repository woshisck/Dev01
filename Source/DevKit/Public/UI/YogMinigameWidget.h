#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "YogMinigameWidget.generated.h"

class AYogBuildingBase;
class APlayerCharacterBase;

DECLARE_MULTICAST_DELEGATE_TwoParams(FYogMinigameFinishedNative, bool /*bSuccess*/, float /*Score*/);

/**
 * Base class of a building close-up minigame. Subclass it in a WBP (or UnLua) and build the minigame
 * inside the widget; the framework around it is handled by AYogBuildPlayerController::OpenMinigame:
 * the widget is centred in the viewport, the game clock is paused, gameplay input is blocked and
 * enemy AI is held for as long as it is on screen.
 *
 * Contract for the minigame logic:
 *  - Start from OnMinigameStarted, not Construct: the building is already known there.
 *  - Do not use world timers or Delay for gameplay if you want to stay frozen with the world; widget
 *    ticks and UMG animations keep running while the game clock is paused.
 *  - End with FinishMinigame (result) or CancelMinigame. Esc / gamepad B cancel by default.
 */
UCLASS(Abstract, Blueprintable)
class DEVKIT_API UYogMinigameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Ends the minigame and reports to the building. Safe to call more than once; only the first counts. */
	UFUNCTION(BlueprintCallable, Category = "Minigame")
	void FinishMinigame(bool bSuccess, float Score = 0.f);

	/** Same as FinishMinigame(false, 0). */
	UFUNCTION(BlueprintCallable, Category = "Minigame")
	void CancelMinigame();

	UFUNCTION(BlueprintPure, Category = "Minigame")
	AYogBuildingBase* GetMinigameBuilding() const { return Building.Get(); }

	UFUNCTION(BlueprintPure, Category = "Minigame")
	bool IsMinigameFinished() const { return bFinished; }

	bool WasCancelled() const { return bCancelled; }

	/** Esc / gamepad B cancel the minigame. Turn off for a minigame that must be completed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame")
	bool bCancelOnBackKey = true;

	/** Called by the controller right before the widget is shown. */
	virtual void BeginMinigame(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer);

	FYogMinigameFinishedNative OnFinishedNative;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Fires once, after the widget is created and before it is shown. Reset and start the minigame here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Minigame")
	void OnMinigameStarted(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer);

private:
	TWeakObjectPtr<AYogBuildingBase> Building;
	bool bFinished = false;
	bool bCancelled = false;
};
