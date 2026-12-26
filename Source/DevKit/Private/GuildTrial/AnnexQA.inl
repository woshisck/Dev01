    int AnnexStep=0,AnnexMark=-1,StartThreat=0;
    bool CheckDining()
    {
        for(int Mask=0;Mask<4;++Mask)
        {
            FState Layout=S.Data;
            Layout.WingMask=Mask;
            const FWalk Map(Layout,true);
            int Counted=0;
            for(int Id=0;Id<Dining::Capacity;++Id)
            {
                if(Id<Dining::BarStart && !Dining::Placed(Layout,Id/Dining::Stools))continue;
                FRun::FTrip Route;
                if(!Require(FRun::MakeTrip(Map,Id,Route),*FString::Printf(TEXT("unreachable chair mask=%d id=%d"),Mask,Id)))return false;
                for(int I=1;I<Route.To.Num()-1;++I)
                    if(!Require(Map.Clear(Route.To[I-1],Route.To[I]),TEXT("chair access crossed geometry")))return false;
                for(int I=2;I<Route.Out.Num();++I)
                    if(!Require(Map.Clear(Route.Out[I-1],Route.Out[I]),TEXT("departure crossed geometry")))return false;
                ++Counted;
            }
            if(!Require(Counted==Dining::Seats(Layout) && Counted==14+6*((Mask&1)+(Mask>>1)),TEXT("capacity mismatch")))return false;
            const FWalk Below(Layout,true,true);
            const auto Through=Map.Find(HostSpot,BarLanding);
            if(!Require(Through.Num() && (Through.Last()-BarLanding).Size()<1. && Below.Valid(Landing),TEXT("staff door blocked")))return false;
            for(auto Place:{EPlace::Bench,EPlace::Rack,EPlace::Smithy,EPlace::Lab,EPlace::Nest,EPlace::Garden,EPlace::Dealer})
            {
                const auto Goal=StopAt(Place);
                const auto& Graph=Downstairs(Place)?Below:Map;
                auto Trip=Graph.Find(Downstairs(Place)?Landing:HostSpot,Goal);
                if(!Require(Graph.Valid(Goal) && Trip.Num() && (Trip.Last()-Goal).Size()<1.,
                    *FString::Printf(TEXT("unreachable worktop mask=%d place=%d"),Mask,int(Place))))return false;
            }
        }
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion routes OK: 4 layouts / 80 chairs / 28 worktops"));
        return true;
    }
    bool ExerciseAnnex()
    {
        if(Case!=TEXT("Counter"))return true;
        if(AnnexMark!=AnnexStep){AnnexMark=AnnexStep;ProgressAt=Elapsed;}
        auto ClickNext=[&](EAct Act,int Param=-2){if(Click(Act,Param))++AnnexStep;};
        switch(AnnexStep)
        {
        case 0:if(CheckDining())ClickNext(EAct::Build);break;
        case 1:
            if(S.Building && !Shot(TEXT("41-layout"))){Tap(EKeys::F1);++AnnexStep;}
            break;
        case 2:
            if(!Require(Photos.Contains(TEXT("guide-5")) && !Lesson && S.Building,TEXT("F1 / Enter planning lesson")))return false;
            ClickNext(EAct::Wing,0);break;
        case 3:
            if(!Require(S.Data.WingMask==1 && Dining::Seats(S.Data)==20,TEXT("west hall assembly")))return false;
            if(!Shot(TEXT("41-west")))ClickNext(EAct::Wing,1);break;
        case 4:
            if(!Require(S.Data.WingMask==3 && Dining::Seats(S.Data)==26,TEXT("two hall assembly")))return false;
            if(!Shot(TEXT("41-extended")))ClickNext(EAct::Wing,0);break;
        case 5:
            if(!Require(S.Data.WingMask==2,TEXT("independent wing removal")))return false;
            ClickNext(EAct::Wing,0);break;
        case 6:
            if(Click(EAct::PreviewSeats))AnnexStep=21;
            break;
        case 21:
            if(Elapsed-ProgressAt<.69)return false; // let all seated poses and the temporal AA history settle
            if(!Require(S.FullHouse() && Set.PreviewSize()==26 && S.Pub.Sales==0 && S.Data.Gold==22,
                TEXT("preview count or trade leak")))return false;
            if(!Shot(TEXT("41-full")))ClickNext(EAct::Wing,1);
            break;
        case 22:
            if(!Require(Set.PreviewSize()==20,TEXT("preview resizing")))return false;
            ClickNext(EAct::Wing,1);break;
        case 23:ClickNext(EAct::PreviewSeats);break;
        case 24:
            if(!Require(Set.PreviewSize()==0 && S.Seller()==0,TEXT("preview changed orders")))return false;
            if(Click(EAct::Build))AnnexStep=51;
            break;
        case 51:
            if(Pointer(Screen({-1010,0},1.)))++AnnexStep;
            break;
        case 52:
            if(!S.Way.IsEmpty())break;
            if(!Require(S.Position.X< -970.,TEXT("west hall approach")))return false;
            ClickNext(EAct::Build);break;
        case 53:ClickNext(EAct::Wing,0);break;
        case 54:
            if(!Require(S.Data.WingMask==3 && S.NoticeTime>0. && S.Position.X< -970.,
                TEXT("a wing closed on the proprietor")))return false;
            if(!Shot(TEXT("41-occupied")))ClickNext(EAct::Build);
            break;
        case 55:
            if(Pointer(Screen(HostSpot)))++AnnexStep;
            break;
        case 56:
            if(!S.Way.IsEmpty())break;
            if(!Require((S.Position-HostSpot).Size()<4.,*FString::Printf(TEXT("return from west wing reached %.2f,%.2f"),S.Position.X,S.Position.Y)))return false;
            AnnexStep=13;
            break;
        case 7:Tap(EKeys::Four);++AnnexStep;break;
        case 8:
            if(S.Desk==EPlace::Bench && !Shot(TEXT("41-kitchen")))ClickNext(EAct::Guild,int(EDeal::Close));
            break;
        case 9:Tap(EKeys::Five);++AnnexStep;break;
        case 10:
            if(S.Desk==EPlace::Rack && !Shot(TEXT("41-beer")))ClickNext(EAct::Guild,int(EDeal::Close));
            break;
        case 11:Tap(EKeys::Six);++AnnexStep;break;
        case 12:
            if(S.Desk==EPlace::Smithy && !Shot(TEXT("41-anvil")) && Click(EAct::Guild,int(EDeal::Close)))AnnexStep=18;
            break;
        case 13:
            KeyEvent(EKeys::D,IE_Pressed);Next=Elapsed+1.23;++AnnexStep;break;
        case 14:
            KeyEvent(EKeys::D,IE_Released);
            if(!Require(Pan.X>1110.,TEXT("expanded pan bounds")))return false;
            Shot(TEXT("41-pan"));++AnnexStep;break;
        case 15:Tap(EKeys::Home);++AnnexStep;break;
        case 16:
            if(!Require(Pan.IsNearlyZero() && FMath::IsNearlyEqual(Zoom,1.),TEXT("home after panning")))return false;
            if(Pointer({431,471},false,false,nullptr,false,1.f))++AnnexStep;
            break;
        case 17:
            if(!Require(Zoom<.99 && Pan.X<0.,TEXT("wheel did not zoom toward the pointer")))return false;
            Tap(EKeys::Home);AnnexStep=40;break;
        case 40:Tap(EKeys::H);++AnnexStep;break;
        case 41:
            if(!Require(Overview,TEXT("whole inn camera")))return false;
            if(Elapsed-ProgressAt>.4 && !Shot(TEXT("41-joined")))ClickNext(EAct::Overview);
            break;
        case 42:
            if(!Require(!Overview && !S.Backstage,TEXT("overview did not recenter")))return false;
            ClickNext(EAct::Passage);break;
        case 43:
            if(!Require(S.Backstage && S.Seller()==0 && S.Position.Equals(Landing,1.),TEXT("host or guest changed floor incorrectly")))return false;
            if(!Shot(TEXT("41-back")))ClickNext(EAct::Fitout,0);
            break;
        case 44:
            if(!Require(S.Fitting && S.FitBay==0,TEXT("stone mill planning")))return false;
            StartThreat=S.Data.Threat;
            if(!Shot(TEXT("41-plan")))ClickNext(EAct::Commission,0);
            break;
        case 45:
            if(!Require(S.CrewJob==0 && !S.DoorOpen && S.Witness<0,TEXT("closed construction")))return false;
            if(!Shot(TEXT("41-worker")))AnnexStep=7;
            break;
        case 18:
        {
            const auto Oven=Screen({-809,-469},85.);
            if(Pointer(Oven) && Pointer(Oven,false,false,nullptr,true))AnnexStep=25;
            break;
        }
        case 25:
            if(!Require(S.Desk==EPlace::Bench && S.Approaching() && FollowDesk && Zoom<.6,
                TEXT("oven double click did not open and frame bakery")))return false;
            ClickNext(EAct::ProductSlot,0);break;
        case 26:Tap(EKeys::Four);++AnnexStep;break;
        case 27:
            if(!Require(S.PlannedJob==0 && S.Approaching() && !S.WorkLeft && S.Pub.Qty[InnB::Flour]==1,
                TEXT("reframing cancelled the pending work or consumed flour")))return false;
            if(!Shot(TEXT("41-schedule")) && Pointer({779,448},true))++AnnexStep;
            break;
        case 28:
            if(!Require(!S.Workshop() && !S.Panel() && S.PlannedJob==-1 && S.Way.IsEmpty() &&
                S.Pub.Qty[InnB::Flour]==1 && S.Pub.Qty[InnB::Dough]==0,TEXT("cancelled work was charged")))return false;
            Tap(EKeys::Five);++AnnexStep;break;
        case 29:
            if(!S.Workshop() && S.Desk==EPlace::Rack)ClickNext(EAct::Guild,int(EDeal::Close));
            break;
        case 30:
            if(S.CrewBusy())break;
            if(!Require(S.Data.DeviceMask==1 && S.Data.Threat==StartThreat && S.YieldOf(9)==2 && !S.DoorOpen,
                TEXT("safe construction or stone mill bonus")))return false;
            if(!Shot(TEXT("41-ready")))ClickNext(EAct::Passage);
            break;
        case 31:
            if(!Require(!S.Backstage && S.Position.Equals(BarLanding,1.) && S.Seller()==0,TEXT("return to counter")))return false;
            UE_LOG(LogGuildTrial,Display,TEXT("Fusion controls OK: zoom, focus, plan, reframe and cancel"));
            ++AnnexStep;break;
        default:return true;
        }
        return false;
    }

    // A fresh disposable run exercises two choices with the same waiting knight.
    void ExerciseBuilder()
    {
        using K=EDeal;using E=EAct;
        if(!S.Trading() || S.OnStairs() || S.Workshop())return;
        if(Phase<10)Phase=10;
        auto Go=[&](E Act,int Param=-2){if(Click(Act,Param))++Phase;};
        switch(Phase)
        {
        case 10:
            if(S.Seller()<0)return;
            StartThreat=S.Data.Threat;
            if(!Shot(TEXT("01-counter")))Go(E::Passage);
            break;
        case 11:
            if(!Shot(TEXT("02-cellar")))Go(E::Fitout,0);
            break;
        case 12:Go(E::Fitout,3);break;
        case 13:
            if(!Require(S.FitBay==3 && S.Pub.Day==1 && !S.CrewBusy(),TEXT("laboratory before unlock")))return;
            for(const auto& H:Hits)if(!Require(H.Act!=E::Commission,TEXT("early laboratory offered")))return;
            Go(E::Fitout,1);break;
        case 14:
            if(!Shot(TEXT("03-brewery")))Go(E::Commission,1);break;
        case 15:
            if(S.Witness<0 || S.Exposure<.23)return;
            if(!Require(S.Witness==0 && S.DoorOpen && S.CrewJob==1,TEXT("bar line of sight")))return;
            if(!Shot(TEXT("04-watched"))){Tap(EKeys::L);++Phase;}
            break;
        case 16:
            if(!Require(!S.DoorOpen && S.Witness<0 && !S.Exposure && S.Data.Threat==StartThreat,TEXT("latched too late")))return;
            if(!Shot(TEXT("05-closed"))){Tap(EKeys::Three);++Phase;}
            break;
        case 17:
            if(S.CrewBusy())return;
            if(!Require(S.Data.DeviceMask==2 && S.Data.Threat==StartThreat && S.YieldOf(1)==3,TEXT("safe mash tun")))return;
            Go(E::Guild,int(K::Rack));break;
        case 18:
            if(!Shot(TEXT("06-triple")))Go(E::ProductSlot,1);break;
        case 19:
            if(!Require(!S.Pub.Qty[InnB::Malt] && S.Pub.Qty[InnB::Ale]==4,TEXT("ale bonus or cost")))return;
            Go(E::Guild,int(K::Close));break;
        case 20:Tap(EKeys::One);++Phase;break;
        case 21:Go(E::Fitout,1);break;
        case 22:Go(E::Fitout,2);break;
        case 23:Go(E::Commission,1);break;
        case 24:
            if(S.Witness<0)return;
            Go(E::Passage);break;
        case 25:
            if(!Require(!S.Backstage && S.Seller()==0 && S.Witness==0 && S.CrewBusy(),TEXT("witness lost during return")))return;
            if(!Shot(TEXT("07-at-bar")))++Phase;
            break;
        case 26:
            if(S.Data.Threat==StartThreat)return;
            if(!Require(!S.DoorOpen && S.Data.Threat==StartThreat+1 && S.Witness<0,TEXT("detection or automatic latch")))return;
            if(!Shot(TEXT("08-detected")))++Phase;
            break;
        case 27:
            if(S.CrewBusy())return;
            if(!Require(S.Data.DeviceMask==6 && S.Data.Threat==StartThreat+1 && S.RecipeTime(3)==.8 && S.RecipeTime(5)==1.1 &&
                S.Seller()==0 && S.Pub.Sales==0,TEXT("forge bonus or threat repeated")))return;
            if(!Shot(TEXT("09-finished")))End(true,TEXT("worker, guest sight, latch, one detection, ale and smithy upgrades"));
            break;
        }
    }

    // Record the uncut walkthrough at 24 Hz, using the ordinary button and
    // world-pick paths. The two hall wings are added through the public UI.
    int InnFrame=-1;
    void Walkthrough()
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(Stop){FPlatformMisc::RequestExit(false);return;}
        using E=EAct;using K=EDeal;
        if(Elapsed>46.){End(false,TEXT("inn capture timeout"));return;}
        if(InnFrame<0)
        {
            if(Elapsed<2. || Elapsed<Next)return;
            if(!S.Live){Click(E::Guild,int(K::StartInn));return;}
            if(Lesson){Click(E::Lesson,-1);return;}
            if(!S.Trading() || S.Seller()!=0 || !SkipLessons)return;
            if(!S.Building){Click(E::Build);return;}
            for(int I=0;I<2;++I)if(!S.Data.HasWing(I)){Click(E::Wing,I);return;}
            if(!S.FullHouse()){Click(E::PreviewSeats);Next=Elapsed+1.1;return;}
            InnFrame=0;StartThreat=S.Data.Threat;
        }
        bool Ok=true;
        switch(InnFrame)
        {
        case 0:Ok=Set.PreviewSize()==26;break;
        case 44:Ok=Click(E::PreviewSeats);break;
        case 57:Ok=Click(E::Build);break;
        case 85:Ok=Click(E::Overview);break;
        case 135:Ok=Overview && Pointer(Screen(StaffDoor,85.));break;
        case 159:Ok=S.OnStairs() && S.Backstage;break;
        case 221:Ok=!S.OnStairs() && S.Backstage && Click(E::Fitout,0);break;
        case 254:Ok=Click(E::Fitout,2);break;
        case 300:Ok=S.FitBay==2 && Click(E::Commission,1);break;
        case 346:Ok=S.Witness==0 && S.DoorOpen && Click(E::Latch);break;
        case 379:Ok=!S.DoorOpen && Click(E::Passage);break;
        case 453:Ok=!S.Backstage && !S.OnStairs() && Click(E::Overview);break;
        case 504:
            End(Overview && S.Seller()==0 && S.Data.Threat==StartThreat && S.Pub.Sales==0,
                TEXT("public seats, door, four rooms, sighting prevented, back to the counter"));
            return;
        default:break;
        }
        if(!Require(Ok,*FString::Printf(TEXT("door tour frame %d"),InnFrame)))return;
        Capture(FString::Printf(TEXT("frame%04d"),InnFrame++));
    }

    // Spend the actual harvest from day two. Day three unlocks distillation,
    // so the same run checks both a restored and a newly installed machine.
    void VerifySupplies()
    {
        using E=EAct;using K=EDeal;
        auto Go=[&](E Act,int Param=-2){if(Click(Act,Param))++Phase;};
        const auto& Q=S.Pub.Qty;
        switch(Phase)
        {
        case 200:
            if(!Require(Q[InnB::Wheat]==1 && Q[InnB::Herb]==1 && !Q[InnB::Flour] && !Q[InnB::Potion],
                TEXT("day three supply stock")))return;
            StartThreat=S.Data.Threat;
            Go(E::Passage);break;
        case 201:Go(E::Fitout,0);break;
        case 202:
            if(Case==TEXT("Resume3Layout") && Shot(TEXT("layout")))return;
            Go(E::Fitout,S.Data.Shops.Find(3));break;
        case 203:Go(E::Commission,0);break;
        case 204:
            if(!Require(S.CrewJob==3 && !S.DoorOpen,TEXT("distillation unlock")))return;
            Tap(EKeys::Four);++Phase;break;
        case 205:Go(E::ProductSlot,9);break;
        case 206:
            if(!Require(!Q[InnB::Wheat] && Q[InnB::Flour]==2,TEXT("mill yield after reload")))return;
            if(!Shot(TEXT("mill-output")))Go(E::Guild,int(K::Close));
            break;
        case 207:
            if(S.CrewBusy())return;
            if(!Require(S.Data.DeviceMask==9 && S.Data.Threat==StartThreat && S.Data.Shops.Find(7)==S.Data.Shops.Find(3),TEXT("distiller installation")))return;
            Tap(EKeys::Seven);++Phase;break;
        case 208:Go(E::ProductSlot,2);break;
        case 209:
            if(!Require(!Q[InnB::Herb] && Q[InnB::Potion]==2,TEXT("distillation yield")))return;
            if(!Shot(TEXT("still-output")))End(true,TEXT("morning recovered after relaunch, mill and distiller output verified"));
            break;
        }
    }
