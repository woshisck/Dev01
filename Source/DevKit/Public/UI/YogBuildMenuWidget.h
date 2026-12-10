#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "YogBuildMenuWidget.generated.h"

class UYogBuildingDataAsset;

/**
 * C++ base for the build menu (WBP_BuildMenu). Layout is Blueprint-only: implement
 * OnCatalogRefreshed to spawn one entry per building, and call SelectBuilding from each
 * entry's click. Opened / closed by AYogBuildPlayerController.
 */
UCLASS(Abstract)
class DEVKIT_API UYogBuildMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Building")
	TArray<UYogBuildingDataAsset*> GetBuildCatalog() const;

	/** Closes the menu and puts Building under the mouse for placement. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	void SelectBuilding(UYogBuildingDataAsset* Building);

	UFUNCTION(BlueprintCallable, Category = "Building")
	void CloseMenu();

protected:
	virtual void NativeConstruct() override;

	/** Fires every time the menu is added to the screen. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Building")
	void OnCatalogRefreshed(const TArray<UYogBuildingDataAsset*>& Catalog);
};
