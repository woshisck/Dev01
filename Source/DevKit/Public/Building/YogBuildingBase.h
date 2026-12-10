#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UnLuaInterface.h"
#include "Character/YogInteractable.h"
#include "YogBuildingBase.generated.h"

class AYogBuildGrid;
class APlayerCharacterBase;
class APawn;
class UBoxComponent;
class UInteractPromptComponent;
class UYogItemContainerComponent;
class UYogMinigameWidget;

UENUM(BlueprintType)
enum class EYogBuildingPort : uint8
{
	Import,
	Export,
};

/**
 * A structure that occupies Footprint.X * Footprint.Y cells on an AYogBuildGrid.
 *
 * Pivot convention: the actor origin is the centre of the footprint at ground level, so the
 * mesh must be authored centred on the origin. Footprint X runs along the grid's local X axis
 * before rotation.
 *
 * The same class is spawned twice by UYogBuildPlacementComponent: once as a collision-less
 * preview that follows the mouse, once for real on confirm. Gameplay logic in Blueprint or Lua
 * should run from OnPlaced, never from BeginPlay, so the preview stays inert.
 *
 * Per-building behaviour lives in the Lua module named by LuaModule. UnLua resolves that name from
 * the class defaults, so each Blueprint subclass picks its own script; previews are bound too,
 * which is why the Lua side must start its work in OnPlaced rather than ReceiveBeginPlay.
 *
 * Ports: ImportPortBox / ExportPortBox are trigger boxes (move and size them in the Blueprint).
 * A player walking into one gets that port's storage next to their backpack. Production takes
 * recipe inputs from ImportStorage and puts outputs into ExportStorage. Turn a port off with
 * bHasImportPort / bHasExportPort for buildings that produce nothing (walls, decor).
 *
 * Minigame: set MinigameWidgetClass to make the building operable (kitchen, forge, ...). Interacting
 * (hold E, same as every IYogInteractable) opens the widget centred on screen through
 * AYogBuildPlayerController::OpenMinigame; the game clock is paused and the player is locked to the
 * minigame until the widget calls FinishMinigame / CancelMinigame. The result arrives in
 * OnMinigameFinished, which Blueprint or the Lua module can use to grant output items, start a
 * recipe, apply a quality bonus, and so on. A building with no MinigameWidgetClass is never
 * interactable and shows no prompt.
 *
 * InteractBox is separate from the port boxes so operating the building does not depend on standing
 * at a port. Move and size it in the Blueprint, like the port boxes.
 */
UCLASS(Blueprintable)
class DEVKIT_API AYogBuildingBase : public AActor, public IUnLuaInterface, public IYogInteractable
{
	GENERATED_BODY()

public:
	AYogBuildingBase();

	// ~ IYogInteractable
	virtual void TryInteract(APlayerCharacterBase *Player) override;
	virtual int32 GetInteractPriority() const override { return YogInteractPriority::Facility; }
	virtual bool CanInteract(const APlayerCharacterBase *Player) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame")
	TSubclassOf<UYogMinigameWidget> MinigameWidgetClass;

	/** Called when the minigame closes, by finishing or by cancelling. Score is whatever the widget reported. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Minigame")
	void OnMinigameFinished(bool bSuccess, float Score);

	/** Called by the controller when the minigame widget closes. */
	void NotifyMinigameFinished(bool bSuccess, float Score);

	UFUNCTION(BlueprintPure, Category = "Minigame")
	bool IsMinigameRunning() const { return bMinigameRunning; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building", meta = (ClampMin = "1", UIMin = "1"))
	FIntPoint Footprint = FIntPoint(1, 1);

	/** Matched against the recipe table's Building column. Empty = only recipes with no Building requirement. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building")
	FName BuildingId;

	/**
	 * Module path relative to Content/Script, dot separated, e.g. "Buildings.Generator".
	 * Empty leaves the class unbound. Class defaults only: UnLua reads it from the CDO, so a
	 * per-instance value would be ignored.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building|Lua")
	FString LuaModule;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building|Ports")
	bool bHasImportPort = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building|Ports")
	bool bHasExportPort = true;

	/** On placement, let the player put in only the inputs of recipes whose Building is this BuildingId. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Building|Ports")
	bool bRestrictImportToRecipeInputs = true;

	/** Null when the port is turned off. */
	UFUNCTION(BlueprintPure, Category = "Building|Ports")
	UYogItemContainerComponent *GetPortStorage(EYogBuildingPort Port) const;

	UFUNCTION(BlueprintPure, Category = "Building|Ports")
	UBoxComponent *GetPortBox(EYogBuildingPort Port) const;

	UFUNCTION(BlueprintPure, Category = "Building|Ports")
	bool IsPawnInPort(const APawn *Pawn, EYogBuildingPort Port) const;

	/** BuildingId, or the class name when no id is set. */
	UFUNCTION(BlueprintPure, Category = "Building")
	FText GetBuildingDisplayName() const;

	/** Footprint after the placed 90-degree rotation steps (X and Y swap on odd steps). */
	UFUNCTION(BlueprintPure, Category = "Building")
	FIntPoint GetRotatedFootprint() const;

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsPlacementPreview() const { return bIsPlacementPreview; }

	UFUNCTION(BlueprintPure, Category = "Building")
	FIntPoint GetAnchorCell() const { return AnchorCell; }

	UFUNCTION(BlueprintPure, Category = "Building")
	int32 GetRotationSteps() const { return RotationSteps; }

	UFUNCTION(BlueprintPure, Category = "Building")
	AYogBuildGrid *GetOwningGrid() const { return OwningGrid.Get(); }

	/** Fires once the building has been committed to the grid. Never fires on a preview. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Building")
	void OnPlaced();

	/** Fires once when a placed building leaves play, while it still holds its grid cells. Never fires on a preview. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Building")
	void OnRemoved(EEndPlayReason::Type EndPlayReason);

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsPlaced() const { return bPlaced; }

	virtual FString GetModuleName_Implementation() const override;

	static FIntPoint RotateFootprint(const FIntPoint &InFootprint, int32 InRotationSteps);

	/** Must be called before FinishSpawning so BeginPlay already sees the preview state. */
	void InitAsPlacementPreview(int32 InRotationSteps);
	void SetPreviewRotationSteps(int32 InRotationSteps) { RotationSteps = InRotationSteps; }

	/** Must be called before FinishSpawning; the grid registration happens in the placement component. */
	void InitPlacement(AYogBuildGrid *InGrid, const FIntPoint &InAnchorCell, int32 InRotationSteps);

	void NotifyPlaced();

	virtual void OnConstruction(const FTransform &Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minigame")
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minigame")
	TObjectPtr<UInteractPromptComponent> InteractPromptComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building|Ports")
	TObjectPtr<UBoxComponent> ImportPortBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building|Ports")
	TObjectPtr<UBoxComponent> ExportPortBox;

	/** Columns / Rows are editable on the component in the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building|Ports")
	TObjectPtr<UYogItemContainerComponent> ImportStorage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building|Ports")
	TObjectPtr<UYogItemContainerComponent> ExportStorage;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditDefaultsOnly, Category = "Building|Debug", meta = (ClampMin = "1.0", UIMin = "1.0", Units = "cm"))
	float PreviewHeight = 200.f;

	/**
	 * Editor-only outline of the footprint; stripped from cooked builds. Its X / Y extent is
	 * Footprint x the AYogBuildGrid CellSize: the owning grid once placed, otherwise the first grid in
	 * the world, otherwise 100 cm.
	 */
	UPROPERTY(VisibleAnywhere, Category = "Building|Debug")
	TObjectPtr<class UBoxComponent> FootprintBox;
#endif

	void RefreshFootprintBox();

private:
	void RegisterPlayer(APlayerCharacterBase *Player);

	UFUNCTION()
	void HandleInteractBeginOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
									int32 OtherBodyIndex, bool bFromSweep, const FHitResult &SweepResult);

	UFUNCTION()
	void HandleInteractEndOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
								  int32 OtherBodyIndex);

	UFUNCTION()
	void HandlePortBeginOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
								int32 OtherBodyIndex, bool bFromSweep, const FHitResult &SweepResult);

	UFUNCTION()
	void HandlePortEndOverlap(UPrimitiveComponent *OverlappedComp, AActor *OtherActor, UPrimitiveComponent *OtherComp,
							  int32 OtherBodyIndex);

	void ConfigureImportFilter();
	void OpenPortsForPawnsAlreadyInside();
	void SpillPortStorage();
	void OpenPortFor(APawn *Pawn, EYogBuildingPort Port);
	bool HasPort(EYogBuildingPort Port) const;

	bool bMinigameRunning = false;
	TWeakObjectPtr<APlayerCharacterBase> ActivePlayer;

	bool bIsPlacementPreview = false;
	bool bPlaced = false;
	int32 RotationSteps = 0;
	FIntPoint AnchorCell = FIntPoint::ZeroValue;
	TWeakObjectPtr<AYogBuildGrid> OwningGrid;
};
