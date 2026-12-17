#include "UI/YogItemContainerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Inventory/YogItemContainerComponent.h"
#include "Styling/CoreStyle.h"
#include "UI/YogItemSlotWidget.h"

void UYogItemContainerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	DefaultHint = NSLOCTEXT("YogItemContainer", "Hint", "Drag to move  |  Shift + drag to split  |  Drag outside to drop on the ground");
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	SetHint(DefaultHint);
}

void UYogItemContainerWidget::BuildDefaultLayout()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	Panel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.92f));
	Panel->SetPadding(FMargin(14.f));
	Panel->SetVisibility(ESlateVisibility::Visible);
	if (UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Center);
	}

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Panel->SetContent(Column);

	TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	TitleText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 16));
	if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(TitleText))
	{
		TitleSlot->SetPadding(FMargin(2.f, 0.f, 2.f, 4.f));
	}

	HintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HintText"));
	HintText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 9));
	HintText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.75f)));
	HintText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* HintSlot = Column->AddChildToVerticalBox(HintText))
	{
		HintSlot->SetPadding(FMargin(2.f, 0.f, 2.f, 10.f));
	}

	SlotGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("SlotGrid"));
	Column->AddChildToVerticalBox(SlotGrid);
}

void UYogItemContainerWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (!Container.IsValid())
	{
		SetContainer(FindDefaultContainer());
		return;
	}

	// Re-shown: cells may have changed while the widget was off screen and unbound, and a cell that
	// was under the cursor when the panel closed never got its mouse-leave.
	Bind();
	for (UYogItemSlotWidget* SlotWidget : SlotWidgets)
	{
		if (SlotWidget)
		{
			SlotWidget->ResetInteractionState();
			SlotWidget->Refresh();
		}
	}
	RefreshTitle();
}

void UYogItemContainerWidget::NativeDestruct()
{
	Unbind();
	Super::NativeDestruct();
}

void UYogItemContainerWidget::Bind()
{
	UYogItemContainerComponent* Source = Container.Get();
	if (!Source || bBound)
	{
		return;
	}
	Source->OnSlotChanged.AddUniqueDynamic(this, &UYogItemContainerWidget::HandleSlotChanged);
	bBound = true;
}

void UYogItemContainerWidget::Unbind()
{
	if (UYogItemContainerComponent* Source = Container.Get())
	{
		Source->OnSlotChanged.RemoveDynamic(this, &UYogItemContainerWidget::HandleSlotChanged);
	}
	bBound = false;
}

void UYogItemContainerWidget::SetContainer(UYogItemContainerComponent* InContainer)
{
	if (Container.Get() == InContainer && !SlotWidgets.IsEmpty())
	{
		return;
	}
	Unbind();
	Container = InContainer;
	Bind();
	RebuildSlots();
	RefreshTitle();
}

void UYogItemContainerWidget::SetTitle(const FText& InTitle)
{
	TitleOverride = InTitle;
	RefreshTitle();
}

void UYogItemContainerWidget::SetHint(const FText& InHint)
{
	if (!HintText)
	{
		return;
	}
	HintText->SetText(InHint);
	HintText->SetVisibility(InHint.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UYogItemContainerWidget::SetSlotActivatedHandler(const FYogSlotActivatedDelegate& Handler)
{
	SlotActivatedHandler = Handler;
	for (UYogItemSlotWidget* SlotWidget : SlotWidgets)
	{
		if (SlotWidget)
		{
			SlotWidget->OnActivated = SlotActivatedHandler;
		}
	}
}

void UYogItemContainerWidget::RebuildSlots()
{
	SlotWidgets.Reset();
	if (!SlotGrid)
	{
		return;
	}
	SlotGrid->ClearChildren();
	SlotGrid->SetSlotPadding(FMargin(SlotSpacing * 0.5f));

	const UYogItemContainerComponent* Source = Container.Get();
	if (!Source)
	{
		return;
	}

	UClass* CellClass = SlotWidgetClass ? SlotWidgetClass.Get() : UYogItemSlotWidget::StaticClass();
	const int32 Columns = FMath::Max(1, Source->Columns);
	for (int32 Index = 0; Index < Source->GetSlotCount(); ++Index)
	{
		UYogItemSlotWidget* Cell = CreateWidget<UYogItemSlotWidget>(this, CellClass);
		if (!Cell)
		{
			continue;
		}
		Cell->OnActivated = SlotActivatedHandler;
		Cell->InitSlot(Container.Get(), Index, SlotSize);
		SlotGrid->AddChildToUniformGrid(Cell, Index / Columns, Index % Columns);
		SlotWidgets.Add(Cell);
	}
}

void UYogItemContainerWidget::RefreshTitle()
{
	if (!TitleText)
	{
		return;
	}
	const UYogItemContainerComponent* Source = Container.Get();
	const FText Name = !TitleOverride.IsEmpty() ? TitleOverride : (Source ? Source->DisplayName : FText::GetEmpty());
	const int32 Used = Source ? Source->GetUsedSlotCount() : 0;
	const int32 Total = Source ? Source->GetSlotCount() : 0;
	TitleText->SetText(FText::Format(NSLOCTEXT("YogItemContainer", "Title", "{0}  {1} / {2}"),
		Name, FText::AsNumber(Used), FText::AsNumber(Total)));
}

void UYogItemContainerWidget::HandleSlotChanged(int32 SlotIndex)
{
	if (SlotWidgets.IsValidIndex(SlotIndex) && SlotWidgets[SlotIndex])
	{
		SlotWidgets[SlotIndex]->Refresh();
	}
	RefreshTitle();
}

bool UYogItemContainerWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	// Released over the panel but between cells: keep the stack where it was instead of dropping it.
	return Cast<UYogItemDragOperation>(InOperation) != nullptr;
}

FReply UYogItemContainerWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The port screen leaves gameplay input on, so a click on the panel must not also swing a weapon.
	return FReply::Handled();
}
