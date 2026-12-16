#include "Inventory/YogItemBackpackComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "System/YogSettings.h"

UYogItemBackpackComponent::UYogItemBackpackComponent()
{
	Columns = 25;
	Rows = 10;
	DisplayName = NSLOCTEXT("YogItemBackpack", "DisplayName", "Backpack");
}

static UYogItemBackpackComponent* YogBackpack_FindOn(const AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	TInlineComponentArray<UYogItemBackpackComponent*> Candidates;
	Actor->GetComponents(Candidates);
	for (UYogItemBackpackComponent* Candidate : Candidates)
	{
		if (Candidate->IsPlayerBackpack())
		{
			return Candidate;
		}
	}
	return nullptr;
}

UYogItemBackpackComponent* UYogItemBackpackComponent::FindOnPlayer(const AController* Controller, const APawn* Pawn)
{
	if (!Pawn && Controller)
	{
		Pawn = Controller->GetPawn();
	}
	if (UYogItemBackpackComponent* Found = YogBackpack_FindOn(Pawn))
	{
		return Found;
	}
	if (UYogItemBackpackComponent* Found = YogBackpack_FindOn(Controller))
	{
		return Found;
	}
	const APlayerState* PlayerState = Controller ? Controller->PlayerState.Get() : (Pawn ? Pawn->GetPlayerState() : nullptr);
	return YogBackpack_FindOn(PlayerState);
}

UYogItemBackpackComponent* UYogItemBackpackComponent::GetPlayerBackpack(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? FindOnPlayer(PC, PC->GetPawn()) : nullptr;
}

void UYogItemBackpackComponent::BeginPlay()
{
	Super::BeginPlay();

	const UYogSettings* Settings = UYogSettings::Get();
	if (!bSeedStartingStock || !Settings || Settings->StartingStock.IsEmpty())
	{
		return;
	}

	TArray<FYogItemAmount> Starting;
	FString Error;
	if (!YogEconomy::ParseItemList(Settings->StartingStock, Starting, Error))
	{
		UE_LOG(LogTemp, Error, TEXT("[Backpack] StartingStock ignored: %s"), *Error);
		return;
	}
	TArray<FYogItemAmount> Leftover;
	if (!AddItems(Starting, Leftover))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Backpack] StartingStock does not fit; %d entr(ies) cut."), Leftover.Num());
	}
}
