#pragma once

#include "CoreMinimal.h"

class FDungeonSimulation;

/**
 * Builds the first-playable dungeon: nine rooms in a 3 x 3 block surrounded by rock, with the entrance at the
 * bottom, the relic at the top, a treasure room beside it and a side loop that gives adventurers a way around
 * anything the player builds between the hall and the relic.
 * Coordinates are laid out for a grid of at least MinWidth x MinHeight.
 */
struct DEVKIT_API FDungeonGenerator
{
	static constexpr int32 MinWidth = 100;
	static constexpr int32 MinHeight = 96;

	/** Fills the simulation's grid, places relic and treasure, fills Layout and spawns the starting monsters. */
	static void GenerateStarterDungeon(FDungeonSimulation& Sim, TConstArrayView<FBox> CastleFloors = {});
};
