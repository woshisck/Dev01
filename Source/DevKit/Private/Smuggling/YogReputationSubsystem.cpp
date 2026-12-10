#include "Smuggling/YogReputationSubsystem.h"

#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "System/YogSettings.h"

UYogReputationSubsystem* UYogReputationSubsystem::GetReputationSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UYogReputationSubsystem>() : nullptr;
}

void UYogReputationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReloadTables();
}

void UYogReputationSubsystem::ReloadTables()
{
	Factions.Reset();
	Npcs.Reset();

	const UYogSettings* Settings = UYogSettings::Get();
	if (!Settings)
	{
		return;
	}
	LoadFactions(Settings->FactionTable.LoadSynchronous());
	LoadNpcs(Settings->NpcTable.LoadSynchronous());

	for (const TPair<FName, FYogFactionRow>& Pair : Factions)
	{
		if (!RepValues.Contains(Pair.Key))
		{
			RepValues.Add(Pair.Key, FMath::Clamp(Pair.Value.StartRep, Pair.Value.MinRep, Pair.Value.MaxRep));
		}
	}
	for (const TPair<FName, FYogNpcRow>& Pair : Npcs)
	{
		if (!TrustValues.Contains(Pair.Key))
		{
			TrustValues.Add(Pair.Key, FMath::Clamp(Pair.Value.StartTrust, MinTrust, MaxTrust));
		}
		if (!Pair.Value.Faction.IsNone() && !Factions.Contains(Pair.Value.Faction))
		{
			UE_LOG(LogYogSmuggling, Warning, TEXT("NPC '%s' belongs to faction '%s', which is not in the faction table."),
				*Pair.Key.ToString(), *Pair.Value.Faction.ToString());
		}
	}

	UE_LOG(LogYogSmuggling, Log, TEXT("Loaded %d faction(s), %d NPC(s)."), Factions.Num(), Npcs.Num());
}

void UYogReputationSubsystem::LoadFactions(UDataTable* Table)
{
	if (!Table)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("No FactionTable set in Project Settings > Yog > Smuggling."));
		return;
	}
	if (Table->GetRowStruct() != FYogFactionRow::StaticStruct())
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("FactionTable %s does not use FYogFactionRow."), *GetNameSafe(Table));
		return;
	}
	Table->ForeachRow<FYogFactionRow>(TEXT("YogFactions"), [this](const FName& RowName, const FYogFactionRow& Row)
	{
		FYogFactionRow Copy = Row;
		if (Copy.MinRep > Copy.MaxRep)
		{
			Swap(Copy.MinRep, Copy.MaxRep);
		}
		Factions.Add(RowName, Copy);
	});
}

void UYogReputationSubsystem::LoadNpcs(UDataTable* Table)
{
	if (!Table)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("No NpcTable set in Project Settings > Yog > Smuggling."));
		return;
	}
	if (Table->GetRowStruct() != FYogNpcRow::StaticStruct())
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("NpcTable %s does not use FYogNpcRow."), *GetNameSafe(Table));
		return;
	}
	Table->ForeachRow<FYogNpcRow>(TEXT("YogNpcs"), [this](const FName& RowName, const FYogNpcRow& Row)
	{
		Npcs.Add(RowName, Row);
	});
}

void UYogReputationSubsystem::ResetReputation()
{
	RepValues.Reset();
	TrustValues.Reset();
	ReloadTables();
}

// ---- Faction rep ----

int32 UYogReputationSubsystem::GetRep(FName Faction) const
{
	const int32* Value = RepValues.Find(Faction);
	return Value ? *Value : 0;
}

void UYogReputationSubsystem::AddRep(FName Faction, int32 Delta)
{
	if (Delta == 0 || Faction.IsNone())
	{
		return;
	}
	SetRep(Faction, GetRep(Faction) + Delta);
}

void UYogReputationSubsystem::SetRep(FName Faction, int32 Value)
{
	const FYogFactionRow* Row = Factions.Find(Faction);
	if (!Row)
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("Rep change for unknown faction '%s' ignored."), *Faction.ToString());
		return;
	}
	const int32 Old = GetRep(Faction);
	const int32 New = FMath::Clamp(Value, Row->MinRep, Row->MaxRep);
	if (New == Old)
	{
		return;
	}
	RepValues.Add(Faction, New);
	OnRepChanged.Broadcast(Faction, New, New - Old);
}

// ---- NPC trust ----

int32 UYogReputationSubsystem::GetTrust(FName Npc) const
{
	const int32* Value = TrustValues.Find(Npc);
	return Value ? *Value : 0;
}

void UYogReputationSubsystem::AddTrust(FName Npc, int32 Delta)
{
	if (Delta == 0 || Npc.IsNone())
	{
		return;
	}
	SetTrust(Npc, GetTrust(Npc) + Delta);
}

void UYogReputationSubsystem::SetTrust(FName Npc, int32 Value)
{
	if (Npc.IsNone())
	{
		return;
	}
	if (!Npcs.Contains(Npc))
	{
		UE_LOG(LogYogSmuggling, Warning, TEXT("Trust change for '%s', which is not in the NPC table."), *Npc.ToString());
	}
	const int32 Old = GetTrust(Npc);
	const int32 New = FMath::Clamp(Value, MinTrust, MaxTrust);
	if (New == Old)
	{
		return;
	}
	TrustValues.Add(Npc, New);
	OnTrustChanged.Broadcast(Npc, New, New - Old);
}

// ---- Table lookups ----

bool UYogReputationSubsystem::FindFaction(FName Faction, FYogFactionRow& OutFaction) const
{
	const FYogFactionRow* Found = Factions.Find(Faction);
	if (!Found)
	{
		return false;
	}
	OutFaction = *Found;
	return true;
}

bool UYogReputationSubsystem::FindNpc(FName Npc, FYogNpcRow& OutNpc) const
{
	const FYogNpcRow* Found = Npcs.Find(Npc);
	if (!Found)
	{
		return false;
	}
	OutNpc = *Found;
	return true;
}

FName UYogReputationSubsystem::GetNpcFaction(FName Npc) const
{
	const FYogNpcRow* Found = Npcs.Find(Npc);
	return Found ? Found->Faction : NAME_None;
}

FText UYogReputationSubsystem::GetNpcDisplayName(FName Npc) const
{
	const FYogNpcRow* Found = Npcs.Find(Npc);
	if (Found && !Found->DisplayName.IsEmpty())
	{
		return Found->DisplayName;
	}
	return FText::FromName(Npc);
}

TArray<FName> UYogReputationSubsystem::GetAllFactionIds() const
{
	TArray<FName> Ids;
	Factions.GetKeys(Ids);
	return Ids;
}

TArray<FName> UYogReputationSubsystem::GetAllNpcIds() const
{
	TArray<FName> Ids;
	Npcs.GetKeys(Ids);
	return Ids;
}
