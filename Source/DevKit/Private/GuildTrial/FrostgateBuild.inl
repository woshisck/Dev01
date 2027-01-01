// The room lens and the overview both write to Data. No separate loadout or
    // inventory is copied when changing the camera. A phase change closes the lens.
    int RoomView=-1,WatchRoom=-1,TrialRoom=-1;
    double TrialHold=0.,FallenAt[3]={};
    // A room drill begins on the previous approach, using the real connected
    // path. Other rooms keep their fixtures and cannot hit this practice party.
    void BeginTrial(int I)
    {
        TrialRoom=I;
        RoomIndex=Road.Find(I);
        check(RoomIndex>=1);
        Along=(RoomIndex-1)*Side;
        MoveParty();
    }
    bool TrialFinished(double Dt)
    {
        if(TrialRoom<0 || TrialHold<=0.)return false;
        TrialHold=FMath::Max(0.,TrialHold-Dt);
        if(TrialHold<=0.)EndRaid();
        return true;
    }
    bool CheckTrialDoor()
    {
        if(TrialRoom<0)return false;
        if(!CountAlive(true) || Along>=(Road.Find(TrialRoom)+.5)*Side-1.e-5)
        {
            // Resolve fleeing members locally instead of following them through
            // the entire castle. Keep the killing lunge and knockdown visible.
            for(const auto& H:Heroes)if(H.Flee && !H.Gone)++Result.Escaped;
            TrialHold=.58;
        }
        return true;
    }
    // A sandbox raid uses the same route, visitors, hit clocks and inventory as
    // the overview. The lens joins them only as they approach the selected bay.
    void TrackBattle()
    {
        if(WatchRoom<0)return;
        const int K=Road.Find(WatchRoom);
        if(!Testing || !Combat() || K<=0 || Along>(K+.5)*Side)
        {
            if(RoomView==WatchRoom)RoomView=-1;
            WatchRoom=-1;return;
        }
        if(RoomView<0 && !Modal() && (Clash<0 || Clash==WatchRoom) && CountAlive(true)>0 && Along>=(K-1)*Side)
        {RoomView=WatchRoom;Focus=Profile=-1;}
    }
    bool CanDress(int I)const
    {
        return (Planning() || Beat==EBeat::Sandbox) && I>=0 && I<Count &&
            Data.Rooms[I].Shell==ERoom::Floor && !Modal() && !Panel();
    }
    bool CanView(int I)const
    {
        if(!Vault::Enabled())return CanDress(I);
        return I>=0 && I<Count && (Planning() || Beat==EBeat::Sandbox) && !Modal() && !Panel();
    }
    void InspectCell(int I)
    {
        if(I>=0 && !CanView(I))return;
        WatchRoom=-1;RoomView=I;Focus=Profile=-1;NoticeTime=0;
        if(I>=0)Bag=EBag::Castle;
    }
    int Neighbour(int Direction)const
    {
        for(int J=1;J<Count;++J)
        {
            const int I=(RoomView+Count+J*Direction)%Count;
            if(CanView(I))return I;
        }
        return -1;
    }
    void Recover(EItem Slot=EItem::None)
    {
        if(Focus<0 || Focus>=Count)return;
        const bool Tutorial=Beat==EBeat::Recover && Focus==OldTrap;
        if(!Planning() && Beat!=EBeat::Sandbox && !Tutorial)return;
        auto& Room=Data.Rooms[Focus];
        if(Slot==EItem::None && !Room.Mixed())
            Slot=Room.Fire()?EItem::Fire:Room.Slime()?EItem::Slime:EItem::Coffer;
        if(Tutorial && (Slot!=EItem::Fire || Data.Gold<ReclaimCost))return;
        if(Slot==EItem::Coffer && !Planning())return;
        if(!Room.Remove(Slot))return;
        if(Tutorial)Data.Gold-=ReclaimCost;
        ++Data.Qty(Slot);
        if(Slot==EItem::Slime){Monster[Focus]=0;Bounce[Focus]=0.;}
        if(Slot==EItem::Fire)Jets[Focus]=0.;
        FloorFlash=Focus;Glow=.55;Focus=-1;Bag=EBag::Castle;Bell=0;
        if(Tutorial)SetBeat(EBeat::PutSlime);
    }
    bool CanPlace(EItem Item,int I)const
    {
        if(I<0 || I>=Count || !Data.Rooms[I].Accepts(Item) || !Have(Item))return false;
        if(Planning())return Item!=EItem::Coffer || TreasureCell()<0;
        if(Beat==EBeat::Sandbox)return Item==EItem::Fire || Item==EItem::Slime;
        if(Beat==EBeat::PutSlime)return Item==EItem::Slime && I==OldTrap;
        return Item==EItem::Fire && ((Beat==EBeat::LayTrap && I==OldTrap) || (Beat==EBeat::PutFire && I==NewTrap));
    }
    void Place(EItem Item,int I)
    {
        if(Formal()){DropDay(Item,I);return;}
        if(!CanPlace(Item,I))
        {
            if(I>=0 && I<Count && Data.Rooms[I].Shell==ERoom::Floor && !Data.Rooms[I].Accepts(Item))
                Note(Item==EItem::Coffer?TEXT("宝箱需要一间空房。"):
                    Item==EItem::Fire?TEXT("这间房已经有陷阱。"):TEXT("这间房已经有驻守怪物。"));
            else Note(TEXT("请把道具拖到亮起的房间。"));
            return;
        }
        --Data.Qty(Item);
        auto& Room=Data.Rooms[I];
        if(Item==EItem::Fire)Room.Trap=Item;
        else if(Item==EItem::Slime){Room.Guardian=Item;Monster[I]=40;}
        else Room.Shell=ERoom::Treasure;
        FloorFlash=I;Glow=.68;Focus=-1;Bell=0;
        if(Beat==EBeat::LayTrap){Bag=EBag::Shut;SetBeat(EBeat::Warning);}
        else if(Beat==EBeat::PutSlime)SetBeat(EBeat::PutFire);
        else if(Beat==EBeat::PutFire)SetBeat(EBeat::CloseBuild);
    }
    void OpenPractice()
    {
        // Only the opt-in practice launcher enters here. No story or morning file is written.
        if(Fusion() || Live || Beat!=EBeat::Book)return;
        Endless=true;Second=true;HasPantry=HasChest=true;
        Data.Rooms[OldTrap]=ERoom::Floor;
        SetBeat(EBeat::Castle);ToggleBox();
        if(Vault::Enabled())
        {
            // Two connected branches in the demonstration only. A new game
            // still starts with the designer's original seven ruined sites.
            Data.Rooms[2]=Data.Rooms[9]=ERoom::Floor;
            Road=Data.Route();
        }
        Place(EItem::Fire,4);Place(EItem::Slime,4);
        Place(EItem::Slime,OldTrap);Place(EItem::Fire,NewTrap);
        Glow=0;FloorFlash=-1;Bell=-1;
        int32 RoomNumber=0;
        if(Vault::Enabled() && FParse::Value(FCommandLine::Get(),TEXT("VesperRoom="),RoomNumber)
            && RoomNumber>=1 && RoomNumber<=Count)InspectCell(RoomNumber-1);
        else if(!Vault::Enabled() || FParse::Param(FCommandLine::Get(),TEXT("FrostgateRoom")))InspectCell(4);
    }
