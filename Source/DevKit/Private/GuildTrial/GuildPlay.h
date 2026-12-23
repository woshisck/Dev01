#pragma once
#include "GuildTrial/GuildPath.h"

// Reuse the original TideLane bell cues. No new audio assets or mixer edits.
namespace HarborTide { bool Broadcast(UWorld* World,int32 Stage); }

namespace GuildTrial
{
struct FPlay;
class STrial final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STrial) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FPlay> Model)
    {
        Game=Model;
        SetVisibility(EVisibility::Visible);
        ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override { return {1600,900}; }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,
        int32,const FWidgetStyle&,bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    // A second click on the same prompt must not perform the next task.
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override {return FReply::Handled();}
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override;
private:
    TWeakPtr<FPlay> Game;
};
struct FTarget
{
    ECmd Cmd=ECmd::None;
    FVector2D Min,Max;
    bool Contains(FVector2D P) const {return P.X>=Min.X && P.Y>=Min.Y && P.X<=Max.X && P.Y<=Max.Y;}
};
struct FPlay : TSharedFromThis<FPlay>
{
    FStage Set;
    FSession Session;
    int32 Pace=1, BookPage=0;
    bool ReturnPaused=false;
    ECmd Overlay=ECmd::None;
    TWeakObjectPtr<AYogHarborController> PC;
    TWeakObjectPtr<ACharacter> Pawn;
    TWeakObjectPtr<USpringArmComponent> Boom;
    TWeakObjectPtr<UCameraComponent> Lens;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<STrial> Root;
    TArray<FTarget> Buttons;
    FVector2D Cursor={-100,-100};
    bool Ready=false,Failed=false,Locked=false,Sound=true;
    void Bell(int32 Signal) const
    {
        if (!Sound || !Set.World || !Set.World->AllowAudioPlayback())return;
        bool Played=HarborTide::Broadcast(Set.World,Signal);
        UE_LOG(LogGuildTrial,Verbose,TEXT("Bell %d audio=%d"),Signal,Played?1:0);
    }
    int32 Faults=0;
    float Wait=0;
    FSession& Game() {return Session;}
    static double Scale(FVector2D Size){return FMath::Max(.0001,FMath::Min(Size.X/1600.,Size.Y/900.));}
    static FVector2D Offset(FVector2D Size){return (Size-FVector2D(1600,900)*Scale(Size))*.5;}
    static FVector2D FromPixels(FVector2D P,FVector2D Size){return (P-Offset(Size))/Scale(Size);}
    static FVector2D Pixels(FVector2D P,FVector2D Size){return Offset(Size)+P*Scale(Size);}
    FVector2D ScreenSize() const
    {
        FVector2D Size(1600,900);
        if (Viewport.IsValid()) Viewport->GetViewportSize(Size);
        return Size;
    }
    FVector2D Project(FVector P) const
    {
        FVector2D Point;
        if (!PC.IsValid() || !PC->ProjectWorldLocationToScreen(P,Point)) return {-3000,-3000};
        return FromPixels(Point,ScreenSize());
    }
    ECmd Find(FVector2D P) const
    {
        for (int i=Buttons.Num()-1;i>=0;--i)
            if (Buttons[i].Contains(P))return Buttons[i].Cmd;
        return ECmd::None;
    }
    void LimitMovement(bool bBlock)
    {
        if (!PC.IsValid() || Locked==bBlock) return;
        Locked=bBlock;
        PC->SetIgnoreMoveInput(bBlock);
        if (bBlock && Pawn.IsValid()) Pawn->GetCharacterMovement()->StopMovementImmediately();
    }
    void Place()
    {
        auto* M=Pawn->GetCharacterMovement();
        M->StopMovementImmediately();
        Pawn->ConsumeMovementInputVector();
        Pawn->SetActorLocation(Set.InnPoint(Game().Position,Pawn->GetSimpleCollisionHalfHeight()+3),
            false,nullptr,ETeleportType::TeleportPhysics);
        M->SetMovementMode(MOVE_Walking);
    }
    void Frame()
    {
        auto& S=Game();
        FVector2D Size=ScreenSize();
        if (Size.X<1 || Size.Y<1 || !Boom.IsValid() || !Lens.IsValid()) return;
        const double Width=(S.Inn()?2120.:2130.)*Size.X/(1600.*Scale(Size));
        Boom->TargetArmLength=Width/(2*FMath::Tan(FMath::DegreesToRadians(0.5*Lens->FieldOfView)));
        Boom->TargetOffset=Set.Point(S.Inn()?InnX:KeepX,S.Inn()?56.:122.,S.Inn()?56.:44.)-Pawn->GetActorLocation();
    }
    void Close()
    {
        LimitMovement(false);
        if (Root && Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(Root.ToSharedRef());
        Root.Reset();Ready=false;
    }
    bool Start(UWorld* World)
    {
        PC=Cast<AYogHarborController>(World->GetFirstPlayerController());
        Viewport=World->GetGameViewport();
        if (!PC.IsValid() || !Viewport.IsValid() || !PC->IsLocalController()) return false;
        Pawn=Cast<ACharacter>(PC->GetPawn());
        if (!Pawn.IsValid())return false;
        Boom=Pawn->FindComponentByClass<USpringArmComponent>();
        Lens=Pawn->FindComponentByClass<UCameraComponent>();
        if (!Boom.IsValid() || !Lens.IsValid() || !Set.Init(World))
        {
            UE_LOG(LogGuildTrial,Error,TEXT("Required Harbor camera, figure or material not found"));
            Failed=true;return false;
        }
        Session.Fresh();
        Lens->bOverrideAspectRatioAxisConstraint=true;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        Lens->SetConstraintAspectRatio(false);
        Lens->SetFieldOfView(32.f);
        Boom->bDoCollisionTest=false;
        Place(); Frame(); Set.Sync(Game(),Pawn.Get(),1.f);
        Root=SNew(STrial,AsShared());
        Viewport->AddViewportWidgetContent(Root.ToSharedRef(),82);
        PC->bShowMouseCursor=true;
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Input);
        Ready=true;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        InitReplay();
#endif
        UE_LOG(LogGuildTrial,Display,TEXT("Ready FlowA | world=%s | pawn=%s | camera=%s | controller=%s"),
            *World->GetMapName(),*Pawn->GetClass()->GetName(),*Lens->GetName(),*PC->GetClass()->GetName());
        return true;
    }
    void Travel(EJob What,FVector2D Goal)
    {
        auto& S=Game();
        if (!S.Inn() || S.Busy())return;
        if (What==EJob::Serve && !S.CanServe()) return;
        if (What==EJob::Brew && !S.CanBrew())return;
        S.Route=FTavernPath::Find(S.Position,Goal);
        if (S.Route.IsEmpty()){++Faults;S.Note(TEXT("找不到路，换个位置再试。"));return;}
        S.Job=What; S.Work=S.Elapsed=0;
        UE_LOG(LogGuildTrial,Display,TEXT("Route job=%d (%.0f %.0f) -> (%.0f %.0f) hops=%d"),
            int32(What),S.Position.X,S.Position.Y,Goal.X,Goal.Y,S.Route.Num());
    }
    void StopWork()
    {
        auto& S=Game();
        S.Job=EJob::Idle;S.Work=S.Elapsed=0;S.Route.Reset();
        if (Pawn.IsValid()) Pawn->GetCharacterMovement()->StopMovementImmediately();
    }
    static float Duration(EJob Job)
    {
        return Job==EJob::Serve?1.65f:Job==EJob::Walk?0.f:3.f;
    }
    void Move(float Dt)
    {
        auto& S=Game();
        const FVector Loc=Pawn->GetActorLocation();
        S.Position=Set.Plane(Loc);
        if (Loc.Z<Set.Point(0,0,-20).Z || FMath::Abs(S.Position.X)>733 || FMath::Abs(S.Position.Y)>478)
        {
            ++Faults; StopWork(); S.Position={-128,-187}; Place();
            S.Note(TEXT("看板娘已回到柜台。"));return;
        }
        if (S.Job==EJob::Idle)return;
        S.Elapsed+=Dt;
        if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::D) ||
            PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::S))
        {
            StopWork();return;
        }
        if (S.Elapsed>14.f && !S.Route.IsEmpty())
        {
            ++Faults;StopWork();S.Note(TEXT("没能走到指定位置，重新点一次即可。"));return;
        }
        if (!S.Route.IsEmpty())
        {
            const FVector Delta=Set.InnPoint(S.Route[0],0)-Loc;
            if (Delta.Size2D()>12.)
            {
                auto* Movement=Pawn->GetCharacterMovement();
                // Brake at corners even when rendering a slow frame.
                if (Delta.Size2D()<Movement->Velocity.Size2D()*Dt)
                    Movement->Velocity=Delta.GetSafeNormal2D()*Delta.Size2D()/FMath::Max(Dt,.001f);
                Pawn->AddMovementInput(Delta.GetSafeNormal2D());
                return;
            }
            Pawn->GetCharacterMovement()->StopMovementImmediately();
            S.Route.RemoveAt(0);
            if (!S.Route.IsEmpty())return;
            UE_LOG(LogGuildTrial,Display,TEXT("Arrived job=%d at (%.1f %.1f), elapsed %.2f"),
                int32(S.Job),S.Position.X,S.Position.Y,S.Elapsed);
        }
        S.Work+=Dt;
        if (S.Work>=Duration(S.Job))S.FinishWork();
    }
    void Click(ECmd C)
    {
        auto& S=Game();
        if (C==ECmd::Sound)
        {
            Sound=!Sound;
            if (Sound) Bell(0);
            return;
        }
        if (Overlay!=ECmd::None)
        {
            if (Overlay==ECmd::Journal && C==ECmd::Previous) {BookPage=FMath::Min(BookPage+1,(S.Record.Num()-1)/7);return;}
            if (Overlay==ECmd::Journal && C==ECmd::Later) {BookPage=FMath::Max(0,BookPage-1);return;}
            if (Overlay==ECmd::Pause && (C==ECmd::Journal || C==ECmd::Restart || C==ECmd::Quit))
            {Overlay=C;ReturnPaused=true;BookPage=0;return;}
            if (C==ECmd::Confirm && Overlay==ECmd::Restart)
            {
                S.Fresh();Pace=1;ReturnPaused=false;Place();Frame();Set.Sync(S,Pawn.Get(),1.f);
            }
            if (C==ECmd::Confirm && Overlay==ECmd::Quit)FPlatformMisc::RequestExit(false);
            if (C==ECmd::Resume || C==ECmd::Confirm)
            {
                Overlay=ReturnPaused?ECmd::Pause:ECmd::None;ReturnPaused=false;
            }
            return;
        }
        const bool AtBar=S.Inn();
        switch(C)
        {
        case ECmd::Pause:case ECmd::Journal:case ECmd::Restart:case ECmd::Quit:
            Overlay=C;BookPage=0;break;
        case ECmd::Retry:S.Retry();Pace=1;break;
        case ECmd::Pace:Pace=(Pace+2)%3;break;
        case ECmd::Barrel:if(S.CanBrew())Travel(EJob::Brew,BrewAt);break;
        case ECmd::Serve:
            if(S.CanServe())Travel(EJob::Serve,{FStage::GuestPlace(S.Talking).X,-151.});
            break;
        case ECmd::Cancel:
            if (S.Job!=EJob::Idle) StopWork();
            else S.Act(C);
            break;
        case ECmd::Portal:
            if(S.CanVisit()){StopWork();S.Act(C);}
            break;
        case ECmd::Bait:if (S.CanBait()){S.Act(C);Bell(4);}break;
        case ECmd::Blind:if(S.CanBlind()){S.Act(C);Bell(6);}break;
        case ECmd::Open:if(S.CanOpen()){S.Act(C);Bell(3);}break;
        case ECmd::Fix:case ECmd::Fire:case ECmd::Guard:case ECmd::Remodel:
            S.Act(C);Bell(0);break;
        default:S.Act(C);break;
        }
        if (AtBar!=S.Inn())
        {
            Place(); Frame(); Set.Sync(S,Pawn.Get(),1.f);
            Bell(0);
        }
    }
    void Point(FVector2D P,bool Right)
    {
        if (!Ready || !PC.IsValid() || !Pawn.IsValid()) return;
        const ECmd C=Find(P);
        if (C!=ECmd::None){Click(C);return;}
        auto& S=Game();
        if (Overlay!=ECmd::None || !S.Inn() || P.Y<85 || P.Y>730)return;
        if (Right && (S.Busy() || S.Talking>=0)){Click(ECmd::Cancel);return;}
        const auto Px=Pixels(P,ScreenSize());
        FVector Origin,Dir;
        if (!PC->DeprojectScreenPositionToWorld(Px.X,Px.Y,Origin,Dir) || Dir.Z>=-.01)return;
        const auto Spot=Set.Plane(Origin+Dir*((Set.Point(0,0,0).Z-Origin.Z)/Dir.Z));
        if (FMath::Abs(Spot.X)<683 && FMath::Abs(Spot.Y)<416)
            Travel(EJob::Walk,Spot);
    }
    void Keys()
    {
        auto& S=Game();
        auto Key=[&](FKey K) {return PC->WasInputKeyJustPressed(K);};
        if (Key(EKeys::M)) Click(ECmd::Sound);
        if (Key(EKeys::Escape) || Key(EKeys::SpaceBar))
        {
            if (Overlay!=ECmd::None) Click(ECmd::Resume);
            else if (Key(EKeys::Escape) && (S.Talking>=0 || S.Job!=EJob::Idle))Click(ECmd::Cancel);
            else if (!S.Over())Click(ECmd::Pause);
            return;
        }
        if (Key(EKeys::F1) || Key(EKeys::Tab))
        {
            Click(Overlay==ECmd::Journal?ECmd::Resume:ECmd::Journal);
            return;
        }
        if (Overlay!=ECmd::None || S.Over())return;
        if (S.Fighting())
        {
            if (Key(EKeys::One))Pace=0;
            if (Key(EKeys::Two))Pace=1;
            if (Key(EKeys::Three))Pace=2;
            if (Key(EKeys::Q)) Click(S.CanBait()?ECmd::Bait:ECmd::Blind);
        }
    }
    void Step(UWorld* World,float Dt)
    {
        if (Failed)return;
        if (!Ready)
        {
            if (Start(World))return;
            Wait+=Dt;
            if (Wait>12.f) {Failed=true;UE_LOG(LogGuildTrial,Error,TEXT("No Harbor controller for TideLane"));}
            return;
        }
        if (!PC.IsValid() || !Pawn.IsValid() || !Viewport.IsValid()) return;
        Keys();
        auto& S=Game();
        const bool Pause=Overlay!=ECmd::None || S.Over();
        LimitMovement(Pause || !S.Inn());
        const float Speed=S.Fighting()?(Pace==0?.5f:Pace==2?2.f:1.f):1.f;
        if (!Pause)
        {
            const int32 WasPaid=S.Sales, WasLoot=S.Loot, WasLife=S.Life;
            const bool HadOffer=S.CanBait();
            const EJob OldJob=S.Job;
            if (S.Inn()) Move(Dt);
            // A hitch or a window drag must not skip an entire encounter.
            S.Tick(FMath::Min(Dt,.20f)*Speed);
            if (S.Life<=0)Bell(5);
            else if (S.Sales>WasPaid || S.Loot>WasLoot)Bell(1);
            else if (S.Life<WasLife)Bell(6);
            else if ((!HadOffer && S.CanBait()) || (OldJob==EJob::Brew && !S.Busy()))Bell(0);
        }
        Frame();
        Set.Sync(S,Pawn.Get(),Pause?0.f:Speed);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        if (!Case.IsEmpty()) Replay(Dt);
#endif
    }
    int32 Paint(const FGeometry& Geo,FSlateWindowElementList& List,int32 Layer);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    #include "GuildTrial/GuildQA.inl"
#endif
};

inline int32 STrial::OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& List,
    int32 Layer,const FWidgetStyle&,bool) const
{
    auto G=Game.Pin();
    return G && G->Ready ? G->Paint(Geo,List,Layer):Layer;
}
inline FReply STrial::OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E)
{
    auto G=Game.Pin();
    if (!G || (E.GetEffectingButton()!=EKeys::RightMouseButton && E.GetEffectingButton()!=EKeys::LeftMouseButton))
        return FReply::Unhandled();
    G->Point(FPlay::FromPixels(Geo.AbsoluteToLocal(E.GetScreenSpacePosition()),Geo.GetLocalSize()),
        E.GetEffectingButton()==EKeys::RightMouseButton);
    return FReply::Handled();
}
inline FReply STrial::OnMouseMove(const FGeometry& Geo,const FPointerEvent& E)
{
    if(auto G=Game.Pin())G->Cursor=FPlay::FromPixels(Geo.AbsoluteToLocal(E.GetScreenSpacePosition()),Geo.GetLocalSize());
    return FReply::Unhandled();
}
inline FCursorReply STrial::OnCursorQuery(const FGeometry&,const FPointerEvent&) const
{
    if (auto G=Game.Pin())
        if (G->Find(G->Cursor)!=ECmd::None)return FCursorReply::Cursor(EMouseCursor::Hand);
    return FCursorReply::Cursor(EMouseCursor::Default);
}
}

