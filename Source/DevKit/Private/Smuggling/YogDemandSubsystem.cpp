#include "Smuggling/YogDemandSubsystem.h"

#include "Economy/YogRecipeSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Smuggling/YogReputationSubsystem.h"
#include "Smuggling/YogSmugglingRules.h"
#include "System/YogSettings.h"
#include "Time/YogGameClockSubsystem.h"

UYogDemandSubsystem* UYogDemandSubsystem::GetDemandSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UYogDemandSubsystem>() : nullptr;
}

void UYogDemandSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// Demand parsing reads contraband flags and NPC rows, so both tables must be loaded first.
	Collection.InitializeDependency<UYogRecipeSubsystem>();
	Collection.InitializeDependency<UYogReputationSubsystem>();
	Super::Initialize(Collection);

	ReloadTables();
	WorldInitHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UYogDemandSubsystem::HandleWorldActorsInitialized);
}

void UYogDemandSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitHandle);
	if (UYogGameClockSubsystem* Clock = BoundClock.Get())
	{
		Clock->OnDayStarted.RemoveDynamic(this, &UYogDemandSubsystem::HandleDayStarted);
	}
	BoundClock.Reset();
	Super::Deinitialize();
}

void UYogDemandSubsystem::ReloadTables()
{
	Demands.Reset();
	DemandOrder.Reset();

	const UYogSettings* Settings = UYogSettings::Get();
	UDataTable* Table = Settings ? Settings->DemandTable.LoadSynchronous() : nullptr;
	if (!Table)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("No DemandTable set in Project Settings > Yog > Smuggling."));
		return;
	}
	if (Table->GetRowStruct() != FYogDemandRow::StaticStruct())
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("DemandTable %s does not use FYogDemandRow."), *GetNameSafe(Table));
		return;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UYogRecipeSubsystem* Recipes = GameInstance ? GameInstance->GetSubsystem<UYogRecipeSubsystem>() : nullptr;
	const UYogReputationSubsystem* Reputation = GameInstance ? GameInstance->GetSubsystem<UYogReputationSubsystem>() : nullptr;

	Table->ForeachRow<FYogDemandRow>(TEXT("YogDemands"), [&](const FName& RowName, const FYogDemandRow& Row)
	{
		FYogDemand Demand;
		Demand.DemandId = RowName;
		Demand.Npc = Row.Npc;
		Demand.DisplayName = Row.DisplayName.IsEmpty() ? FText::FromName(RowName) : Row.DisplayName;
		Demand.Description = Row.Description;
		Demand.RepReward = Row.RepReward;
		Demand.TrustReward = Row.TrustReward;
		Demand.FailRepPenalty = Row.FailRepPenalty;
		Demand.FailTrustPenalty = Row.FailTrustPenalty;
		Demand.MinRep = Row.MinRep;
		Demand.MinTrust = Row.MinTrust;
		Demand.DurationDays = FMath::Max(0, Row.DurationDays);
		Demand.Weight = FMath::Max(0.f, Row.Weight);
		Demand.bRepeatable = Row.bRepeatable;

		FString Error;
		if (!YogEconomy::ParseItemList(Row.Wants, Demand.Wants, Error) || Demand.Wants.IsEmpty())
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Demand '%s' dropped, Wants: %s"), *RowName.ToString(), Error.IsEmpty() ? TEXT("empty") : *Error);
			return;
		}
		if (!YogEconomy::ParseItemList(Row.Reward, Demand.Reward, Error))
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Demand '%s' dropped, Reward: %s"), *RowName.ToString(), *Error);
			return;
		}
		if (!YogSmuggling::ParseConditions(Row.Condition, Demand.Conditions, Error))
		{
			UE_LOG(LogYogSmuggling, Error, TEXT("Demand '%s' dropped, Condition: %s"), *RowName.ToString(), *Error);
			return;
		}
		if (Reputation && !Reputation->FindNpc(Demand.Npc))
		{
			UE_LOG(LogYogSmuggling, Warning, TEXT("Demand '%s' is posted by '%s', which is not in the NPC table."),
				*RowName.ToString(), *Demand.Npc.ToString());
		}

		for (const FYogItemAmount& Want : Demand.Wants)
		{
			if (Recipes && Recipes->IsContraband(Want.Item))
			{
				Demand.bContraband = true;
				break;
			}
		}

		DemandOrder.Add(RowName);
		Demands.Add(RowName, MoveTemp(Demand));
	});

	for (auto It = Statuses.CreateIterator(); It; ++It)
	{
		if (!Demands.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	UE_LOG(LogYogSmuggling, Log, TEXT("Loaded %d demand(s)."), Demands.Num());
}

void UYogDemandSubsystem::ResetDemands()
{
	Statuses.Reset();
	RollOffers(GetCurrentDay());
}

// ---- Clock binding ----

void UYogDemandSubsystem::HandleWorldActorsInitialized(const UWorld::FActorsInitializedParams& Params)
{
	UWorld* World = Params.World;
	if (!World || !World->IsGameWorld() || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	UYogGameClockSubsystem* Clock = World->GetSubsystem<UYogGameClockSubsystem>();
	if (Clock)
	{
		Clock->OnDayStarted.AddUniqueDynamic(this, &UYogDemandSubsystem::HandleDayStarted);
		BoundClock = Clock;
	}

	// First game world of the session: post day-one offers before any NPC is talked to.
	if (LastRolledDay == 0)
	{
		RollOffers(Clock ? Clock->GetCurrentDay() : 1);
	}
}

void UYogDemandSubsystem::HandleDayStarted(int32 Day)
{
	ExpireOverdue(Day);
	if (Day != LastRolledDay)
	{
		RollOffers(Day);
	}
}

UWorld* UYogDemandSubsystem::GetCurrentWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

int32 UYogDemandSubsystem::GetCurrentDay() const
{
	const UWorld* World = GetCurrentWorld();
	const UYogGameClockSubsystem* Clock = World ? World->GetSubsystem<UYogGameClockSubsystem>() : nullptr;
	return Clock ? Clock->GetCurrentDay() : 1;
}

// ---- Queries ----

bool UYogDemandSubsystem::FindDemand(FName DemandId, FYogDemand& OutDemand) const
{
	const FYogDemand* Found = Demands.Find(DemandId);
	if (!Found)
	{
		return false;
	}
	OutDemand = *Found;
	return true;
}

EYogDemandState UYogDemandSubsystem::GetDemandState(FName DemandId) const
{
	const FYogDemandStatus* Status = Statuses.Find(DemandId);
	return Status ? Status->State : EYogDemandState::None;
}

bool UYogDemandSubsystem::GetDemandStatus(FName DemandId, FYogDemandStatus& OutStatus) const
{
	const FYogDemandStatus* Status = Statuses.Find(DemandId);
	if (!Status)
	{
		return false;
	}
	OutStatus = *Status;
	return true;
}

int32 UYogDemandSubsystem::GetTimesCompleted(FName DemandId) const
{
	const FYogDemandStatus* Status = Statuses.Find(DemandId);
	return Status ? Status->TimesCompleted : 0;
}

TArray<FYogDemand> UYogDemandSubsystem::GetOffers(FName Npc) const
{
	TArray<FYogDemand> Result;
	for (const FName& Id : DemandOrder)
	{
		const FYogDemand& Demand = Demands.FindChecked(Id);
		if (Demand.Npc == Npc && GetDemandState(Id) == EYogDemandState::Offered)
		{
			Result.Add(Demand);
		}
	}
	return Result;
}

TArray<FYogDemand> UYogDemandSubsystem::GetActiveDemands(FName Npc) const
{
	TArray<FYogDemand> Result;
	for (const FName& Id : DemandOrder)
	{
		const FYogDemand& Demand = Demands.FindChecked(Id);
		if ((Npc.IsNone() || Demand.Npc == Npc) && GetDemandState(Id) == EYogDemandState::Active)
		{
			Result.Add(Demand);
		}
	}
	return Result;
}

int32 UYogDemandSubsystem::GetActiveDemandCount() const
{
	int32 Count = 0;
	for (const TPair<FName, FYogDemandStatus>& Pair : Statuses)
	{
		if (Pair.Value.State == EYogDemandState::Active)
		{
			++Count;
		}
	}
	return Count;
}

int32 UYogDemandSubsystem::GetMaxActiveDemands() const
{
	const UYogSettings* Settings = UYogSettings::Get();
	return Settings ? FMath::Max(1, Settings->MaxActiveDemands) : 5;
}

bool UYogDemandSubsystem::CanDeliver(FName DemandId) const
{
	const FYogDemand* Demand = Demands.Find(DemandId);
	if (!Demand || GetDemandState(DemandId) != EYogDemandState::Active)
	{
		return false;
	}
	const UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(GetCurrentWorld());
	return Backpack && Backpack->HasItems(Demand->Wants);
}

bool UYogDemandSubsystem::HasDeliverable(FName Npc) const
{
	for (const FName& Id : DemandOrder)
	{
		if (Demands.FindChecked(Id).Npc == Npc && CanDeliver(Id))
		{
			return true;
		}
	}
	return false;
}

// ---- Changes ----

bool UYogDemandSubsystem::OfferDemand(FName DemandId)
{
	const FYogDemand* Demand = Demands.Find(DemandId);
	if (!Demand)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("OfferDemand: unknown demand '%s'."), *DemandId.ToString());
		return false;
	}

	FYogDemandStatus& Status = Statuses.FindOrAdd(DemandId);
	Status.DemandId = DemandId;
	if (Status.State == EYogDemandState::Active)
	{
		return false;
	}
	if (!CanTakeAgain(*Demand, &Status))
	{
		return false;
	}
	Status.bPinned = true;
	SetState(Status, EYogDemandState::Offered);
	return true;
}

bool UYogDemandSubsystem::AcceptDemand(FName DemandId)
{
	const FYogDemand* Demand = Demands.Find(DemandId);
	if (!Demand)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("AcceptDemand: unknown demand '%s'."), *DemandId.ToString());
		return false;
	}

	FYogDemandStatus& Status = Statuses.FindOrAdd(DemandId);
	Status.DemandId = DemandId;
	if (Status.State == EYogDemandState::Active || !CanTakeAgain(*Demand, &Status))
	{
		return false;
	}
	if (GetActiveDemandCount() >= GetMaxActiveDemands())
	{
		UE_LOG(LogYogSmuggling, Log, TEXT("AcceptDemand '%s': already holding %d demand(s), the maximum."),
			*DemandId.ToString(), GetMaxActiveDemands());
		return false;
	}

	const int32 Day = GetCurrentDay();
	Status.AcceptedDay = Day;
	Status.DeadlineDay = Demand->DurationDays > 0 ? Day + Demand->DurationDays - 1 : 0;
	Status.bPinned = false;
	SetState(Status, EYogDemandState::Active);
	return true;
}

EYogDeliverResult UYogDemandSubsystem::DeliverDemand(FName DemandId)
{
	const FYogDemand* Demand = Demands.Find(DemandId);
	if (!Demand)
	{
		return EYogDeliverResult::UnknownDemand;
	}
	FYogDemandStatus* Status = Statuses.Find(DemandId);
	if (!Status || Status->State != EYogDemandState::Active)
	{
		return EYogDeliverResult::NotActive;
	}

	UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(GetCurrentWorld());
	if (!Backpack)
	{
		return EYogDeliverResult::NoBackpack;
	}
	if (!Backpack->RemoveItems(Demand->Wants))
	{
		return EYogDeliverResult::MissingItems;
	}

	YogSmuggling::GiveItemsToPlayer(GetCurrentWorld(), Demand->Reward);
	if (UYogReputationSubsystem* Reputation = GetGameInstance()->GetSubsystem<UYogReputationSubsystem>())
	{
		Reputation->AddRep(Reputation->GetNpcFaction(Demand->Npc), Demand->RepReward);
		Reputation->AddTrust(Demand->Npc, Demand->TrustReward);
	}

	++Status->TimesCompleted;
	Status->DeadlineDay = 0;
	SetState(*Status, EYogDemandState::Completed);
	return EYogDeliverResult::Delivered;
}

int32 UYogDemandSubsystem::DeliverAllFor(FName Npc)
{
	int32 Delivered = 0;
	for (const FName& Id : DemandOrder)
	{
		if (Demands.FindChecked(Id).Npc == Npc && CanDeliver(Id) && DeliverDemand(Id) == EYogDeliverResult::Delivered)
		{
			++Delivered;
		}
	}
	return Delivered;
}

bool UYogDemandSubsystem::AbandonDemand(FName DemandId)
{
	if (GetDemandState(DemandId) != EYogDemandState::Active)
	{
		return false;
	}
	FailDemand(DemandId);
	return true;
}

void UYogDemandSubsystem::RefreshOffers()
{
	RollOffers(GetCurrentDay());
}

// ---- Internals ----

void UYogDemandSubsystem::RollOffers(int32 Day)
{
	LastRolledDay = Day;

	// Yesterday's unpinned offers go back to where they were before being offered.
	for (TPair<FName, FYogDemandStatus>& Pair : Statuses)
	{
		FYogDemandStatus& Status = Pair.Value;
		if (Status.State == EYogDemandState::Offered && !Status.bPinned)
		{
			Status.State = Status.TimesCompleted > 0 ? EYogDemandState::Completed : EYogDemandState::None;
		}
	}

	const UYogReputationSubsystem* Reputation = GetGameInstance()->GetSubsystem<UYogReputationSubsystem>();
	if (!Reputation)
	{
		OnOffersRefreshed.Broadcast();
		return;
	}

	for (const FName& Npc : Reputation->GetAllNpcIds())
	{
		const FYogNpcRow* NpcRow = Reputation->FindNpc(Npc);
		int32 FreeSlots = NpcRow ? NpcRow->MaxOffers : 0;

		TArray<const FYogDemand*> Pool;
		for (const FName& Id : DemandOrder)
		{
			const FYogDemand& Demand = Demands.FindChecked(Id);
			if (Demand.Npc != Npc)
			{
				continue;
			}
			if (GetDemandState(Id) == EYogDemandState::Offered)
			{
				--FreeSlots;
			}
			else if (Demand.Weight > KINDA_SMALL_NUMBER && IsEligibleForOffer(Demand))
			{
				Pool.Add(&Demand);
			}
		}

		while (FreeSlots > 0 && Pool.Num() > 0)
		{
			float TotalWeight = 0.f;
			for (const FYogDemand* Candidate : Pool)
			{
				TotalWeight += Candidate->Weight;
			}

			float Roll = FMath::FRand() * TotalWeight;
			int32 Picked = Pool.Num() - 1;
			for (int32 Index = 0; Index < Pool.Num(); ++Index)
			{
				Roll -= Pool[Index]->Weight;
				if (Roll <= 0.f)
				{
					Picked = Index;
					break;
				}
			}

			FYogDemandStatus& Status = Statuses.FindOrAdd(Pool[Picked]->DemandId);
			Status.DemandId = Pool[Picked]->DemandId;
			Status.bPinned = false;
			Status.State = EYogDemandState::Offered;
			Pool.RemoveAt(Picked);
			--FreeSlots;
		}
	}

	OnOffersRefreshed.Broadcast();
}

void UYogDemandSubsystem::ExpireOverdue(int32 Day)
{
	TArray<FName> Overdue;
	for (const TPair<FName, FYogDemandStatus>& Pair : Statuses)
	{
		const FYogDemandStatus& Status = Pair.Value;
		if (Status.State == EYogDemandState::Active && Status.DeadlineDay > 0 && Day > Status.DeadlineDay)
		{
			Overdue.Add(Pair.Key);
		}
	}
	for (const FName& Id : Overdue)
	{
		UE_LOG(LogYogSmuggling, Log, TEXT("Demand '%s' expired on day %d."), *Id.ToString(), Day);
		FailDemand(Id);
	}
}

void UYogDemandSubsystem::FailDemand(FName DemandId)
{
	const FYogDemand* Demand = Demands.Find(DemandId);
	FYogDemandStatus* Status = Statuses.Find(DemandId);
	if (!Demand || !Status)
	{
		return;
	}

	Status->DeadlineDay = 0;
	SetState(*Status, EYogDemandState::Failed);

	if (UYogReputationSubsystem* Reputation = GetGameInstance()->GetSubsystem<UYogReputationSubsystem>())
	{
		Reputation->AddRep(Reputation->GetNpcFaction(Demand->Npc), -Demand->FailRepPenalty);
		Reputation->AddTrust(Demand->Npc, -Demand->FailTrustPenalty);
	}
}

bool UYogDemandSubsystem::IsEligibleForOffer(const FYogDemand& Demand) const
{
	const FYogDemandStatus* Status = Statuses.Find(Demand.DemandId);
	if (Status && Status->State == EYogDemandState::Active)
	{
		return false;
	}
	if (!CanTakeAgain(Demand, Status))
	{
		return false;
	}

	if (const UYogReputationSubsystem* Reputation = GetGameInstance()->GetSubsystem<UYogReputationSubsystem>())
	{
		const FName Faction = Reputation->GetNpcFaction(Demand.Npc);
		if (!Faction.IsNone() && Reputation->GetRep(Faction) < Demand.MinRep)
		{
			return false;
		}
		if (Reputation->GetTrust(Demand.Npc) < Demand.MinTrust)
		{
			return false;
		}
	}

	return YogSmuggling::EvaluateConditions(GetCurrentWorld(), Demand.Npc, Demand.Conditions);
}

bool UYogDemandSubsystem::CanTakeAgain(const FYogDemand& Demand, const FYogDemandStatus* Status) const
{
	if (!Status)
	{
		return true;
	}
	switch (Status->State)
	{
	case EYogDemandState::None:
	case EYogDemandState::Offered:
		return true;
	case EYogDemandState::Completed:
	case EYogDemandState::Failed:
		return Demand.bRepeatable;
	case EYogDemandState::Active:
		return false;
	}
	return false;
}

void UYogDemandSubsystem::SetState(FYogDemandStatus& Status, EYogDemandState NewState)
{
	if (Status.State == NewState)
	{
		return;
	}
	Status.State = NewState;
	OnDemandStateChanged.Broadcast(Status.DemandId, NewState);
}
