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
	BuildGate,
	BuildChest,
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
 * Select: left click or drag a box (Shift adds). Double click a unit to select all of its type on screen. Ctrl+0-9 saves a control group, 0-9 recalls it.
 * Orders: right click moves or attacks (Shift queues). A attack-move, P patrol, H hold, S stop, X retreat.
 * Build: D dig, W wall, E reinforced wall, T trap, R remove, C cancel designations, drag for an area. Esc or right click leaves.
 * Recruit: F1 warrior, F2 archer, F3 worker. Time: Space pause, Tab speed. F10 debug overlay. Enter restarts after the game ends.
 * Battle test: F jumps to the next hero, Home to the lair, F6 starts the next wave now. Spawning is done with the DungeonSpawn* console commands.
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
	int32 GetRoomKind() const { return RoomKind; }
	bool IsRoomRotated() const { return bRoomRotated; }
	int32 GetRoomTurn() const { return RoomTurn; }
	FIntPoint RoomMin() const;
	bool IsDebugOverlayEnabled() const { return bDebugOverlay; }

	/** Screen-space rectangle of an in-progress box selection. */
	bool GetBoxSelectRect(FVector2D& OutMin, FVector2D& OutMax) const;

	bool HasHoverCell() const { return bHoverValid; }
	FIntPoint GetHoverCell() const { return HoverCell; }

	// Console commands (backtick console, PIE or standalone). Units appear free at the cursor cell,
	// or at the lair when the cursor is off the map. Count is optional (default 1, max 30).

	/** DungeonSpawn <UnitID> [Count]. IDs: GoblinWarrior, GoblinArcher, Worker, Knight, HumanArcher, Sapper, Thief. */
	UFUNCTION(Exec)
	void DungeonSpawn(const FString& UnitID, int32 Count);

	UFUNCTION(Exec)
	void DungeonSpawnGoblinWarrior(int32 Count);

	UFUNCTION(Exec)
	void DungeonSpawnGoblinArcher(int32 Count);

	UFUNCTION(Exec)
	void DungeonSpawnKnight(int32 Count);

	UFUNCTION(Exec)
	void DungeonSpawnHumanArcher(int32 Count);

	// Resource cheats. Amount is optional (default 500) and may be negative.

	UFUNCTION(Exec)
	void DungeonAddStone(int32 Amount);

	UFUNCTION(Exec)
	void DungeonAddGold(int32 Amount);

	UFUNCTION(Exec)
	void DungeonAddResources(int32 Stone, int32 Gold);

private:
	int32 RoomKind = INDEX_NONE;
	bool bRoomRotated = false;
	int32 RoomTurn = 0;
	void SelectRoom(int32 Kind);
	UDungeonSimulationSubsystem* GetSimSubsystem() const;
	UDungeonGridSubsystem* GetGridSubsystem() const;
	UDungeonPresentationSubsystem* GetPresentation() const;

	void UpdateCamera(float DeltaTime);
	void UpdateHover();
	void HandleKeys();
	void HandleMouse();

	/** Camera jumps and move orders on the minimap. True when the mouse was used there. */
	bool HandleMinimapMouse(const FVector2D& Mouse);
	bool bMinimapDragging = false;

	void DrawWorldFeedback();

	void SetMode(EDungeonInteractMode NewMode);
	void PruneSelection();
	void SelectInBox(const FVector2D& MinCorner, const FVector2D& MaxCorner, bool bAdditive);

	/** Adds every visible friendly unit of the given definition to the selection. */
	void SelectSameTypeOnScreen(int32 DefIndex);

	/** Picks the unit whose on-screen body contains the cursor (grown by PixelPadding); the closest body centre wins. */
	bool PickUnitAtCursor(EDungeonFaction Faction, float PixelPadding, FUnitHandle& OutUnit) const;

	/** Screen-space bounds of the unit's visual box, never smaller than a minimum clickable size. */
	bool GetUnitScreenRect(const FUnitHandle& Handle, FBox2D& OutRect) const;

	void IssueUnitCommand(EDungeonCommandType Type, bool bQueue);

	void AddGroundPing(const FVector& Location, float Radius, const FColor& Color);
	void AddTargetPing(const FUnitHandle& Target, const FColor& Color);

	/** Moves the camera to the next living hero, cycling through them on repeated presses. */
	void FocusCameraOnNextHero();
	void FocusCameraOnLair();

	/** Short-lived click feedback: an expanding ring on the ground, or a shrinking ring locking onto a target unit. */
	struct FOrderPing
	{
		FVector Location = FVector::ZeroVector;
		float Radius = 0.f;
		FUnitHandle Target;
		bool bFollowTarget = false;
		FColor Color = FColor::White;
		float StartTime = 0.f;
	};
	TArray<FOrderPing> OrderPings;

	TArray<FUnitHandle> Selection;
	int32 LastFocusedHeroSlot = INDEX_NONE;
	TArray<FUnitHandle> ControlGroups[10];

	EDungeonInteractMode Mode = EDungeonInteractMode::Select;

	FIntPoint HoverCell = FIntPoint::ZeroValue;
	bool bHoverValid = false;

	double LastClickTime = 0.0;
	int32 LastClickDefIndex = INDEX_NONE;

	bool bBoxSelecting = false;
	FVector2D BoxStart = FVector2D::ZeroVector;
	FVector2D BoxCurrent = FVector2D::ZeroVector;

	bool bRectDragging = false;
	FIntPoint RectStart = FIntPoint::ZeroValue;

	bool bDebugOverlay = false;
	float PreviousTimeScale = 1.f;
};
