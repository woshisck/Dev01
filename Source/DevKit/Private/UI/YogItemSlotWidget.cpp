#include "UI/YogItemSlotWidget.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Economy/YogRecipeSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/YogItemContainerComponent.h"
#include "Styling/CoreStyle.h"

void UYogItemDragOperation::DragCancelled_Implementation(const FPointerEvent& PointerEvent)
{
	// No widget took the drop, so the cursor is over the game world.
	if (UYogItemContainerComponent* Source = SourceContainer.Get())
	{
		Source->DropSlotAtCursor(SourceSlot, Count, Player.Get());
	}
	Super::DragCancelled_Implementation(PointerEvent);
}

void UYogItemSlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	ApplySlotSize(SlotSize);
	ApplyStack(FYogItemStack());
}

void UYogItemSlotWidget::BuildDefaultLayout()
{
	SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SizeBox"));
	WidgetTree->RootWidget = SizeBox;

	SlotBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SlotBorder"));
	SlotBorder->SetPadding(FMargin(2.f));
	SizeBox->SetContent(SlotBorder);

	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Layers"));
	SlotBorder->SetContent(Layers);

	IconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IconImage"));
	if (UOverlaySlot* IconSlot = Layers->AddChildToOverlay(IconImage))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Fill);
		IconSlot->SetVerticalAlignment(VAlign_Fill);
	}

	NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NameText"));
	NameText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 7));
	NameText->SetJustification(ETextJustify::Center);
	NameText->SetAutoWrapText(true);
	if (UOverlaySlot* NameSlot = Layers->AddChildToOverlay(NameText))
	{
		NameSlot->SetHorizontalAlignment(HAlign_Center);
		NameSlot->SetVerticalAlignment(VAlign_Center);
	}

	CountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CountText"));
	CountText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 9));
	CountText->SetShadowOffset(FVector2D(1.f, 1.f));
	CountText->SetShadowColorAndOpacity(FLinearColor::Black);
	if (UOverlaySlot* CountSlot = Layers->AddChildToOverlay(CountText))
	{
		CountSlot->SetHorizontalAlignment(HAlign_Right);
		CountSlot->SetVerticalAlignment(VAlign_Bottom);
	}
}

void UYogItemSlotWidget::InitSlot(UYogItemContainerComponent* InContainer, int32 InSlotIndex, float InSlotSize)
{
	Container = InContainer;
	SlotIndex = InSlotIndex;
	ApplySlotSize(InSlotSize);
	Refresh();
}

void UYogItemSlotWidget::ShowStack(const FYogItemStack& Stack, float InSlotSize)
{
	Container.Reset();
	SlotIndex = INDEX_NONE;
	ApplySlotSize(InSlotSize);
	ApplyStack(Stack);
}

void UYogItemSlotWidget::Refresh()
{
	const UYogItemContainerComponent* Source = Container.Get();
	ApplyStack(Source ? Source->GetSlot(SlotIndex) : FYogItemStack());
}

void UYogItemSlotWidget::ResetInteractionState()
{
	bHovered = false;
	bDropTarget = false;
	ApplyBackground();
}

void UYogItemSlotWidget::ApplySlotSize(float InSlotSize)
{
	SlotSize = FMath::Max(8.f, InSlotSize);
	if (SizeBox)
	{
		SizeBox->SetWidthOverride(SlotSize);
		SizeBox->SetHeightOverride(SlotSize);
	}
}

void UYogItemSlotWidget::ApplyStack(const FYogItemStack& Stack)
{
	ShownStack = Stack.IsEmpty() ? FYogItemStack() : Stack;
	const bool bEmpty = ShownStack.IsEmpty();

	FYogItemRow Row;
	bool bHasRow = false;
	if (!bEmpty)
	{
		if (const UYogRecipeSubsystem* Db = UYogRecipeSubsystem::GetRecipeSubsystem(this))
		{
			bHasRow = Db->FindItem(ShownStack.Item, Row);
		}
	}
	const FText DisplayName = (bHasRow && !Row.DisplayName.IsEmpty()) ? Row.DisplayName : FText::FromName(ShownStack.Item);
	const bool bHasIcon = bHasRow && !Row.Icon.IsNull();

	if (IconImage)
	{
		if (bHasIcon)
		{
			IconImage->SetBrushFromSoftTexture(Row.Icon, false);
			IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			IconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (NameText)
	{
		// The name stands in for a missing icon, so items stay tellable apart before art exists.
		NameText->SetText(DisplayName);
		NameText->SetVisibility(!bEmpty && !bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CountText)
	{
		CountText->SetText(FText::AsNumber(ShownStack.Count));
		CountText->SetVisibility(ShownStack.Count > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	SetToolTipText(bEmpty ? FText::GetEmpty()
		: FText::Format(NSLOCTEXT("YogItemSlot", "Tooltip", "{0} x{1}"), DisplayName, FText::AsNumber(ShownStack.Count)));

	ApplyBackground();
	OnStackShown(ShownStack);
}

void UYogItemSlotWidget::ApplyBackground()
{
	if (!SlotBorder)
	{
		return;
	}
	FLinearColor Color = ShownStack.IsEmpty() ? EmptyColor : FilledColor;
	if (bDropTarget)
	{
		Color = DropTargetColor;
	}
	else if (bHovered)
	{
		Color = HoverColor;
	}
	SlotBorder->SetBrushColor(Color);
}

FReply UYogItemSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (OnActivated.IsBound())
	{
		if (!ShownStack.IsEmpty() && Container.IsValid())
		{
			OnActivated.Execute(Container.Get(), SlotIndex, InMouseEvent.GetEffectingButton(), InMouseEvent.IsShiftDown());
		}
		return FReply::Handled();
	}
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && !ShownStack.IsEmpty() && Container.IsValid())
	{
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	}
	// Swallow clicks on the panel so they never reach gameplay input behind it.
	return FReply::Handled();
}

void UYogItemSlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	if (ShownStack.IsEmpty() || !Container.IsValid())
	{
		return;
	}

	int32 Count = ShownStack.Count;
	if (InMouseEvent.IsShiftDown() && Count > 1)
	{
		Count /= 2;
	}

	UYogItemSlotWidget* Visual = CreateWidget<UYogItemSlotWidget>(GetOwningPlayer(), GetClass());
	if (Visual)
	{
		Visual->ShowStack({ ShownStack.Item, Count }, SlotSize);
		Visual->SetRenderOpacity(0.85f);
	}

	UYogItemDragOperation* Operation = NewObject<UYogItemDragOperation>(GetTransientPackage());
	Operation->SourceContainer = Container;
	Operation->Player = GetOwningPlayer();
	Operation->SourceSlot = SlotIndex;
	Operation->Count = Count;
	Operation->DefaultDragVisual = Visual;
	Operation->Pivot = EDragPivot::CenterCenter;
	OutOperation = Operation;
}

bool UYogItemSlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	bDropTarget = false;
	ApplyBackground();

	const UYogItemDragOperation* Operation = Cast<UYogItemDragOperation>(InOperation);
	if (!Operation)
	{
		return false;
	}
	UYogItemContainerComponent::TransferSlot(Operation->SourceContainer.Get(), Operation->SourceSlot,
		Container.Get(), SlotIndex, Operation->Count);
	// Handled even when the move was refused, so a drop on a cell never throws the stack on the ground.
	return true;
}

void UYogItemSlotWidget::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (Cast<UYogItemDragOperation>(InOperation))
	{
		bDropTarget = true;
		ApplyBackground();
	}
}

void UYogItemSlotWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	bDropTarget = false;
	ApplyBackground();
}

void UYogItemSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bHovered = true;
	ApplyBackground();
}

void UYogItemSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bHovered = false;
	ApplyBackground();
}
