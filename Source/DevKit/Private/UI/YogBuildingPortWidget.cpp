#include "UI/YogBuildingPortWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Inventory/YogItemContainerComponent.h"
#include "UI/YogItemContainerWidget.h"
#include "UI/YogItemSlotWidget.h"

void UYogBuildingPortWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
}

void UYogBuildingPortWidget::BuildDefaultLayout()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	// One backing border under both panels, so a stack released in the gap between them counts as
	// "dropped on the UI" (kept) rather than "dropped on the world" (thrown on the ground).
	UBorder* Backing = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backing"));
	Backing->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.35f));
	Backing->SetPadding(FMargin(8.f));
	Backing->SetVisibility(ESlateVisibility::Visible);
	if (UOverlaySlot* BackingSlot = Root->AddChildToOverlay(Backing))
	{
		BackingSlot->SetHorizontalAlignment(HAlign_Center);
		BackingSlot->SetVerticalAlignment(VAlign_Center);
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	Backing->SetContent(Row);

	UClass* Panel = PanelClass ? PanelClass.Get() : UYogItemContainerWidget::StaticClass();
	PortPanel = CreateWidget<UYogItemContainerWidget>(this, Panel);
	BackpackPanel = CreateWidget<UYogItemContainerWidget>(this, Panel);

	if (PortPanel)
	{
		PortPanel->SlotSize = SlotSize;
		if (UHorizontalBoxSlot* PortSlot = Row->AddChildToHorizontalBox(PortPanel))
		{
			PortSlot->SetVerticalAlignment(VAlign_Top);
			PortSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
	}
	if (BackpackPanel)
	{
		BackpackPanel->SlotSize = SlotSize;
		if (UHorizontalBoxSlot* PackSlot = Row->AddChildToHorizontalBox(BackpackPanel))
		{
			PackSlot->SetVerticalAlignment(VAlign_Top);
		}
	}
}

void UYogBuildingPortWidget::ShowPort(AYogBuildingBase* InBuilding, EYogBuildingPort InPort, UYogItemContainerComponent* PlayerBackpack)
{
	Building = InBuilding;
	Port = InPort;

	UYogItemContainerComponent* PortStorage = InBuilding ? InBuilding->GetPortStorage(InPort) : nullptr;
	if (PortPanel)
	{
		PortPanel->SetContainer(PortStorage);

		const FText PortName = InPort == EYogBuildingPort::Import
			? NSLOCTEXT("YogBuildingPort", "Import", "Import")
			: NSLOCTEXT("YogBuildingPort", "Export", "Export");
		const FText BuildingName = InBuilding ? InBuilding->GetBuildingDisplayName() : FText::GetEmpty();
		PortPanel->SetTitle(FText::Format(NSLOCTEXT("YogBuildingPort", "PortTitle", "{0} - {1}"), BuildingName, PortName));

		PortPanel->SetHint(InPort == EYogBuildingPort::Import
			? NSLOCTEXT("YogBuildingPort", "ImportHint", "Drag materials here from your backpack")
			: NSLOCTEXT("YogBuildingPort", "ExportHint", "Drag products into your backpack"));
	}
	if (BackpackPanel)
	{
		BackpackPanel->SetContainer(PlayerBackpack);
	}

	OnPortShown(InBuilding, InPort);
}

bool UYogBuildingPortWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	return Cast<UYogItemDragOperation>(InOperation) != nullptr;
}

FReply UYogBuildingPortWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}
