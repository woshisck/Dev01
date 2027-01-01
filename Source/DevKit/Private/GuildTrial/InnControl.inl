    // The tutorial owns input, including wheel and keyboard, and suspends
    // simulation without changing the speed the player chose.
    int Lesson=0;
    uint32 ReadLessons=0;
    bool SkipLessons=false;
    int ContextLesson()const
    {
        if(S.Chapter())
        {
            if(S.Testing)return 8;
            if(S.Beat==EBeat::Castle)return 7;
            if(S.Beat==EBeat::Free)return S.Backstage?6:5;
            if(S.Inn())return 3;
            if(S.Second)return 4;
            return S.Beat<EBeat::Arrive?1:2;
        }
        if(!S.Inn())return S.Live?4:1;
        if(S.Building)return 5;
        if(S.Fitting || (S.Backstage && S.Live && S.Desk!=EPlace::Lab))return 7;
        if(!S.Live)return 2;
        return S.Desk==EPlace::Lab?6:3;
    }
    void TurnPage(int Which)
    {
        ResetInput();
        if(Which<0)SkipLessons=true;
        Lesson=FMath::Max(0,Which);
        if(Lesson)ReadLessons|=1u<<Lesson;
    }
    bool PreviewEntered=false;
    void Introduce()
    {
        if(!PreviewEntered && S.Chapter() && S.Beat==EBeat::Book &&
            FParse::Param(FCommandLine::Get(),TEXT("GuildAfterLesson")))
        {
            PreviewEntered=true;bAwaitPlayer=false;
            S.PreviewLessonEnd();S.BeginSeason();ResetCam();ResetInput();CheckFloor();
            UE_LOG(LogGuildTrial,Display,TEXT("Campaign preview | day one | independent sample"));
        }
        if(S.Formal())
        {
            if(S.Menu){S.Menu=false;S.ShowDay(FRun::DayPage::Pause);}
            if(S.Year.Page==FRun::DayPage::Service)
            {
                if(PC.IsValid() && PC->WasInputKeyJustPressed(EKeys::B))
                {S.EndPage();Passage();return;}
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
                if(!Case.IsEmpty())HoldSalePointer();
#endif
                const auto Row=At(Mouse);
                const int Id=Row.Act==EAct::Guild && Row.Param>=0x10000 && Charter::Decode(Row.Param)==Charter::ECall::Offer?
                    Charter::Argument(Row.Param):-1;
                if(S.Year.LastHover!=Id){S.Year.LastHover=Id;S.Year.HoverSince=RealTime;}
                else if(Id>=0 && RealTime-S.Year.HoverSince>=1.)S.PickOffer(Id);
            }
            return;
        }
        if(S.Chapter())return;
        if(!Fusion() || S.OnStairs() || Lesson || SkipLessons || S.Modal() || S.RoomView>=0 || S.Beat==EBeat::Book ||
            S.Beat==EBeat::Crossing || S.Age<.32 || Drag!=EItem::None || DragMeal>=0 || DragKit>=0 || Pad.IsSet())return;
        const int Page=S.Beat==EBeat::Repair?1:S.Beat==EBeat::Ale?2:
            S.Trading() && S.Backstage && !S.Panel()?7:
            S.Trading() && S.Pub.Day==1 && !S.Building && !S.Panel()?3:S.Planning() && S.Pub.Day==1?4:0;
        if(Page && !(ReadLessons&(1u<<Page)))TurnPage(Page);
    }

    bool InHall()const{return Fusion() && S.Inn();}
    double AcrossRoom()const{return S.Backstage?2000.:S.Data.Edge(0)+S.Data.Edge(1);}
    double InnWidth()const{return S.Backstage?2710.:FMath::Max(2796.,AcrossRoom()+700.);}
    double MidX()const{return S.Backstage?0.:(S.Data.Edge(1)-S.Data.Edge(0))*.5;}
    double ViewY()const{return S.Backstage?231.:147.;}
    bool CameraDownstairs=false,Overview=false;
    double KitchenCut=-10.;
    bool SlidingKitchen()const{return S.Chapter() && InHall() && RealTime-KitchenCut<.65;}
    FVector LastAim=FVector::ZeroVector,PassageStart=FVector::ZeroVector;
    double PriorWidth=0.,PassageWidth=0.,PriorYaw=0.,EntryYaw=0.,PriorTilt=49.1,EntryTilt=49.1;
    void WholeInn()
    {
        if(!S.Trading() || S.Building || S.OnStairs() || S.Workshop())return;
        S.CloseDesk();S.Equip(-1);
        if(Overview){ResetCam();return;}
        ResetCam();Overview=true;
        Pan=V2(100,1201)-S.RoomOrigin()-V2(MidX(),ViewY());
        Zoom=6390./InnWidth();
    }
#if WITH_EDITOR
    #include "GuildTrial/NRBakeryView.inl"
#endif
    // One critically damped lens per continuous space. An interrupted move
    // starts at the visible pose with its current velocity, including FOV.
    struct FViewPose
    {
        FVector Focus=FVector::ZeroVector;
        double Width=0.,Pitch=0.,Azimuth=0.,Fov=0.;
    };
    FViewPose View,Velocity,SwitchOrigin;
    int ViewKey=INDEX_NONE;
    double ViewTime=0.;
    static double LensScale(double Fov){return 2.*FMath::Tan(FMath::DegreesToRadians(.5*Fov));}
    void FrameView(int Key,FVector Point,double Width,double Pitch,double Azimuth,double Fov=29.)
    {
        const double Dt=FMath::Clamp(RealTime-ViewTime,0.,.065);
        ViewTime=RealTime;
        if(ViewKey!=Key)
        {
            ViewKey=Key;View={Point,Width,Pitch,Azimuth,Fov};Velocity={};
        }
        else
        {
            // B crosses a full room in one command. Ease the destination
            // before damping it, preserving existing velocity on reversal.
            if(Key==1 && SlidingKitchen())
            {
                const double T=FMath::SmoothStep(0.,.46,RealTime-KitchenCut);
                Point=FMath::Lerp(SwitchOrigin.Focus,Point,T);
                Width=FMath::Lerp(SwitchOrigin.Width,Width,T);
                Pitch=FMath::Lerp(SwitchOrigin.Pitch,Pitch,T);
                Fov=FMath::Lerp(SwitchOrigin.Fov,Fov,T);
            }
            const double Rate=Panning?37.:26.;
            const double Decay=FMath::Exp(-Rate*Dt);
            auto Ease=[&](auto& Current,auto& Speed,auto Target)
            {
                const auto Error=Current-Target;
                const auto Travel=(Speed+Error*Rate)*Dt;
                Current=Target+(Error+Travel)*Decay;
                Speed=(Speed-Travel*Rate)*Decay;
            };
            Ease(View.Focus,Velocity.Focus,Point);
            Ease(View.Width,Velocity.Width,Width);
            Ease(View.Pitch,Velocity.Pitch,Pitch);
            Ease(View.Azimuth,Velocity.Azimuth,View.Azimuth+FMath::UnwindDegrees(Azimuth-View.Azimuth));
            Ease(View.Fov,Velocity.Fov,Fov);
        }
        Lens->SetFieldOfView(float(View.Fov));
        Boom->SetWorldRotation(FRotator(View.Pitch,View.Azimuth,0.));
        Boom->TargetArmLength=View.Width/LensScale(View.Fov);
        Boom->TargetOffset=View.Focus-Pawn->GetActorLocation();
    }
    void AimThroughStairs(double Ratio,double Base)
    {
        const auto Focus=Pan+S.RoomOrigin()+V2(MidX(),0)+V2(0,ViewY()).GetRotated(Yaw);
        FVector Aim(Focus,98.+S.FloorHeight());
        double Width=Base*Zoom,Heading=Yaw;
        if(Overview){Aim.Z=-25.;Width=6650.;}
        double Tilt=Overview?54.8:S.Backstage?43.5:49.1;
        if(S.Fitting)
        {
            const bool Detail=S.FitDetail;
            V2 Centre=Detail?Atelier::Centre(S.FitBay):V2(0,Atelier::Apron*.5);
            Width=(Detail?1532.:3540.)*FitZoom;
            Centre+=V2(Width*.022,Detail?13.:147.);
            Aim=FVector(S.RoomOrigin()+Centre,S.FloorHeight()+(Detail?148.:108.));
            Tilt=Detail?44.6:43.2;Heading=0.;
        }
        double Fov=S.Backstage && !Overview?29.7:36.87;
        if(S.Chapter() && !S.Fitting && !Overview)
        {
            // The logical floor has hysteresis. Derive the lens instead from the
            // same world Y on either side so crossing a threshold has no step.
            const double T=FMath::SmoothStep(470.,1440.,double(Focus.Y));
            Aim.Z=98.+CellarZ*T;
            Tilt=FMath::Lerp(49.1,43.5,T);
            Fov=FMath::Lerp(36.87,29.7,T);
            const double Angle=FMath::DegreesToRadians(Yaw);
            Width=FMath::Lerp(FloorSpan(Angle,false),FloorSpan(Angle,true),T)*Zoom;
        }
        if(S.OnStairs())
        {
            const double U=S.Progress();
            const double T=U*U*(3.-2.*U);
            Aim=FMath::Lerp(PassageStart,Aim,T);
            Tilt=FMath::Lerp(EntryTilt,Tilt,T);
            Width=FMath::Lerp(PassageWidth,Width,T)+FMath::Sin(T*PI)*317.;
            Heading=EntryYaw+FMath::UnwindDegrees(Yaw-EntryYaw)*T;
        }
        LastAim=Aim;PriorWidth=Width;PriorYaw=Heading;
        PriorTilt=Tilt;
        FrameView(1,Set.WorldPos(V2(Aim),Aim.Z),Width*Ratio,-Tilt,Heading-45.,Fov);
#if WITH_EDITOR
        BakeryStudyCamera(Ratio);
#endif
    }
    V2 SavedPan=V2::ZeroVector;
    double SavedYaw=0,SavedZoom=1;
    void CheckFloor()
    {
        if(CameraDownstairs==S.Backstage)return;
        const bool ExitingWide=Overview;
        CameraDownstairs=S.Backstage;PassageStart=LastAim;PassageWidth=PriorWidth;EntryYaw=PriorYaw;EntryTilt=PriorTilt;Overview=false;
        if(S.Chapter())
        {
            SwitchOrigin=View;
            KitchenCut=InHall() && ViewKey==1?RealTime:-10.;
            FollowDesk=false;
            Pan=V2::ZeroVector;
            return;
        }
        if(CameraDownstairs)
        {
            SavedPan=FollowDesk || ExitingWide?V2::ZeroVector:Pan;
            SavedYaw=FollowDesk || ExitingWide?0.:Yaw;
            SavedZoom=FollowDesk || ExitingWide?1.:Zoom;
            ResetCam();
        }
        else
        {
            FollowDesk=false;Pan=SavedPan;Yaw=SavedYaw;Zoom=SavedZoom;LimitView();
        }
    }
    void Passage()
    {
        if(!S.MayPass())return;
        ResetInput();S.ChangeFloor(!S.Backstage);CheckFloor();
    }
    // Maintain a continuous world-space camera target when panning across
    // the stairwell. Do not move the host or issue a navigation request.
    void KitchenPan()
    {
        if(!S.Chapter() || !S.MayPass() || SlidingKitchen() || Drag!=EItem::None)return;
        const V2 Centre=Pan+S.RoomOrigin()+V2(MidX(),0.)+V2(0.,ViewY()).GetRotated(Yaw);
        const double Y=Pan.Y+S.RoomOrigin().Y;
        const bool Below=S.Backstage?Y>545.:Y>831.;
        if(Below==S.Backstage)return;
        S.ChangeFloor(Below);CameraDownstairs=S.Backstage;
        Pan=Centre-S.RoomOrigin()-V2(MidX(),0.)-V2(0.,ViewY()).GetRotated(Yaw);
    }
    bool FollowDesk=false;
    void ResetCam(){Overview=false;FollowDesk=false;Pan={0,0};Yaw=0;Zoom=1.;}
    void FrameDesk(EPlace Spot)
    {
        CheckFloor();
        Overview=false;FollowDesk=true;Yaw=0;Zoom=(S.Backstage?1440.:1580.)/InnWidth();
        Pan=WorkPoint(S.Data,Spot)-V2(MidX(),ViewY()-43.);
        if(S.Backstage)Pan.X+=Pan.X<0?91.:-91.;
        if(Spot==EPlace::Guest)Pan=V2(-MidX(),30);
        LimitView();
    }
    void AimAt(EPlace Spot)
    {
        if(!S.Trading() || S.Building || S.WorkLeft>0 || S.QueueOrder>=0)return;
        S.AskFor(Spot);
        if(S.Desk==Spot || S.WalkingTo==Spot)FrameDesk(Spot);
    }
    void FollowRequest(EDeal Command)
    {
        if(S.Formal() && int(Command)>=0x10000)
        {
            const auto Call=Charter::Decode(int(Command));
            if(Call==Charter::ECall::Begin || Call==Charter::ECall::Switch || Call==Charter::ECall::EndDay)
            {ResetInput();ResetCam();CheckFloor();}
            return;
        }
        if(!S.Trading() || S.Building || Command<EDeal::Order || Command>EDeal::Dealer)return;
        const auto Spot=ShopPlace(Command);
        if(S.Desk!=Spot && S.WalkingTo!=Spot)return;
        if(CameraDownstairs!=S.Backstage){CheckFloor();return;}
        if(Overview){ResetCam();return;}
        const auto ScreenPos=Screen(WorkPoint(S.Data,Spot),98.);
        const bool CloseUp=Zoom<.73;
        if(ScreenPos.X<113 || ScreenPos.X>1487 || ScreenPos.Y<132 || ScreenPos.Y>652 ||
            (CloseUp && FMath::Abs(800.-ScreenPos.X)>325.))
        {
            if(CloseUp)FrameDesk(Spot);else ResetCam();
        }
    }
    void LimitView()
    {
        if(InHall())
        {
            const double Reach=FMath::Max(1050.,AcrossRoom()*.5-63.);
            Pan.X=FMath::Clamp(Pan.X,-Reach,Reach);
            Pan.Y=FMath::Clamp(Pan.Y,-715.-S.RoomOrigin().Y,2475.-S.RoomOrigin().Y);
        }
        else
        {
            Pan.X=FMath::Clamp(Pan.X,-730.,730.);
            Pan.Y=FMath::Clamp(Pan.Y,-585.,585.);
        }
    }
    V2 GrabPoint=V2::ZeroVector,RoomPan=V2::ZeroVector;
    bool Panning=false;
    bool CanPan()const
    {
        return !WatchingNest && !Set.GelPlay.Active() && !Lesson && !S.Fitting && !S.OnStairs() &&
            (!S.Modal() || S.Beat==EBeat::Audience) && !S.Menu && !S.WantReset &&
            S.Beat!=EBeat::Book && S.Beat!=EBeat::Crossing &&
            Drag==EItem::None && DragMeal<0 && DragKit<0 && !Pad.IsSet();
    }
    bool BeginPan(V2 Cursor)
    {
        if(!CanPan())return false;
        GrabPoint=Mouse=Cursor;
        Panning=true;
        return true;
    }
    void MovePan(V2 Cursor)
    {
        if(!Panning || !CanPan()){GrabPoint=Cursor;return;}
        // Both rays use this frame's lens and a common horizontal plane.
        // Only mouse displacement is integrated, never camera catch-up.
        const double Z=InHall()?98.-S.FloorHeight():13.;
        const V2 FromPoint=Plane(GrabPoint,Z),ToPoint=Plane(Cursor,Z);
        GrabPoint=Mouse=Cursor;
        if(FromPoint==V2(-4000,-4000) || ToPoint==V2(-4000,-4000))return;
        V2 Travel=FromPoint-ToPoint;
        if(S.RoomView>=0)
        {
            RoomPan+=Travel;
            RoomPan.X=FMath::Clamp(RoomPan.X,-345.,345.);
            RoomPan.Y=FMath::Clamp(RoomPan.Y,-210.,210.);
            return;
        }
        Overview=FollowDesk=false;
        if(S.Beat==EBeat::Audience)Travel=Vault::Site(FromPoint)-Vault::Site(ToPoint);
        Pan+=Travel;KitchenPan();LimitView();
    }
    void CamKeys(double Dt)
    {
        if(S.Formal() && Drag==EItem::None)
        {
            if(PC->WasInputKeyJustPressed(EKeys::Tab))
            {S.ChangeSide();if(!S.Year.InBattle()){ResetCam();CheckFloor();}return;}
            if(PC->WasInputKeyJustPressed(EKeys::G)){S.CampaignAction(Charter::Command(Charter::ECall::Board));return;}
            if(S.Year.InBattle() && PC->WasInputKeyJustPressed(EKeys::R))S.DefenceAction(Charter::ECall::Order,0);
        }
        auto Axis=[&](FKey Key){return PC->IsInputKeyDown(Key)?1.:0.;};
        CheckFloor();
        if(FollowDesk && (!S.Trading() || (!S.Workshop() && !S.Panel())))ResetCam();
        if(PC->WasInputKeyJustPressed(EKeys::Home))ResetCam();
        Yaw=FMath::UnwindDegrees(Yaw+(Axis(EKeys::E)-Axis(EKeys::Q))*85.*Dt);
        V2 Step=V2(Axis(EKeys::D)-Axis(EKeys::A),Axis(EKeys::S)-Axis(EKeys::W)).GetSafeNormal();
        if(!Step.IsNearlyZero() || Axis(EKeys::Q) || Axis(EKeys::E)){Overview=false;FollowDesk=false;}
        Pan+=Step.GetRotated(Yaw)*(Dt*(InHall()?InnWidth()*.32:665.)*Zoom);
        if(!Step.IsNearlyZero())KitchenPan();
        LimitView();
    }
    void Scroll(V2 Cursor,double Delta)
    {
        if(S.Formal() && !S.Modal() && !Lesson && Cursor.Y>=729 && Cursor.X>=20 && Cursor.X<=804 && Delta!=0.)
        {S.CampaignAction(Charter::Command(Charter::ECall::Scroll,Delta>0?-1:1));return;}
        if(S.Chapter() && !S.Shop && !S.Menu && S.Bag!=EBag::Shut && S.LastStack()>0 &&
           (S.Sheet==FRun::EPage::None || S.Sheet==FRun::EPage::Cauldron) &&
           Cursor.X>=23 && Cursor.X<=694 && Cursor.Y>=776 && Cursor.Y<=900)
        {S.RibbonStart=FMath::Clamp(S.RibbonStart+(Delta>0?-1:1),0,S.LastStack());return;}
        if(S.Sheet!=FRun::EPage::None)return;
        if(Delta==0. || WatchingNest || Lesson || S.Menu || S.WantReset || S.Shop || S.Beat==EBeat::Book || S.Beat==EBeat::Crossing)return;
        if(S.Fitting)
        {
            if(DragKit<0)FitZoom=FMath::Clamp(FitZoom*FMath::Pow(.91,Delta),S.FitDetail?.65:.795,1.19);
            return;
        }
        if(S.RoomView>=0){RoomZoom=FMath::Clamp(RoomZoom*FMath::Pow(.92,Delta),.65,1.16);return;}
        if(!InHall()){Zoom=FMath::Clamp(Zoom-Delta*.08,.57,1.47);return;}
        Overview=false;FollowDesk=false;
        const double Target=FMath::Clamp(Zoom*FMath::Pow(.87,Delta),1120./InnWidth(),6940./InnWidth());
        // Zoom toward the floor under the pointer, keeping worktops in reach.
        const auto AtFloor=Plane(Cursor,98.);
        const auto Pivot=Pan+V2(MidX(),0)+V2(0,ViewY()).GetRotated(Yaw);
        if(At(Cursor).Act==EAct::Nothing && FMath::Abs(AtFloor.X)<2600. && FMath::Abs(AtFloor.Y)<2510.)
            Pan+=(AtFloor-Pivot)*(1.-Target/Zoom);
        Zoom=Target;KitchenPan();LimitView();
    }
    double FloorSpan(double Angle,bool Kitchen)const
    {
        const double X=FMath::Abs(FMath::Cos(Angle)),Y=FMath::Abs(FMath::Sin(Angle));
        // Account for the projected height of a wide floor when seen end-on.
        const double Across=Kitchen?2000.:S.Data.Edge(0)+S.Data.Edge(1);
        const double Width=Kitchen?2710.:FMath::Max(2796.,Across+700.);
        return FMath::Max(Width,(Across*Y+(Kitchen?1482.:1120.)*X)*1.33+691.);
    }

    double FitZoom=1.;
    int BayUnder(V2 Cursor)const
    {
        if(!S.Fitting || At(Cursor).Act!=EAct::Nothing)return -1;
        for(double Z:{52.,143.,234.,0.})
        {
            const int Bay=Atelier::At(Plane(Cursor,Z));
            if(Bay>=0 && (!S.FitDetail || S.FitBay==Bay))return Bay;
        }
        return -1;
    }
    void FitPage(int Bay,bool Inspect)
    {
        if(!Atelier::Site(Bay)){S.Equip(-1);ResetCam();return;}
        S.Equip(Bay);
        if(!S.Fitting)return;
        ResetCam();S.FitDetail=Inspect;FitZoom=1.;
    }
    void OpenAtelier()
    {
        if(!Fusion() || !FParse::Param(FCommandLine::Get(),TEXT("NightRavenPractice")))return;
        // The inspection shortcut never loads or writes a campaign morning.
        S.BeginBusiness(true);
        S.Pub.Day=3;
        S.OpenBusiness(true);
        S.Data.DeviceMask=15;
        for(int I=0;I<4;++I)S.Data.Shops.Put(I,4+I);
        S.Backstage=CameraDownstairs=true;
        S.Position=V2(0,61);S.Facing=-73.;
        bAwaitPlayer=false;ReadLessons|=1u<<7;
        const bool InspectBakery=FParse::Param(FCommandLine::Get(),TEXT("NRBInspect"));
        FitPage(0,InspectBakery);
#if WITH_EDITOR
        BakeryCanStudy=InspectBakery;
        BakerySequence=InspectBakery && FParse::Param(FCommandLine::Get(),TEXT("NRBPlates")) &&
            FParse::Param(FCommandLine::Get(),TEXT("unattended"));
        if(InspectBakery && !BakerySequence && FParse::Param(FCommandLine::Get(),TEXT("NRBMacro")))ChangeBakeryView(1);
#endif
        if(InspectBakery)UE_LOG(LogGuildTrial,Display,TEXT("NRBakery camera detail=%d bay=%d"),int32(S.FitDetail),int32(S.FitBay));
        UE_LOG(LogGuildTrial,Display,TEXT("Night Raven workshop practice | all four paired, no morning writes"));
    }
    void ExitFit()
    {
        if(DragKit>=0){ResetInput();return;}
        if(S.FitDetail)FitPage(S.FitBay,false);
        else FitPage(-1,false);
    }
    void FitKeys()
    {
#if WITH_EDITOR
        if(BakeryStudyKeys())return;
#endif
        auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Key(EKeys::Escape)){ExitFit();return;}
        if(DragKit>=0)return;
        if(Key(EKeys::Left) || Key(EKeys::Right))
        {
            // Physical reading order: rear pair, then front pair.
            constexpr int Order[]={0,2,1,3};
            const int NeighbourBay=Order[(Order[S.FitBay]+(Key(EKeys::Left)?3:1))%4];
            FitPage(NeighbourBay,S.FitDetail);
        }
        if(Key(EKeys::Home))FitZoom=1.;
        if(Key(EKeys::Enter))FitPage(S.FitBay,!S.FitDetail);
        if(Key(EKeys::B)){FitPage(-1,false);Passage();}
    }
    EPlace UnderDesk(V2 P)const
    {
        if(!S.Trading() || S.Building || S.Modal() || S.Fitting)return EPlace::None;
        if(GuestUnder(P))return EPlace::Guest;
        const V2 Local=Plane(P,87.);
        if(!S.Backstage)return (Local-Tavern().Trader).Size()<125.?EPlace::Dealer:EPlace::None;
        const auto& Work=S.Data.Shops;
        if(Work.Find(1)>=0 && (Local-WorkPoint(S.Data,EPlace::Garden)).Size()<112.)return EPlace::Garden;
        if(Work.Find(3)>=0 && (Plane(P,60)-WorkPoint(S.Data,EPlace::Nest)).Size()<87.)return EPlace::Nest;
        for(int I=0;I<4;++I)
        {
            const int Bay=Work.Find(I);
            if(Bay<0)continue;
            const auto HitUnit=[&](V2 Q,V2 Half,double Z)
            {
                const V2 D=Plane(P,Z)-Work.World(I,Q);
                return FMath::Abs(D.X)<Half.X && FMath::Abs(D.Y)<Half.Y;
            };
            if(Work.Find(I+4)==Bay && HitUnit(Atelier::Mount(I),I==1 || I==3?V2(165,112):V2(119,91),84.))return Bays[I];
            if(I==0 && (HitUnit({-812,-454},{143,132},136.) || HitUnit({-443,-406},{215,139},106.)))return EPlace::Bench;
            if(I==1 && (HitUnit({-804,453},{151,133},143.) || HitUnit({-398,386},{179,112},113.)))return EPlace::Rack;
            if(I==2 && (HitUnit({819,-438},{139,141},139.) || HitUnit({451,-535},{223,88},124.)))return EPlace::Smithy;
            if(I==3 && HitUnit({481,344},{147,91},132.))return EPlace::Lab;
            if((Local-WorkPoint(S.Data,Bays[I])).Size()<134.)return Bays[I];
        }
        return EPlace::None;
    }
    bool ThroughDoor(V2 P)const
    {
        const auto Global=Plane(P,93.-S.FloorHeight())+S.RoomOrigin();
        const auto OnLower=Plane(P,CellarZ-S.FloorHeight())+S.RoomOrigin()-CellarOffset;
        return (Global-StaffDoor).Size()<139. ||
           (FMath::Abs(Global.X-225.)<137. && Global.Y>=560 && Global.Y<950.) ||
           (S.Backstage && FMath::Abs(Global.X)<1420 && Global.Y>=-572 && Global.Y<602.) ||
           (!S.Backstage && FMath::Abs(OnLower.X)<986 && OnLower.Y> -624 && OnLower.Y<624+Atelier::Apron && Global.Y>734.);
    }
    bool RoomClick(V2 P)
    {
        if(S.Formal() && S.Inn() && S.Backstage && !S.Modal())
        {
            if(ThroughDoor(P)){Passage();return true;}
            return false;
        }
        if(S.OnStairs())return true;
        if(!S.Fitting)
        {
            if(S.MayPass() && ThroughDoor(P)){Passage();return true;}
            return false;
        }
        const int Bay=BayUnder(P);
        if(Bay>=0)S.Equip(Bay);
        return true;
    }
