#include "DungeonRTS/DungeonSettings.h"

UDungeonSettings::UDungeonSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Dungeon RTS");

	const auto AddToonyUnit = [this](const TCHAR* UnitID, const TCHAR* MeshName, const TCHAR* AnimFolder, const TCHAR* AnimPrefix, const TCHAR* TeamColor)
	{
		const auto AssetPath = [](const FString& Folder, const FString& Name)
		{
			return FSoftObjectPath(FString::Printf(TEXT("/Game/Toony_Tiny_RTS_Set/%s/%s.%s"), *Folder, *Name, *Name));
		};
		const auto Anim = [&](const TCHAR* Clip)
		{
			return TSoftObjectPtr<UAnimSequenceBase>(AssetPath(
				FString::Printf(TEXT("Animations/Units/%s"), AnimFolder),
				FString::Printf(TEXT("Anim_%s_%s"), AnimPrefix, Clip)));
		};

		FDungeonSkeletalVisual Visual;
		Visual.Mesh = TSoftObjectPtr<USkeletalMesh>(AssetPath(TEXT("Meshes/Characters_Prebuilt/Units"), MeshName));
		Visual.Material = TSoftObjectPtr<UMaterialInterface>(AssetPath(TEXT("Materials/Units"), FString::Printf(TEXT("MI_Units_%s"), TeamColor)));
		Visual.IdleAnim = Anim(TEXT("01_idle"));
		Visual.MoveAnim = Anim(TEXT("03_run"));
		Visual.AttackAnim = Anim(TEXT("04_attack_A"));
		Visual.HitAnim = Anim(TEXT("05_take_damage"));
		Visual.DeathAnim = Anim(TEXT("06_death_A"));
		Visual.ReferenceHeight = 155.f;
		SkeletalVisuals.Add(FName(UnitID), Visual);
	};

	// Monsters are green, adventurers red.
	AddToonyUnit(TEXT("Worker"), TEXT("SK_Peasant"), TEXT("Infantry"), TEXT("infantry"), TEXT("Green"));
	AddToonyUnit(TEXT("GoblinWarrior"), TEXT("SK_Swordman"), TEXT("Infantry"), TEXT("infantry"), TEXT("Green"));
	AddToonyUnit(TEXT("GoblinArcher"), TEXT("SK_Archer"), TEXT("Archer"), TEXT("archer"), TEXT("Green"));
	AddToonyUnit(TEXT("Knight"), TEXT("SK_Heavy_Infantry"), TEXT("Infantry"), TEXT("infantry"), TEXT("Red"));
	AddToonyUnit(TEXT("HumanArcher"), TEXT("SK_Crossbowman"), TEXT("Crossbow"), TEXT("crossbow"), TEXT("Red"));
	AddToonyUnit(TEXT("Sapper"), TEXT("SK_HeavySwordman"), TEXT("TwoHanded"), TEXT("twohanded"), TEXT("Red"));
	AddToonyUnit(TEXT("Thief"), TEXT("SK_Scout"), TEXT("Infantry"), TEXT("infantry"), TEXT("Red"));
	AddToonyUnit(TEXT("Looter"), TEXT("SK_Scout"), TEXT("Infantry"), TEXT("infantry"), TEXT("Red"));
}
