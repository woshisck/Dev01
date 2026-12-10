#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Smuggling/YogSmugglingTypes.h"
#include "YogSmugglingRules.generated.h"

/** Side effects an effect list asks its caller to perform (the rules layer owns no UI). */
struct DEVKIT_API FYogEffectSignals
{
	/** NPC whose demand board an OpenDemands effect asked for. None = no request. */
	FName OpenDemandsNpc;
	TArray<FName> Events;
};

namespace YogSmuggling
{
	/** "Rep:Syndicate>=20; !Flag:Story.Smuggle.MetVex; Item:Spice>=3". Empty text = no conditions. */
	DEVKIT_API bool ParseConditions(const FString& Text, TArray<FYogCondition>& OutConditions, FString& OutError);

	/** "Rep:Syndicate+5; Trust+2; Give:Credits:50; OpenDemands". Empty text = no effects. */
	DEVKIT_API bool ParseEffects(const FString& Text, TArray<FYogEffect>& OutEffects, FString& OutError);

	/** All conditions must pass. ContextNpc fills in Trust / CanDeliver / HasOffers without a key. */
	DEVKIT_API bool EvaluateConditions(const UObject* WorldContextObject, FName ContextNpc, const TArray<FYogCondition>& Conditions);

	DEVKIT_API bool EvaluateCondition(const UObject* WorldContextObject, FName ContextNpc, const FYogCondition& Condition);

	DEVKIT_API void ApplyEffects(const UObject* WorldContextObject, FName ContextNpc, const TArray<FYogEffect>& Effects, FYogEffectSignals& OutSignals);

	/** Into the item backpack; what does not fit is dropped at the player pawn's feet. */
	DEVKIT_API void GiveItemsToPlayer(const UObject* WorldContextObject, const TArray<FYogItemAmount>& Items);

	/** Removes every contraband stack from the item backpack. Returns how many items were taken. */
	DEVKIT_API int32 ConfiscateContraband(const UObject* WorldContextObject);

	DEVKIT_API bool PlayerHasContraband(const UObject* WorldContextObject);

	/** None and "Self" mean ContextNpc. */
	DEVKIT_API FName ResolveNpc(FName Key, FName ContextNpc);
}

/** Lets Blueprint and Lua use the same condition / effect text the tables use. */
UCLASS()
class DEVKIT_API UYogSmugglingLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** False on a parse error (logged) as well as on a failing condition. */
	UFUNCTION(BlueprintCallable, Category = "Smuggling", meta = (WorldContext = "WorldContextObject"))
	static bool CheckConditions(const UObject* WorldContextObject, const FString& Conditions, FName ContextNpc);

	/** Runs the effects. OpenDemands opens the demand board for ContextNpc; Event:<name> is broadcast by the conversation subsystem. */
	UFUNCTION(BlueprintCallable, Category = "Smuggling", meta = (WorldContext = "WorldContextObject"))
	static bool RunEffects(const UObject* WorldContextObject, const FString& Effects, FName ContextNpc);
};
