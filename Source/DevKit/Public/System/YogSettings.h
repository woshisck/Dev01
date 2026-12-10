#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "YogSettings.generated.h"

class UGlobalHitShakeData;
class UDataTable;
class UEnemyHitImpactData;
class UWhiffVFXData;
class ARewardPickup;
class UStaticMesh;
class URewardLootTableDataAsset;
class UDevourOfferDataAsset;
class UYogConversationWidget;
class UYogDemandBoardWidget;

/**
 * Project Settings → Game → Yog
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Yog"))
class DEVKIT_API UYogSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UYogSettings* Get() { return GetDefault<UYogSettings>(); }

	// Global camera-shake config for the player-hits-enemy impact cue. Bigger damage = bigger shake.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TSoftObjectPtr<UGlobalHitShakeData> HitShakeConfig;

	// DataTable of FCameraShakeLevelRow: integer level -> camera shake (heavy attack = 1, crit = 2, ...).
	// Played through AYogPlayerCameraManager::PlayShakeLevel.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TSoftObjectPtr<UDataTable> CameraShakeLevelTable;

	// DataTable of FBubbleMessageRow: authored speech-bubble lines, looked up by row name through
	// UYogBubbleSubsystem::RequestBubbleByName.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSoftObjectPtr<UDataTable> BubbleMessageTable;

	// Victim-side hit sound/VFX, keyed by the victim's material and state tags.
	// Resolved by UHitImpactVisualComponent on every landed hit.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat")
	TSoftObjectPtr<UEnemyHitImpactData> EnemyHitImpactData;

	// Attacker-side swing VFX/SFX, keyed by montage slot plus the attacker's weapon type and buff tags.
	// Resolved by UMontageVFXBindingComponent when a slot activates, so it fires on hit and on miss alike.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat")
	TSoftObjectPtr<UWhiffVFXData> WhiffVFXData;

	// Pickup class spawned by kill drops and by story / level-flow nodes that do not name one.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward")
	TSoftClassPtr<ARewardPickup> DefaultRewardPickupClass;

	// Devour result used by any corpse whose EnemyData has no DevourOffer of its own.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Corpse")
	TSoftObjectPtr<UDevourOfferDataAsset> DefaultDevourOffer;

	// Rune pool and card count used by any reward pickup that has no LootTable of its own.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Reward")
	TSoftObjectPtr<URewardLootTableDataAsset> DefaultRewardLootTable;

	// DataTable of FYogItemRow. Row names are the item ids recipes and the item backpack refer to.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogItemRow"))
	TSoftObjectPtr<UDataTable> ItemTable;

	// DataTable of FYogRecipeRow, loaded by UYogRecipeSubsystem.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogRecipeRow"))
	TSoftObjectPtr<UDataTable> RecipeTable;

	// Items the player's item backpack starts with, in recipe item-list format: "Wood:20; Stone:10".
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy")
	FString StartingStock;

	// Ground mesh for items whose row has no PickupMesh. Empty = a small engine cube.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy|Ground Items")
	TSoftObjectPtr<UStaticMesh> DefaultPickupMesh;

	// A player pawn this close (horizontally) to a ground item collects it.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy|Ground Items", meta = (ClampMin = "10.0", Units = "cm"))
	float GroundItemPickupRadius = 100.f;

	// Seconds a freshly dropped item waits before it can be collected.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Economy|Ground Items", meta = (ClampMin = "0.0", Units = "s"))
	float GroundItemPickupDelay = 0.4f;

	// Real seconds in one game day at time scale 1.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "10.0", Units = "s"))
	float DayLengthSeconds = 300.f;

	// Hour of day 1 the clock starts at.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "0", ClampMax = "23"))
	int32 StartHour = 6;

	// Highest fast-forward multiplier the player may pick (1x .. MaxTimeScale x).
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Time", meta = (ClampMin = "1", ClampMax = "20"))
	int32 MaxTimeScale = 5;

	// DataTable of FYogFactionRow, loaded by UYogReputationSubsystem.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling", meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogFactionRow"))
	TSoftObjectPtr<UDataTable> FactionTable;

	// DataTable of FYogNpcRow, loaded by UYogReputationSubsystem.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling", meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogNpcRow"))
	TSoftObjectPtr<UDataTable> NpcTable;

	// DataTable of FYogDemandRow, loaded by UYogDemandSubsystem.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling", meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogDemandRow"))
	TSoftObjectPtr<UDataTable> DemandTable;

	// DataTable of FYogDialogueRow, loaded by UYogConversationSubsystem.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling", meta = (RequiredAssetDataTags = "RowStructure=/Script/DevKit.YogDialogueRow"))
	TSoftObjectPtr<UDataTable> DialogueTable;

	// Most demands the player may have accepted at once.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling", meta = (ClampMin = "1"))
	int32 MaxActiveDemands = 5;

	// Conversation lines are speech bubbles; this widget only draws the answer list. Empty = built-in layout.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling|UI")
	TSoftClassPtr<UYogConversationWidget> ConversationWidgetClass;

	// Empty = built-in layout.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Smuggling|UI")
	TSoftClassPtr<UYogDemandBoardWidget> DemandBoardWidgetClass;
};
