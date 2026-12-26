#pragma once
#include "InnB/InnBPath.h"
namespace HarborTide { bool Broadcast(UWorld*,int32); }

namespace InnB
{
struct FPlay;
class SInnB final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SInnB) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FPlay> Model)
    {
        Game=Model; SetVisibility(EVisibility::Visible); ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return {1600,900};}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,
        int32,const FWidgetStyle&,bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E) override {return OnMouseButtonDown(G,E);}
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override;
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
    FIconAtlas Atlas;
    FRun S;
    TWeakObjectPtr<AYogHarborController> PC;
    TWeakObjectPtr<ACharacter> Pawn;
    TWeakObjectPtr<USpringArmComponent> Boom;
    TWeakObjectPtr<UCameraComponent> Lens;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SInnB> Root;
    TArray<FTarget> Buttons;
    FVector2D Cursor={-100,-100},DownAt={0,0};
    int Drag=-1,Selected=-1,Speed=1;
    float RippleAge=10.f,ReturnAge=10.f,DoneAge=10.f;
    FVector2D RippleAt={0,0},ReturnAt={0,0};
    int ReturnItem=-1;
    FVector2D LastHover{-100,-100};
    float HoverAge=0.f;
    bool CanHint=false;
    ETask LastDone=ETask::Idle;
    int LastProduct=-1,LastPrice=0;
    bool Ready=false,Failed=false,Locked=false,Sound=true;
    ECmd Overlay=ECmd::None;
    int32 Faults=0;
    float Wait=0;
    void Bell(int32 Signal) const
    {
        if(Sound && Set.World && Set.World->AllowAudioPlayback())HarborTide::Broadcast(Set.World,Signal);
    }
    int PreviewRoom()const
    {
        const auto Hit=Find(Cursor);
        return Hit==ECmd::Upper?0:Hit==ECmd::Lower?1:-1;
    }
    void Sync(float Rate)
    {
        FStageFrame FrameData;
        S.FillFrame(FrameData);
        if(S.Night() && S.Leg==ELeg::Door)
            FrameData.Path=S.PreviewRoute(Drag>=0?Drag:Selected,PreviewRoom());
        Set.Sync(FrameData,Pawn.Get(),Rate,S.Place==EPlace::Books);
    }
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
        Pawn->SetActorLocation(Set.InnPoint(S.Position,Pawn->GetSimpleCollisionHalfHeight()+3),
            false,nullptr,ETeleportType::TeleportPhysics);
        M->SetMovementMode(MOVE_Walking);
    }
    void Frame()
    {
        FVector2D Size=ScreenSize();
        if (Size.X<1 || Size.Y<1 || !Boom.IsValid() || !Lens.IsValid()) return;
        const double Width=(S.InBar()?1990.:2000.)*Size.X/(1600.*Scale(Size));
        Boom->TargetArmLength=Width/(2*FMath::Tan(FMath::DegreesToRadians(0.5*Lens->FieldOfView)));
        Boom->TargetOffset=Set.Point(S.InBar()?InnX:KeepX,S.InBar()?12.:30.,S.InBar()?60.:48.)-Pawn->GetActorLocation();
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
            UE_LOG(LogInnB,Error,TEXT("Required Harbor camera, figure or material not found"));
            Failed=true;return false;
        }

        if(!Atlas.Load())UE_LOG(LogInnB,Error,TEXT("Missing or invalid Flow B icon atlas in Content/Slate/InnB"));
        Lens->bOverrideAspectRatioAxisConstraint=true;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        Lens->SetConstraintAspectRatio(false);
        Lens->SetFieldOfView(32.f);
        Boom->bDoCollisionTest=false;
        LoadDawn();
        Place(); Frame(); Sync(1.f);
        Root=SNew(SInnB,AsShared());
        Viewport->AddViewportWidgetContent(Root.ToSharedRef(),82);
        PC->bShowMouseCursor=true;
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Input);
        Ready=true;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        InitReplay();
#endif
        UE_LOG(LogInnB,Display,TEXT("Ready Flow%s | world=%s | pawn=%s | camera=%s | controller=%s"),
            S.Chronicle?TEXT("C"):TEXT("B"),*World->GetMapName(),*Pawn->GetClass()->GetName(),*Lens->GetName(),*PC->GetClass()->GetName());
        return true;
    }
    void Stop()
    {
        S.Task=ETask::Idle;S.Work=S.Elapsed=0;S.Route.Reset();
        if (Pawn.IsValid())Pawn->GetCharacterMovement()->StopMovementImmediately();
    }
    // Production belongs to the station, not the character's travel time.
    void WorkAt(ETask T)
    {
        if(!S.InBar() || S.Busy())return;
        S.Task=T;S.Elapsed=S.Work=0;DoneAge=20;S.NoticeTime=0;
    }
    void AdvanceWork(float Dt)
    {
        if(!S.Busy())return;
        S.Work+=Dt;
        if(S.Work<FRun::Duration(S.Task))return;
        LastDone=S.Task;DoneAge=0;
        LastProduct=LastDone==ETask::Brew?S.Blend:LastDone==ETask::Mix?int(Dough):
            LastDone==ETask::Collect?int(Bread):LastDone==ETask::Load?int(Pantry):
            S.AtPalace()?int(Slime):S.Recipe;
        S.Finish();Bell(1);
        UE_LOG(LogInnB,Display,TEXT("Produced %d | day=%d rate=%d"),LastProduct,S.Day,Speed);
    }
    ECmd Tuning=ECmd::None;
    int PlanCard=-1;
    int CalendarFocus=0,PageOffset=0,PlanChoice=-1;
    #include "InnC/Restarts.inl"
    void ChooseCell(int Tool,int R)
    {
        if(!S.Chronicle || !S.Planning() || S.Quiet())return;
        if(Tool==3)S.FitFire(R);
        else if(Tool==4)S.PlanGuard(R);
        else if(R==1 && (Tool==1 || Tool==2))S.Build(Tool);
        else if(Tool<0 && R==S.FireSlot){PlanChoice=3;return;}
        PlanChoice=-1;Bell(1);
    }
    void ReadGuild(ECmd C)
    {
        if(C==ECmd::Continue || C==ECmd::Guild || C==ECmd::Cancel){Overlay=ECmd::None;Buttons.Reset();return;}
        if(C>=ECmd::Mon && C<=ECmd::SunDay)CalendarFocus=int(C)-int(ECmd::Mon);
        if(C==ECmd::Previous)PageOffset=FMath::Max(0,PageOffset-3);
        if(C==ECmd::Later && PageOffset+3<S.Guild.Posts.Num())PageOffset+=3;
        if(C==ECmd::Commission && S.CanContract()){S.DeliverContract();Bell(1);PageOffset=0;}
        if((C==ECmd::PostUp||C==ECmd::PostDown) && S.CanPin())
        {
            const int R=C==ECmd::PostUp?0:1;S.Pin=S.Pin==R?-1:R;Bell(0);
        }
    }
    void Adjust(FVector2D At)
    {
        if(S.Panel!=EPanel::Lab || S.Busy())return;
        if(Tuning==ECmd::Retort)
        {
            S.Powder=FMath::Clamp((At.X-839.)/270.,0.,1.);
            S.Swirl=FMath::Clamp((561.-At.Y)/270.,0.,1.);
        }
        if(Tuning==ECmd::Grind)S.Powder=FMath::Clamp((At.X-444.)/328.,0.,1.);
        if(Tuning==ECmd::Stir)S.Swirl=FMath::Clamp((At.X-444.)/328.,0.,1.);
    }
    void Cancel()
    {
        Selected=Drag=PlanCard=PlanChoice=-1;Tuning=ECmd::None;
        if(S.Task!=ETask::Idle)Stop();
        else S.ClearPanel();
        S.NoticeTime=0;
    }
    void Open(EPanel P)
    {
        Stop();S.ClearPanel();S.Panel=P;S.NoticeTime=0;
    }
    void Click(ECmd C)
    {
        if(Overlay==ECmd::Guild){ReadGuild(C);return;}
        if(C==ECmd::Sound){Sound=!Sound;Bell(0);return;}
        if(Overlay!=ECmd::None)
        {
            if(C==ECmd::Confirm && Overlay==ECmd::Replan)BackToPlan();
            else if(C==ECmd::Confirm && Overlay==ECmd::RewindDay)BackToMorning();
            else if(C==ECmd::Confirm && Overlay==ECmd::NewWeek && S.Chronicle)
            {
                Stop();S=FRun();Speed=1;StartDay();ShowRun();
            }
            else if(C==ECmd::Confirm && Overlay==ECmd::Restart)
            {
                Stop();S=FRun();Speed=1;Selected=Drag=PlanChoice=-1;DoneAge=ReturnAge=10;Place();Frame();Sync(1.f);Overlay=ECmd::None;
                if(S.Chronicle){DayStart.Reset();BeforePlan.Reset();OnDisk=FDawnFile::Save(S);Buttons.Reset();}
            }
            else if(C==ECmd::RewindDay && S.Chronicle && DayStart.IsSet())Overlay=C;
            else if(C==ECmd::Replan && S.Chronicle && BeforePlan.IsSet())Overlay=C;
            else if(C==ECmd::Restart||C==ECmd::Help)Overlay=C;
            else if(C==ECmd::Continue)Overlay=ECmd::None;
            return;
        }
        if(S.Chronicle && C==ECmd::ResumeDay && S.Place==EPlace::Letter){BackToMorning();return;}
        if(S.Chronicle && (C==ECmd::RewindDay || C==ECmd::Replan || C==ECmd::NewWeek))
        {Overlay=C;Buttons.Reset();return;}
        if(C==ECmd::Guild && S.Chronicle && S.Place!=EPlace::Letter && S.Place!=EPlace::Fallen)
        {
            CalendarFocus=FRun::Weekday(S.Day);PageOffset=0;
            Overlay=C;Drag=Selected=PlanCard=PlanChoice=-1;Tuning=ECmd::None;Buttons.Reset();Bell(0);return;
        }
        if(C==ECmd::Pause||C==ECmd::Help){Overlay=C;Drag=Selected=PlanCard=PlanChoice=-1;Tuning=ECmd::None;return;}
        if(C>=ECmd::SelectOne && C<=ECmd::SelectFive){Speed=1+int(C)-int(ECmd::SelectOne);return;}
        if(C==ECmd::Speed){Speed=Speed%5+1;return;}
        if(C==ECmd::VisitBar || C==ECmd::VisitKeep)
        {
            if(S.CanVisit() && S.InBar()!=(C==ECmd::VisitBar))
            {
                Drag=Selected=PlanCard=PlanChoice=-1;Tuning=ECmd::None;
                LastDone=ETask::Idle;ReturnAge=DoneAge=20;CanHint=false;
                S.SwitchView();Place();Frame();Sync(1.f);Bell(3);Buttons.Reset();
                UE_LOG(LogInnB,Display,TEXT("Visit day=%d place=%d other=%d"),S.Day,int(S.Place),int(S.Other.Place));
            }
            return;
        }
        if(C==ECmd::Cancel){Cancel();return;}
        if(S.Busy())return;
        if(Item(C))
        {
            if(S.Night()){Selected=Selected==Id(C)?-1:Id(C);return;}
            if(S.Panel==EPanel::Lab && (C==ECmd::Greed||C==ECmd::Dizzy))
            {S.Blend=Id(C);S.Powder=S.Swirl=0;S.NoticeTime=0;return;}
            if((S.Panel==EPanel::Bench && (C==ECmd::Potion||C==ECmd::Ale||C==ECmd::Dough)) ||
               (S.Panel==EPanel::Forge && (C==ECmd::Sword||C==ECmd::Coat)))
            {S.Recipe=Id(C);S.Slots=0;S.NoticeTime=0;return;}
            S.Select(Id(C));return;
        }
        const bool WasBar=S.InBar();
        switch(C)
        {
        case ECmd::MorningOpen:S.Decide(true);Bell(3);break;
        case ECmd::Closed:if(!S.Tutorial())Open(EPanel::Shut);break;
        case ECmd::TakeBreak:S.Decide(false);break;
        case ECmd::Garden: Open(EPanel::Garden);break;
        case ECmd::SowFlower:S.Sow(Bloom);break;
        case ECmd::SellGrain:case ECmd::SellFlower:
        {
            int Good=C==ECmd::SellGrain?Wheat:Bloom;
            if(S.CanSellCrop(Good)){S.SellCrop(Good);Bell(1);}
            break;
        }
        case ECmd::Nursery:if(S.Planning() && S.HasTrap)S.Go(EPlace::Palace);break;
        case ECmd::Rooms:if(S.AtPalace() && !S.RaidWon)S.Go(EPlace::Plan);break;
        case ECmd::SowGrain:S.Sow(Wheat);break;
        case ECmd::Gather:S.HarvestPlants();Bell(1);break;
        case ECmd::MillGrain:S.ProcessGrain(Flour);break;
        case ECmd::MaltGrain:S.ProcessGrain(Malt);break;
        case ECmd::Lab:Open(EPanel::Lab);S.Powder=S.Swirl=0.;break;
        case ECmd::Distill:case ECmd::Repeat:S.StartBrew(C==ECmd::Repeat);break;
        case ECmd::CollectGoo:S.Tend();Bell(1);break;
        case ECmd::AdoptImp:S.Adopt();Bell(1);break;
        case ECmd::Talk:if(S.Counter()){S.Orders[S.Talking].Talked=true;S.NoticeTime=0;}break;
        case ECmd::Special:S.Season();break;
        case ECmd::RestorePlan:
            if(S.Chronicle && S.Planning())
            {S.FireSlot=S.OldFire;S.Blueprint=S.PriorBuild;S.GuardAt=PlanChoice=-1;S.NoticeTime=0;}
            break;
        case ECmd::Lie:
            if(S.Counter() && S.Day>=3 && S.Talking<S.Raiders() && !S.Orders[S.Talking].Exposed && S.Orders[S.Talking].Talked)
            {S.Orders[S.Talking].Lied=true;S.NoticeTime=0;}
            break;
        case ECmd::SpikeGold:S.Dose(Greed);break;
        case ECmd::SpikeDaze:S.Dose(Dizzy);break;
        case ECmd::ClearDose:S.Dose(-1);break;
        case ECmd::StockNext:S.BookPage=1-S.BookPage;break;
        case ECmd::Fix: S.Build(0);Bell(1);break;
        case ECmd::BuildChest:case ECmd::BuildSpikes:
            S.Build(C==ECmd::BuildChest?1:2);Bell(1);break;
        case ECmd::ClearRoom:S.Build(0);break;
        case ECmd::Fight:
            if(S.Chronicle?S.CanLaunch():S.ReadyToFight() && S.Planning() && (S.Day==1||S.Restored))
            {
                if(S.Chronicle)BeforePlan=S;
                S.BeginRaid();Bell(4);PlanCard=PlanChoice=-1;
            }
            break;
        case ECmd::Flash:S.Ward();break;
        case ECmd::TurnPage:
            if(S.Place==EPlace::Report){++S.Day;StartDay();DoneAge=10;Bell(3);}
            break;
        case ECmd::SellBatch:
            if(S.Day>=3 && S.InBar() && S.Qty[S.Blend] && S.Panel==EPanel::Lab && !S.OrderSold)
            {
                S.UseDose(S.Blend,true);S.Coins()+=8;S.Revenue+=8;S.OrderSold=true;S.Say(TEXT("魔王军收货，货款 +8 金。"),2);Bell(1);
            }break;
        case ECmd::Begin: if(S.Place==EPlace::Letter){StartDay();Bell(3);}break;
        case ECmd::Left:case ECmd::Right:
        {
            int N=S.SeatAt(C==ECmd::Left?0:1);
            if(N>=0){Open(EPanel::Guest);S.Talking=N;}
            break;
        }
        case ECmd::Deliver:
            if(S.CanServe())
            {
                const int I=S.Tray;
                if(S.ServeCounter())
                {
                    LastProduct=I;LastDone=ETask::Serve;LastPrice=S.PaidPrice;DoneAge=0;Bell(1);
                }
            }
            break;
        case ECmd::Reject:
            if(S.Panel==EPanel::Guest && !S.Tutorial() && S.Talking>=0)
            {
                S.Orders[S.Talking].Change(EVisit::Refused);S.ClearPanel();
                S.Say(TEXT("客人空手离开，没付钱。讨伐魔王的心思可没变。"));
            }
            break;
        case ECmd::Farmer: Open(EPanel::Market);break;
        case ECmd::BuyFlour:S.Trade(Flour,2,1);break;
        case ECmd::BuyAle:S.Trade(Ale,2,2);break;
        case ECmd::BuyBread:S.Trade(Bread,2,1);break;
        case ECmd::BuyIron:S.Trade(Iron,3,1);break;
        case ECmd::BuyHide:S.Trade(Hide,2,1);break;
        case ECmd::BuyHerb:S.Trade(Herb,2,1);break;
        case ECmd::BuyMalt:S.Trade(Malt,2,1);break;
        case ECmd::Stock:
            if(S.Panel==EPanel::Stock)S.ClearPanel();else Open(EPanel::Stock);
            break;
        case ECmd::Mill:
            Open(EPanel::Bench);S.Recipe=S.Formula?Dough:Ale;
            if(S.Place==EPlace::Shop)
                for(const auto& O:S.Orders)
                    if(O.State==EVisit::Counter && (O.Want==Potion||O.Want==Ale) && !S.Qty[O.Want])
                    {S.Recipe=O.Want;break;}
            break;
        case ECmd::Forge:
            if(S.Day<2)break;
            Open(EPanel::Forge);S.Recipe=S.Qty[WornSword]||!S.Qty[WornCoat]?Sword:Coat;
            for(const auto& O:S.Orders)
                if(O.State==EVisit::Counter && (O.Want==Sword||O.Want==Coat) && !S.Qty[O.Want])
                {S.Recipe=O.Want;break;}
            break;
        case ECmd::Mix:
            if(S.InBar() && S.CanMake())WorkAt(S.Recipe==Dough?ETask::Mix:ETask::Craft);
            break;
        case ECmd::Cabinet:Open(EPanel::Cabinet);break;
        case ECmd::Load:if(S.CanLoad())WorkAt(ETask::Load);break;
        case ECmd::Collect:if(S.Ripe)WorkAt(ETask::Collect);break;
        case ECmd::Castle:
            if(S.CanEndShop()){Stop();S.Prepare();Bell(4);}
            break;
        case ECmd::Upper:case ECmd::Lower:case ECmd::Gate:
        {
            if(S.Planning() && S.Chronicle){ChooseCell(PlanChoice,C==ECmd::Gate?2:C==ECmd::Lower?1:0);break;}
            if(!S.Night())break;
            int R=C==ECmd::Upper?0:1;
            if(Selected>=0)S.Drop(Selected,R);
            else S.Recall(R);
            Selected=-1;break;
        }
        case ECmd::Ledger:if(S.Place==EPlace::Rumor) S.Go(EPlace::Books);break;
        case ECmd::BuyTrap:
            if(!S.HasTrap){S.HasTrap=true;Bell(1);}
            break;
        case ECmd::BuyMist:
            if(S.Essence && S.HasTrap){--S.Essence;++S.Qty[Mist];Bell(1);}
            break;
        case ECmd::Mend:
            if(S.Essence && S.HasTrap && S.Life<S.MaxLife){--S.Essence;S.Life=FMath::Min(S.Life+14,S.MaxLife);Bell(1);}
            break;
        case ECmd::Home:
            if(S.Place==EPlace::Books && (S.HasTrap||S.Day>1)){S.Go(EPlace::Palace);DoneAge=10;Bell(3);}
            break;
        case ECmd::ShopMore:if(S.AtPalace())S.Go(EPlace::Books);break;
        case ECmd::Hatch:if(S.AtPalace() && S.HasTrap)Open(EPanel::Trap);break;
        case ECmd::Catch:
            if(S.AtPalace() && S.CanMake()){Stop();S.Task=ETask::Catch;DoneAge=10;}
            break;
        case ECmd::Train:
            if(S.CanTrain()){Stop();S.ClearPanel();S.Task=ETask::Train;DoneAge=10;}
            break;
        case ECmd::Sleep:
            if(S.AtPalace() && S.RaidWon && !S.Other.Busy() && (S.Day>1||S.GotCard))
            {Stop();if(S.Day==3 || (S.Chronicle && S.Day%7==0))S.Go(EPlace::Report);else{++S.Day;StartDay();}DoneAge=10;Bell(3);}
            break;
        case ECmd::Retry:
            if(S.Place==EPlace::Fallen){S.BeginRaid(true);}
            break;

        default:break;
        }
        if(WasBar!=S.InBar()){Place();Frame();Sync(1.f);Selected=Drag=-1;}
    }
    void Point(FVector2D P,bool Right)
    {
        if(!Ready || !PC.IsValid() || !Pawn.IsValid())return;
        Cursor=P;
        auto C=Find(P);
        RippleAge=0;RippleAt=P;ReturnAge=10;CanHint=false;LastHover=P;
        if(Right && Overlay==ECmd::Guild){Click(ECmd::Continue);return;}
        if(Right && Overlay==ECmd::None && (S.Busy()||Drag>=0||Selected>=0||PlanChoice>=0)){Cancel();return;}
        if(!Right && Overlay==ECmd::None && !S.Busy())
        {
            if(C==ECmd::Grind||C==ECmd::Stir||C==ECmd::Retort){Tuning=C;Adjust(P);return;}
            if(S.Chronicle && S.Planning() && (C==ECmd::MoveFire || C==ECmd::SetGuard))
            {PlanCard=C==ECmd::MoveFire?3:4;DownAt=P;return;}
            if(S.Planning() && (C==ECmd::BuildChest || C==ECmd::BuildSpikes))
            {PlanCard=C==ECmd::BuildChest?1:2;DownAt=P;return;}
        }
        if(Right && (Tuning!=ECmd::None || PlanCard>=0)){Tuning=ECmd::None;PlanCard=-1;return;}
        const bool InPanel=S.Panel==EPanel::Guest || S.Panel==EPanel::Trap ||
            (S.InWorkshop() && (Id(C)==S.Ingredient()||C==ECmd::Water||C==ECmd::WornSword||C==ECmd::WornCoat||C==ECmd::Iron||C==ECmd::Hide));
        if((S.Night()||InPanel) && Overlay==ECmd::None && Item(C) && !Right && !S.Busy())
        {
            Drag=Id(C);DownAt=P;return;
        }
        if(C!=ECmd::None){Click(C);return;}
        if(Right && S.Panel!=EPanel::None){Cancel();return;}

    }
    void Release(FVector2D P)
    {
        Cursor=P;
        if(Tuning!=ECmd::None){Adjust(P);Tuning=ECmd::None;return;}
        if(PlanCard>=0)
        {
            int K=PlanCard;PlanCard=-1;
            if(S.Planning() && Overlay==ECmd::None)
            {
                if(S.Chronicle)
                {
                    auto DropSite=Find(P);
                    if(FVector2D::Distance(P,DownAt)<10.)
                    {
                        if(K<=2){S.Build(K);PlanChoice=-1;}
                        else if(K==3 && S.Day==1)ChooseCell(K,0);
                        else PlanChoice=PlanChoice==K?-1:K;
                    }
                    else if(DropSite==ECmd::Upper || DropSite==ECmd::Lower || DropSite==ECmd::Gate)
                        ChooseCell(K,DropSite==ECmd::Gate?2:DropSite==ECmd::Lower?1:0);
                    else S.Say(TEXT("放在房间里，或点图标再点房间。"),2);
                    return;
                }
                if(Find(P)==ECmd::Lower || FVector2D::Distance(P,DownAt)<10.){S.Build(K);Bell(1);}
                else S.Say(TEXT("拖到下路的空房间，或直接点设施。"),2);
            }
            return;
        }
        int I=Drag;Drag=-1;CanHint=false;LastHover=P;
        if(I<0 || Overlay!=ECmd::None)return;
        const auto C=Find(P);
        auto Rebound=[&](){ReturnAt=P;ReturnItem=I;ReturnAge=0;};
        if(!S.Night())
        {
            if(S.Panel==EPanel::Guest && (C==ECmd::Left||C==ECmd::Right))
            {
                const int Guest=S.SeatAt(C==ECmd::Right?1:0);
                if(Guest==S.Talking && S.Qty[I]>0 && S.Orders[Guest].Want==I)
                {S.Tray=I;Click(ECmd::Deliver);}
                else {Rebound();S.Say(TEXT("请核对柜台上的订单"),2.f);}
            }
            else if(C==ECmd::TrayTarget || C==Pick(I))S.Select(I);
            else {Rebound();S.Say(TEXT("已放回原位"),1.5f);}
            return;
        }
        if(C==ECmd::Upper||C==ECmd::Lower)
        {
            int R=C==ECmd::Upper?0:1;
            if(!S.CanPlace(I,R))Rebound();
            Selected=-1;S.Drop(I,R);
        }
        else if(FVector2D::Distance(DownAt,P)<9.)Selected=Selected==I?-1:I;
        else {Selected=-1;Rebound();S.Say(TEXT("已收回 · 未消耗"),1.8f);}
    }
    void Keys()
    {
        auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Key(EKeys::M))Click(ECmd::Sound);
        if(Key(EKeys::Escape) || Key(EKeys::SpaceBar))
        {
            if(Overlay!=ECmd::None)Click(ECmd::Continue);
            else if(Key(EKeys::Escape) && (S.Panel!=EPanel::None || S.Task!=ETask::Idle || Drag>=0 || Selected>=0 || PlanChoice>=0))Cancel();
            else Click(ECmd::Pause);
            return;
        }
        if(Key(EKeys::F1))Click(Overlay==ECmd::None?ECmd::Help:ECmd::Continue);
        if(Key(EKeys::G) && S.Chronicle)Click(ECmd::Guild);
        if(Overlay==ECmd::None)
        {
            if(Key(EKeys::Tab))Click(S.InBar()?ECmd::VisitKeep:ECmd::VisitBar);
            const FKey K[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
            for(int i=0;i<5;++i)if(Key(K[i]))Speed=i+1;
        }
    }
    float Rate()const
    {
        if(Overlay!=ECmd::None)return 0;
        return S.Night() && Drag>=0?.22f:float(Speed);
    }
    void Step(UWorld* World,float Dt)
    {
        if(Failed)return;
        if(!Ready)
        {
            if(Start(World))return;
            Wait+=Dt;
            if(Wait>15){Failed=true;UE_LOG(LogInnB,Error,TEXT("Missing TideLane controller"));}
            return;
        }
        if(!PC.IsValid()||!Pawn.IsValid()||!Viewport.IsValid())return;
        Keys();
        if(FVector2D::Distance(Cursor,LastHover)>9.)
        {LastHover=Cursor;CanHint=true;HoverAge=0;}
        else HoverAge+=Dt;
        RippleAge+=Dt;
        // Keep short feedback readable at 5x. Only the simulation uses the selected speed.
        if(Overlay==ECmd::None){ReturnAge+=Dt;DoneAge+=Dt;S.NoticeTime-=Dt;S.ActionAge+=Dt;}
        const float ScaleTime=Rate();
        LimitMovement(true);
        if(ScaleTime>0)
        {
            const auto Where=S.Place;
            const int Deaths=S.Slain,Life=S.Life;
            if(Tuning!=ECmd::None)Adjust(Cursor);
            S.BackgroundWork(FMath::Min(Dt,.2f)*ScaleTime);
            AdvanceWork(FMath::Min(Dt,.2f)*ScaleTime);
            float Left=FMath::Min(Dt,.2f)*ScaleTime;
            while(Left>0)
            {
                float D=FMath::Min(Left,.033f);S.Tick(D);Left-=D;
            }
            if(Where!=S.Place)
            {
                Drag=Selected=-1;CanHint=false;LastHover=Cursor;
                UE_LOG(LogInnB,Display,TEXT("Day %d phase=%d"),S.Day,int(S.Place));
            }
            if(Deaths<S.Slain)Bell(1);
            else if(Life>S.Life)Bell(S.Life?6:5);
        }
        Frame();Sync(ScaleTime);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        if(!Case.IsEmpty())
        {
            if(S.Chronicle && (Phase>=60 || Case==TEXT("CResume")))ReplayWeek(Dt);
            else Replay(Dt); // Shared input sequence through the first proofing rack.
        }
#endif
    }
    int32 Paint(const FGeometry& Geo,FSlateWindowElementList& List,int32 Layer);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    #include "InnB/InnBQA.inl"
#endif
};
inline int32 SInnB::OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& List,
    int32 Layer,const FWidgetStyle&,bool) const
{
    auto G=Game.Pin();
    return G && G->Ready ? G->Paint(Geo,List,Layer):Layer;
}
inline FReply SInnB::OnMouseButtonDown(const FGeometry& Geo,const FPointerEvent& E)
{
    auto G=Game.Pin();
    if (!G || (E.GetEffectingButton()!=EKeys::RightMouseButton && E.GetEffectingButton()!=EKeys::LeftMouseButton))
        return FReply::Unhandled();
    G->Point(FPlay::FromPixels(Geo.AbsoluteToLocal(E.GetScreenSpacePosition()),Geo.GetLocalSize()),
        E.GetEffectingButton()==EKeys::RightMouseButton);
    if(G->Drag>=0 || G->PlanCard>=0 || G->Tuning!=ECmd::None)return FReply::Handled().CaptureMouse(SharedThis(this));
    return FReply::Handled();
}
inline FReply SInnB::OnMouseButtonUp(const FGeometry& Geo,const FPointerEvent& E)
{
    if(E.GetEffectingButton()==EKeys::LeftMouseButton)
    {
        if(auto G=Game.Pin())G->Release(FPlay::FromPixels(Geo.AbsoluteToLocal(E.GetScreenSpacePosition()),Geo.GetLocalSize()));
        if(HasMouseCapture())return FReply::Handled().ReleaseMouseCapture();
    }
    return FReply::Handled();
}
inline void SInnB::OnMouseCaptureLost(const FCaptureLostEvent&)
{
    if(auto G=Game.Pin()){G->Drag=G->PlanCard=-1;G->Tuning=ECmd::None;}
}
inline FReply SInnB::OnMouseMove(const FGeometry& Geo,const FPointerEvent& E)
{
    if(auto G=Game.Pin())G->Cursor=FPlay::FromPixels(Geo.AbsoluteToLocal(E.GetScreenSpacePosition()),Geo.GetLocalSize());
    return FReply::Handled();
}
inline FCursorReply SInnB::OnCursorQuery(const FGeometry&,const FPointerEvent&) const
{
    if (auto G=Game.Pin())
        if (G->Find(G->Cursor)!=ECmd::None)return FCursorReply::Cursor(EMouseCursor::Hand);
    return FCursorReply::Cursor(EMouseCursor::Default);
}
}
