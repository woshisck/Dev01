    // The cellar and the dining room have disjoint navigation maps. Guests
    // never change floors. A trip through the door only relocates the host.
    bool Backstage=false,Fitting=false,DoorOpen=false;
    int FitBay=0,CrewJob=-1,Witness=-1;
    double Built=0,Exposure=0,ReportTime=0;
    FString StaffReport;
    // A walk starts on its own navigation graph, crosses the single threshold,
    // descends ten treads and hands off to the destination graph. Customer
    // paths are computed only by DiningService on the upstairs graph.
    TArray<FVector> PassageRoute;
    FVector Foot=FVector::ZeroVector;
    double PassageLength=0.,RemainingWalk=0.;
    bool OnStairs()const{return PassageRoute.Num()>0;}
    V2 RoomOrigin()const{return Backstage?CellarOffset:V2::ZeroVector;}
    double FloorHeight()const{return Backstage?CellarZ:0.;}
    double Progress()const{return OnStairs()?FMath::Clamp(1.-RemainingWalk/FMath::Max(1.,PassageLength),0.,1.):1.;}
    bool AtDoor()const{return OnStairs() && FMath::Abs(Foot.Y-618.)<104.;}
    FVector StandingPoint()const
    {
        if(Chapter())return FVector(Position,0.);
        return OnStairs()?Foot:FVector(Position+RoomOrigin(),FloorHeight());
    }
    void WalkPassage(double Dt)
    {
        double Budget=Dt*465.;
        while(PassageRoute.Num() && Budget>0.)
        {
            const auto Distance=PassageRoute[0]-Foot;
            if(Distance.SizeSquared2D()>1.)Facing=Angle(V2(Distance));
            const double Length=Distance.Size();
            RemainingWalk=FMath::Max(0.,RemainingWalk-FMath::Min(Budget,Length));
            if(Length<=Budget){Foot=PassageRoute[0];PassageRoute.RemoveAt(0);Budget-=Length;}
            else{Foot+=Distance*(Budget/Length);break;}
        }
    }
    bool CrewBusy()const{return CrewJob>=0;}
    bool MayPass()const
    {
        if(!Fusion() || !Inn() || OnStairs() || Building || Modal() || WorkLeft>0. || QueueOrder>=0)return false;
        return Trading() || StationOpen() || (!Live && NeededStation()>=0);
    }
    void ResetCellar()
    {
        PassageRoute.Reset();RemainingWalk=PassageLength=0.;
        Backstage=Fitting=FitDetail=DoorOpen=false;FitBay=0;CrewJob=Witness=SelectedKit=-1;
        Built=Exposure=ReportTime=0;StaffReport.Reset();
    }
    void ChangeFloor(bool Into)
    {
        if(Backstage==Into || !MayPass())return;
        if(Chapter())
        {
            Backstage=Into;Focus=Profile=-1;
            UE_LOG(LogGuildTrial,Display,TEXT("Kitchen camera | %s host=%.0f,%.0f"),Into?TEXT("kitchen"):TEXT("hall"),Position.X,Position.Y);
            return;
        }
        const V2 Exit=Into?BarLanding:Landing;
        const auto Approach=FWalk(Data,Endless,Backstage).Find(Position,Exit);
        if(Approach.IsEmpty() || (Approach.Last()-Exit).Size()>2.)
        {Note(TEXT("门边的通道被挡住了。"));return;}
        CloseDesk();Equip(-1);
        Bag=Chapter() && HasPantry?EBag::Inn:EBag::Shut;
        RibbonStart=0;
        Foot=StandingPoint();
        for(auto At:Approach)PassageRoute.Add(FVector(At+RoomOrigin(),FloorHeight()));
        const FVector Steps[]={{225,574,0},{225,619,-7},{225,686,-29},{225,990,CellarZ}};
        for(int I=0;I<4;++I)PassageRoute.Add(Steps[Into?I:3-I]);
        Backstage=Into;Position=Into?Landing:BarLanding;
        PassageRoute.Add(FVector(Position+RoomOrigin(),FloorHeight()));
        PassageLength=0.;FVector Prev=Foot;
        for(const auto& At:PassageRoute){PassageLength+=FVector::Distance(At,Prev);Prev=At;}
        RemainingWalk=PassageLength;
        Bell=0;
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion staff passage %s; customers remain upstairs"),
            Into?TEXT("cellar"):TEXT("dining"));
    }
    bool FitDetail=false;
    int SelectedKit=-1;
    // While fitting, no order may start. Keep the single editable state on
    // the run so the new room is visible immediately to pathing and recipes.
    bool CanArrange()const
    {
        return Trading() && Backstage && Fitting && !Workshop() && !CrewBusy() && !Modal() && !Building;
    }
    void Equip(int I)
    {
        if(I<0){Fitting=FitDetail=false;SelectedKit=-1;return;}
        if(!Trading() || !Backstage || Workshop() || CrewBusy() || Building || Modal() || !Atelier::Site(I))return;
        CloseDesk();
        Way.Reset();Bag=EBag::Shut;
        if(!Fitting){SelectedKit=-1;FitDetail=false;}
        Fitting=true;FitBay=I;
    }
    // Hover and release share the same reasons. The owner never moves while
    // furnishing, so only a change to their own bay can cut off the aisle.
    bool CanLeaveRoom(const FWorkrooms& Next)const
    {
        FState Trial=Data;
        Trial.Shops=Next;
        const FWalk Walkable(Trial,true,true);
        return Walkable.Valid(Position) && !Walkable.Find(Position,Landing).IsEmpty();
    }
    const TCHAR* KitIssue(int Id,int Bay)const
    {
        if(!CanArrange() || !Atelier::Site(Bay) || !Atelier::Piece(Id))return TEXT("请先选好物品和房间。");
        if(!Data.StoredKit(Id))return TEXT("这件物品已经放好，或还未建造。");
        if(!Data.Shops.Sites[Bay].Open)return TEXT("房间已封存，请先重建。");
        auto Next=Data.Shops;
        if(!Next.Put(Bay,Id))
        {
            const int Pair=Next.SiteOf(Atelier::Kind(Id));
            return Pair>=0 && Pair!=Bay?TEXT("配套物品还在原房间，请先一起收回。"):TEXT("房内已有其他工种，请先收回。");
        }
        if(Atelier::At(Position)==Bay && !CanLeaveRoom(Next))return TEXT("会挡住店主，请先移到红毯上。");
        return nullptr;
    }
    bool PreviewKit(int Id,int Bay)const{return !KitIssue(Id,Bay);}
    int WorkTrade()const{return Atelier::Site(FitBay)?Data.Shops.Sites[FitBay].Trade():-1;}
    bool ApplyArrangement(const FWorkrooms& Next)
    {
        if(!CanArrange() || !Next.Sound(Data.DeviceMask))return false;
        if(!CanLeaveRoom(Next))
        {
            Note(TEXT("先把店主移到红毯上，再调整这个位置。"));return false;
        }
        Data.Shops=Next;Bell=1;SelectedKit=-1;return true;
    }
    bool CanRemove(int Id)const
    {
        if(!CanArrange() || !Atelier::Piece(Id) || Data.Shops.Find(Id)<0)return false;
        // Keep the baking queue intact. Crop beds, their growth clocks and
        // the familiar move with the worktop; they never generate new stock.
        return Id!=0 || (!Pub.Baking && !Pub.Ripe);
    }
    void TakeKit(int Id)
    {
        if(!CanArrange() || !Atelier::Piece(Id) || Data.Shops.Find(Id)!=FitBay)return;
        if(!CanRemove(Id)){Note(TEXT("烤炉里还有面包，取出后再收回烘焙台。"));return;}
        auto Next=Data.Shops;
        if(!Next.Take(FitBay,Id) || !ApplyArrangement(Next))return;
        SelectedKit=Id;
        Note(FString::Printf(TEXT("%s已收回，可从左侧拖到房间。"),Atelier::Label(Id)));
        UE_LOG(LogGuildTrial,Display,TEXT("Workshop returned id=%d bay=%d"),Id,FitBay);
    }
    void PutKit(int Bay,int Id)
    {
        if(!CanArrange() || !Atelier::Site(Bay) || !Atelier::Piece(Id))return;
        if(const TCHAR* Issue=KitIssue(Id,Bay)){Note(Issue);return;}
        auto Next=Data.Shops;
        if(!Next.Put(Bay,Id) || !ApplyArrangement(Next))return;
        FitBay=Bay;
        const bool Ready=Next.Sites[Bay].Bench>=0;
        Note(FString(Atelier::Label(Id))+(Ready?TEXT("已放好。"):TEXT("已放好。配上工位即可开工。")));
        UE_LOG(LogGuildTrial,Display,TEXT("Workshop placed id=%d bay=%d"),Id,FitBay);
    }
    void ChangeShell(bool Open)
    {
        if(!CanArrange() || !Atelier::Site(FitBay))return;
        auto Next=Data.Shops;
        auto& Site=Next.Sites[FitBay];
        if(Site.Open==Open || !Site.Empty())return;
        Site.Open=Open;
        if(!ApplyArrangement(Next))return;
        Note(Open?TEXT("房间已建好，可以放置工位和设备。"):TEXT("已封存空房，材料留在原位。"));
    }
    bool MayCommission()const
    {
        const int Trade=WorkTrade();
        if(!CanArrange() || Trade<0 || !Data.Shops.CanFit(FitBay,Trade+4) ||
            Data.OwnsKit(Trade+4) || (Trade==3 && Pub.Day<3))return false;
        return true;
    }
    const TCHAR* Watcher()const
    {
        return Witness>=0 && Witness<Pub.Num?Pub.Profile(Pub.Orders[Witness].Role).Name:TEXT("客人");
    }
    int Watching()const
    {
        // The serving hatch is visible from the queue and from both bar seats.
        // The high ends of the bar and the wing screens block the dining tables.
        for(int J=0;J<Pub.Num;++J)
        {
            const auto Step=Pub.Orders[J].State;
            if(Step==InnB::EVisit::Counter)return J;
            if(Step==InnB::EVisit::Eating && Visits.IsValidIndex(J) && Visits[J].Slot>=Dining::BarStart)return J;
        }
        return -1;
    }
    void Latch(bool Open)
    {
        if(!Trading() || Building || Modal())return;
        DoorOpen=Open;Witness=-1;Exposure=0;Bell=0;
    }
    void HireBuilder(bool Hurry)
    {
        if(!MayCommission())return;
        FState Trial=Data;
        const int Trade=WorkTrade();
        if(!Trial.Shops.Put(FitBay,Trade+4))return;
        if(!FWalk(Trial,true,true).Valid(Position)){Note(TEXT("这里要安装设备，请先移开店主。"));return;}
        Latch(Hurry);
        CrewJob=Trade;Built=ReportTime=0;Equip(-1);
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion crew started device=%d door=%d"),CrewJob,int(DoorOpen));
    }
    double SecondsLeft()const{return (1.-Built)*(DoorOpen?9.:15.);}
    void StaffTick(double Dt)
    {
        ReportTime=FMath::Max(0.,ReportTime-Dt);
        if(!CrewBusy())return;
        const int Look=DoorOpen?Watching():-1;
        if(Look!=Witness){Exposure=0;Witness=Look;}
        if(Witness>=0)
        {
            Exposure+=Dt/5.;
            if(Exposure>=1.)
            {
                StaffReport=FString::Printf(TEXT("%s看见了运料的帮工！威胁 +1，后门已关。"),Watcher());
                ++Data.Threat;ReportTime=5.;
                UE_LOG(LogGuildTrial,Display,TEXT("Fusion witness=%d threat=%d door shut"),Witness,Data.Threat);
                Latch(false);
            }
        }
        Built+=Dt/(DoorOpen?9.:15.);
        if(Built>=1.)
        {
            const int Bay=Data.Shops.Find(CrewJob);
            if(!Data.Shops.Put(Bay,CrewJob+4))
            {
                CrewJob=-1;Built=0.;Latch(false);Note(TEXT("工位发生变动，施工已取消。"));return;
            }
            Data.DeviceMask|=1<<CrewJob;
            if(Backstage)
            {
                const FWalk After(Data,true,true);
                if(!After.Valid(Position))Position=After.Safe(Position);
                if(Way.Num())Way=After.Find(Position,Way.Last());
            }
            UE_LOG(LogGuildTrial,Display,TEXT("Fusion built device=%d mask=%d"),CrewJob,Data.DeviceMask);
            StaffReport=FString::Printf(TEXT("%s已装好。%s。"),DeviceName(CrewJob),Improvement(CrewJob));
            CrewJob=-1;Built=0.;ReportTime=5.;Latch(false);Bell=1;
        }
    }
    int YieldOf(int I)const
    {
        const auto& Recipe=MenuBook[I];
        if((Recipe.Output==InnB::Flour && Data.Installed(0)) || (Recipe.Output==InnB::Ale && Data.Installed(1)) ||
           (Recipe.Output==InnB::Potion && Data.Installed(3)))return Recipe.Amount+1;
        return Recipe.Amount;
    }
    double RecipeTime(int I)const
    {
        const auto& Recipe=MenuBook[I];
        return Recipe.Duration*(Recipe.Site==EPlace::Smithy && Data.Installed(2)?.5:1.);
    }
