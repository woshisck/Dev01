    // Interactions run through Slate, including the drag path, and wait for
    // simulation state rather than advancing or replacing the real session.
    void ReplayWeek(float Dt)
    {
        using C=ECmd;
        ReplayTime+=FMath::Min(Dt,.2f);
        if(FScreenshotRequest::IsScreenshotRequested() || ReplayTime<NextEvent)return;
        if(Stopping){FPlatformMisc::RequestExit(false);return;}
        const bool Honest=Case==TEXT("CTruth");
        const bool Returning=Case==TEXT("CResume");
        const bool OpenWeek=Case==TEXT("COpen");
        int N=Returning?0:60;
        const int Here=Phase;
        auto Next=[&](){++Phase;MarkTime=ReplayTime;};
        auto Tap=[&](C Target,EPointer How=EPointer::Tap,double X=.5)
        {
            if(N++!=Here)return;
            if(ReplayTime-MarkTime>6){UE_LOG(LogInnB,Display,TEXT("Waiting for control %d"),int(Target));EndTest(false,TEXT("missing control"));return;}
            Do(Target,How,X);
        };
        auto Multi=[&](std::initializer_list<C> List){for(C K:List)Tap(K);};
        auto Pull=[&](C From,C To){Tap(From,EPointer::Start);Tap(To,EPointer::Move);Tap(To,EPointer::End);};
        auto WaitFor=[&](bool Flag){if(N++==Here && Flag)Next();};
        auto Check=[&](bool Flag,const TCHAR* Why){if(N++==Here && Test(Flag,Why))Next();};
        auto Shot=[&](const TCHAR* Tag){if(N++==Here && !Photo(Tag))Next();};
        auto Done=[&](){WaitFor(!S.Busy());};
        auto Customer=[&](int I){WaitFor(S.WaitingForSale()==I);Tap(I%2?C::Right:C::Left);};
        auto Dawn=[&](int D){WaitFor(S.Day==D && S.Place==EPlace::Morning);};
        auto PressPost=[&](){WaitFor(S.Place==EPlace::Rumor);};
        if(ReplayTime-MarkTime>112.f){EndTest(false,TEXT("event wait timed out"));return;}
        if(Returning)
        {
            if(ReplayTime<1.5f)return;
            Shot(TEXT("Continue"));Tap(C::NewWeek);Tap(C::Continue);Tap(C::ResumeDay);
            Dawn(2);
            Check(S.Ripe && S.Qty[Bread]==0 && S.Fame==2 && S.Qty[WornSword]==1 && S.Qty[WornCoat]==1 &&
                S.Guild.KnownFire[0]==0 && S.Guild.Posts.Num()==1 && S.Life==38 && OnDisk,TEXT("cross-process day two"));
            Multi({C::SelectFive,C::Cabinet,C::Collect});Done();
            Multi({C::VisitKeep,C::Fix,C::MoveFire,C::Gate,C::Pause});Shot(TEXT("PauseDay"));
            Multi({C::RewindDay,C::Confirm});Dawn(2);
            Check(!S.Restored && S.Ripe && S.Qty[Bread]==0 && S.FireSlot==0 && !S.Sales,TEXT("dawn rewind"));
            Tap(C::Guild);Shot(TEXT("SavedHistory"));Tap(C::Continue);
            if(N==Here)EndTest(true,TEXT("load real dawn file, cancel overwrite and roll back day"));
            return;
        }
        WaitFor(S.Planning());Shot(TEXT("Ruins"));Tap(C::Fix);
        Pull(C::MoveFire,C::Upper);
        Check(S.Foundry && S.FireSlot==0 && S.CanLaunch(),TEXT("first construction"));
        Shot(TEXT("Burner"));Multi({C::Fight,C::SelectFive});
        WaitFor(S.Leg==ELeg::Branch);Tap(C::VisitBar);Check(S.InvasionPaused(),TEXT("campaign switch"));
        Tap(C::VisitKeep);WaitFor(S.Leg==ELeg::Room && S.BurstAge>.35f);
        Shot(TEXT("FirstFire"));WaitFor(S.Leg==ELeg::Duel);Tap(C::Flash);
        PressPost();Check(S.Guild.KnownFire[0]==0 && S.Slain==1 && S.RaidLoss==3 && S.Guild.Posts.Num()==1,TEXT("fire memory and ward"));
        Shot(TEXT("FirstPost"));Tap(C::Ledger);Shot(TEXT("Salvage"));
        Multi({C::BuyTrap,C::Mend,C::Home,C::Hatch,C::Bread,C::Ale,C::Catch});
        Done();Tap(C::Train);Done();Tap(C::CollectGoo);
        Check(S.Qty[Goo]==2 && S.SlimeLevel==2,TEXT("nursery"));
        Shot(TEXT("Nursery"));Tap(C::Sleep);Dawn(2);Shot(TEXT("Dawn"));
        Multi({C::Guild,C::Sat});Check(Overlay==C::Guild && CalendarFocus==5 && Rate()==0,TEXT("raid calendar and pause"));
        Shot(TEXT("Guild"));Multi({C::Continue,C::Cabinet,C::Collect});Done();
        Multi({C::Garden,C::SowFlower,C::SowGrain,C::Cancel,C::MorningOpen});
        Customer(0);Tap(C::Talk);Shot(TEXT("Memory"));
        Tap(C::VisitKeep);Shot(TEXT("Marker"));Tap(C::VisitBar);
        Multi({C::Forge,C::WornSword,C::Mix});Done();
        Multi({C::Left,C::Sword});if(!Honest)Tap(C::Special);
        Shot(TEXT("Offer"));Tap(C::Deliver);
        Check(S.PaidPrice==(Honest?8:11) && S.Orders[0].Special==!Honest,TEXT("sword options"));
        Customer(1);Tap(C::Bread);if(!Honest)Tap(C::Special);
        Shot(TEXT("Loaf"));Tap(C::Deliver);
        Check(S.Guild.Tastes==(Honest?0:1) && S.Qty[Goo]==(Honest?2:1),TEXT("loaf consumes exactly one sample"));
        Customer(2);Multi({C::Forge,C::WornCoat,C::Mix});Done();
        Multi({C::Left,C::Coat,C::Deliver});WaitFor(S.Place==EPlace::Dusk && S.FarmerAge>3);
        Tap(C::Garden);WaitFor(S.RipeBed(0)&&S.RipeBed(1));
        Multi({C::Gather,C::MaltGrain,C::Cancel,C::Guild,C::Commission});
        Check(S.CommissionDone && S.Guild.Contracts==1 && !S.CanContract(),TEXT("one contract per day"));
        Shot(TEXT("Commission"));Multi({C::Continue,C::Mill,C::Ale,C::Malt,C::Water,C::Mix});Done();
        Multi({C::Farmer,C::BuyHerb,C::Cancel,C::Mill,C::Potion,C::Herb,C::Water,C::Mix});Done();
        Tap(C::Castle);Tap(C::Fix);
        if(!Honest)
        {
            Pull(C::MoveFire,C::Gate);Tap(C::RestorePlan);
            Check(S.FireSlot==0 && S.PlanCost()==0,TEXT("free undo before night"));
            Pull(C::MoveFire,C::Gate);
            Pull(C::SetGuard,C::Upper);
        }
        Pull(C::BuildChest,C::Lower);
        Check(S.Blueprint==1 && S.PlanCost()==(Honest?0:2) && S.PredictFor(0)==0 && S.PredictFor(1)==1,TEXT("predicted travel and budget"));
        Shot(TEXT("Rebuilt"));Tap(C::Fight);
        WaitFor(S.Leg==ELeg::Room);
        Check(S.Sipped && S.FireBlocked==Honest && S.Fooled==!Honest,TEXT("fire ward consumed in remembered room"));
        Shot(TEXT("Sip"));
        if(!Honest)
        {
            WaitFor(S.Leg==ELeg::Gate && S.BurstAge>.35f);
            Check(S.EnemyLife==2 && S.SeenFire==2,TEXT("ambush then displaced fire"));
            Shot(TEXT("Moved"));WaitFor(S.Broken);Shot(TEXT("Broke"));
        }
        WaitFor(S.Index==1 && S.Escape);
        Shot(TEXT("Escape"));PressPost();
        Check(S.Escaped==1 && S.BonusGuest==1 && S.Guild.Misled==(Honest?0:1) &&
            S.Guild.KnownFire[0]==(Honest?0:2) && S.RaidLoss==(Honest?12:5),TEXT("different results for old and moved rooms"));
        Shot(TEXT("Reviews"));
        if(Honest)
        {
            Tap(C::Replan);Shot(TEXT("Reconsider"));Tap(C::Confirm);
            Check(S.Planning() && S.Life==38 && S.Essence==0 && S.Sales==3 && !S.BonusGuest && S.Guild.RichReturns==0 &&
                S.Qty[WornSword]==0 && S.Guild.Posts.Num()==2 && S.Guild.Contracts==1,TEXT("all raid effects rolled back"));
            Pull(C::MoveFire,C::Gate);Tap(C::Fight);WaitFor(S.Leg==ELeg::Room);
            Check(S.Sipped && S.Fooled && S.EnemyLife==18,TEXT("same blade, no slime, potion wasted"));
            Shot(TEXT("Wasted"));WaitFor(S.Leg==ELeg::Gate && S.BurstAge>.35f);Shot(TEXT("OnlyFire"));
            PressPost();
            Check(S.RaidLoss==8 && S.Escaped==1 && S.Guild.Misled==1 && S.Guild.RichReturns==1 && S.Guild.Wins==2 &&
                S.Guild.Posts.Num()==4 && S.Qty[WornSword]==1,TEXT("same day, only move fire, no duplicate rewards"));
            Shot(TEXT("OnlyMoved"));
            if(N==Here)EndTest(true,TEXT("same trades and chest, changing only fire location reduces loss from 12 to 8"));
            return;
        }
        Multi({C::Ledger,C::BuyMist,C::Home,C::AdoptImp,C::Sleep});
        Dawn(3);Check(S.NewGuest && S.Num==4 && S.Qty[Nail]==1 && S.Qty[Slime]>=1,TEXT("treasure drives demand"));
        Tap(C::Lab);Tap(C::Grind,EPointer::Tap,.66);Tap(C::Stir,EPointer::Tap,.76);
        Shot(TEXT("Alchemy"));Tap(C::Distill);Done();
        Multi({C::Lab,C::Greed});Tap(C::Grind,EPointer::Tap,.36);Tap(C::Stir,EPointer::Tap,.57);
        Tap(C::Distill);Done();
        Multi({C::Forge,C::WornSword,C::Mix});Done();
        Tap(C::MorningOpen);Customer(0);
        Multi({C::Talk,C::Lie,C::Ale,C::SpikeDaze});Shot(TEXT("Dosed"));Tap(C::Deliver);
        Customer(1);Tap(C::Talk);
        Check(S.ReadTip(1) && S.FireIntel(1)==2 && S.TipAuthor==0 && S.Detect(0)==70,TEXT("guide spreads and wary returner"));
        Shot(TEXT("ReadGuide"));Multi({C::Bread,C::SpikeGold,C::Deliver});
        Customer(2);Multi({C::Potion,C::Deliver});Customer(3);Multi({C::Sword,C::Deliver});
        WaitFor(S.CanEndShop());Tap(C::Castle);Multi({C::Guild,C::PostUp,C::Continue});
        Check(S.Pin==0 && S.PredictFor(1)==0,TEXT("pinned walkthrough changes route"));
        Multi({C::MoveFire,C::Upper,C::BuildSpikes,C::Fight});
        Pull(C::Slime,C::Upper);WaitFor(S.Triggered && S.Index==0);
        Shot(TEXT("Dizzy"));WaitFor(S.Index==1);Pull(C::Gold,C::Lower);
        Check(S.RouteChoice()==1,TEXT("greed beats pinned guide"));
        WaitFor(S.Triggered && S.Index==1);Shot(TEXT("Greed"));
        WaitFor(S.Index==2);Pull(C::Mist,C::Upper);WaitFor(S.Frightened);
        Shot(TEXT("Fear"));PressPost();
        Check(S.Guild.Heat==1 && S.Fame>=10 && S.RecipeBook==3 && S.Guild.Wins==3,TEXT("panic, one-star and recipes"));
        Shot(TEXT("NightThree"));Multi({C::Ledger,C::Mend,C::Home,C::Sleep});
        WaitFor(S.Place==EPlace::Report);Shot(TEXT("Three"));Tap(C::TurnPage);
        Dawn(4);Check(S.Quiet() && S.Raiders()==0,TEXT("rest day"));
        Shot(TEXT("Rest"));Multi({C::VisitKeep,C::Nursery,C::CollectGoo,C::Rooms,C::VisitBar,C::Guild,C::Commission,C::Continue});
        Check(S.Guild.Contracts==2,TEXT("guild craft delivery on a quiet day"));
        if(OpenWeek)
        {
            auto Sell=[&](int I,C Product){Customer(I);Tap(Product);Tap(C::Deliver);};
            auto EndBar=[&](){WaitFor(S.CanEndShop());Tap(C::Castle);};
            Multi({C::Farmer,C::BuyFlour,C::BuyAle,C::BuyAle,C::BuyHerb,C::Cancel,C::Mill,C::Flour,C::Water,C::Mix});
            Done();Multi({C::Cabinet,C::Load});Done();
            Tap(C::MorningOpen);Sell(0,C::Bread);Sell(1,C::Ale);EndBar();
            WaitFor(S.AtPalace());Multi({C::ShopMore,C::Home,C::Sleep});Dawn(5);
            Multi({C::Cabinet,C::Collect});Done();
            Multi({C::Forge,C::Sword,C::WornSword,C::Mix});Done();
            Tap(C::MorningOpen);Sell(0,C::Ale);Sell(1,C::Sword);Sell(2,C::Bread);EndBar();
            Tap(C::Fight);WaitFor(S.Night());Pull(C::Slime,C::Upper);Pull(C::Ale,C::Upper);
            PressPost();Multi({C::Ledger,C::Mend,C::Home,C::Sleep});Dawn(6);
            Multi({C::Forge,C::Coat,C::WornCoat,C::Mix});Done();
            Multi({C::Mill,C::Potion,C::Herb,C::Water,C::Mix});Done();
            Tap(C::MorningOpen);Customer(0);Multi({C::Talk,C::Coat,C::Special});
            Shot(TEXT("TrickArmor"));Tap(C::Deliver);
            Sell(1,C::Ale);Sell(2,C::Potion);EndBar();
            Tap(C::Fight);WaitFor(S.Place==EPlace::Fallen);
            Check(S.Life==0 && S.Slain>0,TEXT("unassisted crusade overruns the throne"));
            Shot(TEXT("Fallen"));Multi({C::Replan,C::Confirm});
            Check(S.Planning() && S.Life==38 && S.Essence==1 && S.Sales==3 && S.Guild.Wins==4 && S.Qty[Slime]==1,
                TEXT("rebuild from defeat, keep trades and remove premature loot"));
            Multi({C::MoveFire,C::Gate,C::SetGuard,C::Upper,C::Fight});WaitFor(S.Night());
            Check(S.EnemyDef==4 && S.Tampered(Coat),TEXT("mercenary wears rigged armor"));
            WaitFor(S.Index==0 && S.Broken);
            Check(S.EnemyDef==1,TEXT("armor falls apart after first hit"));
            Shot(TEXT("SplitArmor"));WaitFor(S.Index==1);Pull(C::Imp,C::Upper);
            PressPost();Multi({C::Ledger,C::Mend,C::Home,C::Sleep});Dawn(7);
            Check(S.Quiet() && S.Careful(3) && !S.Careful(0) && !S.Careful(1),TEXT("warned wearer and restored trust"));
            Multi({C::Farmer,C::BuyAle,C::Cancel,C::Forge,C::Coat,C::WornCoat,C::Mix});Done();
            Tap(C::MorningOpen);Sell(0,C::Bread);Sell(1,C::Coat);Sell(2,C::Ale);
            WaitFor(S.CanEndShop());Multi({C::Guild,C::Commission,C::Continue,C::Castle,C::Sleep});
            WaitFor(S.Place==EPlace::Report);
            Check(S.Guild.Contracts==3 && S.Fame>=20 && S.Guild.Wins==5 && S.ShutDays==0,TEXT("all open and two stars"));
            Shot(TEXT("TradingWeek"));Tap(C::TurnPage);Dawn(8);
            if(N==Here)EndTest(true,TEXT("full seven trading days, coat, recovered trust and two stars"));
            return;
        }
        Multi({C::Closed,C::TakeBreak,C::Castle});WaitFor(S.RaidWon && S.AtPalace());
        Check(S.Guild.Wins==3 && S.ClosedToday,TEXT("no phantom fight"));Tap(C::Sleep);
        Dawn(5);Multi({C::Closed,C::TakeBreak,C::Castle,C::Fight});WaitFor(S.Night());
        Check(S.HeatTonight==1 && S.EnemyAtk==7 && S.Guild.Heat==0,TEXT("alarm affects next raid even when closed"));
        Shot(TEXT("Warning"));Pull(C::Slime,C::Upper);Pull(C::Ale,C::Upper);
        PressPost();Multi({C::Ledger,C::Mend,C::Home,C::Sleep});Dawn(6);
        Multi({C::Closed,C::TakeBreak,C::Castle,C::BuildChest});
        Shot(TEXT("Crusade"));Tap(C::Fight);WaitFor(S.Night());
        Check(S.Crusade() && S.EnemyMax==24 && S.EnemyAtk==7,TEXT("crusader stats"));
        WaitFor(S.Index==1);Pull(C::Slime,C::Upper);
        WaitFor(S.Index==2);Pull(C::Imp,C::Upper);
        PressPost();Multi({C::Ledger,C::Home,C::Sleep});Dawn(7);
        Check(S.Quiet(),TEXT("fair day"));
        Multi({C::Closed,C::TakeBreak,C::Castle,C::Sleep});
        WaitFor(S.Place==EPlace::Report);Shot(TEXT("Week"));
        Tap(C::TurnPage);Dawn(8);
        Check(S.Guild.Wins==5 && S.Raiders()==1 && S.Guild.Posts.Num()>=10,TEXT("week persists"));
        Tap(C::Guild);Tap(C::Later);Shot(TEXT("Archive"));
        Check(PageOffset==3,TEXT("post history"));
        if(N==Here)EndTest(true,TEXT("7 days, two rest days, scouting, crusade, recovery and week 2"));
    }
