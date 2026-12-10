#include "Smuggling/YogSmugglingRules.h"

#include "Economy/YogRecipeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Inventory/YogGroundItemSubsystem.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Smuggling/YogConversationSubsystem.h"
#include "Smuggling/YogDemandSubsystem.h"
#include "Smuggling/YogReputationSubsystem.h"
#include "Story/StoryEngineSubsystem.h"
#include "Time/YogGameClockSubsystem.h"

namespace
{
	struct FSmugglingConditionHead
	{
		const TCHAR* Name;
		EYogConditionType Type;
		bool bKeyRequired;
		bool bKeyAllowed;
		bool bNumeric;
	};

	enum class ESmugglingKeyMode : uint8
	{
		None,
		Optional,
		Required,
	};

	struct FSmugglingEffectHead
	{
		const TCHAR* Name;
		EYogEffectType Type;
		ESmugglingKeyMode KeyMode;
		bool bTakesCount;
	};
}

static const FSmugglingConditionHead GSmugglingConditionHeads[] =
{
	{ TEXT("Rep"),          EYogConditionType::Rep,          true,  true,  true  },
	{ TEXT("Trust"),        EYogConditionType::Trust,        false, true,  true  },
	{ TEXT("Item"),         EYogConditionType::Item,         true,  true,  true  },
	{ TEXT("Flag"),         EYogConditionType::Flag,         true,  true,  false },
	{ TEXT("Day"),          EYogConditionType::Day,          false, false, true  },
	{ TEXT("Hour"),         EYogConditionType::Hour,         false, false, true  },
	{ TEXT("DemandActive"), EYogConditionType::DemandActive, true,  true,  false },
	{ TEXT("DemandDone"),   EYogConditionType::DemandDone,   true,  true,  false },
	{ TEXT("CanDeliver"),   EYogConditionType::CanDeliver,   false, true,  false },
	{ TEXT("HasOffers"),    EYogConditionType::HasOffers,    false, true,  false },
	{ TEXT("Contraband"),   EYogConditionType::Contraband,   false, false, false },
};

// Rep and Trust are parsed separately: they carry a signed delta instead of ':' parts.
static const FSmugglingEffectHead GSmugglingEffectHeads[] =
{
	{ TEXT("Give"),        EYogEffectType::Give,         ESmugglingKeyMode::Required, true  },
	{ TEXT("Take"),        EYogEffectType::Take,         ESmugglingKeyMode::Required, true  },
	{ TEXT("Flag"),        EYogEffectType::SetFlag,      ESmugglingKeyMode::Required, false },
	{ TEXT("ClearFlag"),   EYogEffectType::ClearFlag,    ESmugglingKeyMode::Required, false },
	{ TEXT("Offer"),       EYogEffectType::OfferDemand,  ESmugglingKeyMode::Required, false },
	{ TEXT("Accept"),      EYogEffectType::AcceptDemand, ESmugglingKeyMode::Required, false },
	{ TEXT("Deliver"),     EYogEffectType::Deliver,      ESmugglingKeyMode::Optional, false },
	{ TEXT("OpenDemands"), EYogEffectType::OpenDemands,  ESmugglingKeyMode::Optional, false },
	{ TEXT("Confiscate"),  EYogEffectType::Confiscate,   ESmugglingKeyMode::None,     false },
	{ TEXT("Event"),       EYogEffectType::Event,        ESmugglingKeyMode::Required, false },
};

static bool Smuggling_ParseInt(const FString& Text, int32& OutValue)
{
	const FString Trimmed = Text.TrimStartAndEnd();
	const int32 DigitsStart = (!Trimmed.IsEmpty() && (Trimmed[0] == TEXT('+') || Trimmed[0] == TEXT('-'))) ? 1 : 0;
	if (DigitsStart >= Trimmed.Len())
	{
		return false;
	}
	for (int32 Index = DigitsStart; Index < Trimmed.Len(); ++Index)
	{
		if (!FChar::IsDigit(Trimmed[Index]))
		{
			return false;
		}
	}
	const int32 Magnitude = FCString::Atoi(*Trimmed.Mid(DigitsStart));
	OutValue = Trimmed[0] == TEXT('-') ? -Magnitude : Magnitude;
	return true;
}

static bool Smuggling_IsRegisteredTag(const FString& TagName)
{
	return FGameplayTag::RequestGameplayTag(FName(*TagName), false).IsValid();
}

static void Smuggling_SplitEntries(const FString& Text, TArray<FString>& OutEntries)
{
	Text.ParseIntoArray(OutEntries, TEXT(";"), true);
	for (FString& Entry : OutEntries)
	{
		Entry.TrimStartAndEndInline();
	}
	OutEntries.RemoveAll([](const FString& Entry)
	{
		return Entry.IsEmpty();
	});
}

static bool Smuggling_ParseCondition(const FString& Entry, FYogCondition& OutCondition, FString& OutError)
{
	OutCondition = FYogCondition();
	FString Text = Entry.TrimStartAndEnd();
	if (Text.StartsWith(TEXT("!")))
	{
		OutCondition.bNegate = true;
		Text = Text.Mid(1).TrimStart();
	}

	int32 OpPos = INDEX_NONE;
	int32 OpLen = 0;
	EYogCompareOp Op = EYogCompareOp::IsTrue;
	for (int32 Index = 0; Index < Text.Len(); ++Index)
	{
		const TCHAR Char = Text[Index];
		const TCHAR NextChar = Index + 1 < Text.Len() ? Text[Index + 1] : TEXT('\0');
		const bool bFollowedByEquals = NextChar == TEXT('=');
		if (Char == TEXT('>'))
		{
			Op = bFollowedByEquals ? EYogCompareOp::GreaterEqual : EYogCompareOp::Greater;
		}
		else if (Char == TEXT('<'))
		{
			Op = bFollowedByEquals ? EYogCompareOp::LessEqual : EYogCompareOp::Less;
		}
		else if (Char == TEXT('='))
		{
			Op = EYogCompareOp::Equal;
		}
		else if (Char == TEXT('!') && bFollowedByEquals)
		{
			Op = EYogCompareOp::NotEqual;
		}
		else
		{
			continue;
		}
		OpPos = Index;
		OpLen = (bFollowedByEquals || Char == TEXT('!')) ? 2 : 1;
		break;
	}

	const FString Lhs = OpPos == INDEX_NONE ? Text : Text.Left(OpPos);
	const FString Rhs = OpPos == INDEX_NONE ? FString() : Text.Mid(OpPos + OpLen);
	FString Head;
	FString Key;
	if (!Lhs.Split(TEXT(":"), &Head, &Key))
	{
		Head = Lhs;
	}
	Head.TrimStartAndEndInline();
	Key.TrimStartAndEndInline();

	const FSmugglingConditionHead* Found = nullptr;
	for (const FSmugglingConditionHead& Candidate : GSmugglingConditionHeads)
	{
		if (Head.Equals(Candidate.Name, ESearchCase::IgnoreCase))
		{
			Found = &Candidate;
			break;
		}
	}
	if (!Found)
	{
		OutError = FString::Printf(TEXT("unknown condition '%s' in '%s'"), *Head, *Entry);
		return false;
	}
	if (Found->bKeyRequired && Key.IsEmpty())
	{
		OutError = FString::Printf(TEXT("'%s' needs a name, e.g. %s:Something"), *Entry, Found->Name);
		return false;
	}
	if (!Found->bKeyAllowed && !Key.IsEmpty())
	{
		OutError = FString::Printf(TEXT("'%s' takes no ':' name"), *Entry);
		return false;
	}

	OutCondition.Type = Found->Type;
	OutCondition.Key = Key.IsEmpty() ? NAME_None : FName(*Key);

	if (Found->bNumeric)
	{
		if (OpPos == INDEX_NONE)
		{
			if (Found->Type != EYogConditionType::Item)
			{
				OutError = FString::Printf(TEXT("'%s' needs a comparison, e.g. %s>=10"), *Entry, *Lhs.TrimStartAndEnd());
				return false;
			}
			OutCondition.Op = EYogCompareOp::GreaterEqual;
			OutCondition.Value = 1;
		}
		else
		{
			OutCondition.Op = Op;
			if (!Smuggling_ParseInt(Rhs, OutCondition.Value))
			{
				OutError = FString::Printf(TEXT("'%s' in '%s' is not a whole number"), *Rhs.TrimStartAndEnd(), *Entry);
				return false;
			}
		}
	}
	else if (OpPos != INDEX_NONE)
	{
		OutError = FString::Printf(TEXT("'%s' takes no comparison; prefix it with ! to negate"), *Entry);
		return false;
	}

	if (Found->Type == EYogConditionType::Flag && !Smuggling_IsRegisteredTag(Key))
	{
		OutError = FString::Printf(TEXT("flag '%s' is not a registered gameplay tag"), *Key);
		return false;
	}
	return true;
}

static bool Smuggling_ParseDeltaEffect(EYogEffectType Type, const TCHAR* HeadName, const FString& Rest, const FString& Entry, FYogEffect& OutEffect, FString& OutError)
{
	OutEffect.Type = Type;

	int32 SignPos = INDEX_NONE;
	for (int32 Index = Rest.Len() - 1; Index >= 0; --Index)
	{
		if (Rest[Index] == TEXT('+') || Rest[Index] == TEXT('-'))
		{
			SignPos = Index;
			break;
		}
	}
	if (SignPos == INDEX_NONE || !Smuggling_ParseInt(Rest.Mid(SignPos), OutEffect.Value))
	{
		OutError = FString::Printf(TEXT("'%s' needs a signed amount, e.g. %s:Name+5"), *Entry, HeadName);
		return false;
	}

	FString Key = Rest.Left(SignPos).TrimStartAndEnd();
	if (Key.StartsWith(TEXT(":")))
	{
		Key = Key.Mid(1).TrimStartAndEnd();
	}
	else if (!Key.IsEmpty())
	{
		OutError = FString::Printf(TEXT("expected ':' after %s in '%s'"), HeadName, *Entry);
		return false;
	}
	if (Type == EYogEffectType::Rep && Key.IsEmpty())
	{
		OutError = FString::Printf(TEXT("'%s' needs a faction, e.g. Rep:Syndicate+5"), *Entry);
		return false;
	}
	OutEffect.Key = Key.IsEmpty() ? NAME_None : FName(*Key);
	return true;
}

static bool Smuggling_ParseEffect(const FString& Entry, FYogEffect& OutEffect, FString& OutError)
{
	OutEffect = FYogEffect();
	const FString Text = Entry.TrimStartAndEnd();

	int32 HeadLen = 0;
	while (HeadLen < Text.Len() && FChar::IsAlpha(Text[HeadLen]))
	{
		++HeadLen;
	}
	const FString Head = Text.Left(HeadLen);
	const FString Rest = Text.Mid(HeadLen).TrimStartAndEnd();

	if (Head.Equals(TEXT("Rep"), ESearchCase::IgnoreCase))
	{
		return Smuggling_ParseDeltaEffect(EYogEffectType::Rep, TEXT("Rep"), Rest, Entry, OutEffect, OutError);
	}
	if (Head.Equals(TEXT("Trust"), ESearchCase::IgnoreCase))
	{
		return Smuggling_ParseDeltaEffect(EYogEffectType::Trust, TEXT("Trust"), Rest, Entry, OutEffect, OutError);
	}

	const FSmugglingEffectHead* Found = nullptr;
	for (const FSmugglingEffectHead& Candidate : GSmugglingEffectHeads)
	{
		if (Head.Equals(Candidate.Name, ESearchCase::IgnoreCase))
		{
			Found = &Candidate;
			break;
		}
	}
	if (!Found)
	{
		OutError = FString::Printf(TEXT("unknown effect '%s' in '%s'"), *Head, *Entry);
		return false;
	}

	TArray<FString> Parts;
	if (!Rest.IsEmpty())
	{
		if (!Rest.StartsWith(TEXT(":")))
		{
			OutError = FString::Printf(TEXT("unexpected '%s' after %s"), *Rest, Found->Name);
			return false;
		}
		Rest.Mid(1).ParseIntoArray(Parts, TEXT(":"), false);
		for (FString& Part : Parts)
		{
			Part.TrimStartAndEndInline();
		}
	}

	const FString Key = Parts.Num() > 0 ? Parts[0] : FString();
	const int32 MaxParts = Found->bTakesCount ? 2 : (Found->KeyMode == ESmugglingKeyMode::None ? 0 : 1);
	if (Parts.Num() > MaxParts)
	{
		OutError = FString::Printf(TEXT("too many ':' parts in '%s'"), *Entry);
		return false;
	}
	if (Found->KeyMode == ESmugglingKeyMode::Required && Key.IsEmpty())
	{
		OutError = FString::Printf(TEXT("'%s' needs a name, e.g. %s:Something"), *Entry, Found->Name);
		return false;
	}

	OutEffect.Type = Found->Type;
	OutEffect.Key = Key.IsEmpty() ? NAME_None : FName(*Key);

	if (Found->bTakesCount)
	{
		OutEffect.Value = 1;
		if (Parts.Num() == 2 && (!Smuggling_ParseInt(Parts[1], OutEffect.Value) || OutEffect.Value < 1))
		{
			OutError = FString::Printf(TEXT("count '%s' in '%s' must be a whole number >= 1"), *Parts[1], *Entry);
			return false;
		}
	}

	const bool bIsFlag = Found->Type == EYogEffectType::SetFlag || Found->Type == EYogEffectType::ClearFlag;
	if (bIsFlag && !Smuggling_IsRegisteredTag(Key))
	{
		OutError = FString::Printf(TEXT("flag '%s' is not a registered gameplay tag"), *Key);
		return false;
	}
	return true;
}

static bool Smuggling_Compare(int32 Lhs, EYogCompareOp Op, int32 Rhs)
{
	switch (Op)
	{
	case EYogCompareOp::GreaterEqual: return Lhs >= Rhs;
	case EYogCompareOp::Greater:      return Lhs > Rhs;
	case EYogCompareOp::LessEqual:    return Lhs <= Rhs;
	case EYogCompareOp::Less:         return Lhs < Rhs;
	case EYogCompareOp::Equal:        return Lhs == Rhs;
	case EYogCompareOp::NotEqual:     return Lhs != Rhs;
	case EYogCompareOp::IsTrue:       return Lhs != 0;
	}
	return false;
}

static UWorld* Smuggling_GetWorld(const UObject* WorldContextObject)
{
	return GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
}

static UStoryEngineSubsystem* Smuggling_GetStory(const UObject* WorldContextObject)
{
	const UWorld* World = Smuggling_GetWorld(WorldContextObject);
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UStoryEngineSubsystem>() : nullptr;
}

// ---- Parsing ----

bool YogSmuggling::ParseConditions(const FString& Text, TArray<FYogCondition>& OutConditions, FString& OutError)
{
	OutConditions.Reset();
	TArray<FString> Entries;
	Smuggling_SplitEntries(Text, Entries);
	for (const FString& Entry : Entries)
	{
		FYogCondition Condition;
		if (!Smuggling_ParseCondition(Entry, Condition, OutError))
		{
			return false;
		}
		OutConditions.Add(Condition);
	}
	return true;
}

bool YogSmuggling::ParseEffects(const FString& Text, TArray<FYogEffect>& OutEffects, FString& OutError)
{
	OutEffects.Reset();
	TArray<FString> Entries;
	Smuggling_SplitEntries(Text, Entries);
	for (const FString& Entry : Entries)
	{
		FYogEffect Effect;
		if (!Smuggling_ParseEffect(Entry, Effect, OutError))
		{
			return false;
		}
		OutEffects.Add(Effect);
	}
	return true;
}

FName YogSmuggling::ResolveNpc(FName Key, FName ContextNpc)
{
	static const FName SelfName(TEXT("Self"));
	return (Key.IsNone() || Key == SelfName) ? ContextNpc : Key;
}

// ---- Evaluation ----

bool YogSmuggling::EvaluateConditions(const UObject* WorldContextObject, FName ContextNpc, const TArray<FYogCondition>& Conditions)
{
	for (const FYogCondition& Condition : Conditions)
	{
		if (!EvaluateCondition(WorldContextObject, ContextNpc, Condition))
		{
			return false;
		}
	}
	return true;
}

bool YogSmuggling::EvaluateCondition(const UObject* WorldContextObject, FName ContextNpc, const FYogCondition& Condition)
{
	bool bResult = false;
	switch (Condition.Type)
	{
	case EYogConditionType::Rep:
	{
		const UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(WorldContextObject);
		bResult = Smuggling_Compare(Reputation ? Reputation->GetRep(Condition.Key) : 0, Condition.Op, Condition.Value);
		break;
	}
	case EYogConditionType::Trust:
	{
		const UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(WorldContextObject);
		const FName Npc = ResolveNpc(Condition.Key, ContextNpc);
		bResult = Smuggling_Compare(Reputation ? Reputation->GetTrust(Npc) : 0, Condition.Op, Condition.Value);
		break;
	}
	case EYogConditionType::Item:
	{
		const UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(WorldContextObject);
		bResult = Smuggling_Compare(Backpack ? Backpack->GetCount(Condition.Key) : 0, Condition.Op, Condition.Value);
		break;
	}
	case EYogConditionType::Flag:
	{
		const UStoryEngineSubsystem* Story = Smuggling_GetStory(WorldContextObject);
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Condition.Key, false);
		bResult = Story && Tag.IsValid() && Story->HasStoryFlag(Tag, EStoryFlagScope::Save);
		break;
	}
	case EYogConditionType::Day:
	{
		const UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(WorldContextObject);
		bResult = Smuggling_Compare(Clock ? Clock->GetCurrentDay() : 1, Condition.Op, Condition.Value);
		break;
	}
	case EYogConditionType::Hour:
	{
		const UYogGameClockSubsystem* Clock = UYogGameClockSubsystem::GetGameClock(WorldContextObject);
		bResult = Smuggling_Compare(Clock ? Clock->GetHour() : 0, Condition.Op, Condition.Value);
		break;
	}
	case EYogConditionType::DemandActive:
	{
		const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(WorldContextObject);
		bResult = Demands && Demands->GetDemandState(Condition.Key) == EYogDemandState::Active;
		break;
	}
	case EYogConditionType::DemandDone:
	{
		const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(WorldContextObject);
		bResult = Demands && Demands->GetTimesCompleted(Condition.Key) > 0;
		break;
	}
	case EYogConditionType::CanDeliver:
	{
		const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(WorldContextObject);
		bResult = Demands && Demands->HasDeliverable(ResolveNpc(Condition.Key, ContextNpc));
		break;
	}
	case EYogConditionType::HasOffers:
	{
		const UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(WorldContextObject);
		bResult = Demands && !Demands->GetOffers(ResolveNpc(Condition.Key, ContextNpc)).IsEmpty();
		break;
	}
	case EYogConditionType::Contraband:
	{
		bResult = PlayerHasContraband(WorldContextObject);
		break;
	}
	}
	return Condition.bNegate ? !bResult : bResult;
}

// ---- Effects ----

void YogSmuggling::ApplyEffects(const UObject* WorldContextObject, FName ContextNpc, const TArray<FYogEffect>& Effects, FYogEffectSignals& OutSignals)
{
	UYogReputationSubsystem* Reputation = UYogReputationSubsystem::GetReputationSubsystem(WorldContextObject);
	UYogDemandSubsystem* Demands = UYogDemandSubsystem::GetDemandSubsystem(WorldContextObject);

	for (const FYogEffect& Effect : Effects)
	{
		switch (Effect.Type)
		{
		case EYogEffectType::Rep:
			if (Reputation)
			{
				Reputation->AddRep(Effect.Key, Effect.Value);
			}
			break;
		case EYogEffectType::Trust:
			if (Reputation)
			{
				Reputation->AddTrust(ResolveNpc(Effect.Key, ContextNpc), Effect.Value);
			}
			break;
		case EYogEffectType::Give:
		{
			FYogItemAmount Amount;
			Amount.Item = Effect.Key;
			Amount.Count = Effect.Value;
			GiveItemsToPlayer(WorldContextObject, { Amount });
			break;
		}
		case EYogEffectType::Take:
		{
			UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(WorldContextObject);
			if (!Backpack || !Backpack->RemoveItem(Effect.Key, Effect.Value))
			{
				UE_LOG(LogYogSmuggling, Warning, TEXT("Take:%s:%d skipped, the backpack does not hold that many. Gate the line with Item:%s>=%d."),
					*Effect.Key.ToString(), Effect.Value, *Effect.Key.ToString(), Effect.Value);
			}
			break;
		}
		case EYogEffectType::SetFlag:
		case EYogEffectType::ClearFlag:
		{
			UStoryEngineSubsystem* Story = Smuggling_GetStory(WorldContextObject);
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Effect.Key, false);
			if (Story && Tag.IsValid())
			{
				Story->SetStoryFlag(Tag, EStoryFlagScope::Save, Effect.Type == EYogEffectType::SetFlag);
			}
			break;
		}
		case EYogEffectType::OfferDemand:
			if (Demands)
			{
				Demands->OfferDemand(Effect.Key);
			}
			break;
		case EYogEffectType::AcceptDemand:
			if (Demands)
			{
				Demands->AcceptDemand(Effect.Key);
			}
			break;
		case EYogEffectType::Deliver:
			if (Demands)
			{
				if (Effect.Key.IsNone())
				{
					Demands->DeliverAllFor(ContextNpc);
				}
				else
				{
					Demands->DeliverDemand(Effect.Key);
				}
			}
			break;
		case EYogEffectType::OpenDemands:
			OutSignals.OpenDemandsNpc = ResolveNpc(Effect.Key, ContextNpc);
			break;
		case EYogEffectType::Confiscate:
			ConfiscateContraband(WorldContextObject);
			break;
		case EYogEffectType::Event:
			OutSignals.Events.Add(Effect.Key);
			break;
		}
	}
}

void YogSmuggling::GiveItemsToPlayer(const UObject* WorldContextObject, const TArray<FYogItemAmount>& Items)
{
	TArray<FYogItemAmount> Leftover;
	if (UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(WorldContextObject))
	{
		Backpack->AddItems(Items, Leftover);
	}
	else
	{
		Leftover = Items;
	}
	if (Leftover.IsEmpty())
	{
		return;
	}

	const UWorld* World = Smuggling_GetWorld(WorldContextObject);
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UYogGroundItemSubsystem* Ground = UYogGroundItemSubsystem::GetGroundItems(WorldContextObject);
	for (const FYogItemAmount& Amount : Leftover)
	{
		if (Pawn && Ground)
		{
			Ground->DropItem(Amount.Item, Amount.Count, Pawn->GetActorLocation(), Pawn);
		}
		else
		{
			UE_LOG(LogYogSmuggling, Warning, TEXT("Lost %d x %s: no backpack room and nowhere to drop it."), Amount.Count, *Amount.Item.ToString());
		}
	}
}

int32 YogSmuggling::ConfiscateContraband(const UObject* WorldContextObject)
{
	UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(WorldContextObject);
	const UYogRecipeSubsystem* Recipes = UYogRecipeSubsystem::GetRecipeSubsystem(WorldContextObject);
	if (!Backpack || !Recipes)
	{
		return 0;
	}

	TMap<FName, int32> Totals;
	for (int32 SlotIndex = 0; SlotIndex < Backpack->GetSlotCount(); ++SlotIndex)
	{
		const FYogItemStack Stack = Backpack->GetSlot(SlotIndex);
		if (!Stack.IsEmpty() && Recipes->IsContraband(Stack.Item))
		{
			Totals.FindOrAdd(Stack.Item) += Stack.Count;
		}
	}

	int32 Taken = 0;
	for (const TPair<FName, int32>& Pair : Totals)
	{
		if (Backpack->RemoveItem(Pair.Key, Pair.Value))
		{
			Taken += Pair.Value;
		}
	}
	return Taken;
}

bool YogSmuggling::PlayerHasContraband(const UObject* WorldContextObject)
{
	const UYogItemBackpackComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(WorldContextObject);
	const UYogRecipeSubsystem* Recipes = UYogRecipeSubsystem::GetRecipeSubsystem(WorldContextObject);
	if (!Backpack || !Recipes)
	{
		return false;
	}
	for (int32 SlotIndex = 0; SlotIndex < Backpack->GetSlotCount(); ++SlotIndex)
	{
		const FYogItemStack Stack = Backpack->GetSlot(SlotIndex);
		if (!Stack.IsEmpty() && Recipes->IsContraband(Stack.Item))
		{
			return true;
		}
	}
	return false;
}

// ---- Blueprint / Lua ----

bool UYogSmugglingLibrary::CheckConditions(const UObject* WorldContextObject, const FString& Conditions, FName ContextNpc)
{
	TArray<FYogCondition> Parsed;
	FString Error;
	if (!YogSmuggling::ParseConditions(Conditions, Parsed, Error))
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("CheckConditions('%s'): %s"), *Conditions, *Error);
		return false;
	}
	return YogSmuggling::EvaluateConditions(WorldContextObject, ContextNpc, Parsed);
}

bool UYogSmugglingLibrary::RunEffects(const UObject* WorldContextObject, const FString& Effects, FName ContextNpc)
{
	TArray<FYogEffect> Parsed;
	FString Error;
	if (!YogSmuggling::ParseEffects(Effects, Parsed, Error))
	{
		UE_LOG(LogYogSmuggling, Error, TEXT("RunEffects('%s'): %s"), *Effects, *Error);
		return false;
	}

	FYogEffectSignals Signals;
	YogSmuggling::ApplyEffects(WorldContextObject, ContextNpc, Parsed, Signals);

	UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(WorldContextObject);
	if (Conversation)
	{
		for (const FName& EventName : Signals.Events)
		{
			Conversation->OnConversationEvent.Broadcast(EventName, ContextNpc);
		}
		if (!Signals.OpenDemandsNpc.IsNone())
		{
			Conversation->OpenDemandBoard(Signals.OpenDemandsNpc);
		}
	}
	return true;
}
