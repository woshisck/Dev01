#pragma once
#include "GuildTrial/Flow01Stage.h"
#include "GuildTrial/Flow01Art.h"

namespace GuildFlow01
{
struct FGame;
class SStory final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SStory) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FGame> InGame)
    {Play=InGame; SetVisibility(EVisibility::Visible);ForceVolatile(true);}
    virtual FVector2D ComputeDesiredSize(float) const override {return {1600,900};}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,
        int32,const FWidgetStyle&,bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override;
    virtual FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override;
private:
    TWeakPtr<FGame> Play;
};
struct FHit
{
    EAct Act=EAct::Nothing;
    int Param=-1;
    V2 Min=V2::ZeroVector,Max=V2::ZeroVector;
    bool Inside(V2 P)const{return P.X>=Min.X && P.X<=Max.X && P.Y>=Min.Y && P.Y<=Max.Y;}
    V2 Center()const{return (Min+Max)*.5;}
};
struct FGame : TSharedFromThis<FGame>
{
    FRun S;
    Art::FDiorama Set;
    FArt Artbook;
    TWeakObjectPtr<AYogHarborController> PC;
    TWeakObjectPtr<ACharacter> Pawn;
    TWeakObjectPtr<USpringArmComponent> Boom;
    TWeakObjectPtr<UCameraComponent> Lens;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SStory> HUD;
    TArray<FHit> Hits;
    V2 Mouse={-300,-300},DownAt=Mouse,Pan=V2::ZeroVector;
    EItem Drag=EItem::None;
    double Zoom=1,Yaw=0,Wait=0,RealTime=0;
    bool On=false,Failed=false,Audio=true,bAwaitPlayer=false;
    int Announced=-1;
    static double Scale(V2 Size){return GuildTrial::FPlay::Scale(Size);}
    static V2 Offset(V2 Size){return GuildTrial::FPlay::Offset(Size);}
    static V2 Pixels(V2 P,V2 Size){return GuildTrial::FPlay::Pixels(P,Size);}
    static V2 From(V2 P,V2 Size){return GuildTrial::FPlay::FromPixels(P,Size);}
    V2 Size()const
    {
        V2 Ext(1600,900);
        if(Viewport.IsValid())Viewport->GetViewportSize(Ext);
        return Ext;
    }
    V2 Screen(V2 P,double Z=0)const
    {
        V2 Out;
        if(!PC.IsValid() || !PC->ProjectWorldLocationToScreen(Set.WorldPos(P,Z),Out))return {-4000,-4000};
        return From(Out,Size());
    }
    V2 Plane(V2 Point,double Z=0)const
    {
        const V2 PX=Pixels(Point,Size());
        FVector Eye,Dir;
        if(!PC.IsValid() || !PC->DeprojectScreenPositionToWorld(PX.X,PX.Y,Eye,Dir) || Dir.Z>=-.01)return {-4000,-4000};
        return Set.LocalXY(Eye+Dir*((Set.WorldPos(V2::ZeroVector,Z).Z-Eye.Z)/Dir.Z));
    }
    FHit At(V2 P)const
    {
        for(int I=Hits.Num()-1;I>=0;--I)if(Hits[I].Inside(P))return Hits[I];
        return {};
    }
    int Hero(V2 P)const
    {
        if(S.Beat==EBeat::Book || S.Beat==EBeat::Crossing)return -1;
        double Best=1.e9;int Chosen=-1;
        auto Try=[&](int I,V2 Spot,double H,double Width)
        {
            const V2 Base=Screen(Spot,0),Top=Screen(Spot,H);
            const double W=FMath::Clamp((Base-Top).Size()*.40,Width*.74,Width*1.35);
            const double F=FMath::Clamp(V2::DotProduct(P-Base,Top-Base)/FMath::Max(1.,(Top-Base).SizeSquared()),0.,1.);
            const double D=(P-FMath::Lerp(Base,Top,F)).Size()+.10*(P-(Base+Top)*.5).Size();
            if(D<W && D<Best){Best=D;Chosen=I;}
        };
        for(int I=0;I<3;++I)
        {
            const auto& H=S.Heroes[I];if(H.Alive())Try(I,H.At,I==C?237.:193.,44.);
        }
        if(S.Inn())
        {
            if(Drag==EItem::None)Try(Host,S.Position,197.,33.);
            if(S.Endless)Try(Merchant,Tavern().Trader,211,53);
        }
        else Try(King,{663,-27},279,57);
        return Chosen;
    }
    int Station(V2 P)const
    {
        for(int I=0;I<3;++I)
        {
            const auto Q=Screen(Tavern().Stations[I],68);
            if((P-Q).Size()<65. || (Plane(P)-Tavern().Stations[I]).Size()<96)return I;
        }
        return -1;
    }
    int SeatSlot(V2 P)const
    {
        for(int I=0;I<3;++I)
        {
            const V2 Half=Radius(I)+V2(29,20);
            for(double Z:{0.,60.,110.})
            {
                const V2 Q=Plane(P,Z)-Tavern().Tables[I];
                if(FMath::Abs(Q.X)<Half.X && FMath::Abs(Q.Y)<Half.Y)return I;
            }
        }
        return -1;
    }
    bool OverPortal(V2 P)const
    {
        return S.Seal() && (Plane(P,12)-(S.Inn()?Tavern().Portal:HallSeal)).Size()<123.;
    }
    InnB::FIconAtlas ShopArt;
    int DragMeal=-1;
    TOptional<FHit> Pad;
    void ResetInput(){DragMeal=-1;Drag=EItem::None;Pad.Reset();}
    bool GuestUnder(V2 P)const
    {
        if(!S.Trading() || S.Seller()<0 || S.Building)return false;
        const V2 AtGuest=FRun::GuestPosition({0,141});
        const V2 Head=Screen(AtGuest,100);
        return (P-Head).Size()<76 || (Plane(P,60)-AtGuest).Size()<88;
    }
    EPlace UnderDesk(V2 P)const
    {
        if(!S.Trading() || S.Building || S.Modal())return EPlace::None;
        if(GuestUnder(P))return EPlace::Guest;
        double Nearest=118;
        EPlace Which=EPlace::None;
        for(auto D:{EPlace::Bench,EPlace::Rack,EPlace::Nest,EPlace::Garden,EPlace::Dealer,EPlace::Lab,EPlace::Smithy})
        {
            const double Distance=(Plane(P,D==EPlace::Dealer?108:77)-WorkPoint(D)).Size();
            if(Distance<Nearest){Nearest=Distance;Which=D;}
        }
        return Which;
    }
    void TrackPad(V2 P)
    {
        if(!Pad.IsSet() || S.Desk!=EPlace::Lab || S.Workshop())return;
        const V2 Q=(P-Pad->Min)/(Pad->Max-Pad->Min);
        S.Pub.Powder=FMath::Clamp(Q.X,.05,.99);
        S.Pub.Swirl=FMath::Clamp(1.-Q.Y,.05,.99);
    }
    void Hover(V2 P)
    {
        Mouse=P;TrackPad(P);
        if(!S.Menu && S.Beat==EBeat::Inspect)S.Watch(Hero(P));
    }
    void ResetCam(){Pan={0,0};Yaw=0;Zoom=1.;}
    void CamKeys(double Dt)
    {
        auto Axis=[&](FKey Key){return PC->IsInputKeyDown(Key)?1.:0.;};
        if(PC->WasInputKeyJustPressed(EKeys::Home))ResetCam();
        Yaw=FMath::UnwindDegrees(Yaw+(Axis(EKeys::E)-Axis(EKeys::Q))*85.*Dt);
        V2 Step=V2(Axis(EKeys::D)-Axis(EKeys::A),Axis(EKeys::S)-Axis(EKeys::W)).GetSafeNormal();
        Pan+=Step.GetRotated(Yaw)*(Dt*665.*Zoom);
        Pan.X=FMath::Clamp(Pan.X,-730.,730.);Pan.Y=FMath::Clamp(Pan.Y,-585.,585.);
    }
    void Camera()
    {
        const auto Ext=Size();
        if(!Boom.IsValid() || !Lens.IsValid() || Ext.X<1 || Ext.Y<1)return;
        const double Angle=FMath::DegreesToRadians(Yaw);
        const double Span=1200.*FMath::Abs(FMath::Cos(Angle))+1600.*FMath::Abs(FMath::Sin(Angle));
        const double Base=(S.Inn()?2420.:2535.)+FMath::Max(0.,Span-1200.)*.84;
        const double Width=Base*Zoom*Ext.X/(1600.*Scale(Ext));
        Boom->SetWorldRotation(FRotator(S.Inn()?-48.:-50.,Yaw-45.,0));
        Boom->TargetArmLength=Width/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
        Boom->TargetOffset=Set.WorldPos(Pan+V2(0,S.Inn()?-6.:-9.).GetRotated(Yaw),S.Inn()?60:42)-Pawn->GetActorLocation();
    }
    bool Start(UWorld* World)
    {
        PC=Cast<AYogHarborController>(World->GetFirstPlayerController());Viewport=World->GetGameViewport();
        if(!PC.IsValid() || !Viewport.IsValid() || !PC->IsLocalController())return false;
        Pawn=Cast<ACharacter>(PC->GetPawn());if(!Pawn.IsValid())return false;
        Boom=Pawn->FindComponentByClass<USpringArmComponent>();Lens=Pawn->FindComponentByClass<UCameraComponent>();
        if(!Boom.IsValid() || !Lens.IsValid() || !Set.Open(World) || !Artbook.Load() || (Fusion() && !ShopArt.Load()))
        {Failed=true;UE_LOG(LogGuildTrial,Error,TEXT("GameFlow01 unavailable: check map, art and character assets"));return false;}
        PC->SetIgnoreMoveInput(true);
        Pawn->GetCharacterMovement()->DisableMovement();
        Pawn->SetActorLocation(Set.WorldPos({0,0},-186),false,nullptr,ETeleportType::TeleportPhysics);
        Lens->bOverrideAspectRatioAxisConstraint=true;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        Lens->SetConstraintAspectRatio(false);Lens->SetFieldOfView(29.f);
        Boom->bDoCollisionTest=false;Camera();Set.Update(S,Yaw);
        HUD=SNew(SStory,AsShared());
        Viewport->AddViewportWidgetContent(HUD.ToSharedRef(),85);
        PC->bShowMouseCursor=true;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
        bAwaitPlayer=FParse::Param(FCommandLine::Get(),TEXT("Guild01Wait"));
        S.CheckMorning();
        On=true;
        if(Fusion())UE_LOG(LogGuildTrial,Display,TEXT("GuildFusion ready | GameFlow01, InnB and InnC, 1/2/3x"));
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        FParse::Value(FCommandLine::Get(),TEXT("Guild01QA="),Case);
#endif
        UE_LOG(LogGuildTrial,Display,TEXT("GameFlow01 ready | map=%s camera=%s art=%d wait=%d"),*World->GetMapName(),
            *Lens->GetName(),Artbook.Images.Num(),bAwaitPlayer);
        return true;
    }
    void Close()
    {
        if(On && PC.IsValid())PC->SetIgnoreMoveInput(false);
        if(HUD && Viewport.IsValid())Viewport->RemoveViewportWidgetContent(HUD.ToSharedRef());
        HUD.Reset();On=false;
    }
    void Action(FHit Hit)
    {
        using E=EAct;
        switch(Hit.Act)
        {
        case E::Next:
            if(bAwaitPlayer){bAwaitPlayer=false;S.Age=0;}
            else if(S.Beat==EBeat::Book)S.PageNext();
            else if(S.Beat==EBeat::Explain){S.SetBeat(EBeat::PotionLine);S.Profile=A;}
            else if(S.Beat==EBeat::Panic){S.Speed=1;S.SetBeat(EBeat::Escape);}
            break;
        case E::Back:if(S.Beat==EBeat::Book){S.Page=FMath::Max(0,S.Page-1);S.Age=0;}break;
        case E::Replay:S.Page=0;S.Age=0;break;
        case E::Repair:S.Repair();break;
        case E::Tab:S.ToggleBag(EBag(Hit.Param));break;
        case E::Prepare:
            if(S.Beat==EBeat::Warning){S.Bag=EBag::Shut;S.Spawn(false);S.SetBeat(EBeat::Arrive);S.Bell=3;}
            break;
        case E::Pause:S.SetTime(0);break;
        case E::Normal:S.SetTime(1);break;
        case E::Fast:S.SetTime(2);break;
        case E::Triple:if(Fusion())S.SetTime(3);break;
        case E::Guild:
        {
            const auto Command=EDeal(Hit.Param);
            const EBeat Before=S.Beat;
            S.GuildAction(Command);
            if(S.Beat!=Before && (S.Beat==EBeat::Crossing || Before==EBeat::Book))
            {ResetCam();bAwaitPlayer=false;ResetInput();}
            break;
        }
        case E::ProductSlot:
            if(S.Workshop())break;
            if(Hit.Param>=100)S.BuyStock(Hit.Param-100);
            else S.Cook(Hit.Param);
            break;
        case E::Attack:case E::Test:S.StartBattle();break;
        case E::Ash:S.Cast();break;
        case E::Done:S.Dismiss();break;
        case E::Portal:if(S.Seal() && (!S.Live || S.CanTransfer())){S.Travel();ResetCam();}break;
        case E::Take:
            if(Hit.Param>=0 && Hit.Param<3)
            {
                if(S.Near(Hit.Param))S.Collect(Hit.Param);
                else S.Walk(AtStation(Hit.Param));
            }
            break;
        case E::Anchor:
            if(S.Beat==EBeat::Memory){S.Data.Anchor=true;S.SetBeat(EBeat::Explain);S.Profile=A;S.Bell=1;}
            break;
        case E::Build:S.ToggleBuild();break;
        case E::Recover:S.Recover();break;
        case E::Remove:S.RemoveFurniture();break;
        case E::Trade:S.OpenTrade();break;
        case E::Sell:if(Hit.Param>=0 && Hit.Param<Stock)S.Sell(EItem(Hit.Param));break;
        case E::Close:S.Deselect();break;
        case E::Restart:S.WantReset=true;break;
        case E::Confirm:
            if(S.WantReset){S=FRun();S.CheckMorning();ResetInput();ResetCam();bAwaitPlayer=Fusion();Announced=-1;}break;
        case E::Sandbox:S.ToggleBox();break;
        case E::Home:ResetCam();break;
        case E::Sound:Audio=!Audio;break;
        case E::Menu:case E::Resume:S.Menu=!S.Menu;break;
        case E::Quit:FPlatformMisc::RequestExit(false);break;
        default:break;
        }
    }
    bool Down(V2 P,bool Right)
    {
        Hover(P);
        if(Right)
        {
            const bool TakeOrder=S.Trading() && !S.Modal() && !S.Panel() && !S.Workshop() && GuestUnder(P);
            ResetInput();
            if(TakeOrder)S.AskFor(EPlace::Guest);else S.Deselect();
            return false;
        }
        const auto Hit=At(P);
        if(Drag!=EItem::None || DragMeal>=0)return false;
        if(Hit.Act==EAct::Meal && S.Trading() && S.Desk==EPlace::Guest && !S.Workshop())
        {
            if(Hit.Param<0 || Hit.Param>InnB::Coat || !S.Pub.Qty[Hit.Param])return false;
            DragMeal=Hit.Param;DownAt=P;S.Pub.Tray=Hit.Param;return true;
        }
        if(Hit.Act==EAct::BrewPad && S.Desk==EPlace::Lab)
        {Pad=Hit;TrackPad(P);return true;}
        if(Hit.Act==EAct::Item && S.Have(EItem(Hit.Param)) && !S.Modal())
        {
            Drag=EItem(Hit.Param);DownAt=P;S.Focus=S.Profile=-1;return true;
        }
        if(Hit.Act!=EAct::Nothing){Action(Hit);return false;}
        if(S.Modal() || S.Held() || S.Beat==EBeat::Crossing)return false;
        if(S.Beat==EBeat::Book)
        {
            if(bAwaitPlayer || S.Page<5)Action({EAct::Next});
            return false;
        }
        if(S.Live && S.Panel()){S.Deselect();return false;}
        if(S.RaidActive() && S.Combat() && !S.Speed)
        {
            const int Who=Hero(P);
            S.Profile=Who>=0 && Who<3 && Who!=S.Profile?Who:-1;
            S.Focus=-1;return false;
        }
        if(S.Trading() && (S.QueueOrder>=0 || S.WorkLeft>0))return false;
        if(OverPortal(P)){Action({EAct::Portal});return false;}
        if(S.Inn())
        {
            if(S.Building)
            {
                const int I=SeatSlot(P);
                S.Focus=I>=0 && S.Data.Placed[I]?I:-1;return false;
            }
            if(S.Trading())
            {
                const auto D=UnderDesk(P);
                if(D!=EPlace::None)S.AskFor(D);
                else{S.WalkingTo=EPlace::None;S.Walk(Plane(P));}
                return false;
            }
            if(Fusion() && S.NeededStation()>=0)
            {
                const int I=S.NeededStation();
                if(Station(P)==I || (Plane(P)-AtStation(I)).Size()<76.)
                {S.Walk(AtStation(I));return false;}
            }
            // From the default angle a guest's hat can project over the rear
            // aisle. Honour a ground click at the active work surface first.
            const V2 Ground=Plane(P);
            for(int I=0;I<3;++I)if(S.Available(I) && Ground.Y<=-287. &&
                FMath::Abs(Ground.X-Tavern().Stations[I].X)<(I==1?148.:106.) && Ground.Y>=-560.)
            {
                S.Walk(AtStation(I));
                return false;
            }
            const int Who=Hero(P);
            if(Who==Merchant){S.OpenTrade();return false;}
            if(Who>=0){S.Profile=S.Profile==Who?-1:Who;S.Focus=-1;return false;}
            const int What=Station(P);
            if(What>=0 && S.Available(What))S.Walk(Tavern().Stations[What]+V2(0,132));
            else S.Walk(Plane(P));
        }
        else
        {
            const int I=CellAt(Plane(P));
            if(I==-1)S.Deselect();
            else S.ChooseRoom(I);
        }
        return false;
    }
    void Drop(V2 P)
    {
        if(Pad.IsSet()){TrackPad(P);Pad.Reset();return;}
        if(DragMeal>=0)
        {
            const int Id=DragMeal;DragMeal=-1;
            const auto Target=At(P);
            if((P-DownAt).Size()>7. && (GuestUnder(P) || (Target.Act==EAct::Guild && Target.Param==int(EDeal::Order))))S.SendOrder(Id);
            return;
        }
        const auto Item=Drag;
        Drag=EItem::None;Hover(P);
        if(Item==EItem::None || !S.Have(Item) || S.Modal() || (P-DownAt).Size()<7.)return;
        const FHit Hit=At(P);
        if(Hit.Act==EAct::Item)
        {
            if(S.Inn() && Item!=EItem(Hit.Param))S.Combine(Item,EItem(Hit.Param));
            return;
        }
        if(Hit.Act!=EAct::Nothing && Hit.Act!=EAct::Go)return;
        if(!S.Inn()){S.Place(Item,CellAt(Plane(P)));return;}
        if(S.Building){S.PutFurniture(Item,SeatSlot(P));return;}
        const int Who=Hit.Act==EAct::Go?Hit.Param:Hero(P);
        if(Who==A || Who==C)S.Give(Item,Who);
    }
    void Keys(double Dt)
    {
        auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Key(EKeys::Escape))
        {
            if(Drag!=EItem::None || DragMeal>=0 || Pad.IsSet()){ResetInput();return;}
            if(S.Live && !S.Menu && !S.WantReset && (S.Panel() || S.WalkingTo!=EPlace::None))
            {if(S.WorkLeft<=0)S.CloseDesk();else S.Menu=true;return;}
            if(S.WantReset){S.WantReset=false;return;}
            if(S.Shop || S.Menu || S.Profile>=0 || S.Focus>=0)S.Deselect();
            else S.Menu=true;
            return;
        }
        if(S.Menu || S.WantReset)return;
        if(S.Beat==EBeat::Book)
        {
            if(Key(EKeys::Left))Action({EAct::Back});
            else if(Key(EKeys::SpaceBar) || Key(EKeys::Right) || Key(EKeys::Enter))Action({EAct::Next});
            return;
        }
        if(S.Beat==EBeat::Crossing)return;
        CamKeys(Dt);
        if(S.Shop || Drag!=EItem::None || DragMeal>=0 || Pad.IsSet())return;
        if(Fusion())
        {
            if(Key(EKeys::One))S.SetTime(1);
            if(Key(EKeys::Two))S.SetTime(2);
            if(Key(EKeys::Three))S.SetTime(3);
            if(Key(EKeys::R) && S.CanCast())S.Cast();
            if(Key(EKeys::G) && S.Trading())
            {if(S.Desk==EPlace::Board)S.CloseDesk();else S.AskFor(EPlace::Board);}
            if(Key(EKeys::Tab) && S.Live && (S.Trading() || S.Planning()) && S.CanTransfer())
            {S.Travel();ResetCam();}
        }
        if(Key(EKeys::F))S.Interact();
        if(Key(EKeys::SpaceBar) && (S.CanTime() || (Fusion() && (S.Beat==EBeat::Pause || S.Beat==EBeat::Play))))S.SetTime(S.Speed>0?0:S.Beat==EBeat::Play?1:Fusion()?S.UserRate:1);
        if(!Fusion() && Key(EKeys::One) && S.CanCast())S.Cast();
    }
    void Announce()
    {
        if(Announced==int(S.Beat))return;
        Announced=int(S.Beat);
        UE_LOG(LogGuildTrial,Display,TEXT("Flow01 step %d | gold=%d hp=%d souls=%d threat=%d anchor=%d sandbox=%d A=%d B=%d C=%d"),
            Announced,S.Data.Gold,S.Data.HP,S.Data.Souls,S.Data.Threat,S.Data.Anchor,S.Testing,
            S.Heroes[A].HP,S.Heroes[B].HP,S.Heroes[C].HP);
    }
    void Step(UWorld* World,float Dt)
    {
        if(Failed)return;
        if(!On)
        {
            if(!Start(World) && (Wait+=Dt)>20.)
            {Failed=true;UE_LOG(LogGuildTrial,Error,TEXT("No TideLane controller for GameFlow01"));}
            return;
        }
        if(!PC.IsValid() || !Pawn.IsValid() || !Viewport.IsValid())return;
        if(const auto* Loading=World->GetGameInstance()->GetSubsystem<ULoadingScreenManager>())
            if(Loading->GetLoadingScreenDisplayStatus())return;
        const double Delta=FMath::Min(double(Dt),.18);
        RealTime+=Delta;
        Keys(Delta);
        if(!bAwaitPlayer)S.Tick(Delta);
        if(S.Bell>=0)
        {
            if(Audio && World->AllowAudioPlayback())HarborTide::Broadcast(World,S.Bell);
            S.Bell=-1;
        }
        Camera();Set.Update(S,Yaw);
        if(!S.Menu && S.Beat==EBeat::Inspect)S.Watch(Hero(Mouse));
        Announce();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        if(!Case.IsEmpty())Replay(Delta);
#endif
    }
    int32 Draw(const FGeometry&,FSlateWindowElementList&,int32);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    #include "GuildTrial/Flow01QA.inl"
#endif
};
inline int32 SStory::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& List,
    int32 Layer,const FWidgetStyle&,bool) const
{
    auto P=Play.Pin();return P && P->On?P->Draw(G,List,Layer):Layer;
}
inline V2 ScreenPoint(const FGeometry& G,const FPointerEvent& E)
{return FGame::From(G.AbsoluteToLocal(E.GetScreenSpacePosition()),G.GetLocalSize());}
inline FReply SStory::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin())
    {
        const bool Right=E.GetEffectingButton()==EKeys::RightMouseButton;
        if(!Right && E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        if(P->Down(ScreenPoint(G,E),Right))return FReply::Handled().CaptureMouse(SharedThis(this));
        if(Right && HasMouseCapture())return FReply::Handled().ReleaseMouseCapture();
    }
    return FReply::Handled();
}
inline FReply SStory::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Handled();
    if(auto P=Play.Pin())P->Drop(ScreenPoint(G,E));
    return FReply::Handled().ReleaseMouseCapture();
}
inline FReply SStory::OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin())
        if(P->S.Beat==EBeat::Book || P->At(ScreenPoint(G,E)).Act==EAct::Item)return OnMouseButtonDown(G,E);
    return FReply::Handled();
}
inline FReply SStory::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin())P->Hover(ScreenPoint(G,E));
    return FReply::Handled();
}
inline FReply SStory::OnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    if(auto P=Play.Pin())
        if(!P->S.Menu && !P->S.WantReset && !P->S.Shop && P->S.Beat!=EBeat::Book && P->S.Beat!=EBeat::Crossing)
            P->Zoom=FMath::Clamp(P->Zoom-E.GetWheelDelta()*.08,.57,1.47);
    return FReply::Handled();
}
inline void SStory::OnMouseCaptureLost(const FCaptureLostEvent&)
{if(auto P=Play.Pin())P->ResetInput();}
inline FCursorReply SStory::OnCursorQuery(const FGeometry&,const FPointerEvent&)const
{
    if(auto P=Play.Pin())
    {
        if(P->Drag!=EItem::None || P->DragMeal>=0 || P->Pad.IsSet())return FCursorReply::Cursor(EMouseCursor::GrabHandClosed);
        const auto Hit=P->At(P->Mouse);
        if(Hit.Act==EAct::Item || Hit.Act==EAct::Meal)return FCursorReply::Cursor(EMouseCursor::GrabHand);
        if((Hit.Act!=EAct::Nothing && Hit.Act!=EAct::Block) || P->OverPortal(P->Mouse) ||
            (P->S.Inn() && (P->Hero(P->Mouse)>=0 || P->Station(P->Mouse)>=0 || P->UnderDesk(P->Mouse)!=EPlace::None)) ||
            (!P->S.Inn() && CellAt(P->Plane(P->Mouse))>=0 && P->S.Beat!=EBeat::Book))
            return FCursorReply::Cursor(EMouseCursor::Hand);
    }
    return FCursorReply::Cursor(EMouseCursor::Default);
}
}
