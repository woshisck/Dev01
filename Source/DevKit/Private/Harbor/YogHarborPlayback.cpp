#include "Harbor/YogHarborSubsystem.h"
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
#include "Character/YogBuildPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Time/YogGameClockSubsystem.h"
#include "UnrealClient.h"
#include "LoadingScreenManager.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/IToolTip.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

// Opt-in development game replays. No Lua callbacks or UI handles are invoked
// directly. Interactions pass through player input and the current Slate buttons.
void UYogHarborSubsystem::DriveScenario(float Dt)
{
    // The fixed-step replay may run much faster than real time during streaming.
    if (const auto* Loading=GetWorld()->GetGameInstance()->GetSubsystem<ULoadingScreenManager>())
        if (Loading->GetLoadingScreenDisplayStatus()) return;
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
        if (ReplayObstacle.IsValid()) ReplayObstacle->Destroy();
        ReplayObstacle.Reset();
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
    else if (Verb==TEXT("block") || Verb==TEXT("unblock"))
    {
        // Disposable physical obstruction, owned only by an opt-in replay.
        // The controller still sweeps its real capsule and chooses its own route.
        if (ReplayObstacle.IsValid()) ReplayObstacle->Destroy();
        ReplayObstacle.Reset();
        if (Verb==TEXT("block"))
        {
            const auto* Place=Places.FindByPredicate([&](const FYogHarborPlace& P){ return P.Id==Arg; });
            bOk=Place && FVector::Dist2D(Place->Spot,PC->GetPawn()->GetActorLocation())>140;
            if (bOk)
            {
                FActorSpawnParameters Params;
                Params.ObjectFlags|=RF_Transient;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                auto* Wall=GetWorld()->SpawnActor<AStaticMeshActor>(
                    Place->Spot+FVector(0,0,105),FRotator::ZeroRotator,Params);
                if (Wall)
                {
                    ReplayObstacle=Wall;
                    auto* Mesh=Wall->GetStaticMeshComponent();
                    Mesh->SetMobility(EComponentMobility::Movable);
                    Mesh->SetCanEverAffectNavigation(false);
                    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
                    Mesh->SetWorldScale3D(FVector(1.25,1.25,2.1));
                    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
                    Mesh->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                    bOk=Mesh->GetStaticMesh()!=nullptr;
                }
                else bOk=false;
            }
        }
    }
    else if (Verb==TEXT("down") || Verb==TEXT("up"))
    {
        bOk=Arg==TEXT("LeftAlt") && OpenPage.IsEmpty();
        if (bOk) Key(EKeys::LeftAlt,Verb==TEXT("down") ? IE_Pressed : IE_Released);
    }
    else if (Verb==TEXT("icon"))
    {
        FString Id,Expected;
        bOk=Arg.Split(TEXT(" "),&Id,&Expected);
        const auto* Place=Places.FindByPredicate([&](const FYogHarborPlace& P){ return P.Id==Id; });
        const FString Label=Place && Place->Icon && Place->Icon->GetVisibility().IsVisible()
            ? Place->Icon->GetText().ToString() : FString();
        bOk=bOk && OpenPage.IsEmpty() && !Expected.IsEmpty() && Label.Contains(Expected);
        if (bShowingDetail)
        {
            if (const FString* State=StationStatus.Find(Id))
                bOk=bOk && Label.Contains(*State) && (Selected!=Id || Prompt->GetText().ToString().Contains(*State));
        }
        UE_LOG(LogTemp,Display,TEXT("HarborQA icon %s [%s] detail=%d"),*Id,*Label,bShowingDetail ? 1 : 0);
    }
    else if (Verb==TEXT("edit"))
    {
        FString Label,Value;
        bOk=Arg.Split(TEXT(" -> "),&Label,&Value) && !Value.IsEmpty() && Value.Len()<=128;
        auto Entry=ReplayEdits.FindRef(Label).Pin();
        bOk=bOk && Entry && List;
        if (bOk && StepTime<=Dt)
        {
            List->ScrollDescendantIntoView(Entry,false,EDescendantScrollDestination::Center);
            StepWait=.2f;
            return;
        }
        if (bOk)
        {
            auto& Slate=FSlateApplication::Get();
            Slate.SetKeyboardFocus(Entry,EFocusCause::SetDirectly);
            Entry->SelectAllText();
            constexpr uint32 SlateUser=0;
            for (const TCHAR Ch : Value)
                Slate.ProcessKeyCharEvent(FCharacterEvent(Ch,FModifierKeysState(),SlateUser,false));
            bOk=Entry->GetText().ToString()==Value;
            if (bOk)
            {
                const FKeyEvent Enter(EKeys::Enter,FModifierKeysState(),SlateUser,false,13,13);
                Slate.ProcessKeyDownEvent(Enter);
                Slate.ProcessKeyUpEvent(Enter);
                bOk=ReplayEdits.FindRef(Label).Pin()!=Entry;
            }
        }
    }
    else if (Verb==TEXT("hover"))
    {
        const auto* Found=Buttons.FindByPredicate([&](const auto& B){ return B.Key.Contains(Arg) && B.Value.IsValid(); });
        auto& Slate=FSlateApplication::Get();
        FWidgetPath HoverPath;
        bOk=Found && !Arg.IsEmpty() && Slate.GeneratePathToWidgetUnchecked(Found->Value.Pin().ToSharedRef(),HoverPath);
        if (bOk)
        {
            const auto Button=Found->Value.Pin();
            const auto& Geo=HoverPath.Widgets.Last().Geometry;
            const FVector2f At=Geo.LocalToAbsolute(Geo.GetLocalSize()*.5f);
            const TArray<TSharedRef<SWindow>> Windows={HoverPath.GetWindow()};
            const auto Hit=Slate.LocateWindowUnderMouse(At,Windows,false,0);
            bOk=Hit.ContainsWidget(Button.Get());
            if (bOk)
            {
                const TSet<FKey> Keys;
                const FPointerEvent Move(FSlateApplication::CursorPointerIndex,At,At-FVector2f(1,0),
                    Keys,EKeys::Invalid,0,FModifierKeysState());
                Slate.RoutePointerMoveEvent(Hit,Move,false);
                const auto Tip=Button->GetToolTip();
                bOk=Button->IsHovered() && (!Tip || Tip->IsEmpty());
            }
        }
        Delay=.45f;
    }
    else if (Verb==TEXT("stowed"))
    {
        bOk=!Places.ContainsByPredicate([&](const FYogHarborPlace& P){ return P.Id==Arg; });
    }
    else if (Verb==TEXT("placed"))
    {
        FString Id,XY;
        bOk=Arg.Split(TEXT(" "),&Id,&XY);
        const auto* Place=Places.FindByPredicate([&](const FYogHarborPlace& P){ return P.Id==Id; });
        bOk=bOk && Place && CellSize>0 && XY==FString::Printf(TEXT("%d,%d"),
            FMath::RoundToInt((Place->Center.X-Origin.X)/CellSize),FMath::RoundToInt((Place->Center.Y-Origin.Y)/CellSize));
    }
    else if (Verb==TEXT("drag") || Verb==TEXT("arrange"))
    {
        // Hit-test the viewport itself. Never synthesize OS mouse input or
        // call a drop delegate directly. A covered or off-screen tile must fail.
        FString From,To;
        bOk=Arg.Split(TEXT(" -> "),&From,&To);
        auto Find=[this](const FString& Label)->TSharedPtr<SWidget>
        {
            if (Label==TEXT("basket") && OpenPage==TEXT("shop")) return List;
            for (const auto& Pair : Buttons)
                if (Pair.Key.Contains(Label) && Pair.Value.IsValid()) return Pair.Value.Pin();
            return nullptr;
        };
        const bool bFloor=Verb==TEXT("arrange");
        const auto Start=Find(bFloor ? TEXT("layout/")+From : From),End=bFloor ? Root : Find(To);
        auto& Slate=FSlateApplication::Get();
        FWidgetPath SourcePath,TargetPath;
        bOk=bOk && Start && End && Slate.GeneratePathToWidgetUnchecked(Start.ToSharedRef(),SourcePath)
            && Slate.GeneratePathToWidgetUnchecked(End.ToSharedRef(),TargetPath);
        if (bOk)
        {
            auto Center=[](const FGeometry& Geo)->FVector2f { return Geo.LocalToAbsolute(Geo.GetLocalSize()*.5f); };
            const FVector2f A=Center(SourcePath.Widgets.Last().Geometry);
            FVector2f B=Center(TargetPath.Widgets.Last().Geometry);
            if (bFloor)
            {
                // Project the requested world cell and send real desktop-space
                // Slate input. A panel covering this location must fail the run.
                FString X,Y;
                FVector2D Pixel=FVector2D::ZeroVector,Size=FVector2D::ZeroVector;
                GetWorld()->GetGameViewport()->GetViewportSize(Size);
                bOk=OpenPage==TEXT("layout") && Size.X>0 && Size.Y>0 && To.Split(TEXT(","),&X,&Y);
                const FIntPoint TargetCell(FCString::Atoi(*X),FCString::Atoi(*Y));
                const FVector World=Origin+FVector(TargetCell.X*CellSize,TargetCell.Y*CellSize,0);
                bOk=bOk && PC->ProjectWorldLocationToScreen(World,Pixel,false);
                if (bOk)
                {
                    const FGeometry& View=Root->GetTickSpaceGeometry();
                    const FVector2f LocalSize=View.GetLocalSize();
                    B=View.LocalToAbsolute(FVector2f(Pixel.X/Size.X*LocalSize.X,Pixel.Y/Size.Y*LocalSize.Y));
                    FIntPoint Actual;
                    bOk=LayoutCellAt(B,Actual) && Actual==TargetCell;
                }
            }
            const auto Window=SourcePath.GetWindow();
            const TArray<TSharedRef<SWindow>> Windows={Window};
            const auto Down=Slate.LocateWindowUnderMouse(A,Windows,false,0);
            const auto Up=Slate.LocateWindowUnderMouse(B,Windows,false,0);
            // The overlay is intentionally self-hit-test-invisible above
            // the floor. Only actual button destinations require an Up widget.
            bOk=bOk && Down.ContainsWidget(Start.Get()) && (bFloor ? Up.IsValid() : Up.ContainsWidget(End.Get()));
            if (bOk)
            {
                const TSet<FKey> HeldKeys={EKeys::LeftMouseButton},ReleasedKeys;
                auto Pointer=[](FVector2f At,FVector2f Last,const TSet<FKey>& Keys,FKey Key)
                {
                    return FPointerEvent(FSlateApplication::CursorPointerIndex,At,Last,Keys,Key,0,FModifierKeysState());
                };
                Slate.RoutePointerDownEvent(Down,Pointer(A,A,HeldKeys,EKeys::LeftMouseButton));
                Slate.RoutePointerMoveEvent(Up,Pointer(B,A,HeldKeys,EKeys::Invalid),false);
                Slate.RoutePointerMoveEvent(Up,Pointer(B,B,HeldKeys,EKeys::Invalid),false);
                bOk=Slate.IsDragDropping();
                if (bFloor) bOk=bOk && PanelText.Contains(TEXT("格位 ")+To);
                Slate.RoutePointerUpEvent(Up,Pointer(B,B,ReleasedKeys,EKeys::LeftMouseButton));
                if (bFloor) bOk=bOk && PanelText.Contains(TEXT("格位 ")+To);
            }
        }
        Delay=.35f;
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
    else if (Verb==TEXT("until") || Verb==TEXT("untilPaused"))
    {
        const int32 Goal=FCString::Atoi(*Arg);
        const int32 Now=FMath::FloorToInt32(Clock->GetTotalMinutes())%1440;
        bOk=bActive && !Clock->IsClockPaused() && Goal>=0 && Goal<1440;
        if (bOk) Clock->AdvanceMinutes((Goal-Now+1440)%1440);
        if (bOk && Verb==TEXT("untilPaused"))
        {
            // Freeze on the requested minute before the next rendered frame.
            bOk=(FMath::FloorToInt32(Clock->GetTotalMinutes())%1440==Goal);
            if (bOk) { Clock->SetClockPaused(true); RefreshStatus(); }
        }
    }
    else if (Verb==TEXT("advance"))
    {
        bOk=bActive && !Clock->IsClockPaused();
        if (bOk) Clock->AdvanceMinutes(FMath::Clamp(FCString::Atoi(*Arg),0,1440));
    }
    else if (Verb==TEXT("swipe"))
    {
        const bool Timed=Arg==TEXT("up") || Arg==TEXT("down") || Arg==TEXT("cut");
        if (Timed && bTiming && Phase<TimingTarget()-.005f && StepTime<RoundSeconds+2) return;
        FWidgetPath BoardPath;
        auto& Slate=FSlateApplication::Get();
        const auto Surface=CraftSurface;
        bOk=bTiming && Surface && Slate.GeneratePathToWidgetUnchecked(Surface.ToSharedRef(),BoardPath);
        if(bOk)
        {
            const FGeometry& Geo=BoardPath.Widgets.Last().Geometry;
            const FVector2D Center=Geo.GetLocalSize()*.5;
            const FVector2D Offset=Arg==TEXT("left") ? FVector2D(-102,0) : Arg==TEXT("right") ? FVector2D(102,0) :
                Arg==TEXT("up") ? FVector2D(0,-55) : Arg==TEXT("down") ? FVector2D(0,55) : FVector2D(0,0);
            const FVector2f A=Geo.LocalToAbsolute(Center-Offset),B=Geo.LocalToAbsolute(Center+Offset);
            const TArray<TSharedRef<SWindow>> Windows={BoardPath.GetWindow()};
            const auto Start=Slate.LocateWindowUnderMouse(A,Windows,false,0);
            const auto End=Slate.LocateWindowUnderMouse(B,Windows,false,0);
            bOk=Start.ContainsWidget(Surface.Get()) && End.ContainsWidget(Surface.Get());
            if(bOk)
            {
                auto Pointer=[](FVector2f At,FVector2f Last,const TSet<FKey>& Keys,FKey Key)
                {
                    return FPointerEvent(FSlateApplication::CursorPointerIndex,At,Last,Keys,Key,0,FModifierKeysState());
                };
                const TSet<FKey> HeldKeys={EKeys::LeftMouseButton},ReleasedKeys;
                Slate.RoutePointerDownEvent(Start,Pointer(A,A,HeldKeys,EKeys::LeftMouseButton));
                if(!Offset.IsZero()) Slate.RoutePointerMoveEvent(End,Pointer(B,A,HeldKeys,EKeys::Invalid),false);
                Slate.RoutePointerUpEvent(End,Pointer(B,B,ReleasedKeys,EKeys::LeftMouseButton));
            }
        }
    }
    else if (Verb==TEXT("strike"))
    {
        if ((!bTiming || Phase<TimingTarget()-.005f) && StepTime<FMath::Max(6.f,RoundSeconds+2.f)) return;
        bOk=bTiming;
        if (bOk) { Held=EKeys::SpaceBar; Key(Held,IE_Pressed); }
    }
    else if (Verb==TEXT("page")) bOk=OpenPage==Arg;
    else if (Verb==TEXT("scrollmark"))
    {
        SavedOffset=List ? List->GetScrollOffset() : 0.f;
        bOk=SavedOffset>1.f;
    }
    else if (Verb==TEXT("scrollsame"))
        bOk=List && SavedOffset>1.f && FMath::IsNearlyEqual(List->GetScrollOffset(),SavedOffset,1.f);
    else if (Verb==TEXT("clock"))
    {
        const bool Manual=Clock->HasPauseSource(TEXT("Manual"));
        const bool Panel=Clock->HasPauseSource(TEXT("Harbor")) ||
            Clock->HasPauseSource(TEXT("OpeningRead")) || Clock->HasPauseSource(TEXT("OpeningLesson"));
        bOk=Arg==(Manual ? (Panel ? TEXT("both") : TEXT("manual")) :
            (Panel ? TEXT("panel") : TEXT("running"))) && Clock->IsClockPaused()==(Manual || Panel);
    }
    else if (Verb==TEXT("far")) bOk=!Focus.Contains(TEXT("|")+Arg+TEXT("|"));
    else if (Verb==TEXT("near")) bOk=Focus.Contains(TEXT("|")+Arg+TEXT("|"));
    else if (Verb==TEXT("expect") || Verb==TEXT("absent"))
    {
        bOk=Status->GetText().ToString().Contains(Arg) || Notice->GetText().ToString().Contains(Arg)
            || Prompt->GetText().ToString().Contains(Arg) || ConditionLabel->GetText().ToString().Contains(Arg)
            || (bTiming && TimingLabel && TimingLabel->GetText().ToString().Contains(Arg))
            || LastNotice.Contains(Arg) || PanelText.Contains(Arg);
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
