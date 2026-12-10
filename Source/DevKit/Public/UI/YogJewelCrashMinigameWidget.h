#pragma once

#include "CoreMinimal.h"
#include "UI/YogMinigameWidget.h"
#include "YogJewelCrashMinigameWidget.generated.h"

/**
 * Jewel Crash (match-3) in a fixed 600 x 400 popup: an 8 x 8 board on the left, score / moves / combo
 * on the right. Everything is painted in NativePaint, so the widget needs no WBP layout; point
 * AYogBuildingBase::MinigameWidgetClass straight at this class, or subclass it in a WBP to change the
 * tuning values.
 *
 * Mouse only: press a jewel and drag it onto a neighbour (or past half a cell in that direction) to
 * swap them. A swap must make a line of 3 or more, otherwise it bounces back and costs nothing. Cleared
 * jewels drop and refill from the top; every further chain in the same move raises the combo multiplier.
 * Esc / gamepad B quit with a loss through the base class; no other key is used.
 *
 * Reaching TargetScore wins (bSuccess = true); running out of MaxMoves first loses. Either way the result
 * banner shows for EndScreenSeconds and then FinishMinigame reports the final score.
 */
UCLASS(Blueprintable)
class DEVKIT_API UYogJewelCrashMinigameWidget : public UYogMinigameWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 BoardSize = 8;
	static constexpr int32 JewelTypeCount = 6;

	/** Score that wins the game. 0 or less means no target: the game only ends when the moves run out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "JewelCrash")
	int32 TargetScore = 1500;

	/** Successful swaps allowed. 0 or less means unlimited: the game only ends by reaching the target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "JewelCrash")
	int32 MaxMoves = 20;

	/** Points per cleared jewel, multiplied by the current combo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "JewelCrash", meta = (ClampMin = "1"))
	int32 ScorePerJewel = 10;

	/** How long the win / game over banner stays up before the result is reported. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "JewelCrash", meta = (ClampMin = "0.0", Units = "s"))
	float EndScreenSeconds = 1.5f;

	UFUNCTION(BlueprintPure, Category = "JewelCrash")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintPure, Category = "JewelCrash")
	int32 GetMovesLeft() const { return MovesLeft; }

	/** 0 while idle, 1 for the first clear of a move, then +1 per chain reaction. */
	UFUNCTION(BlueprintPure, Category = "JewelCrash")
	int32 GetCombo() const { return Combo; }

	virtual void BeginMinigame(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer) override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	                          FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
	                          bool bParentEnabled) const override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	enum class EPhase : uint8
	{
		Idle,
		Swapping,
		Reverting,
		Clearing,
		Falling,
		Ending,
	};

	static int32 ToIndex(int32 Column, int32 Row) { return Row * BoardSize + Column; }

	void ResetGame();
	void FillBoard();
	bool TrySwap(int32 IndexA, int32 IndexB);
	void FinishSwap();
	void BeginClearing();
	void ResolveClear();
	void DropJewels();
	void AdvanceFall(float DeltaTime);
	void SettleBoard();
	void BeginEnding(bool bInWon);
	int32 CollectMatches();
	int32 GetRunLength(int32 Column, int32 Row) const;
	bool HasAnyMove();
	int32 CellFromLocal(const FVector2D& Local) const;
	bool AreNeighbours(int32 IndexA, int32 IndexB) const;

	// Board cells hold Type + 1, 0 is empty.
	TArray<uint8> Board;
	TArray<bool> Marked;
	// Rows a jewel still has to fall; it is drawn that far above its cell.
	TArray<float> FallOffset;

	int32 Score = 0;
	int32 MovesLeft = 0;
	int32 Combo = 0;
	float PhaseTimer = 0.f;
	bool bWon = false;
	EPhase Phase = EPhase::Idle;

	int32 SwapA = INDEX_NONE;
	int32 SwapB = INDEX_NONE;

	int32 DragIndex = INDEX_NONE;
	FVector2D DragStart = FVector2D::ZeroVector;
	FVector2D DragLocal = FVector2D::ZeroVector;
};
