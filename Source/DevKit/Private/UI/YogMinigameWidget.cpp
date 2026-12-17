#include "UI/YogMinigameWidget.h"

#include "Building/YogBuildingBase.h"
#include "UI/YogInputKeyUtils.h"

void UYogMinigameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
}

void UYogMinigameWidget::BeginMinigame(AYogBuildingBase* InBuilding, APlayerCharacterBase* InPlayer)
{
	Building = InBuilding;
	bFinished = false;
	bCancelled = false;
	OnMinigameStarted(InBuilding, InPlayer);
}

void UYogMinigameWidget::FinishMinigame(bool bSuccess, float Score)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	OnFinishedNative.Broadcast(bSuccess, Score);
}

void UYogMinigameWidget::CancelMinigame()
{
	if (bFinished)
	{
		return;
	}
	bCancelled = true;
	FinishMinigame(false, 0.f);
}

FReply UYogMinigameWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Unhandled clicks bubble to the game viewport, which takes keyboard focus and silences the minigame.
	return FReply::Handled().SetUserFocus(TakeWidget(), EFocusCause::Mouse);
}

void UYogMinigameWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// A click outside the popup lands on the game viewport and steals focus; take it back.
	if (bFinished)
	{
		return;
	}
	APlayerController* PC = GetOwningPlayer();
	if (PC && !HasUserFocus(PC) && !HasFocusedDescendants())
	{
		SetUserFocus(PC);
	}
}

FReply UYogMinigameWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (bCancelOnBackKey && YogInputKeys::IsBackKey(InKeyEvent.GetKey()))
	{
		CancelMinigame();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
