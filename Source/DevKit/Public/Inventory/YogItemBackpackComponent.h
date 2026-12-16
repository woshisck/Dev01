#pragma once

#include "CoreMinimal.h"
#include "Inventory/YogItemContainerComponent.h"
#include "YogItemBackpackComponent.generated.h"

class AController;
class APawn;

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

	/**
	 * The backpack of one player: the pawn's first backpack that IsPlayerBackpack(), else the
	 * controller's, else the player state's. The pawn goes first so a bag placed on the character
	 * (for example a flagged trade component) wins over the controller's default one.
	 * Pickups, ports, production, trading and the Tab panel all resolve the bag through this.
	 */
	static UYogItemBackpackComponent* FindOnPlayer(const AController* Controller, const APawn* Pawn);

	/** False lets a subclass sit on a player actor without being the bag (see UYogTradeComponent::bIsPlayerBackpack). */
	virtual bool IsPlayerBackpack() const { return true; }

	/** Fill with Project Settings > Yog > Economy > StartingStock on BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Backpack")
	bool bSeedStartingStock = true;

protected:
	virtual void BeginPlay() override;
};
