#pragma once

#include "CoreMinimal.h"
#include "Smuggling/YogSmugglingTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "YogReputationSubsystem.generated.h"

class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FYogRepChangedSignature, FName, Faction, int32, NewRep, int32, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FYogTrustChangedSignature, FName, Npc, int32, NewTrust, int32, Delta);

/**
 * Faction reputation and personal NPC trust, plus the faction / NPC tables they are defined by
 * (Project Settings > Yog > Smuggling). Lives on the game instance so it survives level travel
 * and room streaming on the Ark.
 */
UCLASS()
class DEVKIT_API UYogReputationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MinTrust = -100;
	static constexpr int32 MaxTrust = 100;

	UFUNCTION(BlueprintPure, Category = "Reputation", meta = (WorldContext = "WorldContextObject"))
	static UYogReputationSubsystem* GetReputationSubsystem(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Re-reads both tables. Values of factions / NPCs already known are kept. */
	UFUNCTION(BlueprintCallable, Category = "Reputation")
	void ReloadTables();

	/** Back to every faction's StartRep and every NPC's StartTrust. */
	UFUNCTION(BlueprintCallable, Category = "Reputation")
	void ResetReputation();

	// ---- Faction rep ----

	UFUNCTION(BlueprintPure, Category = "Reputation")
	int32 GetRep(FName Faction) const;

	/** Clamped to the faction's MinRep .. MaxRep. Unknown factions are ignored with a warning. */
	UFUNCTION(BlueprintCallable, Category = "Reputation")
	void AddRep(FName Faction, int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "Reputation")
	void SetRep(FName Faction, int32 Value);

	// ---- NPC trust ----

	UFUNCTION(BlueprintPure, Category = "Reputation")
	int32 GetTrust(FName Npc) const;

	/** Clamped to MinTrust .. MaxTrust. */
	UFUNCTION(BlueprintCallable, Category = "Reputation")
	void AddTrust(FName Npc, int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "Reputation")
	void SetTrust(FName Npc, int32 Value);

	// ---- Table lookups ----

	UFUNCTION(BlueprintCallable, Category = "Reputation")
	bool FindFaction(FName Faction, FYogFactionRow& OutFaction) const;

	UFUNCTION(BlueprintCallable, Category = "Reputation")
	bool FindNpc(FName Npc, FYogNpcRow& OutNpc) const;

	const FYogNpcRow* FindNpc(FName Npc) const { return Npcs.Find(Npc); }

	/** None when the NPC is unknown or belongs to no faction. */
	UFUNCTION(BlueprintPure, Category = "Reputation")
	FName GetNpcFaction(FName Npc) const;

	/** Falls back to the id itself so a missing row still reads in the UI. */
	UFUNCTION(BlueprintPure, Category = "Reputation")
	FText GetNpcDisplayName(FName Npc) const;

	UFUNCTION(BlueprintPure, Category = "Reputation")
	TArray<FName> GetAllFactionIds() const;

	UFUNCTION(BlueprintPure, Category = "Reputation")
	TArray<FName> GetAllNpcIds() const;

	UPROPERTY(BlueprintAssignable, Category = "Reputation")
	FYogRepChangedSignature OnRepChanged;

	UPROPERTY(BlueprintAssignable, Category = "Reputation")
	FYogTrustChangedSignature OnTrustChanged;

private:
	void LoadFactions(UDataTable* Table);
	void LoadNpcs(UDataTable* Table);

	TMap<FName, FYogFactionRow> Factions;
	TMap<FName, FYogNpcRow> Npcs;
	TMap<FName, int32> RepValues;
	TMap<FName, int32> TrustValues;
};
