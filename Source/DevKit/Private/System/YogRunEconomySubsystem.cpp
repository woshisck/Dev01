#include "System/YogRunEconomySubsystem.h"
#include "SaveGame/YogSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

UYogSaveSubsystem* UYogRunEconomySubsystem::GetSaveSys() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UYogSaveSubsystem>() : nullptr;
}

void UYogRunEconomySubsystem::AddGold(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	Gold += Amount;

	if (UYogSaveSubsystem* SaveSys = GetSaveSys())
	{
		SaveSys->RecordGoldEarned(Amount);
	}

	OnGoldChanged.Broadcast(Gold);
}

bool UYogRunEconomySubsystem::SpendGold(int32 Amount)
{
	if (Amount < 0 || Gold < Amount)
	{
		return false;
	}

	Gold -= Amount;
	OnGoldChanged.Broadcast(Gold);
	return true;
}

void UYogRunEconomySubsystem::RestoreGold(int32 Amount)
{
	Gold = FMath::Max(0, Amount);
	OnGoldChanged.Broadcast(Gold);
}

void UYogRunEconomySubsystem::ResetForNewRun()
{
	Gold = 0;
	OnGoldChanged.Broadcast(Gold);
}

// Registered with the console manager instead of relying on UYogCheatManager exec functions: those
// only resolve when a PlayerController with a cheat manager is the console target, which is not the
// case when the command is typed into the editor Output Log outside the PIE target.
#if !UE_BUILD_SHIPPING

static UYogRunEconomySubsystem* Economy_ResolveForCommand(UWorld* World, const TCHAR* CommandName)
{
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UYogRunEconomySubsystem* Economy = GI ? GI->GetSubsystem<UYogRunEconomySubsystem>() : nullptr;
	if (!Economy)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no economy subsystem. Start PIE and select the PIE world as the console target."), CommandName);
	}
	return Economy;
}

static void Economy_ExecSetGold(const TArray<FString>& Args, UWorld* World)
{
	UYogRunEconomySubsystem* Economy = Economy_ResolveForCommand(World, TEXT("Yog_SetGold"));
	if (!Economy)
	{
		return;
	}

	if (Args.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Yog_SetGold: usage: Yog_SetGold <amount>"));
		return;
	}

	Economy->RestoreGold(FCString::Atoi(*Args[0]));
	UE_LOG(LogTemp, Log, TEXT("Yog_SetGold: gold is now %d"), Economy->GetGold());
}

static void Economy_ExecAddGold(const TArray<FString>& Args, UWorld* World)
{
	UYogRunEconomySubsystem* Economy = Economy_ResolveForCommand(World, TEXT("Yog_AddGold"));
	if (!Economy)
	{
		return;
	}

	if (Args.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Yog_AddGold: usage: Yog_AddGold <amount>"));
		return;
	}

	Economy->AddGold(FCString::Atoi(*Args[0]));
	UE_LOG(LogTemp, Log, TEXT("Yog_AddGold: gold is now %d"), Economy->GetGold());
}

static FAutoConsoleCommandWithWorldAndArgs GYogSetGoldCommand(
	TEXT("Yog_SetGold"),
	TEXT("Set the run gold. Usage: Yog_SetGold <amount>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Economy_ExecSetGold));

static FAutoConsoleCommandWithWorldAndArgs GYogAddGoldCommand(
	TEXT("Yog_AddGold"),
	TEXT("Add to the run gold. Usage: Yog_AddGold <amount>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Economy_ExecAddGold));

#endif // !UE_BUILD_SHIPPING
