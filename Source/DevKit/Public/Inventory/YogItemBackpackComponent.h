#pragma once

#include "CoreMinimal.h"
#include "Inventory/YogItemContainerComponent.h"
#include "YogItemBackpackComponent.generated.h"

/**
 * The player's item backpack for building maps (25 x 10 by default). Lives on the player controller
 * so it survives the pawn dying and respawning. Ground items are collected into it, and it is where
 * items go when taken out of a building's export port.
 *
 * Unrelated to the combat rune grid (UBackpackGridComponent).
 */
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogItemBackpackComponent : public UYogItemContainerComponent
{
	GENERATED_BODY()

public:
	UYogItemBackpackComponent();

	/** First local player's backpack, wherever the component sits (controller, pawn or player state). */
	UFUNCTION(BlueprintPure, Category = "Backpack", meta = (WorldContext = "WorldContextObject"))
	static UYogItemBackpackComponent* GetPlayerBackpack(const UObject* WorldContextObject);

	/** Fill with Project Settings > Yog > Economy > StartingStock on BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Backpack")
	bool bSeedStartingStock = true;

protected:
	virtual void BeginPlay() override;
};
