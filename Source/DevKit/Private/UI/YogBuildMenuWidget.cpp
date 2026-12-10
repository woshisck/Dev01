#include "UI/YogBuildMenuWidget.h"

#include "Building/YogBuildingDataAsset.h"
#include "Character/YogBuildPlayerController.h"

TArray<UYogBuildingDataAsset*> UYogBuildMenuWidget::GetBuildCatalog() const
{
	const AYogBuildPlayerController* PC = GetOwningPlayer<AYogBuildPlayerController>();
	return PC ? PC->GetBuildCatalog() : TArray<UYogBuildingDataAsset*>();
}

void UYogBuildMenuWidget::SelectBuilding(UYogBuildingDataAsset* Building)
{
	if (AYogBuildPlayerController* PC = GetOwningPlayer<AYogBuildPlayerController>())
	{
		PC->SelectBuildingFromMenu(Building);
	}
}

void UYogBuildMenuWidget::CloseMenu()
{
	if (AYogBuildPlayerController* PC = GetOwningPlayer<AYogBuildPlayerController>())
	{
		PC->CloseBuildMenu();
	}
}

void UYogBuildMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	OnCatalogRefreshed(GetBuildCatalog());
}
