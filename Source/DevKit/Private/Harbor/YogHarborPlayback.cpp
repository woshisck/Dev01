#include "Harbor/YogHarborSubsystem.h"
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
#include "Character/YogBuildPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Time/YogGameClockSubsystem.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

// Opt-in development game replays. No Lua callbacks or UI handles are invoked
// directly. Interactions pass through player input and the current Slate buttons.
void UYogHarborSubsystem::DriveScenario(float Dt)
{
    const auto Key=[this](const FKey& K,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    if (StepWait>0) { StepWait-=Dt; return; }
    if (Held.IsValid())
    {
        Key(Held,IE_Released); Held=FKey(); StepWait=.12f; return;
    }
    if (!Instructions.IsValidIndex(Instruction))
    {
        bAutoplay=false;
        UE_LOG(LogTemp,Display,TEXT("HarborQA DONE %s steps=%d failures=%d"),*RunName,Instruction,ScenarioErrors);
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    const FString Line=Instructions[Instruction].TrimStartAndEnd();
    FString Verb,Arg;
    if (!Line.Split(TEXT(" "),&Verb,&Arg)) Verb=Line;
    StepTime+=Dt;
    bool bOk=true;
    float Delay=.12f;
    const auto Capture=[this](const FString& Id)
    {
        FString Clean=FPaths::MakeValidFileName(Id);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("HarborQA")/(RunName+TEXT("-")+Clean+TEXT(".png")),true,false);
    };
    if (Verb==TEXT("wait")) Delay=FCString::Atof(*Arg);
    else if (Verb==TEXT("shot")) { Capture(Arg); Delay=.22f; }
    else if (Verb==TEXT("key") || Verb==TEXT("hold"))
    {
        FString Name=Arg,Duration;
        if (Verb==TEXT("hold")) Arg.Split(TEXT(" "),&Name,&Duration);
        Held=FKey(FName(*Name));
        bOk=Held.IsValid();
        if (bOk) Key(Held,IE_Pressed);
        Delay=FMath::Max(.066f,FCString::Atof(*Duration));
    }
    else if (Verb==TEXT("times"))
    {
        FString Count,Label;
        bOk=Arg.Split(TEXT(" "),&Count,&Label) && !Label.IsEmpty();
        const int32 Reps=FCString::Atoi(*Count);
        bOk=bOk && Reps>0 && Reps<=100;
        for (int32 I=0; bOk && I<Reps; ++I)
        {
            const auto* Found=Buttons.FindByPredicate([&](const auto& B){return B.Key.Contains(Label) && B.Value.IsValid();});
            bOk=Found!=nullptr;
            if (bOk) Found->Value.Pin()->SimulateClick();
        }
    }
    else if (Verb==TEXT("click") || Verb==TEXT("show"))
    {
        const auto* Found=Buttons.FindByPredicate([&](const auto& B){return B.Key.Contains(Arg) && B.Value.IsValid();});
        bOk=Found!=nullptr && !Arg.IsEmpty();
        if (bOk)
        {
            auto Button=Found->Value.Pin();
            if (Verb==TEXT("click")) Button->SimulateClick();
            else if (List) List->ScrollDescendantIntoView(Button,false,EDescendantScrollDestination::Center);
        }
    }
    else if (Verb==TEXT("arrive"))
    {
        if (!Target.IsEmpty() && StepTime<18) return;
        bOk=Target.IsEmpty() && (Arg.IsEmpty() || Focus.Contains(TEXT("|")+Arg+TEXT("|")));
    }
    else if (Verb==TEXT("face"))
    {
        bOk=Focus.Contains(TEXT("|")+Arg+TEXT("|"));
        if (bOk && Selected!=Arg)
        {
            if (StepTime>3) bOk=false;
            else
            {
                Key(EKeys::MouseScrollDown,IE_Pressed);
                Held=EKeys::MouseScrollDown;
                StepWait=.05f;
                return;
            }
        }
    }
    else if (Verb==TEXT("until"))
    {
        const int32 Goal=FCString::Atoi(*Arg);
        const int32 Now=FMath::FloorToInt32(Clock->GetTotalMinutes())%1440;
        bOk=bActive && !Clock->IsClockPaused() && Goal>=0 && Goal<1440;
        if (bOk) Clock->AdvanceMinutes((Goal-Now+1440)%1440);
    }
    else if (Verb==TEXT("advance"))
    {
        bOk=bActive && !Clock->IsClockPaused();
        if (bOk) Clock->AdvanceMinutes(FMath::Clamp(FCString::Atoi(*Arg),0,1440));
    }
    else if (Verb==TEXT("strike"))
    {
        if ((!bTiming || Phase<.495f) && StepTime<6) return;
        bOk=bTiming;
        if (bOk) { Held=EKeys::SpaceBar; Key(Held,IE_Pressed); }
    }
    else if (Verb==TEXT("page")) bOk=OpenPage==Arg;
    else if (Verb==TEXT("near")) bOk=Focus.Contains(TEXT("|")+Arg+TEXT("|"));
    else if (Verb==TEXT("expect") || Verb==TEXT("absent"))
    {
        bOk=Status->GetText().ToString().Contains(Arg) || Notice->GetText().ToString().Contains(Arg)
            || Prompt->GetText().ToString().Contains(Arg) || ConditionLabel->GetText().ToString().Contains(Arg)
            || PanelText.Contains(Arg);
        if (Verb==TEXT("absent")) bOk=!bOk;
    }
    else if (!Line.IsEmpty() && !Line.StartsWith(TEXT("#"))) bOk=false;
    UE_LOG(LogTemp,Display,TEXT("HarborQA %03d %s %s | %s | %s %s | %s | %s"),Instruction,bOk?TEXT("OK"):TEXT("FAIL"),
        *Line,*OpenPage,*Selected,*PC->GetPawn()->GetActorLocation().ToString(),*Status->GetText().ToString(),*Notice->GetText().ToString());
    if (!bOk)
    {
        FString Options;
        for (const auto& B : Buttons) Options+=B.Key+TEXT(" / ");
        UE_LOG(LogTemp,Warning,TEXT("HarborQA options %s ; near %s"),*Options,*Focus);
        Capture(TEXT("failed"));
        ++ScenarioErrors;
        Instruction=Instructions.Num();
        StepWait=.4f;
        return;
    }
    ++Instruction;
    StepWait=Delay;
    StepTime=0;
}
#endif
