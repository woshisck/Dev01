#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/UserWidget.h"
#include "Economy/YogEconomyTypes.h"
#include "YogItemSlotWidget.generated.h"

class UBorder;
class UImage;
class USizeBox;
class UTextBlock;
class APlayerController;
class UYogItemContainerComponent;

/** Raised instead of starting a drag when a cell is clicked and a handler is bound. Args: container, cell, button, shift held. */
DECLARE_DELEGATE_FourParams(FYogSlotActivatedDelegate, UYogItemContainerComponent*, int32, FKey, bool);

/**
 * Carries a stack being dragged out of a container cell. Dropped on another cell (in the same or
 * another container) it moves there; released where no widget accepts it (the game world) it is
 * dropped on the ground at the cursor.
 */
UCLASS()
class DEVKIT_API UYogItemDragOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	TWeakObjectPtr<UYogItemContainerComponent> SourceContainer;
	TWeakObjectPtr<APlayerController> Player;
	int32 SourceSlot = INDEX_NONE;
	int32 Count = 0;

protected:
	virtual void DragCancelled_Implementation(const FPointerEvent& PointerEvent) override;
};

/**
 * One container cell. Builds a default look in code (box, icon or item name, stack count) so it works
 * without a widget Blueprint; a WBP subclass may supply its own SizeBox / SlotBorder / IconImage /
 * NameText / CountText and restyle freely.
 *
 * Left-drag moves the stack, Shift+left-drag takes half.
 */
UCLASS()
class DEVKIT_API UYogItemSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void InitSlot(UYogItemContainerComponent* InContainer, int32 InSlotIndex, float InSlotSize);

	/** When bound, clicking the cell calls this and the cell can no longer be dragged (a read-only shelf). */
	FYogSlotActivatedDelegate OnActivated;

	/** Shows a stack without being tied to a cell, e.g. as the drag visual. */
	void ShowStack(const FYogItemStack& Stack, float InSlotSize);

	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void Refresh();

	/**
	 * Clears hover / drop-target highlight. Needed on reopen: closing the panel under the cursor
	 * removes the cell without a mouse-leave, so its hover flag would otherwise survive.
	 */
	UFUNCTION(BlueprintCallable, Category = "Backpack")
	void ResetInteractionState();

	UFUNCTION(BlueprintPure, Category = "Backpack")
	int32 GetSlotIndex() const { return SlotIndex; }

	UFUNCTION(BlueprintPure, Category = "Backpack")
	FYogItemStack GetShownStack() const { return ShownStack; }

	/** Raised after every refresh so a WBP subclass can add its own visuals. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Backpack")
	void OnStackShown(const FYogItemStack& Stack);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backpack|Style")
	FLinearColor EmptyColor = FLinearColor(0.08f, 0.08f, 0.10f, 0.9f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backpack|Style")
	FLinearColor FilledColor = FLinearColor(0.16f, 0.16f, 0.20f, 0.95f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backpack|Style")
	FLinearColor HoverColor = FLinearColor(0.30f, 0.30f, 0.38f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backpack|Style")
	FLinearColor DropTargetColor = FLinearColor(0.20f, 0.45f, 0.70f, 1.f);

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, Category = "Backpack", meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> SizeBox;

	UPROPERTY(BlueprintReadOnly, Category = "Backpack", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SlotBorder;

	UPROPERTY(BlueprintReadOnly, Category = "Backpack", meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage;

	UPROPERTY(BlueprintReadOnly, Category = "Backpack", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Backpack", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountText;

private:
	void BuildDefaultLayout();
	void ApplySlotSize(float InSlotSize);
	void ApplyStack(const FYogItemStack& Stack);
	void ApplyBackground();

	TWeakObjectPtr<UYogItemContainerComponent> Container;
	int32 SlotIndex = INDEX_NONE;
	float SlotSize = 44.f;
	FYogItemStack ShownStack;
	bool bHovered = false;
	bool bDropTarget = false;
};
