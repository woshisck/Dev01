#include "DungeonRTS/DungeonSimulation.h"

#include "ProfilingDebugging/CpuProfilerTrace.h"

static float DungeonDistanceToSegment(const FVector2f& Point, const FVector2f& A, const FVector2f& B)
{
	const FVector2f AB = B - A;
	const float LengthSquared = AB.SizeSquared();
	const float T = LengthSquared > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2f::DotProduct(Point - A, AB) / LengthSquared, 0.f, 1.f) : 0.f;
	return FVector2f::Distance(Point, A + AB * T);
}

float FDungeonSimulation::GapBetween(int32 SlotA, int32 SlotB) const
{
	const FUnitMovementData& A = Units.Movement[SlotA];
	const FUnitMovementData& B = Units.Movement[SlotB];
	return FVector2f::Distance(A.Position, B.Position) - A.Radius - B.Radius;
}

FUnitHandle FDungeonSimulation::FindNearestEnemy(int32 Slot, float Range, bool bRequireLineOfSight) const
{
	const FUnitMovementData& Move = Units.Movement[Slot];
	const EDungeonFaction EnemyFaction = Units.Brain[Slot].Faction == EDungeonFaction::Monster ? EDungeonFaction::Adventurer : EDungeonFaction::Monster;

	int32 BestSlot = INDEX_NONE;
	float BestDistanceSquared = Range * Range;
	Spatial.ForEachNear(Move.Position, Range, [&](int32 Other)
	{
		if (!Units.IsSlotActive(Other))
		{
			return;
		}

		const FUnitBrainData& OtherBrain = Units.Brain[Other];
		if (OtherBrain.Faction != EnemyFaction || OtherBrain.bDying)
		{
			return;
		}

		const float DistanceSquared = FVector2f::DistSquared(Move.Position, Units.Movement[Other].Position);
		if (DistanceSquared >= BestDistanceSquared)
		{
			return;
		}
		if (bRequireLineOfSight && !Grid.HasLineOfSight(Move.Position, Units.Movement[Other].Position, Move.CurrentCell, Units.Movement[Other].CurrentCell))
		{
			return;
		}

		BestDistanceSquared = DistanceSquared;
		BestSlot = Other;
	});

	return BestSlot == INDEX_NONE ? FUnitHandle() : Units.MakeHandle(BestSlot);
}

void FDungeonSimulation::ApplyDamage(int32 Slot, float Amount, const FUnitHandle& Source)
{
	if (!Units.IsSlotActive(Slot))
	{
		return;
	}

	FUnitBrainData& Brain = Units.Brain[Slot];
	if (Brain.bDying)
	{
		return;
	}

	FUnitCombatData& Combat = Units.Combat[Slot];
	// A raised shield stops most of what arrives from within 60 degrees of where the unit faces.
	if (Brain.ShieldTime > 0.f && Units.IsValid(Source))
	{
		const float Yaw = FMath::DegreesToRadians(Units.Movement[Slot].FacingYaw);
		const FVector2f ToSource = (Units.Movement[Source.Index].Position - Units.Movement[Slot].Position).GetSafeNormal();
		if (FVector2f::DotProduct(ToSource, FVector2f(FMath::Cos(Yaw), FMath::Sin(Yaw))) >= 0.5f)
		{
			Amount *= 0.2f;
		}
	}

	const float Applied = FMath::Max(1.f, Amount * 10.f / (10.f + FMath::Max(0.f, Combat.Armor + GetRoomBonus(Slot).Armor)));
	Combat.CurrentHealth -= Applied;

	PublishEvent(EDungeonEventType::UnitDamaged, Units.MakeHandle(Slot), Source, FIntPoint::ZeroValue, Applied, 0);

	if (Combat.CurrentHealth <= 0.f)
	{
		Brain.bDying = true;
		FPendingDeath Death;
		Death.Victim = Units.MakeHandle(Slot);
		Death.Killer = Source;
		PendingDeaths.Add(Death);
	}
}

float FDungeonSimulation::AttackRangeAgainst(int32 Slot, int32 TargetSlot) const
{
	const FUnitCombatData& Combat = Units.Combat[Slot];
	if (Combat.ProjectileSpeed <= 0.f)
	{
		return Combat.AttackRange;
	}
	const float Above = Grid.NodeHeight(Units.Movement[Slot].CurrentCell)
		- Grid.NodeHeight(Units.Movement[TargetSlot].CurrentCell);
	return Combat.AttackRange + FMath::Max(0.f, Above) / StairRise * HighGroundRange;
}

void FDungeonSimulation::FireProjectile(int32 Slot, int32 TargetSlot)
{
	const FUnitMovementData& Move = Units.Movement[Slot];
	const FUnitMovementData& TargetMove = Units.Movement[TargetSlot];
	const FUnitCombatData& Combat = Units.Combat[Slot];

	const float Speed = FMath::Max(100.f, Combat.ProjectileSpeed);
	const float FlightTime = FVector2f::Distance(Move.Position, TargetMove.Position) / Speed;
	const FVector2f Aim = TargetMove.Position + TargetMove.Velocity * FlightTime;
	const FVector2f Direction = (Aim - Move.Position).GetSafeNormal();

	FDungeonProjectile* Projectile = &Projectiles.AddDefaulted_GetRef();

	Projectile->Position = Move.Position + Direction * Move.Radius;
	Projectile->FloorNode = Move.CurrentCell;
	Projectile->PrevPosition = Projectile->Position;
	Projectile->Velocity = Direction * Speed;
	Projectile->Damage = Combat.AttackDamage + GetRoomBonus(Slot).Damage;
	Projectile->RemainingLife = 3.f;
	Projectile->Faction = Units.Brain[Slot].Faction;
	Projectile->Owner = Units.MakeHandle(Slot);
}

void FDungeonSimulation::ResolveCombat()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(DungeonSimulation_Combat);

	for (int32 Slot = 0; Slot < Units.GetCapacity(); ++Slot)
	{
		if (!Units.IsSlotActive(Slot))
		{
			continue;
		}

		FUnitBrainData& Brain = Units.Brain[Slot];
		FUnitCombatData& Combat = Units.Combat[Slot];
		Combat.AttackCooldown = FMath::Max(0.f, Combat.AttackCooldown - StepSeconds);
		if (Brain.bDying)
		{
			continue;
		}

		const FDungeonRoomBonus Bonus = GetRoomBonus(Slot);
		if (Bonus.HealPerSecond > 0.f)
		{
			Combat.CurrentHealth = FMath::Min(Combat.MaxHealth, Combat.CurrentHealth + Bonus.HealPerSecond * StepSeconds);
		}

		// Healing and charging occupy the hero's hands.
		if (Brain.HealTime > 0.f || Brain.ChargeTime > 0.f)
		{
			continue;
		}

		if (Brain.Action == EUnitAction::Attacking)
		{
			if (Units.IsValid(Brain.CombatTarget))
			{
				const int32 TargetSlot = Brain.CombatTarget.Index;
				if (Units.Brain[TargetSlot].bDying)
				{
					Brain.CombatTarget = FUnitHandle();
					Brain.Action = EUnitAction::Idle;
					continue;
				}

				const FUnitMovementData& Move = Units.Movement[Slot];
				const bool bRanged = Combat.ProjectileSpeed > 0.f;
				if (GapBetween(Slot, TargetSlot) <= AttackRangeAgainst(Slot, TargetSlot) && Combat.AttackCooldown <= 0.f
					&& Grid.HasLineOfSight(Move.Position, Units.Movement[TargetSlot].Position, Move.CurrentCell, Units.Movement[TargetSlot].CurrentCell))
				{
					Combat.AttackCooldown = Combat.AttackInterval / Bonus.AttackSpeedScale;
					if (bRanged)
					{
						FireProjectile(Slot, TargetSlot);
					}
					else
					{
						ApplyDamage(TargetSlot, Combat.AttackDamage + Bonus.Damage, Units.MakeHandle(Slot));
					}
				}
			}
			else if (Brain.TargetStructure != INDEX_NONE)
			{
				const FDungeonStructure* Structure = Structures.Find(Brain.TargetStructure);
				if (!Structure)
				{
					Brain.TargetStructure = INDEX_NONE;
					Brain.Action = EUnitAction::Idle;
					continue;
				}

				if (Combat.AttackCooldown <= 0.f && GapToCell(Units.Movement[Slot].Position, Units.Movement[Slot].Radius, Structure->Cell) <= Combat.AttackRange + 5.f)
				{
					Combat.AttackCooldown = Combat.AttackInterval / Bonus.AttackSpeedScale;
					// Walls only yield to siege damage; the relic takes ordinary attacks.
					const float Amount = Structure->IsWall() ? Combat.SiegeDPS * Combat.AttackInterval : Combat.AttackDamage + Bonus.Damage;
					DamageStructure(Brain.TargetStructure, Amount, Units.MakeHandle(Slot));
				}
			}
		}
		else if (Brain.Action == EUnitAction::BreakingWall)
		{
			const FDungeonStructure* Structure = Structures.Find(Brain.TargetStructure);
			if (!Structure || !Structure->IsBarrier())
			{
				// The wall is gone or the gate opened: resume the route, which the navigation revision has already invalidated.
				Brain.TargetStructure = INDEX_NONE;
				Brain.Action = EUnitAction::Moving;
				Brain.NavState = EUnitNavState::None;
				continue;
			}

			const float BreachDPS = Structure->IsGate() ? FMath::Max(Combat.SiegeDPS, Settings.GateBashDPS) : Combat.SiegeDPS;
			DamageStructure(Brain.TargetStructure, BreachDPS * StepSeconds, Units.MakeHandle(Slot));
		}
	}
}

void FDungeonSimulation::UpdateProjectiles()
{
	const float HalfCell = Grid.GetCellSize() * 0.5f;
	// Backwards, so swap-removing the current arrow never skips one.
	for (int32 Index = Projectiles.Num() - 1; Index >= 0; --Index)
	{
		FDungeonProjectile& Projectile = Projectiles[Index];
		Projectile.PrevPosition = Projectile.Position;
		Projectile.Position += Projectile.Velocity * StepSeconds;
		Projectile.RemainingLife -= StepSeconds;
		if (Projectile.RemainingLife <= 0.f)
		{
			Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			continue;
		}

		const FVector2f Delta = Projectile.Position - Projectile.PrevPosition;
		const float Length = Delta.Size();
		const int32 Samples = FMath::Max(1, FMath::CeilToInt(Length / HalfCell));
		bool bHitWall = false;
		if (Projectile.FloorNode == INDEX_NONE) Projectile.FloorNode = Grid.TopDeck(Grid.PosToCell(Projectile.PrevPosition));
		for (int32 Sample = 1; Sample <= Samples; ++Sample)
		{
			const FIntPoint Cell = Grid.PosToCell(Projectile.PrevPosition + Delta * (static_cast<float>(Sample) / static_cast<float>(Samples)));
			Projectile.FloorNode = Grid.NextNode(Projectile.FloorNode, Cell);
			if (Projectile.FloorNode == INDEX_NONE || Grid.BlocksMovement(Projectile.FloorNode))
			{
				bHitWall = true;
				break;
			}
		}
		if (bHitWall)
		{
			Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			continue;
		}

		const EDungeonFaction EnemyFaction = Projectile.Faction == EDungeonFaction::Monster ? EDungeonFaction::Adventurer : EDungeonFaction::Monster;
		int32 HitSlot = INDEX_NONE;
		const FVector2f Midpoint = (Projectile.Position + Projectile.PrevPosition) * 0.5f;
		Spatial.ForEachNear(Midpoint, Length * 0.5f + 120.f, [&](int32 Other)
		{
			if (HitSlot != INDEX_NONE || !Units.IsSlotActive(Other)
				|| FMath::Abs(Grid.NodeHeight(Projectile.FloorNode) - Grid.NodeHeight(Units.Movement[Other].CurrentCell)) >= DeckClearance)
			{
				return;
			}

			const FUnitBrainData& OtherBrain = Units.Brain[Other];
			if (OtherBrain.Faction != EnemyFaction || OtherBrain.bDying)
			{
				return;
			}

			const FUnitMovementData& OtherMove = Units.Movement[Other];
			if (DungeonDistanceToSegment(OtherMove.Position, Projectile.PrevPosition, Projectile.Position) <= OtherMove.Radius + 10.f)
			{
				HitSlot = Other;
			}
		});

		if (HitSlot != INDEX_NONE)
		{
			ApplyDamage(HitSlot, Projectile.Damage, Projectile.Owner);
			Projectiles.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
}

void FDungeonSimulation::UpdateTraps()
{
	const float HalfCell = Grid.GetCellSize() * 0.5f;
	for (FDungeonStructure& Structure : Structures.Structures)
	{
		if (!Structure.bActive || Structure.Type != EDungeonStructureType::Trap)
		{
			continue;
		}

		Structure.Cooldown = FMath::Max(0.f, Structure.Cooldown - StepSeconds);
		if (Structure.Cooldown > 0.f)
		{
			continue;
		}

		const FVector2f Center = Grid.CellCenter(Structure.Cell);
		bool bTriggered = false;
		Spatial.ForEachNear(Center, HalfCell * 1.5f, [&](int32 Other)
		{
			if (bTriggered || !Units.IsSlotActive(Other))
			{
				return;
			}

			const FUnitBrainData& OtherBrain = Units.Brain[Other];
			if (OtherBrain.Faction != EDungeonFaction::Adventurer || OtherBrain.bDying)
			{
				return;
			}

			const FVector2f& Position = Units.Movement[Other].Position;
			if (FMath::Abs(Position.X - Center.X) <= HalfCell && FMath::Abs(Position.Y - Center.Y) <= HalfCell)
			{
				bTriggered = true;
			}
		});

		if (!bTriggered)
		{
			continue;
		}

		Structure.Cooldown = Settings.TrapCooldown;
		const bool bWasHidden = !Structure.bRevealed;
		Structure.bRevealed = true;

		TArray<int32> Victims;
		Spatial.ForEachNear(Center, Settings.TrapRadius, [&](int32 Other)
		{
			if (!Units.IsSlotActive(Other))
			{
				return;
			}
			const FUnitBrainData& OtherBrain = Units.Brain[Other];
			if (OtherBrain.Faction == EDungeonFaction::Adventurer && !OtherBrain.bDying
				&& FVector2f::Distance(Units.Movement[Other].Position, Center) <= Settings.TrapRadius)
			{
				Victims.Add(Other);
			}
		});
		for (const int32 Victim : Victims)
		{
			ApplyDamage(Victim, Settings.TrapDamage, FUnitHandle());
		}

		PublishEvent(EDungeonEventType::TrapTriggered, FUnitHandle(), FUnitHandle(), Structure.Cell, Settings.TrapDamage, Victims.Num());
		if (bWasHidden)
		{
			// Adventurers now know about this trap, so routes through it get more expensive.
			Grid.InvalidateNavigation(Structure.Cell);
		}
	}
}

void FDungeonSimulation::ResolveDeaths()
{
	if (PendingDeaths.Num() == 0)
	{
		return;
	}

	TArray<FPendingDeath> Deaths = MoveTemp(PendingDeaths);
	PendingDeaths.Reset();

	for (const FPendingDeath& Death : Deaths)
	{
		if (!Units.IsValid(Death.Victim))
		{
			continue;
		}

		const int32 Slot = Death.Victim.Index;
		const FUnitBrainData& Brain = Units.Brain[Slot];
		const FDungeonUnitDefData* Def = GetDefinition(Brain.DefIndex);
		const bool bMonster = Brain.Faction == EDungeonFaction::Monster;
		const FIntPoint Cell = Grid.ToPoint(FMath::Max(0, Units.Movement[Slot].CurrentCell));

		if (bMonster)
		{
			if (FMonsterCharacterRecord* Record = Characters.Find(Brain.CharacterIndex))
			{
				Record->bDead = true;
			}
		}
		else
		{
			const int32 Gold = (Def ? Def->GoldReward : 0) + Brain.CarriedGold;
			if (Gold > 0)
			{
				AddResources(0, Gold);
			}

			if (Units.IsValid(Death.Killer) && Units.Brain[Death.Killer.Index].Faction == EDungeonFaction::Monster)
			{
				const int32 KillerSlot = Death.Killer.Index;
				const int32 CharacterIndex = Units.Brain[KillerSlot].CharacterIndex;
				if (FMonsterCharacterRecord* KillerRecord = Characters.Find(CharacterIndex))
				{
					++KillerRecord->KillCount;
					if (Characters.AddExperience(CharacterIndex, Def ? Def->XPReward : 0))
					{
						ApplyLevelStats(KillerSlot);
						PublishEvent(EDungeonEventType::UnitLevelUp, Death.Killer, FUnitHandle(), FIntPoint::ZeroValue, 0.f, KillerRecord->Level);
					}
				}
			}
		}

		PublishEvent(EDungeonEventType::UnitDied, Death.Victim, Death.Killer, Cell, 0.f, Brain.DefIndex);
		ReleaseUnitResources(Slot);
		Units.Release(Death.Victim);
	}
}
