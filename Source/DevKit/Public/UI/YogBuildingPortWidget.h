#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Building/YogBuildingBase.h"
#include "YogBuildingPortWidget.generated.h"

class UYogItemContainerComponent;
class UYogItemContainerWidget;

/**
 * Shown while the player stands in a building's import or export port: the port's grid on the left,
 * the player's backpack on the right. Stacks drag between the two; the port's own rules decide what
 * may go in (an import port only takes its recipes' inputs, an export port takes nothing).
 *
 * Gameplay input stays on so the player can walk out of the port, which is what closes the screen.
 */
UCLASS()
class DEVKIT_API UYogBuildingPortWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Port")
	TSubclassOf<UYogItemContainerWidget> PanelClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Port", meta = (ClampMin = "16.0"))
	float SlotSize = 40.f;

	UFUNCTION(BlueprintCallable, Category = "Port")
	void ShowPort(AYogBuildingBase* InBuilding, EYogBuildingPort InPort, UYogItemContainerComponent* PlayerBackpack);

	UFUNCTION(BlueprintPure, Category = "Port")
	AYogBuildingBase* GetBuilding() const { return Building.Get(); }

	UFUNCTION(BlueprintPure, Category = "Port")
	EYogBuildingPort GetPort() const { return Port; }

	/** For a WBP subclass to react (header art, recipe preview). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Port")
	void OnPortShown(AYogBuildingBase* InBuilding, EYogBuildingPort InPort);

protected:
	virtual void NativeOnInitialized() override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, Category = "Port", meta = (BindWidgetOptional))
	TObjectPtr<UYogItemContainerWidget> PortPanel;

	UPROPERTY(BlueprintReadOnly, Category = "Port", meta = (BindWidgetOptional))
	TObjectPtr<UYogItemContainerWidget> BackpackPanel;

private:
	void BuildDefaultLayout();

	TWeakObjectPtr<AYogBuildingBase> Building;
	EYogBuildingPort Port = EYogBuildingPort::Import;
};
