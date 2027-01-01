#include "DungeonRTS/DungeonUnitDefinition.h"

FDungeonUnitDefData UDungeonUnitDefinition::ToData() const
{
	FDungeonUnitDefData Data;
	Data.ID = UnitID.IsNone() ? GetFName() : UnitID;
	Data.DisplayName = DisplayName.IsEmpty() ? Data.ID.ToString() : DisplayName;
	Data.Species = Species;
	Data.Faction = Faction;
	Data.Role = Role;
	Data.MaxHealth = MaxHealth;
	Data.Damage = Damage;
	Data.Armor = Armor;
	Data.MoveSpeed = MoveSpeed;
	Data.Radius = CollisionRadius;
	Data.AttackRange = AttackRange;
	Data.AttackInterval = AttackInterval;
	Data.SightRange = SightRange;
	Data.SiegeDPS = SiegeDPS;
	Data.ProjectileSpeed = ProjectileSpeed;
	Data.WorkRate = WorkRate;
	Data.RecruitCostGold = RecruitCostGold;
	Data.XPReward = XPReward;
	Data.GoldReward = GoldReward;
	Data.Aggression = Aggression;
	Data.Courage = Courage;
	Data.Greed = Greed;
	Data.Color = Color;
	Data.VisualSize = FVector3f(VisualSize);
	return Data;
}

void UDungeonUnitDefinition::BuildDefaultDefinitions(TArray<FDungeonUnitDefData>& OutDefinitions)
{
	OutDefinitions.Reset();

	{
		FDungeonUnitDefData Worker;
		Worker.ID = TEXT("Worker");
		Worker.DisplayName = TEXT("Goblin Worker");
		Worker.Species = TEXT("Goblin");
		Worker.Faction = EDungeonFaction::Monster;
		Worker.Role = EDungeonUnitRole::Worker;
		Worker.MaxHealth = 45.f;
		Worker.Damage = 4.f;
		Worker.Armor = 0.f;
		Worker.MoveSpeed = 300.f;
		Worker.Radius = 30.f;
		Worker.AttackRange = 20.f;
		Worker.AttackInterval = 1.2f;
		Worker.SightRange = 500.f;
		Worker.WorkRate = 20.f;
		Worker.RecruitCostGold = 30;
		Worker.XPReward = 5;
		Worker.Aggression = 0.1f;
		Worker.Courage = 0.2f;
		Worker.Color = FLinearColor(0.75f, 0.6f, 0.2f);
		Worker.VisualSize = FVector3f(60.f, 60.f, 120.f);
		OutDefinitions.Add(Worker);
	}
	{
		FDungeonUnitDefData Warrior;
		Warrior.ID = TEXT("GoblinWarrior");
		Warrior.DisplayName = TEXT("Goblin Warrior");
		Warrior.Species = TEXT("Goblin");
		Warrior.Faction = EDungeonFaction::Monster;
		Warrior.Role = EDungeonUnitRole::Melee;
		Warrior.MaxHealth = 80.f;
		Warrior.Damage = 12.f;
		Warrior.Armor = 3.f;
		Warrior.MoveSpeed = 320.f;
		Warrior.Radius = 35.f;
		Warrior.AttackRange = 25.f;
		Warrior.AttackInterval = 1.f;
		Warrior.RecruitCostGold = 50;
		Warrior.XPReward = 12;
		Warrior.Aggression = 0.7f;
		Warrior.Courage = 0.6f;
		Warrior.Color = FLinearColor(0.2f, 0.75f, 0.25f);
		Warrior.VisualSize = FVector3f(70.f, 70.f, 140.f);
		OutDefinitions.Add(Warrior);
	}
	{
		FDungeonUnitDefData Archer;
		Archer.ID = TEXT("GoblinArcher");
		Archer.DisplayName = TEXT("Goblin Archer");
		Archer.Species = TEXT("Goblin");
		Archer.Faction = EDungeonFaction::Monster;
		Archer.Role = EDungeonUnitRole::Ranged;
		Archer.MaxHealth = 50.f;
		Archer.Damage = 9.f;
		Archer.Armor = 1.f;
		Archer.MoveSpeed = 310.f;
		Archer.Radius = 32.f;
		Archer.AttackRange = 550.f;
		Archer.AttackInterval = 1.3f;
		Archer.ProjectileSpeed = 1400.f;
		Archer.SightRange = 950.f;
		Archer.RecruitCostGold = 60;
		Archer.XPReward = 12;
		Archer.Aggression = 0.5f;
		Archer.Courage = 0.4f;
		Archer.Color = FLinearColor(0.1f, 0.55f, 0.45f);
		Archer.VisualSize = FVector3f(60.f, 60.f, 130.f);
		OutDefinitions.Add(Archer);
	}
	{
		FDungeonUnitDefData Knight;
		Knight.ID = TEXT("Knight");
		Knight.DisplayName = TEXT("Knight");
		Knight.Species = TEXT("Human");
		Knight.Faction = EDungeonFaction::Adventurer;
		Knight.Role = EDungeonUnitRole::Melee;
		Knight.MaxHealth = 110.f;
		Knight.Damage = 14.f;
		Knight.Armor = 5.f;
		Knight.MoveSpeed = 290.f;
		Knight.Radius = 40.f;
		Knight.AttackRange = 25.f;
		Knight.AttackInterval = 1.1f;
		Knight.SiegeDPS = 8.f;
		Knight.XPReward = 20;
		Knight.GoldReward = 14;
		Knight.Aggression = 0.6f;
		Knight.Courage = 0.7f;
		Knight.Greed = 0.3f;
		Knight.Color = FLinearColor(0.75f, 0.75f, 0.85f);
		Knight.VisualSize = FVector3f(80.f, 80.f, 180.f);
		OutDefinitions.Add(Knight);
	}
	{
		FDungeonUnitDefData Archer;
		Archer.ID = TEXT("HumanArcher");
		Archer.DisplayName = TEXT("Human Archer");
		Archer.Species = TEXT("Human");
		Archer.Faction = EDungeonFaction::Adventurer;
		Archer.Role = EDungeonUnitRole::Ranged;
		Archer.MaxHealth = 60.f;
		Archer.Damage = 10.f;
		Archer.Armor = 1.f;
		Archer.MoveSpeed = 300.f;
		Archer.Radius = 35.f;
		Archer.AttackRange = 600.f;
		Archer.AttackInterval = 1.4f;
		Archer.ProjectileSpeed = 1500.f;
		Archer.SightRange = 1000.f;
		Archer.XPReward = 16;
		Archer.GoldReward = 12;
		Archer.Aggression = 0.5f;
		Archer.Courage = 0.4f;
		Archer.Greed = 0.4f;
		Archer.Color = FLinearColor(0.9f, 0.55f, 0.15f);
		Archer.VisualSize = FVector3f(70.f, 70.f, 170.f);
		OutDefinitions.Add(Archer);
	}
	{
		FDungeonUnitDefData Siege;
		Siege.ID = TEXT("Sapper");
		Siege.DisplayName = TEXT("Sapper");
		Siege.Species = TEXT("Human");
		Siege.Faction = EDungeonFaction::Adventurer;
		Siege.Role = EDungeonUnitRole::Siege;
		Siege.MaxHealth = 90.f;
		Siege.Damage = 8.f;
		Siege.Armor = 2.f;
		Siege.MoveSpeed = 260.f;
		Siege.Radius = 40.f;
		Siege.AttackRange = 25.f;
		Siege.AttackInterval = 1.2f;
		Siege.SiegeDPS = 45.f;
		Siege.XPReward = 24;
		Siege.GoldReward = 18;
		Siege.Aggression = 0.3f;
		Siege.Courage = 0.5f;
		Siege.Greed = 0.2f;
		Siege.Color = FLinearColor(0.85f, 0.2f, 0.2f);
		Siege.VisualSize = FVector3f(90.f, 90.f, 160.f);
		OutDefinitions.Add(Siege);
	}
	{
		FDungeonUnitDefData Thief;
		Thief.ID = TEXT("Thief");
		Thief.DisplayName = TEXT("Thief");
		Thief.Species = TEXT("Human");
		Thief.Faction = EDungeonFaction::Adventurer;
		Thief.Role = EDungeonUnitRole::Thief;
		Thief.MaxHealth = 45.f;
		Thief.Damage = 7.f;
		Thief.Armor = 0.f;
		Thief.MoveSpeed = 380.f;
		Thief.Radius = 30.f;
		Thief.AttackRange = 20.f;
		Thief.AttackInterval = 0.8f;
		Thief.XPReward = 16;
		Thief.GoldReward = 10;
		Thief.Aggression = 0.2f;
		Thief.Courage = 0.3f;
		Thief.Greed = 0.95f;
		Thief.Color = FLinearColor(0.55f, 0.2f, 0.75f);
		Thief.VisualSize = FVector3f(60.f, 60.f, 150.f);
		OutDefinitions.Add(Thief);

		FDungeonUnitDefData Looter = Thief;
		Looter.ID = TEXT("Looter");
		Looter.DisplayName = TEXT("Looter");
		Looter.MaxHealth = 100.f;
		Looter.MoveSpeed = 340.f;
		Looter.Damage = 10.f;
		Looter.GoldReward = 25;
		Looter.XPReward = 30;
		Looter.Color = FLinearColor(1.f, 0.7f, 0.1f);
		Looter.VisualSize = FVector3f(70.f, 70.f, 175.f);
		OutDefinitions.Add(Looter);
	}
	{
		FDungeonUnitDefData Hero;
		Hero.ID = TEXT("HeroLooter");
		Hero.DisplayName = TEXT("Hero Looter");
		Hero.Species = TEXT("Human");
		Hero.Faction = EDungeonFaction::Adventurer;
		Hero.Role = EDungeonUnitRole::Hero;
		Hero.MaxHealth = 600.f;
		Hero.Damage = 18.f;
		Hero.Armor = 4.f;
		Hero.MoveSpeed = 300.f;
		Hero.Radius = 42.f;
		Hero.AttackRange = 30.f;
		Hero.AttackInterval = 1.f;
		Hero.SiegeDPS = 45.f;
		Hero.XPReward = 60;
		Hero.GoldReward = 80;
		Hero.Aggression = 0.6f;
		Hero.Courage = 1.f;
		Hero.Greed = 1.f;
		Hero.Color = FLinearColor(1.f, 0.8f, 0.1f);
		Hero.VisualSize = FVector3f(90.f, 90.f, 220.f);
		OutDefinitions.Add(Hero);
	}
}
