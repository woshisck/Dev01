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
    return World && World->IsGameWorld() && !World->IsNetMode(NM_DedicatedServer)
        && (FParse::Param(FCommandLine::Get(),TEXT("GuildTrial")) ||
            FParse::Param(FCommandLine::Get(),TEXT("GuildFlow01"))) && Super::ShouldCreateSubsystem(Outer);
}

void UGuildTrialSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!InWorld.GetMapName().EndsWith(TEXT("TideLane"))) return;
    // The ordinary Harbor session must not start or load a wake save in this world.
    if (auto* Harbor=InWorld.GetSubsystem<UYogHarborSubsystem>())
        Harbor->SetTickableTickType(ETickableTickType::Never);
    if (FParse::Param(FCommandLine::Get(),TEXT("GuildFlow01")))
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
