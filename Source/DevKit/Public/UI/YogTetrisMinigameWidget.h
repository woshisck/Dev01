#pragma once

#include "CoreMinimal.h"
#include "UI/YogMinigameWidget.h"
#include "YogTetrisMinigameWidget.generated.h"

/**
 * Tetris in a fixed 600 x 400 popup: a 10 x 20 board of 20 px cells on the left, score / next piece /
 * controls on the right. Everything is painted in NativePaint, so the widget needs no WBP layout;
 * point AYogBuildingBase::MinigameWidgetClass straight at this class, or subclass it in a WBP to
 * change the tuning values.
 *
 * Reaching TargetLines wins (bSuccess = true); topping out loses. Either way the result banner shows
 * for EndScreenSeconds and then FinishMinigame reports the final score. Esc / gamepad B quit with a
 * loss through the base class.
 *
 * Keys: A / D / arrows move, W / Up / X rotate clockwise, Z rotate counter-clockwise, S / Down soft
 * drop, Space hard drop. Gamepad: D-pad moves, A rotates, X rotates back, Y hard drops.
 */
UCLASS(Blueprintable)
class DEVKIT_API UYogTetrisMinigameWidget : public UYogMinigameWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 BoardWidth = 10;
	static constexpr int32 BoardHeight = 20;

	/** Lines to clear to win. 0 or less means endless: the game only ends by topping out or quitting. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tetris", meta = (ClampMin = "0"))
	int32 TargetLines = 10;

	/** Seconds per automatic row drop at level 1. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tetris", meta = (ClampMin = "0.05", Units = "s"))
	float StartDropInterval = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tetris", meta = (ClampMin = "0.02", Units = "s"))
	float MinDropInterval = 0.1f;

	/** Drop interval removed per level. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tetris", meta = (ClampMin = "0.0", Units = "s"))
	float DropIntervalPerLevel = 0.07f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tetris", meta = (ClampMin = "1"))
	int32 LinesPerLevel = 3;

	/** How long the win / game over banner stays up before the result is reported. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tetris", meta = (ClampMin = "0.0", Units = "s"))
	float EndScreenSeconds = 1.5f;

	UFUNCTION(BlueprintPure, Category = "Tetris")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintPure, Category = "Tetris")
	int32 GetLinesCleared() const { return LinesCleared; }

	UFUNCTION(BlueprintPure, Category = "Tetris")
	int32 GetLevel() const { return 1 + LinesCleared / FMath::Max(LinesPerLevel, 1); }

	virtual void BeginMinigame(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer) override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	                          FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
	                          bool bParentEnabled) const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class EPhase : uint8
	{
		Playing,
		Ending,
	};

	void ResetGame();
	void SpawnNextPiece();
	int32 DrawFromBag();
	bool IsValidPosition(int32 Type, int32 Rotation, int32 X, int32 Y) const;
	bool TryMove(int32 DeltaX, int32 DeltaY);
	bool TryRotate(int32 Direction);
	void HardDrop();
	void SoftDrop();
	void LockPiece();
	int32 ClearFullLines();
	void BeginEnding(bool bInWon);
	float GetDropInterval() const;
	int32 GetGhostY() const;

	TArray<uint8> Board;
	TArray<uint8> Bag;

	// Type is an index 0..6; Board cells hold Type + 1, 0 is empty.
	int32 CurrentType = 0;
	int32 CurrentRotation = 0;
	int32 CurrentX = 0;
	int32 CurrentY = 0;
	int32 NextType = 0;

	int32 Score = 0;
	int32 LinesCleared = 0;
	float DropTimer = 0.f;
	float EndTimer = 0.f;
	bool bWon = false;
	EPhase Phase = EPhase::Playing;
};
