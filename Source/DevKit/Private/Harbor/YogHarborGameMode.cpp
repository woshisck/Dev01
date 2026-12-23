#include "Harbor/YogHarborGameMode.h"
#include "Harbor/YogHarborSubsystem.h"
#include "GuildTrial/GuildTrialSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputKeyEventArgs.h"
#include "InputMappingContext.h"
#include "Misc/CommandLine.h"
#include "Time/YogGameClockSubsystem.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> UYogHarborLoadingScreen::RebuildWidget()
{
    return SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.009f,.028f,.036f))
        .HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(STextBlock)
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",24))
                .ColorAndOpacity(FLinearColor(.98f,.78f,.46f))
                .Text(FText::FromString(FParse::Param(FCommandLine::Get(),TEXT("GuildFlow01"))
                    ? TEXT("魔王城    ·    正在翻开序章……")
                    : TEXT("正在准备场景……")))
        ];
}

AYogHarborGameMode::AYogHarborGameMode()
{
    PlayerControllerClass=AYogHarborController::StaticClass();
    DefaultPawnClass=AYogHarborCharacter::StaticClass();
    HUDClass=nullptr;
}

void AYogHarborGameMode::StartPlay()
{
    Super::StartPlay();
    if (auto* Clock=GetWorld()->GetSubsystem<UYogGameClockSubsystem>()) Clock->StartClock();
}

AYogHarborCharacter::AYogHarborCharacter()
{
    GetCapsuleComponent()->InitCapsuleSize(35.f,90.f);
    GetCharacterMovement()->MaxWalkSpeed=340.f;
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,720,0);
    GetCharacterMovement()->BrakingDecelerationWalking=3600;
    GetCharacterMovement()->MaxStepHeight=23;
    bUseControllerRotationYaw=false;

    auto* Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("HarborArm"));
    Arm->SetupAttachment(RootComponent);
    Arm->SetUsingAbsoluteRotation(true);
    Arm->SetRelativeRotation(FRotator(-48,-45,0));
    Arm->TargetArmLength=1900;
    Arm->bDoCollisionTest=false;
    auto* Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("HarborView"));
    Camera->SetupAttachment(Arm,USpringArmComponent::SocketName);
    Camera->FieldOfView=46;
    auto& Post=Camera->PostProcessSettings;
    Post.bOverride_AutoExposureMethod=true;
    Post.AutoExposureMethod=AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=.2f;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
}

AYogHarborController::AYogHarborController()
{
    PlayerCameraManagerClass=APlayerCameraManager::StaticClass();
    DefaultMappingContext=CreateDefaultSubobject<UInputMappingContext>(TEXT("HarborInput"));
}

void AYogHarborController::SetupInputComponent()
{
    APlayerController::SetupInputComponent();
}

bool AYogHarborController::InputKey(const FInputKeyEventArgs& Params)
{
    if (UWorld* World=GetWorld())
    {
        // E is a camera axis in the story, including PIE without launch flags.
        if (Params.Key==EKeys::E)
            if (auto* Trial=World->GetSubsystem<UGuildTrialSubsystem>(); Trial && Trial->UsesStoryCamera())
                return APlayerController::InputKey(Params);
        if (auto* Harbor=World->GetSubsystem<UYogHarborSubsystem>())
            if (Harbor->HandleKey(Params)) return true;
    }
    if (Params.Key==EKeys::E && Params.Event==IE_Pressed)
    {
        OnInteractPressedRaw.Broadcast();
        return true;
    }
    // Skip the dungeon-specific shortcut handler, preserving Slate and engine input.
    return APlayerController::InputKey(Params);
}

void AYogHarborController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    APawn* Avatar=GetPawn();
    if (!Avatar || IsGameplayInputBlocked()) return;
    const auto* Clock=GetWorld()->GetSubsystem<UYogGameClockSubsystem>();
    if (!Clock || Clock->IsClockPaused()) return;
    const int32 Forward=IsInputKeyDown(EKeys::W)-IsInputKeyDown(EKeys::S);
    const int32 Right=IsInputKeyDown(EKeys::D)-IsInputKeyDown(EKeys::A);
    const FVector Direction(Forward+Right,Right-Forward,0);
    if (!Direction.IsZero()) Avatar->AddMovementInput(Direction.GetSafeNormal());
}
