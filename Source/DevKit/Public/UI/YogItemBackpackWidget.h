#pragma once

#include "CoreMinimal.h"
#include "UI/YogItemContainerWidget.h"
#include "YogItemBackpackWidget.generated.h"

/** The full-screen backpack panel. Shows the owning player's UYogItemBackpackComponent by default. */
UCLASS()
class DEVKIT_API UYogItemBackpackWidget : public UYogItemContainerWidget
{
	GENERATED_BODY()

protected:
	virtual UYogItemContainerComponent* FindDefaultContainer() const override;
};
