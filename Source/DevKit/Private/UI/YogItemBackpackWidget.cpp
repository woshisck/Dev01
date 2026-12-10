#include "UI/YogItemBackpackWidget.h"

#include "GameFramework/PlayerController.h"
#include "Inventory/YogItemBackpackComponent.h"

UYogItemContainerComponent* UYogItemBackpackWidget::FindDefaultContainer() const
{
	const APlayerController* PC = GetOwningPlayer();
	UYogItemBackpackComponent* Found = PC ? PC->FindComponentByClass<UYogItemBackpackComponent>() : nullptr;
	return Found ? Found : UYogItemBackpackComponent::GetPlayerBackpack(this);
}
