// Driven by the practice launcher and real Slate hit rectangles. A second,
    // isolated run checks planning boundaries without advancing a player's bar.
    bool RoomRules()
    {
        FRun T;T.Live=true;T.SetBeat(EBeat::Castle);
        T.Data.Qty(EItem::Fire)=2;T.Data.Qty(EItem::Slime)=2;T.Data.Qty(EItem::Coffer)=1;
        const FState Clean=T.Data;
        for(int I:{-1,Gate,Dais,1,Count})for(auto It:{EItem::Fire,EItem::Slime,EItem::Coffer})
            if(T.CanPlace(It,I))return false;
        for(auto It:{EItem::Fire,EItem::Slime})
        {
            const auto Other=It==EItem::Fire?EItem::Slime:EItem::Fire;
            T.Place(It,4);const auto Single=T.Data;
            T.Place(It,4);T.Place(EItem::Coffer,4);
            if(!(T.Data==Single) || T.CanPlace(It,4) || !T.CanPlace(Other,4))return false;
            if(It==EItem::Slime)T.Monster[4]=21;
            T.Place(Other,4);
            const auto Mixed=T.Data;
            if(!Mixed.Rooms[4].Mixed() || Mixed.Route()!=Clean.Route() || T.CanPlace(It,4) || T.CanPlace(Other,4))return false;
            T.Focus=4;T.Recover();if(!(T.Data==Mixed))return false;
            T.Focus=4;T.Recover(Other);
            if(!(T.Data==Single) || T.Monster[4]!=(It==EItem::Slime?21:0))return false;
            T.Focus=4;T.Recover(It);
            if(!(T.Data==Clean))return false;
        }
        T.Place(EItem::Coffer,4);
        if(T.CanPlace(EItem::Fire,4) || T.CanPlace(EItem::Slime,4))return false;
        T.Focus=4;T.Recover(EItem::Coffer);if(!(T.Data==Clean))return false;
        for(int Code=0;Code<=int(ERoom::Mixed);++Code)if(int(FChamber(ERoom(Code)).Preset())!=Code)return false;
        // Resistant raider: consume the potion only on the right tile, then
        // keep the defender and the independent dizzy effect for melee.
        T.Place(EItem::Slime,4);T.Place(EItem::Fire,4);T.SetBeat(EBeat::March);
        auto& HeroA=T.Heroes[A];HeroA.Present=true;HeroA.HP=20;HeroA.Potion=true;HeroA.At=Cell(4);
        T.RaidGuest[A].Memory=4;T.RaidGuest[A].Role=0;T.RaidGuest[A].Effect=InnB::Dizzy;
        T.CrossDoors();T.CrossDoors();
        if(HeroA.HP!=20 || HeroA.Shield || HeroA.Potion || HeroA.Blind<=0 || T.Monster[4]!=40 ||
            T.Pub.Guild.KnownFire[0]!=4)return false;
        auto& HeroB=T.Heroes[B];HeroB.Present=true;HeroB.At=Cell(4);HeroB.HP=35;T.RaidGuest[B].Role=1;
        T.CrossDoors();HeroB.At=Cell(Gate);T.CrossDoors();HeroB.At=Cell(4);T.CrossDoors();
        if(HeroB.HP!=25 || T.Pub.Guild.KnownFire[1]!=4)return false;
        T.Focus=4;const FState Locked=T.Data;T.Recover(EItem::Slime);
        if(!(T.Data==Locked) || T.CanPlace(EItem::Slime,NewTrap))return false;
        return true;
    }
    // Development capture only. Record each frame with Slate at a fixed timestep.
    // There is no branch in the combat simulation and no mutation of the loadout.
    int TourFrame=-120;
    void FrostTour()
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(Stop){FPlatformMisc::RequestExit(false);return;}
        using E=EAct;using It=EItem;
        if(++TourFrame<0)return;
        const auto& Room=S.Data.Rooms[4];
        bool Handled=true;
        switch(TourFrame)
        {
        case 0:
            if(!Require(S.Testing && S.RoomView==4 && Room.Mixed(),TEXT("open practice first")))return;
            Trial=S.Data;break;
        case 36:Handled=Click(E::Recover,int(It::Fire));break;
        case 73:Handled=Room.Slime() && !Room.Fire() && Click(E::Recover,int(It::Slime));break;
        case 104:Handled=Room.Empty() && Click(E::FitSlot,int(It::Fire));break;
        case 139:Handled=Room.Fire() && !Room.Slime() && Click(E::FitSlot,int(It::Slime));break;
        case 178:Handled=Room.Mixed() && S.Data==Trial && Click(E::Test);break;
        case 315:Handled=S.Beat==EBeat::TestEnd && S.Data==Trial && Click(E::Done);break;
        case 346:Handled=Pointer(Screen(Cell(4)));break;
        case 383:Handled=S.Focus==4 && Pointer(Screen(Cell(4)),true);break;
        case 402:Handled=S.RoomView<0 && Click(E::Test);break;
        case 535:
            End(SawFire && Inspected && S.Result.Kills==2 && S.Result.Escaped==1 && S.Data==Trial &&
                S.Beat==EBeat::TestEnd,TEXT("room and board capture, identical test loadout"));
            return;
        default:break;
        }
        if(!Require(Handled,TEXT("room tour control or timing")))return;
        if(S.Jets[4]>0.)
        {
            if(S.RoomView==4)SawFire=true;
            else Inspected=true;
        }
        Capture(FString::Printf(TEXT("frame%04d"),TourFrame));
    }
    void FrostTest()
    {
        using E=EAct;using It=EItem;
        auto Move=[&](bool Ok){if(Ok){++Phase;Next=Elapsed+.46;}};
        const auto& R=S.Data.Rooms[4];
        switch(Phase)
        {
        case 0:
            if(Elapsed<6.)return;
            if(!Require(S.Testing && S.Beat==EBeat::Sandbox && S.RoomView==4 && R.Mixed(),TEXT("launch and loadout")))return;
            if(!Require(RoomRules(),TEXT("order, inventory, potion, re-entry, special rooms")))return;
            if(FParse::Param(FCommandLine::Get(),TEXT("FrostgateHorned")) &&
                !Require(!Set.Viewed(S.RoomView).Guard && Set.Viewed(S.RoomView).Body->GetNumChildrenComponents()>0 &&
                    (Set.OldGallery || (!Set.Tile[4].Guard && Set.Tile[4].Body->GetNumChildrenComponents()>0)),
                    TEXT("horned guardian must match in the chamber and on the board")))return;
            Trial=S.Data;Formal=S.BeforeBox;
            if(!Require(Set.Viewed(S.RoomView).Moss->IsVisible() && Set.Viewed(S.RoomView).Embers->IsVisible() && !Set.Viewed(S.RoomView).Plumes->IsVisible(),TEXT("detail slots")))return;
            Move(Shot(TEXT("01-mixed")));break;
        case 1:Move(Click(E::InspectCell,5));break;
        case 2:
            if(!Require(S.RoomView==5 && Set.Viewed(S.RoomView).Moss->IsVisible() && !Set.Viewed(S.RoomView).Embers->IsVisible(),TEXT("guard set")))return;
            if(!Shot(TEXT("02-guardian")))Move(Click(E::InspectCell,6));break;
        case 3:
            if(!Require(S.RoomView==6 && !Set.Viewed(S.RoomView).Moss->IsVisible() && Set.Viewed(S.RoomView).Embers->IsVisible(),TEXT("trap set")))return;
            if(!Shot(TEXT("03-fire")))Move(Click(E::InspectCell,4));break;
        case 4:Move(Click(E::Recover,int(It::Fire)));break;
        case 5:
            if(!Require(R.Slime() && !R.Fire() && S.Monster[4]==40 && S.Data.Qty(It::Fire)==4,TEXT("refund fire only")))return;
            Move(Click(E::Recover,int(It::Slime)));break;
        case 6:
            if(!Require(R.Empty() && S.Data.Qty(It::Slime)==4,TEXT("empty base")))return;
            if(!Shot(TEXT("04-empty")))Move(Click(E::FitSlot,int(It::Fire)));break;
        case 7:Move(Click(E::FitSlot,int(It::Slime)));break;
        case 8:
            if(!Require(S.Data==Trial && R.Mixed(),TEXT("refit both")))return;
            Move(Click(E::InspectCell,-1));break;
        case 9:
            if(!Require(S.RoomView==-1 && Set.Tile[4].Embers->IsVisible() && Set.Tile[4].Moss->IsVisible(),TEXT("grid shares state")))return;
            if(!Shot(TEXT("05-board")))Move(Pointer(Screen(Cell(4))));break;
        case 10:
            if(!Require(S.Focus==4,TEXT("room focus")))return;
            if(!Shot(TEXT("06-slots")))Move(Click(E::Recover,int(It::Slime)));break;
        case 11:
            if(!Require(R.Fire() && !R.Slime(),TEXT("keep trap")))return;
            Move(DragOver(It::Slime,Screen(Cell(4))));break;
        case 12:
            if(!Require(R.Mixed() && S.Data==Trial,TEXT("guard over fire")))return;
            Move(Pointer(Screen(Cell(4))));break;
        case 13:Move(Click(E::Recover,int(It::Fire)));break;
        case 14:Move(DragOver(It::Fire,Screen(Cell(4))));break;
        case 15:
            if(!Require(R.Mixed() && S.Data==Trial,TEXT("fire over guard")))return;
            Move(DragOver(It::Fire,Screen(Cell(4))));break;
        case 16:
            if(!Require(S.Data==Trial,TEXT("duplicate charged")))return;
            Move(Pointer(Screen(Cell(4))));break;
        case 17:Move(Click(E::InspectCell,4));break;
        case 18:Move(Click(E::Test));break;
        case 19:
            if(S.Jets[4]>.26 && S.Jets[4]<.88 && !SawFire)
            {
                if(!Require(S.RoomView==4 && S.Heroes[A].HP==10 && S.Monster[4]==40 && Set.Viewed(S.RoomView).Plumes->IsVisible() &&
                    !Set.Figures[A].Person->IsHidden() && (Set.OldGallery ? (Set.Grate && Set.Grate->GetRelativeLocation().Z>180.):
                    (Set.Chambers[4].Passage->IsVisible() && !Set.Chambers[4].Wicket->IsVisible())),TEXT("room opening burst")))return;
                SawFire=Shot(TEXT("07-burst"));
            }
            if(S.Clash==4 && S.DefenderClock>.28 && !Photos.Contains(TEXT("08-clash")))Shot(TEXT("08-clash"));
            if(S.Bounce[4]>.12 && S.Bounce[4]<.32 && !Photos.Contains(TEXT("08-strike")))Shot(TEXT("08-strike"));
            if(S.Beat!=EBeat::TestEnd)return;
            if(!Require(SawFire && Photos.Contains(TEXT("08-clash")) && S.Result.Kills==2 && S.Result.Escaped==1 && S.Data==Trial,TEXT("raid and restore")))return;
            if(!Shot(TEXT("09-result")))Move(Click(E::Done));break;
        case 20:
            if(!Require(S.Beat==EBeat::Sandbox && S.Data==Trial && S.Monster[4]==40 && S.Jets[4]==0,TEXT("test reset")))return;
            Move(Click(E::Test));break;
        case 21:
            if(!Require(S.RoomView<0,TEXT("grid camera retained")))return;
            if(S.Jets[4]>.26 && S.Jets[4]<.88 && !Photos.Contains(TEXT("07-board-fire")))
            {
                if(!Require(S.Heroes[A].HP==10 && S.Monster[4]==40 && Set.Tile[4].Plumes->IsVisible(),TEXT("board opening burst")))return;
                Shot(TEXT("07-board-fire"));
            }
            if(S.Clash==4 && S.DefenderClock>.28 && !Photos.Contains(TEXT("08-board-clash")))Shot(TEXT("08-board-clash"));
            if(S.Beat!=EBeat::TestEnd)return;
            if(!Require(Photos.Contains(TEXT("08-board-clash")) && Photos.Contains(TEXT("07-board-fire")) &&
                S.Result.Kills==2 && S.Result.Escaped==1 && S.Data==Trial,TEXT("board matches room")))return;
            Move(Click(E::Done));break;
        case 22:Move(Click(E::Sandbox));break;
        case 23:
            if(!Require(!S.Testing && S.Data==Formal,TEXT("sandbox isolation")))return;
            Move(Click(E::Restart));break;
        case 24:Move(Click(E::Confirm));break;
        case 25:
            if(!Require(S.Testing && S.RoomView==4 && S.Beat==EBeat::Sandbox && S.Data==Trial,TEXT("practice reset")))return;
            Move(Click(E::Test));break;
        case 26:Move(Click(E::Pause));break;
        case 27:
            if(!Require(S.Speed==0 && S.Combat() && S.RoomView==4 && S.Data==Trial,TEXT("pause on entry")))return;
            Move(Click(E::InspectCell,-1));break;
        case 28:Move(Click(E::Normal));break;
        case 29:
            if(!Require(S.RoomView<0 && S.WatchRoom<0 && S.Speed==1,TEXT("exit room in combat")))return;
            if(S.Beat!=EBeat::TestEnd)return;
            if(!Require(S.Data==Trial && S.Result.Kills==2 && S.Result.Escaped==1 && S.TrialRoom==4,TEXT("mid-fight exit")))return;
            Move(Click(E::Done,4));break;
        case 30:Move(S.RoomView==4 && Click(E::InspectCell,5));break;
        case 31:Move(S.RoomView==5 && Click(E::Test));break;
        case 32:
            if(!Require(S.TrialRoom==5 && S.Jets[4]==0 && S.Monster[4]==40,TEXT("earlier defences skipped")))return;
            if(S.Clash==5 && !Photos.Contains(TEXT("14-guardian")))
            {
                if(!Require(S.Heroes[A].HP==20 && S.Heroes[B].HP==10 && S.Heroes[C].HP==10 && S.RoomView==5,TEXT("undamaged party")))return;
                Shot(TEXT("14-guardian"));return;
            }
            if(S.Beat!=EBeat::TestEnd)return;
            if(!Require(S.Data==Trial && S.Road==Trial.Route() && Photos.Contains(TEXT("14-guardian")),TEXT("guardian-only result")))return;
            if(!Shot(TEXT("17-guardian-result")))Move(Click(E::Done,5));break;
        case 33:Move(S.RoomView==5 && Click(E::InspectCell,6));break;
        case 34:Move(S.RoomView==6 && Click(E::Test));break;
        case 35:
            if(!Require(S.TrialRoom==6 && S.Jets[4]==0 && S.Monster[5]==40 && S.Clash<0,TEXT("no outside melee")))return;
            if(S.Jets[6]>.27 && S.Jets[6]<.78 && !Photos.Contains(TEXT("15-fire")))Shot(TEXT("15-fire"));
            if(S.Beat!=EBeat::TestEnd)return;
            if(!Require(S.Data==Trial && S.Result.Kills==1 && S.Result.Escaped==1 && Photos.Contains(TEXT("15-fire")),TEXT("one breakthrough")))return;
            if(!Shot(TEXT("16-through")))Move(Click(E::Done,6));break;
        case 36:Move(S.RoomView==6 && Click(E::Recover,int(It::Fire)));break;
        case 37:Move(S.Data.Rooms[6].Empty() && Click(E::Test));break;
        case 38:
            if(S.Beat!=EBeat::TestEnd)return;
            if(!Require(S.Result.Kills==0 && S.Result.Escaped==0 && S.Data.Rooms[6].Empty(),TEXT("empty drill")))return;
            if(!Shot(TEXT("18-empty-result")))Move(Click(E::Done,6));break;
        case 39:Move(S.RoomView==6 && Click(E::FitSlot,int(It::Fire)));break;
        case 40:
            End(S.Data==Trial && S.Road==Trial.Route() && S.Monster[4]==40 && S.Monster[5]==40,
                TEXT("B, both orders, refunds, isolated empty/fire/guardian/mixed, full raid, pause, rollback, practice reset"));break;
        default:End(false,TEXT("unknown room phase"));break;
        }
    }
