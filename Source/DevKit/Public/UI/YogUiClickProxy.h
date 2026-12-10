#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "YogUiClickProxy.generated.h"

/**
 * Lets a code-built UButton run a lambda. UButton::OnClicked is a dynamic delegate that carries no
 * sender, so each button gets its own proxy; the owning widget keeps them in a UPROPERTY array so
 * they survive until the widget rebuilds its rows.
 */
UCLASS()
class DEVKIT_API UYogUiClickProxy : public UObject
{
	GENERATED_BODY()

public:
	TFunction<void()> Callback;

	UFUNCTION()
	void HandleClicked()
	{
		if (Callback)
		{
			Callback();
		}
	}
};
