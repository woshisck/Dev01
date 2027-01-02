// Use two launches with an isolated copy of the ordinary third-morning
    // Counter fixture. No save fabrication, silent grants or skipped raid.
    float WatchAtEntry=-1.f;
    void FrostNight()
    {
        using E=EAct;using K=EDeal;using It=EItem;
        const bool Resuming=Case==TEXT("FrostgateResume");
        auto Move=[&](bool Ok){if(Ok){++Phase;Next=Elapsed+.43;}};
        if(Phase==0)
        {
            if(!Require(Fusion() && bAwaitPlayer && S.SavedDay==(Resuming?4:3),TEXT("starting morning")))return;
            if(Click(E::Guild,int(K::Continue)))Phase=Resuming?120:90;
            return;
        }
        if(Phase>=90 && Phase<100){FusionTest();return;}
        const auto& Room=S.Data.Rooms[OldTrap];
        switch(Phase)
        {
        case 100:
            if(!S.Planning() || S.Age<.5)return;
            if(!Require(Room==ERoom::Slime && S.Data.Rooms[NewTrap]==ERoom::Fire,TEXT("read old single codes")))return;
            // Enter an actual occupied mainline room before stacking fire.
            // Leave its inventory untouched; the original raid follows.
            Formal=S.Data;
            if(Pointer(Screen(Cell(OldTrap),10))){Phase=150;Next=Elapsed+.43;}
            break;
        case 150:
            Move(Click(E::InspectCell,OldTrap));break;
        case 151:
            if(!Require(S.RoomView==OldTrap && !Set.Watch.Active && Set.Joined && !S.Testing &&
                Set.Tile[OldTrap].Guard && Set.Tile[OldTrap].Guard->IsVisible() &&
                Set.Watch.Bone[2].Body->IsVisible() && Set.Watch.Puddle.Guard->IsVisible(),
                TEXT("mainline emerald, orderly and companion")))return;
            WatchAtEntry=Set.Watch.Bone[2].Row;
            Capture(TEXT("09-occupied"));++Phase;Next=Elapsed+.86;break;
        case 152:
            if(!Require(Set.Watch.Bone[2].Row!=WatchAtEntry && S.Data==Formal,
                TEXT("mainline poses advanced without a gameplay transaction")))return;
            if(!Shot(TEXT("09-sweep")))Move(Click(E::InspectCell,-1));break;
        case 153:
            if(!Require(S.RoomView<0 && S.Data==Formal,TEXT("return from night watch")))return;
            if(Pointer(Screen(Cell(NewTrap),10))){Phase=101;Next=Elapsed+.43;}
            break;
        case 101:Move(Click(E::Recover,int(It::Fire)));break;
        case 102:
            if(!Require(S.Have(It::Fire) && S.Data.Rooms[NewTrap].Empty(),TEXT("planner inventory")))return;
            Move(DragOver(It::Fire,Screen(Cell(OldTrap))));break;
        case 103:
            if(!Require(Room.Mixed() && S.Monster[OldTrap]==40 && S.Data.Route()==Formal.Route(),TEXT("planner stack or path")))return;
            Trial=S.Data;Move(Pointer(Screen(Cell(OldTrap),10)));break;
        case 104:if(!Shot(TEXT("10-planner")))Move(Click(E::InspectCell,OldTrap));break;
        case 105:
            if(!Require(S.RoomView==OldTrap,TEXT("planner view")))return;
            if(!Require(!Set.Watch.Bone[2].Body->IsVisible() && !Set.Watch.Puddle.Guard->IsVisible(),
                TEXT("orderly must clear the fire lane")))return;
            if(!Shot(TEXT("11-castle")))Move(Click(E::Recover,int(It::Slime)));break;
        case 106:
            if(!Require(S.Have(It::Slime) && Room.Fire() && !Room.Slime(),TEXT("planner refund only slime")))return;
            Move(Click(E::FitSlot,int(It::Slime)));break;
        case 107:
            if(!Require(S.Data==Trial,TEXT("planner refit altered inventory")))return;
            Move(Click(E::InspectCell,-1));break;
        case 108:Move(Click(E::Guild,int(K::Raid)));break;
        case 109:
            if(S.Combat() && S.Jets[OldTrap]>.1 && !SawFire)SawFire=Shot(TEXT("12-night"));
            if(S.Beat!=EBeat::Results){if(S.CanCast())Click(E::Ash);return;}
            if(!Require(Room.Mixed() && S.Result.Won && S.Pub.Day==3 && SawFire,TEXT("guard and fire night")))return;
            if(!Shot(TEXT("13-rewards")))Move(Click(E::Guild,int(K::Claim)));break;
        case 110:
            if(!S.Trading() || S.Pub.Day!=4 || S.Age<.33)return;
            if(!Require(!S.SaveFailed && S.SavedDay==4 && Room.Mixed() && S.Data.Rooms[NewTrap].Empty(),TEXT("fourth morning write")))return;
            End(true,TEXT("loaded old rooms, mixed defence, night and day four persisted"));break;
        case 120:
            if(!S.Trading() || S.Age<.4)return;
            if(!Require(S.Pub.Day==4 && Room.Mixed() && S.Data.Rooms[NewTrap].Empty() &&
                !S.Have(It::Slime) && !S.Have(It::Fire) && !S.SaveFailed,TEXT("mixed room restored from disk")))return;
            End(true,TEXT("fourth morning restored in a fresh process, no duplicate goods"));break;
        default:End(false,TEXT("unknown night phase"));break;
        }
    }
