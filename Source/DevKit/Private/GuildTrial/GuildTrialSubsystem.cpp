#include "GuildTrial/GuildTrialSubsystem.h"

#include "Harbor/YogHarborGameMode.h"
#include "Harbor/YogHarborSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/LocalFogVolume.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "RenderStyle/YogRenderStyleSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"
#include "Fonts/FontMeasure.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "InputKeyEventArgs.h"
#include "Layout/WidgetPath.h"
#include "LoadingScreenManager.h"
#include "Engine/GameInstance.h"

DEFINE_LOG_CATEGORY_STATIC(LogGuildTrial, Log, All);

#include "GuildTrial/GuildRules.h"
#include "GuildTrial/GuildStage.h"

#include "GuildTrial/GuildPlay.h"
#include "GuildTrial/GuildView.inl"
#include "GuildTrial/Flow01Play.h"
#include "GuildTrial/Flow01View.inl"

bool UGuildTrialSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    auto* World=Cast<UWorld>(Outer);
    if (!World || !World->IsGameWorld() || World->IsNetMode(NM_DedicatedServer) ||
        IsRunningCommandlet() || !Super::ShouldCreateSubsystem(Outer)) return false;

    const TCHAR* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("InnBTutorial")) || FParse::Param(Args,TEXT("InnCTutorial"))) return false;
    if (FParse::Param(Args,TEXT("GuildTrial")) || FParse::Param(Args,TEXT("GuildFlow01")) ||
        FParse::Param(Args,TEXT("GuildFusion"))) return true;

    // Unflagged TideLane play (including PIE) uses the same story as PlayGameFlow01.
    // Keep the legacy QA tools and other maps isolated from the new default.
    FString LegacyScenario;
    return World->GetMapName().EndsWith(TEXT("TideLane")) &&
        !FParse::Param(Args,TEXT("HarborPlayer")) && !FParse::Param(Args,TEXT("HarborGM")) &&
        !FParse::Param(Args,TEXT("TideClassic")) &&
        !FParse::Value(Args,TEXT("HarborRun="),LegacyScenario);
}

void UGuildTrialSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!InWorld.GetMapName().EndsWith(TEXT("TideLane"))) return;
    // The ordinary Harbor session must not start or load a wake save in this world.
    if (auto* Harbor=InWorld.GetSubsystem<UYogHarborSubsystem>())
        Harbor->SetTickableTickType(ETickableTickType::Never);
    const TCHAR* Args=FCommandLine::Get();
    {
        // The old combat vision plugin creates a radial post-process on its first tick.
        // Suppress it only in this story world, including PIE. Keep editor previews and
        // other maps intact without adding a hard dependency on the optional plugin.
        if (UClass* VisionClass=FindObject<UClass>(nullptr,TEXT("/Script/YogVisionRuntime.YogVisionSubsystem")))
        {
            if (auto* Vision=Cast<UTickableWorldSubsystem>(InWorld.GetSubsystemBase(VisionClass)))
                Vision->SetTickableTickType(ETickableTickType::Never);
        }
        // Use the same clear backdrop as the launchers. Change only the running
        // world. No console overrides can leak into the editor or another PIE client.
        for (TActorIterator<AExponentialHeightFog> Fog(&InWorld); Fog; ++Fog)
            Fog->SetActorHiddenInGame(true);
        for (TActorIterator<ALocalFogVolume> Fog(&InWorld); Fog; ++Fog)
            Fog->SetActorHiddenInGame(true);
        if (AWorldSettings* Settings=InWorld.GetWorldSettings())
        {
            auto* Style=NewObject<UYogRenderStyleComponent>(Settings,NAME_None,RF_Transient);
            Style->bOverrideGlobalStyle=true;
            Style->Style.bEnabled=false;
            Style->RegisterComponent();
        }
    }
    if (!FParse::Param(Args,TEXT("GuildTrial")) || FParse::Param(Args,TEXT("GuildFlow01")) ||
        FParse::Param(Args,TEXT("GuildFusion")))
    {
        Story=MakeShared<GuildFlow01::FGame>();
        UE_LOG(LogGuildTrial,Display,TEXT("GameFlow01 active on %s"),*InWorld.GetMapName());
        return;
    }
    Session=MakeShared<GuildTrial::FPlay>();
    UE_LOG(LogGuildTrial,Display,TEXT("Trial active on %s"),*InWorld.GetMapName());
}
void UGuildTrialSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (Session && GetWorld()->HasBegunPlay()) Session->Step(GetWorld(),DeltaTime);
    if (Story && GetWorld()->HasBegunPlay()) Story->Step(GetWorld(),DeltaTime);
}
void UGuildTrialSubsystem::Deinitialize()
{
    if (Session) Session->Close();
    Session.Reset();
    if (Story) Story->Close();
    Story.Reset();
    Super::Deinitialize();
}
TStatId UGuildTrialSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UGuildTrialSubsystem,STATGROUP_Tickables);
}
