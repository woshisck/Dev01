#pragma once

#include "CoreMinimal.h"
#include "UI/YogItemContainerWidget.h"
#include "YogItemBackpackWidget.generated.h"

class UTextBlock;
class UYogRunEconomySubsystem;

/**
 * The full-screen backpack panel. Shows the owning player's UYogItemBackpackComponent by default,
 * with the current Gold balance underneath the grid.
 *
 * The default code-built layout gets a Gold row automatically. A WBP subclass can place its own by
 * adding a TextBlock named GoldText.
 */
UCLASS()
class DEVKIT_API UYogItemBackpackWidget : public UYogItemContainerWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual UYogItemContainerComponent* FindDefaultContainer() const override;

	UPROPERTY(BlueprintReadOnly, Category = "Backpack", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GoldText;

private:
	void BindGold();
	void UnbindGold();
	void RefreshGold(int32 Gold);

	UFUNCTION()
	void HandleGoldChanged(int32 NewGold);

	TWeakObjectPtr<UYogRunEconomySubsystem> BoundEconomy;
};
