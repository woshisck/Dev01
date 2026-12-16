#include "Inventory/YogItemContainerComponent.h"

#include "Economy/YogRecipeSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/YogGroundItemSubsystem.h"

UYogItemContainerComponent::UYogItemContainerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UYogItemContainerComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureSlots();

	for (const FYogItemAmount& Entry : InitialItems)
	{
		const int32 Left = AddItem(Entry.Item, Entry.Count);
		if (Left > 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: InitialItems overflow, %d x %s did not fit."),
				*GetNameSafe(GetOwner()), Left, *Entry.Item.ToString());
		}
	}
}

UYogItemContainerComponent* UYogItemContainerComponent::FindOn(const AActor* Actor, FName ComponentName)
{
	if (!Actor)
	{
		return nullptr;
	}
	TInlineComponentArray<UYogItemContainerComponent*> Containers(Actor);
	for (UYogItemContainerComponent* Container : Containers)
	{
		if (ComponentName.IsNone() || Container->GetFName() == ComponentName)
		{
			return Container;
		}
	}
	return nullptr;
}

void UYogItemContainerComponent::EnsureSlots()
{
	const int32 Wanted = FMath::Max(1, Columns) * FMath::Max(1, Rows);
	if (Slots.Num() != Wanted)
	{
		Slots.SetNum(Wanted);
	}
}

FYogItemStack UYogItemContainerComponent::GetSlot(int32 SlotIndex) const
{
	return IsValidSlot(SlotIndex) ? Slots[SlotIndex] : FYogItemStack();
}

int32 UYogItemContainerComponent::GetUsedSlotCount() const
{
	int32 Used = 0;
	for (const FYogItemStack& Stack : Slots)
	{
		if (!Stack.IsEmpty())
		{
			++Used;
		}
	}
	return Used;
}

int32 UYogItemContainerComponent::GetMaxStack(FName Item) const
{
	const UYogRecipeSubsystem* Db = UYogRecipeSubsystem::GetRecipeSubsystem(this);
	return Db ? Db->GetMaxStack(Item) : UYogRecipeSubsystem::DefaultMaxStack;
}

bool UYogItemContainerComponent::CanPlayerInsert(FName Item) const
{
	return bPlayerCanInsert && !Item.IsNone() && (AllowedItems.IsEmpty() || AllowedItems.Contains(Item));
}

int32 UYogItemContainerComponent::GetCount(FName Item) const
{
	int32 Total = 0;
	for (const FYogItemStack& Stack : Slots)
	{
		if (Stack.Item == Item)
		{
			Total += Stack.Count;
		}
	}
	return Total;
}

bool UYogItemContainerComponent::HasItems(const TArray<FYogItemAmount>& Items) const
{
	TMap<FName, int32> Needed;
	for (const FYogItemAmount& Entry : Items)
	{
		Needed.FindOrAdd(Entry.Item) += FMath::Max(0, Entry.Count);
	}
	for (const TPair<FName, int32>& Pair : Needed)
	{
		if (GetCount(Pair.Key) < Pair.Value)
		{
			return false;
		}
	}
	return true;
}

int32 UYogItemContainerComponent::GetSpaceFor(FName Item) const
{
	if (Item.IsNone())
	{
		return 0;
	}
	const int32 MaxStack = GetMaxStack(Item);
	int32 Space = 0;
	for (const FYogItemStack& Stack : Slots)
	{
		if (Stack.IsEmpty())
		{
			Space += MaxStack;
		}
		else if (Stack.Item == Item)
		{
			Space += FMath::Max(0, MaxStack - Stack.Count);
		}
	}
	return Space;
}

bool UYogItemContainerComponent::CanFitAll(const TArray<FYogItemAmount>& Items) const
{
	TMap<FName, int32> Wanted;
	for (const FYogItemAmount& Entry : Items)
	{
		if (!Entry.Item.IsNone() && Entry.Count > 0)
		{
			Wanted.FindOrAdd(Entry.Item) += Entry.Count;
		}
	}

	int32 FreeCells = Slots.Num() - GetUsedSlotCount();
	for (const TPair<FName, int32>& Pair : Wanted)
	{
		const int32 MaxStack = GetMaxStack(Pair.Key);
		int32 Remaining = Pair.Value;
		for (const FYogItemStack& Stack : Slots)
		{
			if (Stack.Item == Pair.Key)
			{
				Remaining -= FMath::Max(0, MaxStack - Stack.Count);
			}
		}
		if (Remaining > 0)
		{
			FreeCells -= FMath::DivideAndRoundUp(Remaining, MaxStack);
		}
		if (FreeCells < 0)
		{
			return false;
		}
	}
	return true;
}

int32 UYogItemContainerComponent::AddItem(FName Item, int32 Count)
{
	if (Item.IsNone() || Count <= 0)
	{
		return 0;
	}
	EnsureSlots();
	const int32 MaxStack = GetMaxStack(Item);
	int32 Remaining = Count;

	// Partial stacks first so picking up five Wood does not open a new cell next to a half-full one.
	for (int32 Index = 0; Index < Slots.Num() && Remaining > 0; ++Index)
	{
		const FYogItemStack Stack = Slots[Index];
		if (Stack.Item != Item || Stack.Count >= MaxStack)
		{
			continue;
		}
		const int32 Moved = FMath::Min(Remaining, MaxStack - Stack.Count);
		SetSlot(Index, { Item, Stack.Count + Moved });
		Remaining -= Moved;
	}
	for (int32 Index = 0; Index < Slots.Num() && Remaining > 0; ++Index)
	{
		if (!Slots[Index].IsEmpty())
		{
			continue;
		}
		const int32 Moved = FMath::Min(Remaining, MaxStack);
		SetSlot(Index, { Item, Moved });
		Remaining -= Moved;
	}
	return Remaining;
}

bool UYogItemContainerComponent::AddItems(const TArray<FYogItemAmount>& Items, TArray<FYogItemAmount>& OutLeftover)
{
	OutLeftover.Reset();
	for (const FYogItemAmount& Entry : Items)
	{
		const int32 Left = AddItem(Entry.Item, Entry.Count);
		if (Left > 0)
		{
			OutLeftover.Add({ Entry.Item, Left });
		}
	}
	return OutLeftover.IsEmpty();
}

bool UYogItemContainerComponent::RemoveItem(FName Item, int32 Count)
{
	if (Count <= 0)
	{
		return true;
	}
	if (GetCount(Item) < Count)
	{
		return false;
	}

	// Take from the back so the cells the player arranged at the top-left stay put the longest.
	int32 Remaining = Count;
	for (int32 Index = Slots.Num() - 1; Index >= 0 && Remaining > 0; --Index)
	{
		const FYogItemStack Stack = Slots[Index];
		if (Stack.Item != Item)
		{
			continue;
		}
		const int32 Taken = FMath::Min(Remaining, Stack.Count);
		SetSlot(Index, { Item, Stack.Count - Taken });
		Remaining -= Taken;
	}
	return true;
}

bool UYogItemContainerComponent::RemoveItems(const TArray<FYogItemAmount>& Items)
{
	if (!HasItems(Items))
	{
		return false;
	}
	for (const FYogItemAmount& Entry : Items)
	{
		RemoveItem(Entry.Item, Entry.Count);
	}
	return true;
}

bool UYogItemContainerComponent::MoveSlot(int32 FromSlot, int32 ToSlot, int32 Count)
{
	return TransferSlot(this, FromSlot, this, ToSlot, Count);
}

bool UYogItemContainerComponent::TransferSlot(UYogItemContainerComponent* From, int32 FromSlot, UYogItemContainerComponent* To, int32 ToSlot, int32 Count)
{
	if (!IsValid(From) || !IsValid(To) || !From->IsValidSlot(FromSlot) || !To->IsValidSlot(ToSlot))
	{
		return false;
	}
	const bool bSameContainer = From == To;
	if (bSameContainer && FromSlot == ToSlot)
	{
		return false;
	}

	const FYogItemStack Source = From->Slots[FromSlot];
	const FYogItemStack Target = To->Slots[ToSlot];
	if (Source.IsEmpty())
	{
		return false;
	}
	// Rearranging inside an export port is fine; only moving items INTO a container is gated.
	if (!bSameContainer && !To->CanPlayerInsert(Source.Item))
	{
		return false;
	}

	const int32 Moving = (Count <= 0 || Count >= Source.Count) ? Source.Count : Count;

	if (Target.IsEmpty())
	{
		To->SetSlot(ToSlot, { Source.Item, Moving });
		From->SetSlot(FromSlot, { Source.Item, Source.Count - Moving });
		return true;
	}

	if (Target.Item == Source.Item)
	{
		const int32 Merged = FMath::Min(Moving, To->GetMaxStack(Source.Item) - Target.Count);
		if (Merged <= 0)
		{
			return false;
		}
		To->SetSlot(ToSlot, { Target.Item, Target.Count + Merged });
		From->SetSlot(FromSlot, { Source.Item, Source.Count - Merged });
		return true;
	}

	// A split stack cannot swap: the remainder would have nowhere to go. A swap also puts the target's
	// item into the source container, which that container must accept.
	if (Moving != Source.Count || (!bSameContainer && !From->CanPlayerInsert(Target.Item)))
	{
		return false;
	}
	To->SetSlot(ToSlot, Source);
	From->SetSlot(FromSlot, Target);
	return true;
}

bool UYogItemContainerComponent::DropSlot(int32 SlotIndex, int32 Count, FVector WorldLocation, APawn* IgnoredUntilLeft)
{
	if (!bCanDropOnGround || !IsValidSlot(SlotIndex) || Slots[SlotIndex].IsEmpty())
	{
		return false;
	}
	UYogGroundItemSubsystem* GroundItems = UYogGroundItemSubsystem::GetGroundItems(this);
	if (!GroundItems)
	{
		return false;
	}

	const FYogItemStack Stack = Slots[SlotIndex];
	const int32 Dropping = (Count <= 0 || Count >= Stack.Count) ? Stack.Count : Count;
	if (GroundItems->DropItem(Stack.Item, Dropping, WorldLocation, IgnoredUntilLeft) == 0)
	{
		return false;
	}
	SetSlot(SlotIndex, { Stack.Item, Stack.Count - Dropping });
	return true;
}

bool UYogItemContainerComponent::DropSlotAtCursor(int32 SlotIndex, int32 Count, APlayerController* Player)
{
	if (!Player)
	{
		const UWorld* World = GetWorld();
		Player = World ? World->GetFirstPlayerController() : nullptr;
	}
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn)
	{
		return false;
	}

	const FVector Origin = Pawn->GetActorLocation();
	FVector Target = Origin + Pawn->GetActorForwardVector() * 100.f;
	FHitResult Hit;
	if (Player->GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit))
	{
		Target = Hit.ImpactPoint;
	}

	FVector Offset = Target - Origin;
	const float Vertical = Offset.Z;
	Offset.Z = 0.f;
	if (Offset.Size() > MaxDropDistance)
	{
		Offset = Offset.GetSafeNormal() * MaxDropDistance;
	}

	// The dropper is ignored until they step off it, so a stack dropped at their feet stays dropped.
	return DropSlot(SlotIndex, Count, Origin + Offset + FVector(0.f, 0.f, Vertical), Pawn);
}

void UYogItemContainerComponent::SetSlot(int32 SlotIndex, const FYogItemStack& NewStack)
{
	const FName OldItem = Slots[SlotIndex].Item;
	Slots[SlotIndex] = NewStack.IsEmpty() ? FYogItemStack() : NewStack;

	OnSlotChanged.Broadcast(SlotIndex);
	if (!OldItem.IsNone())
	{
		OnItemCountChanged.Broadcast(OldItem, GetCount(OldItem));
	}
	if (!NewStack.IsEmpty() && NewStack.Item != OldItem)
	{
		OnItemCountChanged.Broadcast(NewStack.Item, GetCount(NewStack.Item));
	}
}
