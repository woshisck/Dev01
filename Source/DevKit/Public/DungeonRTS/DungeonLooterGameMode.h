#pragma once

#include "CoreMinimal.h"
#include "DungeonRTS/DungeonGameMode.h"
#include "DungeonLooterGameMode.generated.h"

/**
 * Raid variant of the dungeon mode: the player defends the castle basement against a lone hero who
 * comes to carry gold out. Open a map with "?game=/Script/DevKit.DungeonLooterGameMode".
 */
UCLASS()
class DEVKIT_API ADungeonLooterGameMode : public ADungeonGameMode
{
	GENERATED_BODY()

protected:
	virtual void ConfigureSimulation(FDungeonSimulation& Sim) const override;
};
