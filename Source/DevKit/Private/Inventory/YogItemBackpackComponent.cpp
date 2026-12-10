#include "Inventory/YogItemBackpackComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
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

UYogItemBackpackComponent* UYogItemBackpackComponent::GetPlayerBackpack(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return nullptr;
	}
	if (UYogItemBackpackComponent* Found = PC->FindComponentByClass<UYogItemBackpackComponent>())
	{
		return Found;
	}
	if (const APawn* Pawn = PC->GetPawn())
	{
		if (UYogItemBackpackComponent* Found = Pawn->FindComponentByClass<UYogItemBackpackComponent>())
		{
			return Found;
		}
	}
	return PC->PlayerState ? PC->PlayerState->FindComponentByClass<UYogItemBackpackComponent>() : nullptr;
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
