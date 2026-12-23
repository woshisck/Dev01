#include "InnB/InnBTutorialSubsystem.h"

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
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/FileManager.h"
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

DEFINE_LOG_CATEGORY_STATIC(LogInnB, Log, All);

#include "InnB/InnBAtlas.h"
#include "InnB/InnBStage.h"
#include "InnC/GuildLedger.h"
#include "InnB/InnBRules.h"
#include "InnC/Dawn.h"
#include "InnB/InnBPlay.h"
#include "InnB/InnBView.inl"

bool UInnBTutorialSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    auto* World=Cast<UWorld>(Outer);
    return World && World->IsGameWorld() && !World->IsNetMode(NM_DedicatedServer)
        && (FParse::Param(FCommandLine::Get(),TEXT("InnBTutorial")) ||
            FParse::Param(FCommandLine::Get(),TEXT("InnCTutorial"))) && Super::ShouldCreateSubsystem(Outer);
}

void UInnBTutorialSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!InWorld.GetMapName().EndsWith(TEXT("TideLane"))) return;
    // The ordinary Harbor session must not start or load a wake save in this world.
    if (auto* Harbor=InWorld.GetSubsystem<UYogHarborSubsystem>())
        Harbor->SetTickableTickType(ETickableTickType::Never);
    Session=MakeShared<InnB::FPlay>();
    UE_LOG(LogInnB,Display,TEXT("Flow %s active on %s"),Session->S.Chronicle?TEXT("C"):TEXT("B"),*InWorld.GetMapName());
}
void UInnBTutorialSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (Session && GetWorld()->HasBegunPlay()) Session->Step(GetWorld(),DeltaTime);
}
void UInnBTutorialSubsystem::Deinitialize()
{
    if (Session) Session->Close();
    Session.Reset();
    Super::Deinitialize();
}
TStatId UInnBTutorialSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UInnBTutorialSubsystem,STATGROUP_Tickables);
}
