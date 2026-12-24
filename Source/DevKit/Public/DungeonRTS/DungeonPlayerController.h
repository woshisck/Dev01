#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DungeonRTS/DungeonSimulation.h"
#include "DungeonRTS/DungeonTypes.h"
#include "DungeonPlayerController.generated.h"

class UDungeonSimulationSubsystem;
class UDungeonGridSubsystem;
class UDungeonPresentationSubsystem;
class ADungeonCameraPawn;

enum class EDungeonInteractMode : uint8
{
	Select,
	Dig,
	BuildWall,
	BuildReinforcedWall,
	BuildTrap,
	RemoveStructure,
	CancelDesignation,
	AttackMoveArmed,
	PatrolArmed
};

/**
 * RTS input. Polls raw keys instead of using Input Mapping Contexts so the mode works on any map with no
 * input assets. Every gameplay action becomes an FDungeonCommand; nothing here changes simulation state.
 *
 * Camera: arrow keys or screen edges to pan, mouse wheel to zoom.
 * Select: left click or drag a box (Shift adds). Ctrl+0-9 saves a control group, 0-9 recalls it.
 * Orders: right click moves or attacks (Shift queues). A attack-move, P patrol, H hold, S stop, X retreat.
 * Build: D dig, W wall, E reinforced wall, T trap, R remove, C cancel designations, drag for an area. Esc or right click leaves.
 * Recruit: F1 warrior, F2 archer, F3 worker. Time: Space pause, Tab speed. F10 debug overlay. Enter restarts after the game ends.
 * Battle test: F jumps to the next hero, Home to the lair, F5 spawns a hero knight at the cursor (Shift: archer), F6 starts the next wave now.
 */
UCLASS()
class DEVKIT_API ADungeonPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADungeonPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	const TArray<FUnitHandle>& GetSelection() const { return Selection; }
	EDungeonInteractMode GetMode() const { return Mode; }
	FString GetModeLabel() const;
	bool IsDebugOverlayEnabled() const { return bDebugOverlay; }

	/** Screen-space rectangle of an in-progress box selection. */
	bool GetBoxSelectRect(FVector2D& OutMin, FVector2D& OutMax) const;

	bool HasHoverCell() const { return bHoverValid; }
	FIntPoint GetHoverCell() const { return HoverCell; }

private:
	UDungeonSimulationSubsystem* GetSimSubsystem() const;
	UDungeonGridSubsystem* GetGridSubsystem() const;
	UDungeonPresentationSubsystem* GetPresentation() const;

	void UpdateCamera(float DeltaTime);
	void UpdateHover();
	void HandleKeys();
	void HandleMouse();
	void DrawWorldFeedback() const;

	void SetMode(EDungeonInteractMode NewMode);
	void PruneSelection();
	void SelectInBox(const FVector2D& MinCorner, const FVector2D& MaxCorner, bool bAdditive);
	bool PickUnitAtCursor(EDungeonFaction Faction, float PixelRadius, FUnitHandle& OutUnit) const;
	bool UnitToScreen(const FUnitHandle& Handle, FVector2D& OutScreen) const;

	void IssueUnitCommand(EDungeonCommandType Type, bool bQueue);

	/** Moves the camera to the next living hero, cycling through them on repeated presses. */
	void FocusCameraOnNextHero();
	void FocusCameraOnLair();

	TArray<FUnitHandle> Selection;
	int32 LastFocusedHeroSlot = INDEX_NONE;
	TArray<FUnitHandle> ControlGroups[10];

	EDungeonInteractMode Mode = EDungeonInteractMode::Select;

	FIntPoint HoverCell = FIntPoint::ZeroValue;
	bool bHoverValid = false;

	bool bBoxSelecting = false;
	FVector2D BoxStart = FVector2D::ZeroVector;
	FVector2D BoxCurrent = FVector2D::ZeroVector;

	bool bRectDragging = false;
	FIntPoint RectStart = FIntPoint::ZeroValue;

	bool bDebugOverlay = false;
	float PreviousTimeScale = 1.f;
};
