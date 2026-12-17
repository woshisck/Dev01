#include "UI/YogItemBackpackWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Styling/CoreStyle.h"
#include "System/YogRunEconomySubsystem.h"

void UYogItemBackpackWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Only the code-built layout has the "Column" box; a WBP root provides its own GoldText or none.
	if (GoldText || !WidgetTree)
	{
		return;
	}
	UVerticalBox* Column = WidgetTree->FindWidget<UVerticalBox>(TEXT("Column"));
	if (!Column)
	{
		return;
	}

	GoldText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("GoldText"));
	GoldText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 14));
	GoldText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.82f, 0.25f)));
	if (UVerticalBoxSlot* GoldSlot = Column->AddChildToVerticalBox(GoldText))
	{
		GoldSlot->SetPadding(FMargin(2.f, 10.f, 2.f, 0.f));
	}
}

void UYogItemBackpackWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindGold();
}

void UYogItemBackpackWidget::NativeDestruct()
{
	UnbindGold();
	Super::NativeDestruct();
}

void UYogItemBackpackWidget::BindGold()
{
	UnbindGold();

	const UGameInstance* GameInstance = GetGameInstance();
	UYogRunEconomySubsystem* Economy = GameInstance ? GameInstance->GetSubsystem<UYogRunEconomySubsystem>() : nullptr;
	if (!Economy)
	{
		RefreshGold(0);
		return;
	}

	BoundEconomy = Economy;
	Economy->OnGoldChanged.AddUniqueDynamic(this, &UYogItemBackpackWidget::HandleGoldChanged);
	RefreshGold(Economy->GetGold());
}

void UYogItemBackpackWidget::UnbindGold()
{
	if (UYogRunEconomySubsystem* Economy = BoundEconomy.Get())
	{
		Economy->OnGoldChanged.RemoveDynamic(this, &UYogItemBackpackWidget::HandleGoldChanged);
	}
	BoundEconomy.Reset();
}

void UYogItemBackpackWidget::RefreshGold(int32 Gold)
{
	if (GoldText)
	{
		GoldText->SetText(FText::Format(NSLOCTEXT("YogItemBackpack", "Gold", "Gold  {0}"), FText::AsNumber(Gold)));
	}
}

void UYogItemBackpackWidget::HandleGoldChanged(int32 NewGold)
{
	RefreshGold(NewGold);
}

UYogItemContainerComponent* UYogItemBackpackWidget::FindDefaultContainer() const
{
	const APlayerController* PC = GetOwningPlayer();
	UYogItemBackpackComponent* Found = PC ? UYogItemBackpackComponent::FindOnPlayer(PC, PC->GetPawn()) : nullptr;
	return Found ? Found : UYogItemBackpackComponent::GetPlayerBackpack(this);
}
