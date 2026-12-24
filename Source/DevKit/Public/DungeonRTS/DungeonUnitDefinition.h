#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DungeonRTS/DungeonTypes.h"
#include "DungeonRTS/DungeonUnits.h"
#include "DungeonUnitDefinition.generated.h"

/**
 * Designer-authored unit definition, shared by every unit of that type (DA_Unit_GoblinWarrior).
 * The simulation only sees the plain FDungeonUnitDefData copy produced by ToData.
 * When no definitions are registered in Project Settings > Dungeon RTS, built-in defaults are used.
 */
UCLASS(BlueprintType)
class DEVKIT_API UDungeonUnitDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Identity")
	FName UnitID;

	UPROPERTY(EditAnywhere, Category = "Identity")
	FString DisplayName;

	UPROPERTY(EditAnywhere, Category = "Identity")
	FString Species = TEXT("Goblin");

	UPROPERTY(EditAnywhere, Category = "Identity")
	EDungeonFaction Faction = EDungeonFaction::Monster;

	UPROPERTY(EditAnywhere, Category = "Identity")
	EDungeonUnitRole Role = EDungeonUnitRole::Melee;

	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "1"))
	float MaxHealth = 80.f;

	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float Damage = 12.f;

	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float Armor = 3.f;

	/** Gap between collision circle edges at which an attack lands (cm). */
	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0", Units = "cm"))
	float AttackRange = 30.f;

	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 1.f;

	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0", Units = "cm"))
	float SightRange = 900.f;

	/** Damage per second against walls. Zero means the unit cannot breach walls. */
	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0"))
	float SiegeDPS = 0.f;

	/** Zero for melee units. */
	UPROPERTY(EditAnywhere, Category = "Combat", meta = (ClampMin = "0", Units = "cm/s"))
	float ProjectileSpeed = 0.f;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "1", Units = "cm/s"))
	float MoveSpeed = 320.f;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "10", Units = "cm"))
	float CollisionRadius = 35.f;

	/** Mining and building work units per second. Zero means the unit never takes tasks. */
	UPROPERTY(EditAnywhere, Category = "Work", meta = (ClampMin = "0"))
	float WorkRate = 0.f;

	UPROPERTY(EditAnywhere, Category = "Economy", meta = (ClampMin = "0"))
	int32 RecruitCostGold = 0;

	/** Experience granted to the killer. */
	UPROPERTY(EditAnywhere, Category = "Economy", meta = (ClampMin = "0"))
	int32 XPReward = 10;

	/** Gold dropped on death. */
	UPROPERTY(EditAnywhere, Category = "Economy", meta = (ClampMin = "0"))
	int32 GoldReward = 0;

	UPROPERTY(EditAnywhere, Category = "Personality", meta = (ClampMin = "0", ClampMax = "1"))
	float Aggression = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Personality", meta = (ClampMin = "0", ClampMax = "1"))
	float Courage = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Personality", meta = (ClampMin = "0", ClampMax = "1"))
	float Greed = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Visual")
	FLinearColor Color = FLinearColor::White;

	/** Cylinder diameter X/Y and height Z (cm) used by the placeholder renderer. */
	UPROPERTY(EditAnywhere, Category = "Visual")
	FVector VisualSize = FVector(70.0, 70.0, 150.0);

	FDungeonUnitDefData ToData() const;

	/** The six units the first playable needs. Used when no data assets are configured. */
	static void BuildDefaultDefinitions(TArray<FDungeonUnitDefData>& OutDefinitions);
};
