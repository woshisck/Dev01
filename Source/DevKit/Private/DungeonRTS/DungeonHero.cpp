#include "DungeonRTS/DungeonSimulation.h"

void FDungeonSimulation::UpdateHeroSkills(int32 Slot)
{
	FUnitBrainData& Brain = Units.Brain[Slot];
	FUnitMovementData& Move = Units.Movement[Slot];
	FUnitCombatData& Combat = Units.Combat[Slot];

	Brain.ChargeCooldown = FMath::Max(0.f, Brain.ChargeCooldown - StepSeconds);
	Brain.ShieldCooldown = FMath::Max(0.f, Brain.ShieldCooldown - StepSeconds);
	Brain.HealCooldown = FMath::Max(0.f, Brain.HealCooldown - StepSeconds);
	Brain.ShieldTime = FMath::Max(0.f, Brain.ShieldTime - StepSeconds);

	const auto Announce = [this, Slot](const TCHAR* Text)
	{
		PublishEvent(EDungeonEventType::HeroSkill, Units.MakeHandle(Slot), FUnitHandle(), FIntPoint::ZeroValue, 0.f, 0, Text);
	};

	// Heal: stands still while channelling, which is the window to burst the hero down.
	if (Brain.HealTime > 0.f)
	{
		Move.DesiredVelocity = FVector2f::ZeroVector;
		Brain.HealTime -= StepSeconds;
		if (Brain.HealTime <= 0.f)
		{
			Combat.CurrentHealth = FMath::Min(Combat.MaxHealth, Combat.CurrentHealth + Combat.MaxHealth * 0.35f);
		}
		return;
	}
	if (Brain.HealCooldown <= 0.f && Combat.CurrentHealth < Combat.MaxHealth * 0.45f)
	{
		Brain.HealTime = 1.5f;
		Brain.HealCooldown = 15.f;
		Brain.ChargeTime = 0.f;
		Move.DesiredVelocity = FVector2f::ZeroVector;
		Announce(TEXT("The hero is drinking a healing potion"));
		return;
	}

	// Shield: raised when an enemy closes in.
	if (Brain.ShieldCooldown <= 0.f && Units.IsValid(FindNearestEnemy(Slot, 300.f, true)))
	{
		Brain.ShieldTime = 3.f;
		Brain.ShieldCooldown = 10.f;
		Announce(TEXT("The hero raises a shield: attack from the sides or behind"));
	}

	// Charge: a fast rush at a target some distance away that lands a double-damage hit.
	const bool bHasTarget = Brain.Action == EUnitAction::Attacking && Units.IsValid(Brain.CombatTarget);
	if (!bHasTarget)
	{
		Brain.ChargeTime = 0.f;
		return;
	}

	const int32 TargetSlot = Brain.CombatTarget.Index;
	const FVector2f TargetPosition = Units.Movement[TargetSlot].Position;
	const float Gap = GapBetween(Slot, TargetSlot);
	if (Brain.ChargeTime <= 0.f && Brain.ChargeCooldown <= 0.f && Gap >= 200.f && Gap <= 700.f
		&& Grid.HasLineOfSight(Move.Position, TargetPosition))
	{
		Brain.ChargeTime = 0.8f;
		Brain.ChargeCooldown = 8.f;
		Announce(TEXT("The hero charges"));
	}

	if (Brain.ChargeTime > 0.f)
	{
		Brain.ChargeTime -= StepSeconds;
		if (Gap <= Combat.AttackRange)
		{
			Brain.ChargeTime = 0.f;
			Move.DesiredVelocity = FVector2f::ZeroVector;
			ApplyDamage(TargetSlot, Combat.AttackDamage * 2.f, Units.MakeHandle(Slot));
			return;
		}
		StopMoving(Slot);
		SteerToward(Slot, TargetPosition, 3.f);
	}
}
