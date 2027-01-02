#pragma once
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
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
    double RoomZoom=1;
    bool WatchingNest=false;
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
        if(!S.Inn() && !Set.OldGallery)P=S.RoomView>=0?P+Vault::Centre(S.RoomView):Vault::Site(P);
        if(!PC.IsValid() || !PC->ProjectWorldLocationToScreen(Set.WorldPos(P+S.RoomOrigin(),Z+S.FloorHeight()),Out))return {-4000,-4000};
        return From(Out,Size());
    }
    V2 Plane(V2 Point,double Z=0)const
    {
        const V2 PX=Pixels(Point,Size());
        FVector Eye,Dir;
        if(!PC.IsValid() || !PC->DeprojectScreenPositionToWorld(PX.X,PX.Y,Eye,Dir) || Dir.Z>=-.01)return {-4000,-4000};
        const V2 Ground=Set.LocalXY(Eye+Dir*((Set.WorldPos(V2::ZeroVector,Z+S.FloorHeight()).Z-Eye.Z)/Dir.Z))-S.RoomOrigin();
        if(S.Inn() || Set.OldGallery)return Ground;
        return S.RoomView>=0?Ground-Vault::Centre(S.RoomView):Vault::Ledger(Ground);
    }
    FHit At(V2 P)const
    {
        for(int I=Hits.Num()-1;I>=0;--I)if(Hits[I].Inside(P))return Hits[I];
        return {};
    }
    bool HeroInCircle(V2 P,V2 Origin,double Height,double Radius)const
    {return (Screen(Origin,Height)-P).Size()<Radius;}
    int Hero(V2 P,bool PatrolOnly=false)const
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
        if(PatrolOnly)
        {
            for(int I=0;I<S.Invaders.Num();++I)
            {
                const auto& Scout=S.Invaders[I];
                if(Scout.H.Alive())Try(I,Scout.H.At,Scout.Kind==C?237.:193.,44.);
            }
            return Chosen;
        }
        for(int I=0;I<3;++I)
        {
            const auto& H=S.Heroes[I];if(H.Alive() && !S.Backstage)Try(I,H.At,I==C?237.:193.,44.);
        }
        if(S.Inn())
        {
            if(Drag==EItem::None && (!S.Chapter() || !S.Backstage))Try(Host,S.Position,197.,33.);
            if(S.DealerHere() && !S.Backstage)Try(Merchant,Tavern().Trader,211,53);
        }
        else Try(King,{663,-27},279,57);
        return Chosen;
    }
    V2 WorkSurface(int I)const
    {
        const int Trade=I==0?1:I==1?0:3;
        return Fusion()?S.Data.Shops.World(Trade,Tavern().Stations[I]):Tavern().Stations[I];
    }
    bool OnWorktop(V2 P, int I)const
    {
        if(!Fusion())return false;
        const V2 Local=Plane(P,I==0?110.:104.)-WorkSurface(I);
        return FMath::Abs(Local.X)<206. && FMath::Abs(Local.Y)<102.;
    }
    int Station(V2 P)const
    {
        if(Fusion() && !S.Backstage)return -1;
        if(S.Chapter())
        {
            if(!S.StationOpen() || S.Building)return -1;
            // Both the workstation itself and its front worktop are targets.
            const auto Body=[&](V2 At,double Z,V2 Radius)
            {
                const V2 Offset=Plane(P,Z)-At;
                return FMath::Abs(Offset.X)<Radius.X && FMath::Abs(Offset.Y)<Radius.Y;
            };
            if(Body({-804.,453.},143.,{160.,137.}) || Body(WorkSurface(0),111.,{214.,127.}))return 0;
            if(Body({-812.,-454.},140.,{155.,140.}) || Body(WorkSurface(1),104.,{244.,130.}))return 1;
            if(Body(WorkSurface(2),85.,{122.,130.}) || Body({481.,344.},113.,{146.,95.}))return 2;
            return -1;
        }
        for(int I=0;I<3;++I)
        {
            const auto Q=Screen(WorkSurface(I),68);
            if((I<2 && OnWorktop(P,I)) || (P-Q).Size()<65. || (Plane(P)-WorkSurface(I)).Size()<96)return I;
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
        if(S.Backstage || !S.Seal() || S.RoomView>=0)return false;
        if(!S.Inn() && !Set.OldGallery)
            return !S.Testing && Vault::Site(Plane(P,13.)-Set.PortalSite()).Size()<90.;
        return (Plane(P,12)-(S.Inn()?Tavern().Portal:HallSeal)).Size()<123.;
    }
    InnB::FIconAtlas ShopArt;
    #include "GuildTrial/RavenFaces.inl"
    int DragMeal=-1,DragKit=-1;
    TOptional<FHit> Pad;
    void ResetInput(){Panning=false;Set.GelPlay.Following=false;DragKit=DragMeal=-1;Drag=EItem::None;Pad.Reset();}
    bool GuestUnder(V2 P)const
    {
        if(!S.Trading() || S.Backstage || S.Seller()<0 || S.Building)return false;
        const V2 AtGuest=FRun::GuestPosition({0,141});
        const V2 Head=Screen(AtGuest,100);
        return (P-Head).Size()<76 || (Plane(P,60)-AtGuest).Size()<88;
    }
    void TrackPad(V2 P)
    {
        if(Pad.IsSet() && Pad->Act==EAct::ScrollBag)
        {
            const double T=FMath::Clamp((P.X-Pad->Min.X)/(Pad->Max.X-Pad->Min.X),0.,1.);
            S.RibbonStart=FMath::RoundToInt(T*S.LastStack());
            return;
        }
        if(!Pad.IsSet() || S.Desk!=EPlace::Lab || S.Workshop())return;
        const V2 Q=(P-Pad->Min)/(Pad->Max-Pad->Min);
        S.Pub.Powder=FMath::Clamp(Q.X,.05,.99);
        S.Pub.Swirl=FMath::Clamp(1.-Q.Y,.05,.99);
    }
    void Hover(V2 P)
    {
        Mouse=P;TrackPad(P);
        if(Set.GelPlay.Following)Set.GelPlay.Seek(Plane(P,2.),false);
        if(Set.GelPlay.WindUp)Set.GelPlay.AimAt(Plane(P,2.));
        if(!Lesson && !S.Menu && S.Beat==EBeat::Inspect)S.Watch(Hero(P));
    }
    #include "GuildTrial/InnControl.inl"
    bool NestReady()const
    {
        return Set.StoryCast && S.Trading() && S.Backstage && !S.Fitting && S.Panel() &&
               S.Desk==EPlace::Nest && !S.Approaching() && Set.Worktops[3] && Set.Nursery[2].Guard;
    }
    void NurseryLens()
    {
        // Keep the same camera and profile. The recipe card takes the left
        // third of the display. Locate the bowl in the *placed* worktop.
        const V2 Ext=Size();
        const double Ratio=Ext.X/(1600.*Scale(Ext));
        const FVector Bowl=Set.Worktops[3]->GetComponentTransform().TransformPosition({322.,334.,56.});
        const FRotator Look(-23.,-45.,0.);
        const double Width=165.;
        Boom->SetWorldRotation(Look);
        Boom->TargetArmLength=Width*Ratio/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
        Boom->TargetOffset=Bowl+Look.RotateVector(FVector(0.,-Width*.155,-Width*.026))-Pawn->GetActorLocation();
    }
    void Camera()
    {
        const auto Ext=Size();
        if(!Boom.IsValid() || !Lens.IsValid() || Ext.X<1 || Ext.Y<1)return;
        if(WatchingNest && !NestReady())WatchingNest=false;
        if(WatchingNest){ViewKey=INDEX_NONE;Lens->SetFieldOfView(S.Backstage?29.7f:36.87f);NurseryLens();return;}
        if(Set.Watch.Active && Set.Watch.Close)
        {
            const auto& W=Set.Watch;
            const FVector Target=Art::FDiorama::XYZ(Vault::Centre(W.Room()))+W.Focus();
            const double Ratio=Ext.X/(1600.*Scale(Ext));
            ViewKey=INDEX_NONE;Lens->SetFieldOfView(29.f);
            Boom->SetWorldRotation(FRotator(-19.,-27.,0.));
            Boom->TargetArmLength=W.Span()*Ratio/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
            Boom->TargetOffset=Set.WorldPos(V2(Target),Target.Z)-Pawn->GetActorLocation();
            return;
        }
        if(Set.GelPlay.Active())
        {
            const double Ratio=Ext.X/(1600.*Scale(Ext));
            ViewKey=INDEX_NONE;Lens->SetFieldOfView(29.f);
            Boom->SetWorldRotation(FRotator(-28.,-45.,0.));
            Boom->TargetArmLength=765.*RoomZoom*Ratio/(2.*FMath::Tan(FMath::DegreesToRadians(.5*Lens->FieldOfView)));
            Boom->TargetOffset=Set.WorldPos(Vault::Centre(Set.GelPlay.Room),79.)-Pawn->GetActorLocation();
            return;
        }
        if(S.RoomView>=0)
        {
            // Perspective and centre of the original B three-quarter camera, in cm.
            const double Ratio=Ext.X/(1600.*Scale(Ext));
            const int I=S.RoomView;
#if defined(YOG_SLATE_WARD)
            if(Vault::Ash() && !Set.OldGallery)
            {
                if(ViewKey!=10+I)RoomPan=V2::ZeroVector;
                const auto& CameraPose=Set.Ward.Cells[I];
                const V2 XY=Vault::Centre(I)+RoomPan+V2(CameraPose.Target);
                FrameView(10+I,Set.WorldPos(XY,CameraPose.Target.Z),CameraPose.Arm*RoomZoom*Ratio*LensScale(CameraPose.Field),CameraPose.Pitch,CameraPose.Yaw+45.,CameraPose.Field);
                return;
            }
#endif
            const bool Special=!Set.OldGallery && (I==Gate || I==Dais || !S.Data.Open(I));
            const bool Crown=I==Dais || I==Gate;
            const FRotator Face(Special?-40.:-40.60,Special?-32.5:-22.67,0);
            if(ViewKey!=10+I)RoomPan=V2::ZeroVector;
            const double Arm=(Crown?2940.:Special?2665.:Set.OldGallery?2370.:2500.)*RoomZoom*Ratio;
            const V2 Centre=Set.OldGallery?V2::ZeroVector:Vault::Centre(I);
            const auto Point=Set.WorldPos(Centre+RoomPan+(Special?V2(0,-8):V2(-7,3)),Crown?154:Special?133:Set.OldGallery?94:105);
            FrameView(10+I,Point,Arm*LensScale(29.),Face.Pitch,Face.Yaw);
            return;
        }
        const double Angle=FMath::DegreesToRadians(Yaw);
        if(S.Chapter() && S.Beat==EBeat::Audience)
        {
            // The map transition hides the cut. Show both visitors above the
            // dialogue strip. Pan, rotate, zoom and Home remain available.
            const double Ratio=Ext.X/(1600.*Scale(Ext));
            FrameView(3,Set.WorldPos(Vault::Centre(Dais)+Pan+V2(0.,34.),62.),2015.*Ratio*Zoom*LensScale(29.),-37.,-24.+Yaw);
            return;
        }
        const double Span=1200.*FMath::Abs(FMath::Cos(Angle))+1600.*FMath::Abs(FMath::Sin(Angle));
        const bool HallView=Fusion() && S.Inn();
        const double Base=HallView?FloorSpan(Angle,S.Backstage):(S.Inn()?2420.:2535.)+FMath::Max(0.,Span-1200.)*.84;
        if(HallView){AimThroughStairs(Ext.X/(1600.*Scale(Ext)),Base);return;}
        if(!S.Inn() && !Set.OldGallery)
        {
            // Fit the *assembled* volume, rotating its rectangular extents.
            // Leave the lower strip free for inventory and planning controls.
            const double AbsSin=FMath::Abs(FMath::Sin(Angle)),AbsCos=FMath::Abs(FMath::Cos(Angle));
            const double W=Cols*Vault::PitchX+155.,H=Rows*Vault::PitchY+150.;
            const double Frame=FMath::Max((W*AbsCos+H*AbsSin)*1.111,((H*AbsCos+W*AbsSin)*.878+184.)*2.27);
            const double Width=Frame*Zoom*Ext.X/(1600.*Scale(Ext));
            const V2 Look=Vault::Site(Pan)+V2(0.,Frame*.067*Zoom).GetRotated(Yaw);
            FrameView(2,Set.WorldPos(Look,57.),Width,-63.,Yaw-45.);
            return;
        }
        const double Width=Base*Zoom*Ext.X/(1600.*Scale(Ext));
        FrameView(S.Inn()?4:2,Set.WorldPos(Pan+V2(0,S.Inn()?-6.:-9.).GetRotated(Yaw),S.Inn()?60:42),Width,S.Inn()?-48.:-50.,Yaw-45.);
    }
    bool Start(UWorld* World)
    {
        PC=Cast<AYogHarborController>(World->GetFirstPlayerController());Viewport=World->GetGameViewport();
        if(!PC.IsValid() || !Viewport.IsValid() || !PC->IsLocalController())return false;
        Pawn=Cast<ACharacter>(PC->GetPawn());if(!Pawn.IsValid())return false;
        Boom=Pawn->FindComponentByClass<USpringArmComponent>();Lens=Pawn->FindComponentByClass<UCameraComponent>();
        if(!Boom.IsValid() || !Lens.IsValid() || !Set.Open(World) || !Artbook.Load() || !ReadPortraits() || (Fusion() && !ShopArt.Load()))
        {Failed=true;UE_LOG(LogGuildTrial,Error,TEXT("GameFlow01 unavailable: check map, art and character assets"));return false;}
        PC->SetIgnoreMoveInput(true);
        Pawn->GetCharacterMovement()->DisableMovement();
        Pawn->SetActorLocation(Set.WorldPos({0,0},-186),false,nullptr,ETeleportType::TeleportPhysics);
        Lens->bOverrideAspectRatioAxisConstraint=true;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        Lens->SetConstraintAspectRatio(false);Lens->SetFieldOfView(29.f);
        if(FParse::Param(FCommandLine::Get(),TEXT("FrostgatePractice")))S.OpenPractice();else OpenAtelier();
        if(S.Testing && Set.Watch.Active)Set.Watch.Select(S,Set.Watch.Shot);
        if(S.Testing && Set.StoryCast && !Set.OldGallery && FParse::Param(FCommandLine::Get(),TEXT("RavenGelPractice")))
        {
            S.InspectCell(OldTrap);
            if(S.RoomView==OldTrap && Set.Tile[OldTrap].Guard)Set.StartGelPractice(OldTrap);
        }
#if defined(YOG_SLATE_WARD)
        if(Vault::Ash())Art::AshWard::SetCamera(Lens.Get());
#endif
        Boom->bDoCollisionTest=false;Camera();Set.Update(S,Yaw);
        if(Fusion())Set.FrameInn(S,Yaw,*Lens.Get());
        HUD=SNew(SStory,AsShared());
        Viewport->AddViewportWidgetContent(HUD.ToSharedRef(),85);
        PC->bShowMouseCursor=true;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
        bAwaitPlayer=S.Beat==EBeat::Book && ((Fusion() && !S.Chapter()) || FParse::Param(FCommandLine::Get(),TEXT("Guild01Wait")));
        if(bAwaitPlayer)S.CheckMorning();
        On=true;
        if(Fusion())UE_LOG(LogGuildTrial,Display,TEXT("GuildFusion ready | GameFlow01, InnB and InnC, 1/2/3x"));
        if(S.Chapter())UE_LOG(LogGuildTrial,Display,TEXT("Flow journey ready | prologue to free play | kitchen, audience and waves"));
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
        Set.ClearPreview();Set.ClearPatrol();
        if(HUD && Viewport.IsValid())Viewport->RemoveViewportWidgetContent(HUD.ToSharedRef());
        HUD.Reset();On=false;
    }
    void Action(FHit Hit)
    {
        using E=EAct;
        if(Lesson && Hit.Act!=E::Lesson)return;
        switch(Hit.Act)
        {
        case E::Recipes:S.OpenNotes();break;
        case E::Go:
            if(S.Inn() && (Hit.Param==A || Hit.Param==C))
            {
                if(S.Chapter() && S.Backstage)Passage();
                S.Profile=S.Profile==Hit.Param?-1:Hit.Param;
            }
            break;
        case E::RecipeTab:S.SelectSection(Hit.Param);break;
        case E::RecipeRow:if(S.Knows(EItem(Hit.Param)))S.RecipeFocus=EItem(Hit.Param);break;
        case E::ReadLetter:S.ReadLetter();break;
        case E::OpenPot:S.OpenPot();break;
        case E::PotSlot:if(S.Sheet==FRun::EPage::Cauldron)S.Refund(Hit.Param);break;
        case E::Distill:S.Brew();break;
        case E::Buy:S.BuyIngredient(EItem(Hit.Param));break;
        case E::AudienceNext:S.NextAudience();if(S.Beat==EBeat::Return)ResetCam();break;
        case E::Crystal:S.Summon();break;
        case E::Patron:if(S.Data.Summoned)S.Sheet=FRun::EPage::Offering;break;
        case E::SendAway:S.DismissPatron();break;
        case E::DismissPage:S.CloseSheet();break;
        case E::ComingSoon:if(S.Finished())S.Sheet=FRun::EPage::Soon;break;
        case E::Paths:S.ShowPath=!S.ShowPath;break;
        case E::Passage:Passage();break;
        case E::Overview:WholeInn();break;
        case E::Latch:S.Latch(!S.DoorOpen);break;
        case E::Fitout:FitPage(Hit.Param,S.Fitting && S.FitDetail);break;
        case E::InspectNest:
            if(NestReady()){WatchingNest=!WatchingNest;ResetInput();}
            break;
        case E::WorkshopZoom:FitPage(S.FitBay,!S.FitDetail);break;
        case E::WorkshopTake:S.TakeKit(Hit.Param);break;
        case E::WorkshopPut:S.PutKit(S.FitBay,Hit.Param);break;
        case E::WorkshopShell:S.ChangeShell(Hit.Param!=0);break;
        case E::Commission:S.HireBuilder(Hit.Param==1);if(!S.Fitting)ResetCam();break;
        case E::WorkshopView:AimAt(EPlace(Hit.Param));break;
        case E::Wing:if(S.ChangeWing(Hit.Param))ResetCam();break;
        case E::Lesson:TurnPage(Hit.Param==99?ContextLesson():Hit.Param);break;
        case E::PreviewSeats:
            if(S.Trading() && S.Building)
            {
                S.Preview=!S.Preview;S.Focus=-1;S.NoticeTime=0;ResetInput();
                if(S.Preview)ResetCam();
            }
            break;
        case E::Next:
            if(bAwaitPlayer){bAwaitPlayer=false;S.Age=0;}
            else if(S.Beat==EBeat::Book)S.PageNext();
            else if(S.Beat==EBeat::Explain){S.SetBeat(EBeat::PotionLine);S.Profile=A;}
            else if(S.Beat==EBeat::Panic){S.Speed=1;S.SetBeat(EBeat::Escape);}
            break;
        case E::Back:if(S.Beat==EBeat::Book){S.Page=FMath::Max(0,S.Page-1);S.Age=0;}break;
        case E::Replay:S.Page=0;S.Age=0;break;
        case E::Repair:
            if(S.RoomView>=0)S.Focus=S.RoomView;
            S.Repair();break;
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
            FollowRequest(Command);
            if(S.Beat!=Before && (S.Beat==EBeat::Crossing || Before==EBeat::Book))
            {ResetCam();bAwaitPlayer=false;ResetInput();}
            break;
        }
        case E::ProductSlot:
            if(!S.MayPlan())break;
            if(Hit.Param>=100)S.BuyStock(Hit.Param-100);
            else S.Cook(Hit.Param);
            break;
        case E::Attack:case E::Test:
        {
            const int Observed=S.Testing?S.RoomView:-1;
            S.StartBattle();
            if(S.Combat() && !S.Chapter())S.WatchRoom=Observed;
            break;
        }
        case E::Ash:S.Cast();break;
        case E::Done:
        {
            const int Reopen=S.Beat==EBeat::TestEnd && Hit.Param==S.TrialRoom?S.TrialRoom:-1;
            S.Dismiss();
            if(Reopen>=0)S.InspectCell(Reopen);
            break;
        }
        case E::Portal:if(S.Seal() && (!S.Live || S.CanTransfer())){S.Travel();ResetCam();}break;
        case E::Take:
            if(Hit.Param>=0 && Hit.Param<3)
            {
                if(S.Chapter() || S.Near(Hit.Param))S.Collect(Hit.Param);
                else S.Walk(AtStation(Hit.Param));
            }
            break;
        case E::Anchor:
            if(S.Beat==EBeat::Memory){S.Data.Anchor=true;S.SetBeat(EBeat::Explain);S.Profile=A;S.Bell=1;}
            break;
        case E::Build:
            if(S.Trading() && S.Panel() && !S.Workshop())S.CloseDesk();
            S.ToggleBuild();
            if(S.Trading() && S.Building)ResetCam();
            break;
        case E::InspectCell:S.InspectCell(Hit.Param);RoomZoom=1.;break;
        case E::FitSlot:
            if(S.RoomView>=0 && S.CanDress(S.RoomView))S.Place(EItem(Hit.Param),S.RoomView);
            break;
        case E::Recover:
            if(S.RoomView>=0)S.Focus=S.RoomView;
            S.Recover(EItem(Hit.Param));break;
        case E::Remove:S.RemoveFurniture();break;
        case E::Trade:S.OpenTrade();break;
        case E::Sell:if(Hit.Param>=0 && Hit.Param<Stock)S.Sell(EItem(Hit.Param));break;
        case E::Close:S.Deselect();break;
        case E::Restart:S.WantReset=true;break;
        case E::Confirm:
            if(S.WantReset)
            {
                S=FRun();ResetInput();ResetCam();RoomZoom=1.;bAwaitPlayer=Fusion() && !S.Chapter();Announced=-1;
                if(bAwaitPlayer)S.CheckMorning();
                CameraDownstairs=false;Lesson=0;ReadLessons=0;SkipLessons=false;
                if(FParse::Param(FCommandLine::Get(),TEXT("FrostgatePractice")))S.OpenPractice();else OpenAtelier();
            }
            break;
        case E::Sandbox:S.ToggleBox();break;
        case E::Home:ResetCam();break;
        case E::Sound:Audio=!Audio;break;
        case E::Menu:case E::Resume:S.Menu=!S.Menu;break;
        case E::Quit:FPlatformMisc::RequestExit(false);break;
        default:break;
        }
    }
    bool KitchenClick(V2 Point)
    {
        if(!S.Chapter() || !S.Backstage || !S.StationOpen() || S.Modal() || S.Building ||
            Drag!=EItem::None || DragMeal>=0 || Pad.IsSet() || Lesson || S.Menu || S.WantReset)return false;
        const auto Button=At(Point);
        if(Button.Act==EAct::Take || Button.Act==EAct::OpenPot || Button.Act==EAct::ReadLetter)
        {Action(Button);return true;}
        if(Button.Act!=EAct::Nothing)return false;
        if(S.PotReady())
        {
            if(!S.HasLetter() && (Screen(FRun::LetterSpot(),116.)-Point).Size()<32.){S.ReadLetter();return true;}
            if((Plane(Point,113.)-FRun::PotSpot()).Size()<133.){S.OpenPot();return true;}
        }
        const int I=Station(Point);
        if(I<0)return false;
        S.MakeNow(I);return true;
    }
    bool Down(V2 P,bool Right)
    {
        if(Set.Watch.Active)return false;
        Hover(P);
        if(Set.GelPlay.Active())
        {
            Set.GelPlay.Following=!Right;
            Set.GelPlay.Seek(Plane(P,2.),Right);
            return !Right;
        }
        if(Lesson)
        {
            if(Right)TurnPage(0);
            else if(At(P).Act==EAct::Lesson)Action(At(P));
            return false;
        }
        if(KitchenClick(P))return false;
        if(Right)
        {
            if(S.Sheet!=FRun::EPage::None){if(Drag==EItem::None)S.CloseSheet();ResetInput();return false;}
            if(WatchingNest){WatchingNest=false;return false;}
            if(S.Fitting && !S.Modal()){ExitFit();return false;}
            if(S.RoomView>=0){ResetInput();S.InspectCell(-1);return false;}
            const bool TakeOrder=S.Trading() && !S.Modal() && !S.Panel() && !S.Workshop() && GuestUnder(P);
            ResetInput();
            if(TakeOrder)S.AskFor(EPlace::Guest);else S.Deselect();
            return false;
        }
        const auto Hit=At(P);
        if(Drag!=EItem::None || DragMeal>=0 || DragKit>=0)return false;
        if(Hit.Act==EAct::WorkshopStock && S.CanArrange() && S.Data.StoredKit(Hit.Param))
        {
            S.NoticeTime=0.;DragKit=S.SelectedKit=Hit.Param;DownAt=P;return true;
        }
        if(S.Fitting && !S.Modal() && Hit.Act==EAct::Nothing){RoomClick(P);return false;}
        if(Hit.Act==EAct::Meal && S.Trading() && S.Desk==EPlace::Guest && !S.Workshop())
        {
            if(Hit.Param<0 || Hit.Param>InnB::Coat || !S.Pub.Qty[Hit.Param])return false;
            DragMeal=Hit.Param;DownAt=P;S.Pub.Tray=Hit.Param;return true;
        }
        if(Hit.Act==EAct::BrewPad && S.Desk==EPlace::Lab)
        {Pad=Hit;TrackPad(P);return true;}
        if(Hit.Act==EAct::ScrollBag){Pad=Hit;TrackPad(P);return true;}
        if(Hit.Act==EAct::Item && S.Have(EItem(Hit.Param)) && (!S.Modal() || S.Sheet==FRun::EPage::Cauldron))
        {
            if(Hit.Param==int(EItem::Letter)){S.ReadLetter();return false;}
            Drag=EItem(Hit.Param);DownAt=P;S.Focus=S.Profile=-1;return true;
        }
        if(Hit.Act!=EAct::Nothing){Action(Hit);return false;}
        if(WatchingNest){WatchingNest=false;return false;}
        if(S.RoomView>=0)return false;
        if(S.Modal() || S.Held() || S.Beat==EBeat::Crossing)return false;
        if(S.Beat==EBeat::Book)
        {
            if(bAwaitPlayer || S.Page<5)Action({EAct::Next});
            return false;
        }
        if(Fusion() && RoomClick(P))return false;
        if(S.Live && S.Panel())
        {
            const EPlace Spot=UnderDesk(P);
            if(Spot!=EPlace::None)S.AskFor(Spot);
            else S.Deselect();
            return false;
        }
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
                if(S.FullHouse())return false;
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
            if(S.Chapter())
            {
                if(S.OnStairs() || S.Backstage)return false;
                const int Person=Hero(P);
                if(Person==Merchant){S.OpenTrade();return false;}
                if(Person>=0){S.Profile=S.Profile==Person?-1:Person;S.Focus=-1;return false;}
                S.Walk(Plane(P));return false;
            }
            if(Fusion() && S.NeededStation()>=0)
            {
                if(!S.Backstage)return false;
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
            if(S.Chapter() && S.CrystalHere())
            {
                if(S.Data.Summoned && HeroInCircle(P,FRun::VisitorSpot(),115.,71.)){Action({EAct::Patron});return false;}
                if(HeroInCircle(P,FRun::OrbSpot(),97.,42.)){S.Summon();return false;}
            }
            const int I=CellAt(Plane(P));
            if(I==-1)S.Deselect();
            else S.ChooseRoom(I);
        }
        return false;
    }
    void Drop(V2 P)
    {
        if(Set.GelPlay.Active()){Set.GelPlay.Following=false;return;}
        if(DragKit>=0)
        {
            const int Id=DragKit;DragKit=-1;Hover(P);
            if(!S.CanArrange() || Lesson || (P-DownAt).Size()<7.)return;
            const int Bay=BayUnder(P);
            if(Bay>=0)S.PutKit(Bay,Id);
            else S.Note(TEXT("拖到房间里才能放置，物品仍在储藏间。"));
            return;
        }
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
        if(Item==EItem::None || !S.Have(Item) || (P-DownAt).Size()<7.)return;
        const FHit Hit=At(P);
        if(S.Sheet==FRun::EPage::Cauldron)
        {
            if(Hit.Act==EAct::PotSlot)S.AddMeasure(Item,Hit.Param);
            return;
        }
        if(S.Modal())return;
        if(Hit.Act==EAct::Item)
        {
            if(S.Inn() && Item!=EItem(Hit.Param))S.Combine(Item,EItem(Hit.Param));
            return;
        }
        if(Hit.Act!=EAct::Nothing && Hit.Act!=EAct::Go)return;
        if(S.RoomView>=0)
        {
            const auto Coords=Plane(P);
            if(FMath::Abs(Coords.X)<412.5 && FMath::Abs(Coords.Y)<212.5 &&
                (Item==EItem::Fire || Item==EItem::Slime))S.Place(Item,S.RoomView);
            return;
        }
        if(!S.Inn()){S.Place(Item,CellAt(Plane(P)));return;}
        if(S.Building){S.PutFurniture(Item,SeatSlot(P));return;}
        const int Who=Hit.Act==EAct::Go?Hit.Param:Hero(P);
        if(Who==A || Who==C)S.Give(Item,Who);
    }
    void Keys(double Dt)
    {
        auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Set.Watch.Active)
        {
            auto& W=Set.Watch;
            if(Key(EKeys::Escape))
            {
                W.Active=false;W.Cut=true;RoomZoom=1.;RoomPan=V2::ZeroVector;
                ResetInput();return;
            }
            if(Key(EKeys::H))W.HUD=!W.HUD;
            if(Key(EKeys::V)){W.Close=!W.Close;W.Cut=true;}
            if(Key(EKeys::SpaceBar))W.Paused=!W.Paused;
            if(!W.Paused)W.Time+=Dt;
            const FKey Hot[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            int Pick=INDEX_NONE;
            if(Key(EKeys::Right))Pick=W.Shot+1;
            if(Key(EKeys::Left))Pick=W.Shot+Art::WatchArt::Shots-1;
            if(Key(EKeys::R))Pick=W.Shot;
            for(int I=0;I<Art::WatchArt::Shots;++I)if(Key(Hot[I]))Pick=I;
            if(Pick!=INDEX_NONE){W.Select(S,Pick);RoomZoom=1.;RoomPan=V2::ZeroVector;}
            return;
        }
        if(Set.GelPlay.Active())
        {
            auto& Play=Set.GelPlay;
            if(Key(EKeys::Escape)){Set.StopGelPractice();RoomZoom=1.;ResetInput();return;}
            if(Key(EKeys::H))Play.HUD=!Play.HUD;
            if(Key(EKeys::P))Play.Paused=!Play.Paused;
            if(Key(EKeys::SpaceBar))Play.ChargeAt(Plane(Mouse,2.));
            Set.MoveGel(Dt,PC->IsInputKeyDown(EKeys::SpaceBar));
            return;
        }
        if(Lesson)
        {
            if(S.Chapter() && Key(EKeys::Left) && Lesson>1){TurnPage(Lesson-1);return;}
            if(S.Chapter() && Key(EKeys::Right) && Lesson<8){TurnPage(Lesson+1);return;}
            if(Key(EKeys::Escape) || Key(EKeys::F1) || Key(EKeys::Enter) || Key(EKeys::SpaceBar))TurnPage(0);
            return;
        }
        if(WatchingNest && !S.Modal() && Key(EKeys::Escape)){WatchingNest=false;return;}
        if(Key(EKeys::F1) && !S.Modal() && S.Beat!=EBeat::Book && S.Beat!=EBeat::Crossing && S.RoomView<0)
        {TurnPage(ContextLesson());return;}
        if(S.Fitting && !S.Modal()){FitKeys();return;}
        if(S.RoomView>=0)
        {
            if(Key(EKeys::Escape)){if(Drag!=EItem::None)ResetInput();else S.InspectCell(-1);}
            if(S.Combat() && Key(EKeys::SpaceBar))S.SetTime(S.Speed==0?1:0);
            if(!S.Combat() && Drag==EItem::None && (Key(EKeys::Left) || Key(EKeys::Right)))
            {
                const int I=S.Neighbour(Key(EKeys::Left)?-1:1);
                if(I>=0)S.InspectCell(I);
            }
            if(Key(EKeys::Home)){RoomZoom=1.;RoomPan=V2::ZeroVector;}
            return;
        }
        if(Key(EKeys::Escape))
        {
            if(Drag!=EItem::None || DragMeal>=0 || Pad.IsSet()){ResetInput();return;}
            if(S.Sheet!=FRun::EPage::None){S.CloseSheet();return;}
            if(S.Chapter() && (S.Shop || S.Profile>=0 || S.Focus>=0)){S.Deselect();return;}
            if(S.Live && !S.Menu && !S.WantReset && (S.Panel() || S.WalkingTo!=EPlace::None))
            {if(S.WorkLeft<=0)S.CloseDesk();else S.Menu=true;return;}
            if(!S.Menu && !S.WantReset && S.Fitting){S.Equip(-1);return;}
            if(!S.Menu && !S.WantReset && S.Backstage){Passage();return;}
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
        if(!WatchingNest && !S.Shop && S.Sheet==FRun::EPage::None)CamKeys(Dt);
        if(S.Beat==EBeat::Audience){if(Key(EKeys::Enter) || Key(EKeys::SpaceBar))Action({EAct::AudienceNext});return;}
        if(S.Sheet!=FRun::EPage::None)
        {
            if(Drag==EItem::None && ((S.Sheet==FRun::EPage::Notes && Key(EKeys::N)) ||
                (S.Sheet!=FRun::EPage::Cauldron && Key(EKeys::Enter))))S.CloseSheet();
            return;
        }
        if(S.Shop || Drag!=EItem::None || DragMeal>=0 || Pad.IsSet())return;
        if(S.Chapter() && Key(EKeys::N))S.OpenNotes();
        if(Fusion())
        {
            if(Key(EKeys::One))S.SetTime(1);
            if(Key(EKeys::Two))S.SetTime(2);
            if(Key(EKeys::Three))S.SetTime(3);
            if(Key(EKeys::R) && S.CanCast())S.Cast();
            if(Key(EKeys::H) && S.Trading()){WholeInn();return;}
            if(Key(EKeys::J) && S.Trading() && S.Backstage){FitPage(S.FitBay,false);return;}
            if(Key(EKeys::B) && S.MayPass()){Passage();return;}
            if(Key(EKeys::L) && S.Trading() && (S.Backstage || S.CrewBusy()))S.Latch(!S.DoorOpen);
            if(Key(EKeys::Four))AimAt(EPlace::Bench);
            if(Key(EKeys::Five))AimAt(EPlace::Rack);
            if(Key(EKeys::Six))AimAt(EPlace::Smithy);
            if(Key(EKeys::Seven))AimAt(EPlace::Lab);
            if(Key(EKeys::Eight) && S.Seller()>=0)AimAt(EPlace::Guest);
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
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        if(Case==TEXT("RavenGel"))ReplayGelAim();
#endif
        Keys(Delta);
        if(!Set.GelPlay.Active() && !Set.Watch.Active && !Lesson && !bAwaitPlayer)S.Tick(Delta);
        CheckFloor();Introduce();
        if(S.Bell>=0)
        {
            if(Audio && World->AllowAudioPlayback())HarborTide::Broadcast(World,S.Bell);
            S.Bell=-1;
        }
        S.TrackBattle();
        Camera();
        const double Orbit=(ViewKey==1 || ViewKey==2)?FMath::UnwindDegrees(View.Azimuth+45.):Yaw;
        Set.Update(S,Orbit);
        if(Fusion())Set.FrameInn(S,Orbit,*Lens.Get());
        if(WatchingNest)Set.Player.Person->SetActorHiddenInGame(true);
        if(!Lesson && !S.Menu && S.Beat==EBeat::Inspect)S.Watch(Hero(Mouse));
        Announce();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        if(!Case.IsEmpty())Replay(Delta);
        if(FittingPage>=0)FrameCast();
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
        if(P->Panning)return FReply::Handled();
        if(E.GetEffectingButton()==EKeys::MiddleMouseButton)
        {
            if(P->BeginPan(ScreenPoint(G,E)))return FReply::Handled().CaptureMouse(SharedThis(this));
            return FReply::Handled();
        }
        const bool Right=E.GetEffectingButton()==EKeys::RightMouseButton;
        if(!Right && E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        if(P->Down(ScreenPoint(G,E),Right))return FReply::Handled().CaptureMouse(SharedThis(this));
        if(Right && HasMouseCapture())return FReply::Handled().ReleaseMouseCapture();
    }
    return FReply::Handled();
}
inline FReply SStory::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin();P && P->Panning)
    {
        if(E.GetEffectingButton()!=EKeys::MiddleMouseButton)return FReply::Handled();
        P->Panning=false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Handled();
    if(auto P=Play.Pin())P->Drop(ScreenPoint(G,E));
    return FReply::Handled().ReleaseMouseCapture();
}
inline FReply SStory::OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin())
    {
        if(E.GetEffectingButton()==EKeys::MiddleMouseButton || P->Panning)return OnMouseButtonDown(G,E);
        const auto At=ScreenPoint(G,E);
        if(P->Set.GelPlay.Active() || P->Lesson || P->S.Beat==EBeat::Book || P->At(At).Act==EAct::Item)return OnMouseButtonDown(G,E);
        // Slate routes the second press of a rapid pair here, not through Down.
        if((E.GetEffectingButton()==EKeys::LeftMouseButton || E.GetEffectingButton()==EKeys::RightMouseButton)
            && P->KitchenClick(At))return FReply::Handled();
        if(P->S.Fitting && !P->S.Modal())
        {
            const int Bay=P->BayUnder(At);
            if(Bay>=0 && E.GetEffectingButton()==EKeys::LeftMouseButton)P->FitPage(Bay,true);
            return FReply::Handled();
        }
        if(P->S.Trading() && !P->S.Modal() && !P->S.Building && E.GetEffectingButton()==EKeys::LeftMouseButton)
        {
            const auto H=P->At(At);
            const auto Spot=H.Act==EAct::Guild?ShopPlace(EDeal(H.Param)):H.Act==EAct::Nothing?P->UnderDesk(At):EPlace::None;
            if(Workroom(Spot))
            {
                if(P->S.Desk==Spot)P->FrameDesk(Spot);
                else P->AimAt(Spot);
                return FReply::Handled();
            }
        }
        if(P->S.RoomView<0 && E.GetEffectingButton()==EKeys::LeftMouseButton && P->At(At).Act==EAct::Nothing)
        {
            const int I=CellAt(P->Plane(At));
            if(P->S.CanView(I)){P->S.InspectCell(I);P->RoomZoom=1.;}
        }
    }
    return FReply::Handled();
}
inline FReply SStory::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin())
    {
        if(P->Panning){P->MovePan(ScreenPoint(G,E));return FReply::Handled();}
        // Synthetic Slate repaints have zero travel. They must not replace
        // the player's last true aim while a hold is in progress.
        if(!P->Set.GelPlay.Active() || !E.GetCursorDelta().IsNearlyZero())P->Hover(ScreenPoint(G,E));
    }
    return FReply::Handled();
}
inline FReply SStory::OnMouseWheel(const FGeometry& G,const FPointerEvent& E)
{
    if(auto P=Play.Pin())P->Scroll(ScreenPoint(G,E),E.GetWheelDelta());
    return FReply::Handled();
}
inline void SStory::OnMouseCaptureLost(const FCaptureLostEvent&)
{if(auto P=Play.Pin())P->ResetInput();}
inline FCursorReply SStory::OnCursorQuery(const FGeometry&,const FPointerEvent&)const
{
    if(auto P=Play.Pin())
    {
        if(P->Drag!=EItem::None || P->DragMeal>=0 || P->DragKit>=0 || P->Pad.IsSet())return FCursorReply::Cursor(EMouseCursor::GrabHandClosed);
        const auto Hit=P->At(P->Mouse);
        if(Hit.Act==EAct::Item || Hit.Act==EAct::Meal)return FCursorReply::Cursor(EMouseCursor::GrabHand);
        if((Hit.Act!=EAct::Nothing && Hit.Act!=EAct::Block) || P->OverPortal(P->Mouse) ||
            (P->S.MayPass() && P->ThroughDoor(P->Mouse)) ||
            (P->S.Inn() && (P->Hero(P->Mouse)>=0 || P->Station(P->Mouse)>=0 || P->UnderDesk(P->Mouse)!=EPlace::None)) ||
            (!P->S.Inn() && CellAt(P->Plane(P->Mouse))>=0 && P->S.Beat!=EBeat::Book))
            return FCursorReply::Cursor(EMouseCursor::Hand);
    }
    return FCursorReply::Cursor(EMouseCursor::Default);
}
}
