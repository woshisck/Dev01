#include "Economy/YogProductionComponent.h"

#include "Building/YogBuildingBase.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Components/BoxComponent.h"
#include "Inventory/YogGroundItemSubsystem.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Inventory/YogItemContainerComponent.h"
#include "Time/YogGameClockSubsystem.h"

UYogProductionComponent::UYogProductionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UYogItemContainerComponent* UYogProductionComponent::GetInputContainer() const
{
	if (const AYogBuildingBase* Building = Cast<AYogBuildingBase>(GetOwner()))
	{
		if (UYogItemContainerComponent* Port = Building->GetPortStorage(EYogBuildingPort::Import))
		{
			return Port;
		}
	}
	return UYogItemBackpackComponent::GetPlayerBackpack(this);
}

UYogItemContainerComponent* UYogProductionComponent::GetOutputContainer() const
{
	if (const AYogBuildingBase* Building = Cast<AYogBuildingBase>(GetOwner()))
	{
		if (UYogItemContainerComponent* Port = Building->GetPortStorage(EYogBuildingPort::Export))
		{
			return Port;
		}
	}
	return UYogItemBackpackComponent::GetPlayerBackpack(this);
}

bool UYogProductionComponent::OutputsGoToPort() const
{
	const AYogBuildingBase* Building = Cast<AYogBuildingBase>(GetOwner());
	return Building && Building->GetPortStorage(EYogBuildingPort::Export);
}

void UYogProductionComponent::BindPortStorage()
{
	const AYogBuildingBase* Building = Cast<AYogBuildingBase>(GetOwner());
	if (!Building)
	{
		return;
	}
	for (const EYogBuildingPort Port : { EYogBuildingPort::Import, EYogBuildingPort::Export })
	{
		if (UYogItemContainerComponent* Storage = Building->GetPortStorage(Port))
		{
			Storage->OnSlotChanged.AddUniqueDynamic(this, &UYogProductionComponent::HandlePortStorageChanged);
		}
	}
}

void UYogProductionComponent::UnbindPortStorage()
{
	const AYogBuildingBase* Building = Cast<AYogBuildingBase>(GetOwner());
	if (!Building)
	{
		return;
	}
	for (const EYogBuildingPort Port : { EYogBuildingPort::Import, EYogBuildingPort::Export })
	{
		if (UYogItemContainerComponent* Storage = Building->GetPortStorage(Port))
		{
			Storage->OnSlotChanged.RemoveDynamic(this, &UYogProductionComponent::HandlePortStorageChanged);
		}
	}
}

void UYogProductionComponent::HandlePortStorageChanged(int32 SlotIndex)
{
	// The player just put materials in or took products out: try now instead of at the next retry
	// tick. Our own input removal also lands here and must not recurse into a second start.
	if (bConsumingInputs || !IsWaitingToRetry())
	{
		return;
	}
	HandleRetry();
}

void UYogProductionComponent::HandleOwnerPlaced()
{
	BindPortStorage();

	if (DefaultRecipe.IsNone() || IsProducing() || IsWaitingToRetry())
	{
		return;
	}
	const EYogProductionResult Result = StartRecipe(DefaultRecipe, bRepeatDefaultRecipe);

	// A repeating default recipe placed before its inputs exist should wait for them rather than
	// stay idle forever, just like a repeat cycle that runs dry later.
	if (Result != EYogProductionResult::Started && bRepeatDefaultRecipe && Result != EYogProductionResult::UnknownRecipe
		&& Result != EYogProductionResult::WrongBuilding && Result != EYogProductionResult::NotPlaced)
	{
		ActiveRecipeId = DefaultRecipe;
		bRepeatActive = true;
		ScheduleRetry();
	}
}

EYogProductionResult UYogProductionComponent::CheckRecipe(FName RecipeId, const FYogRecipe*& OutRecipe) const
{
	OutRecipe = nullptr;

	const UYogRecipeSubsystem* RecipeDb = UYogRecipeSubsystem::GetRecipeSubsystem(this);
	const FYogRecipe* Recipe = RecipeDb ? RecipeDb->FindRecipe(RecipeId) : nullptr;
	if (!Recipe)
	{
		return EYogProductionResult::UnknownRecipe;
	}
	OutRecipe = Recipe;

	const AYogBuildingBase* Building = Cast<AYogBuildingBase>(GetOwner());
	if (Building)
	{
		if (!Building->IsPlaced())
		{
			return EYogProductionResult::NotPlaced;
		}
		if (!Recipe->Building.IsNone() && Recipe->Building != Building->BuildingId)
		{
			return EYogProductionResult::WrongBuilding;
		}
	}
	else if (!Recipe->Building.IsNone())
	{
		return EYogProductionResult::WrongBuilding;
	}

	if (const UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		if (Clock->GetCurrentDay() < Recipe->MinDay)
		{
			return EYogProductionResult::DayLocked;
		}
		if (!YogEconomy::IsHourInWindow(Clock->GetHour(), Recipe->StartHour, Recipe->EndHour))
		{
			return EYogProductionResult::OutsideHours;
		}
	}

	const UYogItemContainerComponent* Input = GetInputContainer();
	if (!Recipe->Inputs.IsEmpty() && (!Input || !Input->HasItems(Recipe->Inputs)))
	{
		return EYogProductionResult::MissingInputs;
	}

	// The export port is a hard limit: products wait for the player rather than spill on the floor.
	if (OutputsGoToPort())
	{
		const UYogItemContainerComponent* Output = GetOutputContainer();
		if (!Output || !Output->CanFitAll(Recipe->Outputs))
		{
			return EYogProductionResult::OutputFull;
		}
	}
	return EYogProductionResult::Started;
}

EYogProductionResult UYogProductionComponent::CanStartRecipe(FName RecipeId) const
{
	if (IsProducing())
	{
		return EYogProductionResult::Busy;
	}
	const FYogRecipe* Recipe = nullptr;
	return CheckRecipe(RecipeId, Recipe);
}

EYogProductionResult UYogProductionComponent::StartRecipe(FName RecipeId, bool bRepeat)
{
	if (IsProducing())
	{
		return EYogProductionResult::Busy;
	}

	const FYogRecipe* Recipe = nullptr;
	const EYogProductionResult Result = CheckRecipe(RecipeId, Recipe);
	if (Result != EYogProductionResult::Started)
	{
		return Result;
	}

	UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this);
	if (!Clock)
	{
		return EYogProductionResult::NotPlaced;
	}

	if (!Recipe->Inputs.IsEmpty())
	{
		UYogItemContainerComponent* Input = GetInputContainer();
		bConsumingInputs = true;
		const bool bConsumed = Input && Input->RemoveItems(Recipe->Inputs);
		bConsumingInputs = false;
		if (!bConsumed)
		{
			return EYogProductionResult::MissingInputs;
		}
	}

	ClearRetry();
	ActiveRecipeId = RecipeId;
	bRepeatActive = bRepeat;
	ActiveDurationMinutes = Recipe->DurationMinutes;
	ConsumedInputs = Recipe->Inputs;

	FYogGameTimerDelegate OnComplete;
	OnComplete.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(UYogProductionComponent, HandleCycleComplete));
	CycleTimer = Clock->SetGameTimer(OnComplete, ActiveDurationMinutes, false);

	OnProductionStarted.Broadcast(RecipeId);
	return EYogProductionResult::Started;
}

void UYogProductionComponent::HandleCycleComplete()
{
	CycleTimer = 0;
	ConsumedInputs.Reset();

	const FName FinishedRecipe = ActiveRecipeId;
	const UYogRecipeSubsystem* RecipeDb = UYogRecipeSubsystem::GetRecipeSubsystem(this);
	const FYogRecipe* Recipe = RecipeDb ? RecipeDb->FindRecipe(FinishedRecipe) : nullptr;
	if (Recipe)
	{
		DeliverItems(Recipe->Outputs, false);
	}

	OnProductionCompleted.Broadcast(FinishedRecipe);

	// A listener may have stopped production or started a different recipe from the event.
	if (IsProducing() || ActiveRecipeId != FinishedRecipe)
	{
		return;
	}
	if (bRepeatActive)
	{
		TryStartCycle();
	}
	else
	{
		ActiveRecipeId = NAME_None;
	}
}

void UYogProductionComponent::TryStartCycle()
{
	const FName RecipeId = ActiveRecipeId;
	const EYogProductionResult Result = StartRecipe(RecipeId, true);
	if (Result == EYogProductionResult::Started)
	{
		return;
	}

	OnProductionBlocked.Broadcast(RecipeId, Result);

	// These cannot fix themselves by waiting.
	if (Result == EYogProductionResult::UnknownRecipe || Result == EYogProductionResult::WrongBuilding
		|| Result == EYogProductionResult::NotPlaced)
	{
		ActiveRecipeId = NAME_None;
		bRepeatActive = false;
		return;
	}
	ScheduleRetry();
}

void UYogProductionComponent::ScheduleRetry()
{
	if (RetryTimer > 0)
	{
		return;
	}
	UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this);
	if (!Clock)
	{
		return;
	}
	FYogGameTimerDelegate OnRetry;
	OnRetry.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(UYogProductionComponent, HandleRetry));
	RetryTimer = Clock->SetGameTimer(OnRetry, RetryIntervalMinutes, true);
}

void UYogProductionComponent::ClearRetry()
{
	if (RetryTimer <= 0)
	{
		return;
	}
	if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
	{
		Clock->ClearGameTimer(RetryTimer);
	}
	RetryTimer = 0;
}

void UYogProductionComponent::HandleRetry()
{
	if (IsProducing() || ActiveRecipeId.IsNone())
	{
		ClearRetry();
		return;
	}
	// StartRecipe clears the retry loop itself on success.
	StartRecipe(ActiveRecipeId, true);
}

void UYogProductionComponent::StopProduction(bool bRefundInputs)
{
	ClearRetry();

	if (CycleTimer > 0)
	{
		if (UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this))
		{
			Clock->ClearGameTimer(CycleTimer);
		}
		CycleTimer = 0;

		if (bRefundInputs)
		{
			DeliverItems(ConsumedInputs, true);
		}
	}

	ConsumedInputs.Reset();
	ActiveRecipeId = NAME_None;
	bRepeatActive = false;
	ActiveDurationMinutes = 0.f;
}

float UYogProductionComponent::GetCycleRemainingMinutes() const
{
	const UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(this);
	if (!Clock || CycleTimer <= 0)
	{
		return 0.f;
	}
	return FMath::Max(0.f, Clock->GetGameTimerRemaining(CycleTimer));
}

float UYogProductionComponent::GetCycleProgress() const
{
	if (CycleTimer <= 0)
	{
		return 0.f;
	}
	if (ActiveDurationMinutes <= KINDA_SMALL_NUMBER)
	{
		return 1.f;
	}
	return FMath::Clamp(1.f - GetCycleRemainingMinutes() / ActiveDurationMinutes, 0.f, 1.f);
}

void UYogProductionComponent::DeliverItems(const TArray<FYogItemAmount>& Items, bool bIntoInputSide)
{
	TArray<FYogItemAmount> Overflow = Items;
	if (UYogItemContainerComponent* Target = bIntoInputSide ? GetInputContainer() : GetOutputContainer())
	{
		Target->AddItems(Items, Overflow);
	}

	// A full container must not eat the goods: leave them on the ground by the port instead.
	const AActor* Owner = GetOwner();
	UYogGroundItemSubsystem* GroundItems = UYogGroundItemSubsystem::GetGroundItems(this);
	if (Overflow.IsEmpty() || !Owner || !GroundItems)
	{
		return;
	}
	FVector Base = Owner->GetActorLocation();
	if (const AYogBuildingBase* Building = Cast<AYogBuildingBase>(Owner))
	{
		const EYogBuildingPort Side = bIntoInputSide ? EYogBuildingPort::Import : EYogBuildingPort::Export;
		const UBoxComponent* Box = Building->GetPortBox(Side);
		if (Box && Building->GetPortStorage(Side))
		{
			Base = Box->GetComponentLocation();
		}
	}
	for (int32 Index = 0; Index < Overflow.Num(); ++Index)
	{
		const float Angle = Index * 2.39996f;
		const FVector Offset(FMath::Cos(Angle) * OverflowDropRadius, FMath::Sin(Angle) * OverflowDropRadius, 0.f);
		GroundItems->DropItem(Overflow[Index].Item, Overflow[Index].Count, Base + Offset);
	}
}

void UYogProductionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Only a building the player removed should refund; on world teardown nothing outlives the refund.
	const bool bRefund = bRefundInputsOnRemove && EndPlayReason == EEndPlayReason::Destroyed;
	UnbindPortStorage();
	StopProduction(bRefund);

	Super::EndPlay(EndPlayReason);
}
