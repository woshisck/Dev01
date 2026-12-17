#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/YogItemSlotWidget.h"
#include "YogItemContainerWidget.generated.h"

class UTextBlock;
class UUniformGridPanel;
class UYogItemContainerComponent;

/**
 * A panel showing one item container as a grid of UYogItemSlotWidget cells, with a title and a hint.
 * Used on its own for the backpack screen and side by side in the building port screen.
 *
 * Builds a default layout in code, so the plain C++ class works without a widget Blueprint.
 * A WBP subclass can provide its own SlotGrid (UniformGridPanel), TitleText and HintText.
 */
UCLASS()
class DEVKIT_API UYogItemContainerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container")
	TSubclassOf<UYogItemSlotWidget> SlotWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container", meta = (ClampMin = "16.0"))
	float SlotSize = 44.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container", meta = (ClampMin = "0.0"))
	float SlotSpacing = 2.f;

	UFUNCTION(BlueprintCallable, Category = "Container")
	void SetContainer(UYogItemContainerComponent* InContainer);

	UFUNCTION(BlueprintPure, Category = "Container")
	UYogItemContainerComponent* GetContainer() const { return Container.Get(); }

	/** Replaces the container's DisplayName as the title. Empty = use DisplayName. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	void SetTitle(const FText& InTitle);

	UFUNCTION(BlueprintCallable, Category = "Container")
	void SetHint(const FText& InHint);

	/** Makes every cell click-only (no dragging) and routes clicks to Handler. Unbound = normal drag cells. */
	void SetSlotActivatedHandler(const FYogSlotActivatedDelegate& Handler);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** Container to show when none was set before construct. */
	virtual UYogItemContainerComponent* FindDefaultContainer() const { return nullptr; }

	UPROPERTY(BlueprintReadOnly, Category = "Container", meta = (BindWidgetOptional))
	TObjectPtr<UUniformGridPanel> SlotGrid;

	UPROPERTY(BlueprintReadOnly, Category = "Container", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Container", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HintText;

	FText DefaultHint;

private:
	void BuildDefaultLayout();
	void RebuildSlots();
	void RefreshTitle();
	void Bind();
	void Unbind();

	UFUNCTION()
	void HandleSlotChanged(int32 SlotIndex);

	UPROPERTY()
	TArray<TObjectPtr<UYogItemSlotWidget>> SlotWidgets;

	TWeakObjectPtr<UYogItemContainerComponent> Container;
	FText TitleOverride;
	FYogSlotActivatedDelegate SlotActivatedHandler;
	bool bBound = false;
};
