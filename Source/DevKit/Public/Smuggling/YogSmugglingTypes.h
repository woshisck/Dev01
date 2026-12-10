#pragma once

#include "CoreMinimal.h"
#include "Economy/YogEconomyTypes.h"
#include "Engine/DataTable.h"
#include "YogSmugglingTypes.generated.h"

class UTexture2D;

DEVKIT_API DECLARE_LOG_CATEGORY_EXTERN(LogYogSmuggling, Log, All);

// ---------------------------------------------------------------------------------------------
// Conditions and effects
//
// Dialogue and demand tables write their rules as short text so they survive a CSV / Excel round
// trip. Entries are separated by ';'. The grammar is documented in
// Docs/BuildMode/Guides/Smuggling_Guide.md; YogSmuggling::ParseConditions / ParseEffects turn it
// into the structs below once at load time.
// ---------------------------------------------------------------------------------------------

UENUM(BlueprintType)
enum class EYogConditionType : uint8
{
	Rep,
	Trust,
	Item,
	Flag,
	Day,
	Hour,
	DemandActive,
	DemandDone,
	CanDeliver,
	HasOffers,
	Contraband,
};

UENUM(BlueprintType)
enum class EYogCompareOp : uint8
{
	IsTrue,
	GreaterEqual,
	Greater,
	LessEqual,
	Less,
	Equal,
	NotEqual,
};

USTRUCT(BlueprintType)
struct DEVKIT_API FYogCondition
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	EYogConditionType Type = EYogConditionType::Flag;

	/** Faction, NPC, item, flag tag or demand id, depending on Type. None / Self = the context NPC. */
	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	FName Key;

	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	EYogCompareOp Op = EYogCompareOp::IsTrue;

	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	int32 Value = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	bool bNegate = false;
};

UENUM(BlueprintType)
enum class EYogEffectType : uint8
{
	Rep,
	Trust,
	Give,
	Take,
	SetFlag,
	ClearFlag,
	OfferDemand,
	AcceptDemand,
	Deliver,
	OpenDemands,
	Confiscate,
	Event,
};

USTRUCT(BlueprintType)
struct DEVKIT_API FYogEffect
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	EYogEffectType Type = EYogEffectType::Event;

	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	FName Key;

	/** Rep / trust delta, or item count. */
	UPROPERTY(BlueprintReadOnly, Category = "Smuggling")
	int32 Value = 0;
};

// ---------------------------------------------------------------------------------------------
// Reputation tables
// ---------------------------------------------------------------------------------------------

/** Faction table row. The row name is the faction id ("Syndicate", "Security", ...). */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogFactionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Faction")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Faction")
	int32 StartRep = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Faction")
	int32 MinRep = -100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Faction")
	int32 MaxRep = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Faction", meta = (MultiLine = "true"))
	FString Notes;
};

/** NPC table row. The row name is the NPC id that AYogNpcCharacter, demands and dialogue refer to. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogNpcRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	FText DisplayName;

	/** Delivering this NPC's demands moves this faction's rep. None = personal trust only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	FName Faction;

	/** Conversation id in the dialogue table started when the player talks to this NPC. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	FName Conversation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	TSoftObjectPtr<UTexture2D> Portrait;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	int32 StartTrust = 0;

	/** Demands this NPC posts each game day (pinned story offers count toward it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC", meta = (ClampMin = "0"))
	int32 MaxOffers = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC", meta = (MultiLine = "true"))
	FString Notes;
};

// ---------------------------------------------------------------------------------------------
// Demands
// ---------------------------------------------------------------------------------------------

/** Demand table row. The row name is the demand id. Item lists use the recipe format "Spice:3; Food". */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogDemandRow : public FTableRowBase
{
	GENERATED_BODY()

	/** NPC id that posts the demand and takes the delivery. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	FName Npc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand", meta = (MultiLine = "true"))
	FText Description;

	/** Taken from the item backpack on delivery. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	FString Wants;

	/** Put into the item backpack on delivery; whatever does not fit drops at the player's feet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	FString Reward;

	/** Added to the NPC's faction on delivery. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	int32 RepReward = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	int32 TrustReward = 2;

	/** Subtracted from the NPC's faction when the demand expires or is abandoned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	int32 FailRepPenalty = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	int32 FailTrustPenalty = 2;

	/** Only offered while the NPC's faction rep is at least this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand|Gate")
	int32 MinRep = -100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand|Gate")
	int32 MinTrust = -100;

	/** Extra condition text that must pass for the demand to be offered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand|Gate")
	FString Condition;

	/** Game days to deliver, counting the day it was accepted (1 = before midnight). 0 = no deadline. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand", meta = (ClampMin = "0"))
	int32 DurationDays = 2;

	/** Chance weight in the daily offer roll. 0 = never rolled; only an Offer:<id> effect posts it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** May be offered again after it was completed or failed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand")
	bool bRepeatable = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demand", meta = (MultiLine = "true"))
	FString Notes;

	virtual void OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems) override;
};

/** A demand row with its text parsed. This is what gameplay code and the demand board work with. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogDemand
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	FName DemandId;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	FName Npc;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	TArray<FYogItemAmount> Wants;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	TArray<FYogItemAmount> Reward;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 RepReward = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 TrustReward = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 FailRepPenalty = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 FailTrustPenalty = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 MinRep = -100;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 MinTrust = -100;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	TArray<FYogCondition> Conditions;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 DurationDays = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	float Weight = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	bool bRepeatable = false;

	/** True when any wanted item is flagged contraband in the item table. */
	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	bool bContraband = false;
};

UENUM(BlueprintType)
enum class EYogDemandState : uint8
{
	None,
	Offered,
	Active,
	Completed,
	Failed,
};

UENUM(BlueprintType)
enum class EYogDeliverResult : uint8
{
	Delivered,
	UnknownDemand,
	NotActive,
	MissingItems,
	NoBackpack,
};

/** Runtime progress of one demand. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogDemandStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	FName DemandId;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	EYogDemandState State = EYogDemandState::None;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 AcceptedDay = 0;

	/** Last game day the delivery is accepted on. 0 = no deadline. */
	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 DeadlineDay = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	int32 TimesCompleted = 0;

	/** Posted by an Offer:<id> effect; survives the daily re-roll until accepted. */
	UPROPERTY(BlueprintReadOnly, Category = "Demand")
	bool bPinned = false;
};

// ---------------------------------------------------------------------------------------------
// Dialogue
// ---------------------------------------------------------------------------------------------

UENUM(BlueprintType)
enum class EYogDialogueRowType : uint8
{
	/** Start point of a conversation. The first Entry (table order) whose Condition passes wins. */
	Entry,
	/** One spoken line. Choices attach to it through their Parent column. */
	Line,
	/** A player answer under the Line named in Parent. Hidden while its Condition fails. */
	Choice,
};

/**
 * Dialogue table row. The row name is the node id. Rows of one conversation share Conversation;
 * order inside the table decides Entry priority and Choice order.
 */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Conversation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	EYogDialogueRowType Type = EYogDialogueRowType::Line;

	/** Choice rows only: the Line this answer belongs to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Parent;

	/** Line rows only: empty / Self = the NPC being talked to, Player, Narrator, or another NPC id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = "true"))
	FText Text;

	/** Node shown after this one (after the line is read / the choice is picked). Empty or End = close. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Next;

	/** Entry: must pass to start here. Line: when it fails the line is skipped straight to Next. Choice: hidden while it fails. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FString Condition;

	/** Run when the entry is taken, the line is shown, or the choice is picked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FString Effects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = "true"))
	FString Notes;

	virtual void OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems) override;
};

USTRUCT(BlueprintType)
struct DEVKIT_API FYogDialogueChoice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName ChoiceId;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText Text;
};

/** What the conversation widget draws for the current line. */
USTRUCT(BlueprintType)
struct DEVKIT_API FYogDialogueNode
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName NodeId;

	/** NPC id, "Player" or "Narrator". */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName SpeakerId;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText SpeakerName;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	TSoftObjectPtr<UTexture2D> Portrait;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText Text;

	/** Visible answers in table order. Empty = Advance moves on. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	TArray<FYogDialogueChoice> Choices;

	/** No answers and nothing after this line: Advance closes the conversation. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	bool bEndsConversation = false;
};
