#pragma once

#include "CoreMinimal.h"

class FDungeonSimulation;

/**
 * Builds the first-playable dungeon: rock with an entrance hall, a defence hall, a relic room, a treasure
 * room and a side loop that gives adventurers a way around anything the player builds in the main corridor.
 * Coordinates are laid out for a grid of at least MinWidth x MinHeight.
 */
struct DEVKIT_API FDungeonGenerator
{
	static constexpr int32 MinWidth = 100;
	static constexpr int32 MinHeight = 96;

	/** Fills the simulation's grid, places relic and treasure, fills Layout and spawns the starting monsters. */
	static void GenerateStarterDungeon(FDungeonSimulation& Sim);
};
