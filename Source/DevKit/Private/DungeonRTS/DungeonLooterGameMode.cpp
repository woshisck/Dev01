#include "DungeonRTS/DungeonLooterGameMode.h"

#include "DungeonRTS/DungeonSimulation.h"
#include "DungeonRTS/DungeonSimulationSubsystem.h"

void ADungeonLooterGameMode::ConfigureSimulation(FDungeonSimulation& Sim) const
{
	Sim.bLooterRaid = true;
	Sim.AddResources(0, Sim.Settings.LooterBonusGold);
}
