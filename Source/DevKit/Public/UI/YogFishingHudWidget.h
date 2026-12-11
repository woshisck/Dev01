#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "YogFishingHudWidget.generated.h"

class UImage;
class UMaterialInterface;
class UTextBlock;
class UTexture2D;

/**
 * On-screen feedback for fishing: a hint while the cursor is over castable water, a ring that follows
 * the cursor and fills while the mouse button is held, a status line (casting / waiting / bite) and a
 * fading toast for results and catches.
 *
 * Owned by UYogFishingComponent. With no Blueprint subclass the layout is built in code; a subclass
 * can bind widgets with the same names (HintText, StatusText, ToastText, ToastIcon, CursorRing) to
 * restyle it.
 */
UCLASS(Blueprintable, BlueprintType)
class DEVKIT_API UYogFishingHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	void SetHintVisible(bool bVisible);

	/** Empty text hides the status line. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	void SetStatus(const FText& Text, FLinearColor Color);

	/** Shows Text for Duration seconds, then fades it out. Icon may be null. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	void ShowToast(const FText& Text, FLinearColor Color, UTexture2D* Icon, float Duration = 2.5f);

	/** Shows the ring at the mouse cursor; Progress 0..1 fills it. */
	UFUNCTION(BlueprintCallable, Category = "Fishing")
	void SetCursorRing(bool bVisible, float Progress);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HintText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ToastText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> ToastIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> CursorRing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing")
	FText HintLabel = NSLOCTEXT("YogFishing", "Hint", "Hold left mouse to cast");

	/** Radial fill material with a scalar parameter named Percent (shared with the interact prompt). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing")
	TSoftObjectPtr<UMaterialInterface> RingMaterial =
		TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Playtest_UI/Interact/M_InteractHoldRing.M_InteractHoldRing")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "8.0"))
	float RingSize = 72.f;

private:
	void BuildFallbackLayout();

	float ToastTimeLeft = 0.f;
	float ToastDuration = 1.f;
	FLinearColor ToastColor = FLinearColor::White;
	bool bRingVisible = false;
};
