    // These fixtures are private to a developer replay. They never mutate the
    // real player, skip a journey step, access the save directory or award loot.
    bool CheckJourneyMap()
    {
        FState Map;
        for(auto& R:Map.Rooms)if(R==ERoom::Broken)R=ERoom::Floor;
        FRandomStream Roll(82413);
        if(Court::Linear())
        {
            const TArray<int> Spine={Gate,4,5,6,Dais},Library={Gate,4,2,9,8,6,Dais},Arcade={Gate,4,3,1,10,6,Dais};
            if(!Require(Map.Route()==Spine && Court::TravelTo(Spine,4)<5700. &&
                Court::Sites()==11 && Court::Links().Num()==14,TEXT("expected the direct teaching route")))return false;
            int Examples=0;
            for(int Id=0;Id<Court::Choices;++Id)
            {
                Map.Doors=(1<<Id);
                const auto& Way=Court::Links()[Id];
                for(int From:{Way.A,Way.B})
                {
                    const int To=Way.Other(From);
                    const int D=Court::SideOf(From,Way.Exit(From));
                    const auto Delta=Way.Exit(From)-Court::Core(From);
                    const auto Along=Court::Normal(D);
                    if(!Require(Court::Compass(From,D)==To && Map.Joined(From,To) &&
                        Map.Route(From,To).Num()==2 &&
                        FMath::Abs(V2::DotProduct(Delta,Along)-V2::DotProduct(Court::Site(From).Half,FMath::Abs(Along.X)>.5?V2(1.,0.):V2(0.,1.)))<.01 &&
                        FMath::Abs(V2::DotProduct(Way.Exit(From)-Way.Exit(To),V2(-Along.Y,Along.X)))<.001,
                        TEXT("PCG door not shared by both facing bays")))return false;
                    ++Examples;
                }
            }
            // Compare the engine's paths with the transitive closure of
            // every possible hand-drawn door set, including disconnections.
            int Connected=0;
            for(int Flags=0;Flags<=Court::AllRows;++Flags)
            {
                Map.Doors=Flags;
                int Reach=1<<Gate;
                for(int Step=0;Step<Court::Sites();++Step)
                {
                    int Was=Reach;
                    for(int Id=0;Id<Court::Choices;++Id)if(Flags&(1<<Id))
                    {
                        const auto& Pair=Court::Pairs()[Id];
                        const int Ends=(1<<Pair.First)|(1<<Pair.Last);
                        if(Reach&Ends)Reach|=Ends;
                    }
                    if(Reach==Was)break;
                }
                const auto Route=FRun::Explore(Map,Roll);
                if(!Require(bool(Reach&(1<<Dais))==!Route.IsEmpty() && Map.Carved()==Flags,
                    TEXT("different architectural and gameplay graphs")))return false;
                if(Route.IsEmpty())continue;
                ++Connected;
                if(!Require(Route.Num()>=5 && Route.Num()<=Court::Sites() && Route[0]==Gate && Route.Last()==Dais,
                    TEXT("linear field endpoint error")))return false;
                for(int K=1;K<Route.Num();++K)if(!Require(Map.Joined(Route[K-1],Route[K]),TEXT("closed wall crossed")))return false;
            }
            Map.Doors=0x00f9;
            if(!Require(Map.Route()==Library,TEXT("north wing not linked")))return false;
            Map.Doors=0x0f09;
            if(!Require(Map.Route()==Arcade && Map.Joined(6,10),TEXT("missing door below inner hall")))return false;
            Map.Rooms[10]=ERoom::Broken;
            if(!Require(Map.Route().IsEmpty() && !Map.Joined(6,10),TEXT("opening in damaged bay")))return false;
            UE_LOG(LogGuildTrial,Display,TEXT("Masonry rules | %d schedules, %d connected, %d paired approaches, main=%.2fm"),
                Court::AllRows+1,Connected,Examples,Court::TravelTo(Spine,4)/100.);
            return true;
        }
        int East=0,North=0,South=0,Forward=0;
        constexpr int Runs=6000;
        for(int I=0;I<Runs;++I)
        {
            const auto Path=FRun::Explore(Map,Roll);
            if(!Require(Path.Num()>=5 && Path.Num()<2*Count && Path[0]==Gate && Path.Last()==Dais,TEXT("incomplete route")))return false;
            East+=Path[1]==1;
            uint16 Visited=1;
            for(int J=1;J<Path.Num();++J)
            {
                const int Here=Path[J-1],NextCell=Path[J];
                const auto Neighbour=[&](int K)
                {return Map.Open(K) && Court::Exits(Here).Contains(K);};
                if(!Require(Neighbour(NextCell),TEXT("crossed a wall")))return false;
                if(Visited&(1<<NextCell))
                {
                    for(int K=0;K<Count;++K)if(Neighbour(K) && !(Visited&(1<<K)))
                        return Require(false,TEXT("backtracked before exhausting new doors"));
                }
                Visited|=uint16(1<<NextCell);
            }
            if(Court::Active())
            {
                const int Index=Path.Find(9);
                if(Index>=0 && Path.IsValidIndex(Index+1)){North+=Path[Index+1]==2;Forward+=Path[Index+1]==Dais;}
            }
            else if(Path[1]==4 && Path[2]==5)
            {
                North+=Path[3]==1;South+=Path[3]==9;Forward+=Path[3]==6;
            }
        }
        const int Three=North+South+Forward;
        UE_LOG(LogGuildTrial,Display,TEXT("Journey map | rolls=%d east=%d south=%d three-way=%d/%d/%d"),Runs,East,Runs-East,North,South,Forward);
        if(!Require(FMath::Abs(East-Runs/2)<Runs*.035 && Three>900,TEXT("two-way branch distribution")))return false;
        if(Court::Active())
        {
            if(!Require(Three==East && FMath::Abs(North-Forward)<Three*.08,TEXT("library and throne fork distribution")))return false;
        }
        else for(const int N:{North,South,Forward})if(!Require(FMath::Abs(3*N-Three)<Three*.17,TEXT("three-way branch distribution")))return false;
        FState Fork;
        Fork.Rooms[Court::Active()?1:8]=ERoom::Fire;Fork.Rooms[OldTrap]=ERoom::Floor;
        bool Found=false;
        for(int I=0;I<64;++I)Found|=FRun::Explore(Fork,Roll)==(Court::Active()?TArray<int>{0,1,0,4,5,6,7}:TArray<int>{0,4,8,4,5,6,7});
        return Require(Found,TEXT("one-door detour must return to the junction"));
    }
    bool CheckKitchenJobs()
    {
        using It=EItem;
        auto Local=MakeUnique<FRun>();
        auto& J=*Local;
        J.Position=HostSpot;J.FirstService();
        J.Data.Qty(It::WeakPotion)=1;
        J.MakeNow(0);
        if(!Require(J.Data.Qty(It::Ale)==3 && J.Data.Qty(It::Bread)==2 && J.Data.Qty(It::Wheat)==4 &&
            J.Shelf(It::Sword)==J.Shelf(It::WeakPotion) && J.Shelf(It::Sword)==J.Shelf(It::Bread) &&
            !J.AcceptTab(EBag::Chest),TEXT("opening stock and common warehouse")))return false;
        J.ChangeFloor(true);J.SetTime(0);J.MakeNow(0);J.MakeNow(0);J.MakeNow(1);
        if(!Require(J.Speed==0 && J.Data.Qty(It::Ale)==5 && J.Data.Qty(It::Bread)==3 && J.Data.Qty(It::Wheat)==1,
            TEXT("instant production during pause")))return false;
        J.MakeNow(1);J.MakeNow(0);J.ChangeFloor(false);J.SetTime(3);
        for(int I=0;I<12;++I)J.Tick(.2);
        if(!Require(!J.Backstage && !J.OnStairs() && J.Way.IsEmpty() && J.Position==HostSpot &&
            J.Data.Qty(It::Ale)==5 && J.Data.Qty(It::Bread)==4 && !J.Have(It::Wheat) && J.Bag==EBag::Inn,
            TEXT("overdraft, delayed delivery or host movement")))return false;
        J.Blend(It::Bread,It::Ale);J.Blend(It::WeakPotion,It::Ale);
        J.ChangeFloor(true);J.Serve(It::WeakAle,A);J.Serve(It::Stretch,C);
        return Require(J.Beat==EBeat::Thank && !J.Backstage && !J.Have(It::Baby) && J.Position==HostSpot,
            TEXT("serving from kitchen or unwanted slime requirement"));
    }
    bool CheckJourneyKitchen()
    {
        using It=EItem;using Ep=FRun::EPage;
        auto Local=MakeUnique<FRun>();
        auto& J=*Local;
        J.SetBeat(EBeat::Mix);J.Data.Gold=20;J.Data.Qty(It::WeakPotion)=1;
        for(It I:{It::Ale,It::Bread,It::Baby})J.Data.Qty(I)=1;
        if(!Require(J.CanMix(It::Stretch) && J.CanMix(It::WeakAle) && !J.CanMix(It::WeakBread) &&
            !J.CanMix(It::None) && Kitchen::TwoMugs && Kitchen::BreadOrder.DragHint().Contains(TEXT("麦酒")),
            TEXT("intro hint and valid drop targets")))return false;
        J.Blend(It::Bread,It::Baby);
        if(!Require(!J.Have(It::Stretch) && J.Have(It::Bread) && J.Have(It::Baby),TEXT("invalid mixture consumed stock")))return false;
        ++J.Data.Qty(It::Ale);
        J.Blend(It::WeakPotion,It::Bread);
        if(!Require(J.Data.Qty(It::WeakPotion)==1 && J.Have(It::Bread),TEXT("only bottle protected")))return false;
        J.Blend(It::WeakPotion,It::Ale);J.Serve(It::WeakAle,A);
        J.Blend(It::Bread,It::Ale);J.Serve(It::Stretch,C);
        if(!Require(!J.Have(It::Ale) && !J.Have(It::Bread) && J.Data.Qty(It::Baby)==1,TEXT("recipe ingredient count")))return false;
        if(!Require(J.Beat==EBeat::Thank && J.Data.Gold==27 && J.Heroes[A].Power(A)==2.5,TEXT("direct two-order path")))return false;
        J.SetBeat(EBeat::MageLine);J.SetTime(1);
        for(int I=0;I<18;++I)J.Tick(.2);
        if(!Require(J.Shop && J.Beat==EBeat::ToCastle,TEXT("no trader on closing")))return false;
        for(int I=0;I<9;++I)J.BuyIngredient(It::Wheat);
        if(!Require(J.Data.Gold==ReclaimCost && J.Data.Qty(It::Wheat)==7,TEXT("story reserve or wheat ledger")))return false;
        J.Deselect();J.SetBeat(EBeat::Free);J.Endless=true;J.Backstage=true;J.Position=HostSpot;
        if(!Require(J.CanMix(It::WeakBread) && !J.CanMix(It::None),TEXT("free mixing unlock")))return false;
        J.ReadLetter();J.CloseSheet();J.CloseSheet();J.ReadLetter();J.CloseSheet();
        if(!Require(J.Sheet==Ep::None && J.Data.Qty(It::Letter)==1 && J.Knows(It::WeakPotion),TEXT("read letter twice")))return false;
        J.Data.Qty(It::Baby)=9;J.Data.Qty(It::Gelatin)=2;J.Data.Qty(It::Apple)=4;
        J.OpenPot();const FState Full=J.Data;
        for(int I=0;I<6;++I)J.AddMeasure(It::Baby,I%3);
        if(!Require(J.Measures[0].Total==5 && J.Measures[1].Total==0 && J.Data.Qty(It::Baby)==4,TEXT("five unit cap")))return false;
        J.AddMeasure(It::Apple,1);J.AddMeasure(It::Gelatin,2);J.Brew();
        if(!Require(J.Data==Full && J.LastBrew==It::None,TEXT("excess count or third item accepted")))return false;
        J.AddMeasure(It::Baby,0);J.AddMeasure(It::Gelatin,1);J.AddMeasure(It::Gelatin,2);J.Brew();
        if(!Require(J.Data==Full,TEXT("accepted a recipe with the wrong ratio")))return false;
        J.AddMeasure(It::Apple,0);J.AddMeasure(It::Baby,2);J.CloseSheet();
        if(!Require(J.Data==Full,TEXT("abandoned batch lost materials")))return false;
        J.OpenPot();
        J.AddMeasure(It::Apple,1);J.AddMeasure(It::Baby,0);J.Brew();
        if(!Require(J.Sheet==Ep::Discovery && J.Discovery==It::StickyPotion,TEXT("missing hidden discovery")))return false;
        J.CloseSheet();J.Marked=false;
        J.AddMeasure(It::Baby,2);J.AddMeasure(It::Apple,0);J.Brew();
        if(!Require(J.Sheet==Ep::Cauldron && J.Marked && J.Data.Qty(It::StickyPotion)==2,TEXT("repeat brew or discovery")))return false;
        J.CloseSheet();J.Backstage=false;J.Data.Qty(It::Stretch)=1;
        J.Blend(It::Stretch,It::StickyPotion);
        if(!Require(Kitchen::Border(It::StickyStretch)==Kitchen::EBorder::Curse && J.Have(It::StickyStretch),TEXT("debuff border precedence")))return false;
        J.Serve(It::StickyStretch,C);J.OpenTrade();J.Sell(It::Letter);J.Data.Gold=1;J.BuyIngredient(It::Apple);
        if(!Require(J.Heroes[C].Pace()==.75 && J.Data.Qty(It::Letter)==1 && J.Data.Gold==1 && J.Data.Qty(It::Apple)==2,TEXT("stiff guest, locked letter or overdraft")))return false;
        for(const auto& F:Kitchen::Formulas)
        {
            if(!Require(Kitchen::Combine(F.Right,F.Left,F.Method)==F.Output && Kitchen::Formula(F.Output)==&F,TEXT("ambiguous formula")))return false;
        }
        return true;
    }
    bool CheckJourneyBattle()
    {
        auto Local=MakeUnique<FRun>();
        auto& J=*Local;
        J.ShowHP=J.Endless=J.Second=J.Data.Anchor=J.Data.HasCrystal=true;
        J.Data.CrystalRaids=1;J.SetBeat(EBeat::Castle);
        J.Data.Rooms[OldTrap]=ERoom::Floor;
        const auto Original=J.Data;
        J.ToggleBox();J.StartBattle();
        if(!Require(J.Invaders.Num()==3 && !J.Invaders[A].H.Potion && !J.Invaders[A].H.Weak,TEXT("test inherited memory")))return false;
        J.SetTime(0);J.Tick(.2);
        if(!Require(J.WaveTime==0.,TEXT("pause advanced spawn timer")))return false;
        J.SetTime(1);
        for(int N=1;N<=400;++N)
        {
            J.Tick(.05);
            if(!Require(J.Teams==1+N/100 && J.Invaders.Num()==3*J.Teams,TEXT("wave clock drift")))return false;
        }
        for(int I=0;I<(Court::Active()?1880:600) && J.Combat();++I)J.Tick(.1);
        if(!Require(J.Beat==EBeat::TestEnd && !J.Result.Won && J.Breaches>0 &&
            J.Breaches+J.Result.Kills+J.Result.Escaped==15 && J.Data==J.BeforeTest,TEXT("breach or defeat rollback")))return false;
        J.Dismiss();J.ToggleBox();
        if(!Require(J.Data==Original,TEXT("sandbox corrupted the original after defeat")))return false;
        J.ToggleBox();J.StartBattle();
        auto& Knight=J.Invaders[A];auto& Rogue=J.Invaders[B];auto& Mage=J.Invaders[C];
        Knight.Room=Rogue.Room=J.Clash=Dais;Mage.Room=OldTrap;
        Knight.Melee=Rogue.Melee=true;
        J.Cast();J.Cooldown=9.;J.Cast();
        if(!Require(J.Cooldown==9. && Knight.H.Blind==3. && Rogue.H.Blind==3. && Mage.H.Blind==0.,TEXT("ash range or cooldown")))return false;
        Knight.AttackTime=Rogue.AttackTime=1.49;J.WaveMelee(.02);
        if(!Require(J.Result.Blocks==2 && J.Data.HP==HpMax,TEXT("blinded scout inflicted damage")))return false;
        J.HitScout(Rogue,10);
        if(!Require(Mage.H.Sanity==5 && !Mage.H.Flee,TEXT("witness through a wall")))return false;
        Mage.Room=Dais;Mage.Team=1;J.HitScout(Knight,20);
        if(!Require(Mage.H.Sanity==5 && !Mage.H.Flee,TEXT("witness from another party")))return false;
        J.ResetRaid();J.AddWave();
        auto& Slow=J.Invaders[A];Slow.H.Stiff=Slow.H.Weak=true;Slow.Travel=0.;
        J.StepScout(Slow,.1);
        if(!Require(FMath::IsNearlyEqual(Slow.Travel,.1*.75*(Court::Active()?Court::Pace:MarchSpeed),.0001),TEXT("movement slow")))return false;
        Slow.Room=OldTrap;Slow.Melee=true;J.Monster[OldTrap]=40.;
        // Offset the defender by one tenth so the second hit cannot kill the
        // warrior before his slowed attack lands at exactly two seconds.
        J.GuardClock[OldTrap]=-.1;
        for(int I=0;I<199;++I)J.WaveMelee(.01);
        if(!Require(J.Monster[OldTrap]==40.,TEXT("stiff attack landed too early")))return false;
        J.WaveMelee(.01);
        if(!Require(J.Monster[OldTrap]==37.5,TEXT("stiff attack interval or weak damage")))return false;
        J.Invaders[C].Room=OldTrap;J.HitScout(Slow,20);
        return Require(J.Invaders[C].H.Flee && J.Invaders[C].H.Sanity==0,TEXT("witness did not flee"));
    }
    #include "GuildTrial/Campaign/RulesQA.inl"
    #include "GuildTrial/Campaign/EventsQA.inl"
    #include "GuildTrial/Campaign/BattleQA.inl"
    void JourneyRules()
    {
        if(!Require(S.Chapter(),TEXT("rules must run in the merged flow")))return;
        if(CheckJourneyMap() && CheckKitchenJobs() && CheckJourneyKitchen() && CheckJourneyBattle() &&
           CheckCampaignDays() && CheckCampaignRecipes() && CheckCampaignEvents() && CheckKeep() && CheckRoundRules() && CheckMilestonePlay())
            End(true,TEXT("6000 routes, orders, potion limits, discovery, slow, blind, witnesses, rollback, 4000 days, production, events, rooms, buffs, raids and defeat"));
    }
