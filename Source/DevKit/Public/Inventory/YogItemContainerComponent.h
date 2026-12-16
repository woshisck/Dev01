#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Economy/YogEconomyTypes.h"
#include "YogItemContainerComponent.generated.h"

class APawn;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogContainerSlotChangedSignature, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogContainerItemCountChangedSignature, FName, Item, int32, NewTotal);

/**
 * A Columns x Rows grid of item stacks (one item type per cell, capped by the item table's MaxStack).
 * The player's backpack and a building's import / export ports are all containers, so the same
 * widget shows any of them and stacks drag freely between two containers.
 */
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class DEVKIT_API UYogItemContainerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UYogItemContainerComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Container", meta = (ClampMin = "1"))
	int32 Columns = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Container", meta = (ClampMin = "1"))
	int32 Rows = 2;

	/** Panel title in the UI. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Container")
	FText DisplayName;

	/** False = the player may only take items out (e.g. an export port). Code can still add. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Container")
	bool bPlayerCanInsert = true;

	/** Items the player may put in. Empty = any item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container")
	TArray<FName> AllowedItems;

	/** Items placed in the container when play begins, so any actor can start with stock. Overflow is logged and dropped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Container")
	TArray<FYogItemAmount> InitialItems;

	/** False = a stack dragged out of the UI and released over the world stays put instead of landing on the ground. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Container")
	bool bCanDropOnGround = true;

	/** Stacks dragged out of the UI land at the cursor, but never farther than this from the player. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Container", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxDropDistance = 400.f;

	/** Sizes the grid on first use, so code that fills a container before BeginPlay does not lose items. Safe to repeat. */
	void EnsureSlots();

	/** The container on Actor named ComponentName, or the first one when the name is None. Null when there is none. */
	UFUNCTION(BlueprintPure, Category = "Container")
	static UYogItemContainerComponent* FindOn(const AActor* Actor, FName ComponentName = NAME_None);

	// ---- Queries ----

	UFUNCTION(BlueprintPure, Category = "Container")
	int32 GetSlotCount() const { return Slots.Num(); }

	UFUNCTION(BlueprintPure, Category = "Container")
	FYogItemStack GetSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "Container")
	int32 GetUsedSlotCount() const;

	UFUNCTION(BlueprintPure, Category = "Container")
	int32 GetCount(FName Item) const;

	UFUNCTION(BlueprintPure, Category = "Container")
	bool HasItems(const TArray<FYogItemAmount>& Items) const;

	/** How many of Item still fit, counting free space in partial stacks and empty cells. */
	UFUNCTION(BlueprintPure, Category = "Container")
	int32 GetSpaceFor(FName Item) const;

	/** True when every entry fits at once (items compete for the same empty cells). */
	UFUNCTION(BlueprintPure, Category = "Container")
	bool CanFitAll(const TArray<FYogItemAmount>& Items) const;

	UFUNCTION(BlueprintPure, Category = "Container")
	int32 GetMaxStack(FName Item) const;

	/** bPlayerCanInsert and AllowedItems together. */
	UFUNCTION(BlueprintPure, Category = "Container")
	bool CanPlayerInsert(FName Item) const;

	// ---- Changes ----

	/** Tops up existing stacks first, then fills empty cells. Returns how many did NOT fit. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	int32 AddItem(FName Item, int32 Count);

	/** Adds every entry; whatever did not fit is returned in OutLeftover. True when everything fit. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	bool AddItems(const TArray<FYogItemAmount>& Items, TArray<FYogItemAmount>& OutLeftover);

	/** All or nothing: on a shortfall nothing is removed. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	bool RemoveItem(FName Item, int32 Count);

	/** All or nothing across the whole list. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	bool RemoveItems(const TArray<FYogItemAmount>& Items);

	/** Drag-and-drop within this container. See TransferSlot. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	bool MoveSlot(int32 FromSlot, int32 ToSlot, int32 Count = 0);

	/**
	 * Player drag-and-drop between two cells, possibly in different containers. Count <= 0 moves the
	 * whole stack. Onto an empty cell: moves. Onto the same item: merges up to MaxStack. Onto a
	 * different item: swaps (whole stack only). Respects CanPlayerInsert on whichever side receives.
	 */
	UFUNCTION(BlueprintCallable, Category = "Container")
	static bool TransferSlot(UYogItemContainerComponent* From, int32 FromSlot, UYogItemContainerComponent* To, int32 ToSlot, int32 Count = 0);

	/** Takes Count (<= 0 = whole stack) out of a cell and puts it on the ground at WorldLocation. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	bool DropSlot(int32 SlotIndex, int32 Count, FVector WorldLocation, APawn* IgnoredUntilLeft = nullptr);

	/** DropSlot at the ground under Player's cursor, clamped to MaxDropDistance from Player's pawn. */
	UFUNCTION(BlueprintCallable, Category = "Container")
	bool DropSlotAtCursor(int32 SlotIndex, int32 Count, APlayerController* Player);

	UPROPERTY(BlueprintAssignable, Category = "Container")
	FYogContainerSlotChangedSignature OnSlotChanged;

	UPROPERTY(BlueprintAssignable, Category = "Container")
	FYogContainerItemCountChangedSignature OnItemCountChanged;

protected:
	virtual void BeginPlay() override;

	void SetSlot(int32 SlotIndex, const FYogItemStack& NewStack);
	bool IsValidSlot(int32 SlotIndex) const { return Slots.IsValidIndex(SlotIndex); }

private:
	UPROPERTY()
	TArray<FYogItemStack> Slots;
};
