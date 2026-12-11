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
class UYogFishingHudWidget;
class UNiagaraSystem;
class USoundBase;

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

	// ---- Fishing ----

	// A straight tube along Z. One full copy is stretched over each of the rod's 6 segments, so keep it plain:
	// taper comes from RodBaseRadius / RodTipRadius, not from the mesh. Empty = engine cylinder.
	// Spline-deformed materials need "Used with Spline Meshes" enabled to render in packaged builds.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	TSoftObjectPtr<UStaticMesh> RodSegmentMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));

	// Same idea for the fishing line (10 segments). Empty = engine cylinder.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	TSoftObjectPtr<UStaticMesh> LineSegmentMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));

	// The float on the water. Any mesh roughly 100 uu across (it is scaled to FloatRadius). Empty = engine sphere.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	TSoftObjectPtr<UStaticMesh> FloatMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Sphere.Sphere")));

	// Socket on the player's skeletal mesh the rod grows from. If it does not exist the rod starts at the chest.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	FName RodSocketName = TEXT("hand_r");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod", meta = (ClampMin = "20.0", Units = "cm"))
	float RodLength = 220.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod", meta = (ClampMin = "0.1", Units = "cm"))
	float RodBaseRadius = 2.5f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod", meta = (ClampMin = "0.1", Units = "cm"))
	float RodTipRadius = 0.8f;

	// How steeply the rod points up when relaxed, 0 = along the ground.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod", meta = (ClampMin = "0.0", ClampMax = "85.0", Units = "deg"))
	float RodPitchDegrees = 50.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod", meta = (ClampMin = "0.05", Units = "cm"))
	float LineRadius = 0.4f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod", meta = (ClampMin = "1.0", Units = "cm"))
	float FloatRadius = 7.f;

	// Applied to a material parameter named "Color" (the engine basic-shape material has one).
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	FLinearColor RodColor = FLinearColor(0.25f, 0.14f, 0.07f);

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	FLinearColor LineColor = FLinearColor(0.9f, 0.9f, 0.9f);

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Rod")
	FLinearColor FloatColor = FLinearColor(0.9f, 0.1f, 0.1f);

	// Played where the float lands. Empty = nothing.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<UNiagaraSystem> LandSplashVFX;

	// Played at the float when a fish bites.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<UNiagaraSystem> BiteSplashVFX;

	// Played at the float when the fish is caught.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<UNiagaraSystem> CatchSplashVFX;

	// Added to the caught fish's yaw while it is reeled in, so a mesh whose head is not on +X still faces the player.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects", meta = (Units = "deg"))
	float CaughtFishYawOffset = 0.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<USoundBase> CastSound;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<USoundBase> LandSound;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<USoundBase> BiteSound;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|Effects")
	TSoftObjectPtr<USoundBase> CatchSound;

	// Hint, status text, catch toast and cursor ring. Empty = built-in layout.
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Fishing|UI")
	TSoftClassPtr<UYogFishingHudWidget> FishingHudWidgetClass;
};
