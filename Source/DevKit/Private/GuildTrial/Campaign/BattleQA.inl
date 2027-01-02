    bool CheckRoundRules()
    {
        using It=EItem;using Kind=Charter::EType;using Order=Charter::EOrder;using Event=Charter::EEvent;
        FRandomStream Stream(741);
        Charter::FBattle W;
        FState D;D.HP=200;D.Rooms[OldTrap]=ERoom::Floor;
        Charter::FRoom Map[Count];
        if(Court::Active())
        {
            FRandomStream Probe(461);
            int Approaches=0;
            for(const auto& Road:Court::Links())for(int From:{Road.A,Road.B})
            {
                const int To=Road.Other(From);
                if(To==Gate || To==Dais)continue;
                Charter::FBattle March;
                Charter::FRoom Test[Count];
                Test[To].Base=It::Fire;
                auto& U=March.Spawn(Kind::Fighter,From);
                const int Initial=U.HP;
                March.Relocate(U,To);
                March.Arrange();
                March.Traps(Test,Probe);
                const auto& Z=March.Zones[To];
                if(!Require(Z.Fuse>0. && !Z.Flash && U.HP<Initial && U.HitWait>0. &&
                    U.TravelPoint(0.).Equals(U.Origin,.01),TEXT("trap did not wait for the doorway")))return false;
                March.Animate(Road.Enter(From)/Court::RoundRun);
                if(!Require(!Z.Flash && U.TravelPoint(0.).Equals(Road.Exit(To),.01),
                    TEXT("rank did not collapse at threshold")))return false;
                March.Animate(Z.Fuse+.001);
                if(!Require(Z.Flash>0. && !U.HitWait && Court::Within(To,U.TravelPoint(0.)),
                    TEXT("trap outside receiving hall")))return false;
                ++Approaches;
            }
            UE_LOG(LogGuildTrial,Display,TEXT("Night Court | %d trap arrivals verified after sill"),Approaches);
        }
        auto Reset=[&](){W=Charter::FBattle{};W.Active=true;W.Spawn(Kind::Lord,Dais);};
        Reset();
        W.Spawn(Kind::Ranger,Gate);W.Spawn(Kind::Fighter,Gate);W.Spawn(Kind::Guard,Gate);
        W.Spawn(Kind::Ranger,Gate).Status=Charter::Stiff;
        W.Round(D,Map,Stream);W.Round(D,Map,Stream);
        if(!Require(W.Living(true,Gate)==4,TEXT("early move")))return false;
        W.Round(D,Map,Stream);
        if(!Require(W.Living(true,4)==1 && W.Units[1].CellId==4,TEXT("ranger stays three rounds")))return false;
        W.Round(D,Map,Stream);
        if(!Require(W.Living(true,4)==3 && W.Units[3].CellId==Gate,TEXT("standard move and slowed ranger")))return false;
        W.Round(D,Map,Stream);
        if(!Require(W.Living(true,4)==4,TEXT("guard stays five rounds")))return false;
        Reset();W.Spawn(Kind::Slime,4);
        for(int N=0;N<6;++N)W.Spawn(Kind::Fighter,4);
        W.Lock();W.March(D);
        if(!Require(W.Defence(4)==4 && W.Living(true,4)==4 && W.Living(true,5)==2,
            TEXT("excess invaders ignore room wait")))return false;
        if(!Require(W.Deploy(It::Goblins,4,Stream) && W.Deploy(It::Knight,4,Stream) && !W.Deploy(It::Knight,4,Stream) &&
            W.GroupsAt(4)==2 && W.Defence(4)==11,TEXT("two temporary squads at most")))return false;
        for(auto& U:W.Units)if(U.Group==1)W.Hurt(U,500,Stream,true);
        TArray<Charter::FRecovery> Recovery;
        W.Finish(D,Recovery,Stream);W.Finish(D,Recovery,Stream);
        if(!Require(D.Qty(It::Goblins)==1 && D.Qty(It::Knight)==1 && Recovery.Num()==1 &&
            Recovery[0].Id==It::Knight && Recovery[0].Days==2,TEXT("surviving and resting squads")))return false;
        Reset();
        W.Spawn(Kind::Fighter,Dais).HP=2;W.Units[0].HP=3;
        W.Lock();W.Duel(Stream);
        if(!Require(!W.Units[1].Alive() && !W.Units[0].Alive(),TEXT("equal-speed mutual kill")))return false;
        Reset();W.Spawn(Kind::Fighter,Gate).HP=3;W.Spawn(Kind::Mage,Gate);
        W.Units[1].Bleed=2;W.Units[1].Curse=5;W.Accrue(Stream);
        if(!Require(!W.Units[1].Alive() && W.Units[2].Curse==5 && W.Units[2].HP==24,TEXT("spreading curse single tick")))return false;
        for(int N=0;N<6;++N)W.Accrue(Stream);
        if(!Require(W.Units[2].HP==19 && !W.Units[2].Curse,TEXT("curse duration")))return false;
        Reset();W.Spawn(Kind::Fighter,Gate).HP=1;W.Units[1].Curse=5;
        W.Spawn(Kind::Mage,Gate).Bleed=2;W.Accrue(Stream);
        if(!Require(W.Units[2].HP==22 && W.Units[2].Curse==5 && W.Units[2].Bleed==1,
            TEXT("a bleed tick must not consume a newly transferred curse")))return false;
        Reset();W.Spawn(Kind::Fighter,Gate).HP=6;W.Spawn(Kind::Priest,Gate);
        W.Spawn(Kind::Mage,Gate).HP=5;W.Duel(Stream);
        if(!Require(W.Units[3].HP==9 && W.Units[2].Heal==4 && W.Units[1].HP==6,TEXT("priest heals lowest wounded ally")))return false;
        W.Units[2].Heal=0;W.Deploy(It::Smoke,Gate,Stream);
        if(!Require(W.Patient(2,Stream)<0,TEXT("silence blocks holy light")))return false;
        W.Units[1].Status=Charter::Tinder|Charter::Stiff;W.Units[1].Curse=3;W.Units[1].Stun=1;
        W.Bless(1,Stream);W.Bless(0,Stream);
        if(!Require(W.Units[1].HP==25 && W.Units[1].Ailments().IsEmpty() && W.Units[0].HP==180,
            TEXT("holy water discriminates humans from monsters")))return false;
        Reset();W.Spawn(Kind::Guard,4).Status=Charter::Tinder;W.Deploy(It::Bomb,4,Stream);
        if(!Require(W.Units[1].HP==71,TEXT("weak fire extra damage floor")))return false;
        W.Hurt(W.Units[1],3,Stream);W.Deploy(It::Acid,4,Stream);W.Hurt(W.Units[1],3,Stream);
        if(!Require(W.Units[1].HP==67,TEXT("armor, minimum damage, acid")))return false;
        W.Deploy(It::Chain,4,Stream);W.Units[1].Stride=20;
        for(int N=0;N<4;++N)W.Round(D,Map,Stream);
        if(!Require(W.Units[1].CellId==4 && W.Zones[4].Seal==0,TEXT("four-turn seal")))return false;
        W.Round(D,Map,Stream);
        if(!Require(W.Units[1].CellId==5,TEXT("seal releases on fifth round")))return false;
        Reset();Map[4].Base=It::Fire;Map[4].Extra=It::Rocks;
        W.Spawn(Kind::Fighter,4);W.Spawn(Kind::Guard,4);W.Traps(Map,Stream);W.Traps(Map,Stream);
        if(!Require(W.Units[1].HP==38 && W.Units[2].HP==71,TEXT("fire all and trap interval")))return false;
        if(!Require(W.Trigger(D,Map,4,Stream) && !W.Trigger(D,Map,4,Stream) &&
            W.Units[1].Stun==2 && W.Units[1].HP==27 && W.Units[2].HP==63,TEXT("falling rocks once")))return false;
        W.Round(D,Map,Stream);W.Round(D,Map,Stream);
        if(!Require(!W.Units[1].Stun && W.Units[1].Stride==0 && W.Units[2].HP==56,TEXT("no action while stunned")))return false;
        if(!Require(W.Cast(Order::Reload,4,Map,Stream) && !Map[4].Used && W.Cooling[2]==2 &&
            !W.Cast(Order::Reload,4,Map,Stream),TEXT("reload rule")))return false;
        Map[4].Used=true;W.Cooling[2]=0;W.Cast(Order::Reload,4,Map,Stream);Map[4].Used=true;W.Cooling[2]=0;
        if(!Require(!W.Cast(Order::Reload,4,Map,Stream) && Map[4].Used && W.Spent==2,TEXT("two reloads per battle")))return false;
        Reset();Map[4]=Charter::FRoom{};Map[4].Base=It::Nest;Map[4].Extra=It::Log;Map[4].Direction=Court::Active() && !Court::Linear()?2:0;
        for(int N=0;N<5;++N){W.Hatch(Map);W.Spawn(Kind::Guard,4);}
        if(!Require(W.Living(false,4)==4 && W.Trigger(D,Map,4,Stream) && W.Living(true,5)==3 &&
            W.Living(true,4)==2,TEXT("nest cap and log knocks at most three")))return false;
        Map[4].Used=false;Map[4].Direction=Court::Linear()?1:Court::Active()?0:2;W.Trigger(D,Map,4,Stream);
        for(const auto& U:W.Units)if(U.CellId==4 && U.Human() && !Require(U.Stun==2,TEXT("log into wall")))return false;
        Map[4]=Charter::FRoom{};Map[4].Base=It::Axe;
        Reset();W.Spawn(Kind::Fighter,4);W.Spawn(Kind::Fighter,4);W.Traps(Map,Stream);
        if(!Require(W.Units[1].HP+W.Units[2].HP==83,TEXT("axe hits one enemy")))return false;
        if(!Require(W.Cast(Order::Claw,1,Map,Stream) && W.Cooling[1]==8 && W.Units[1].Curse==5 &&
            W.Cast(Order::Sand,4,Map,Stream) && W.Zones[4].Sand==4,TEXT("initial spells")))return false;
        Map[4]=Charter::FRoom{};
        Charter::FMealQueue Doses;
        Doses.Record(1,0,0,Charter::Weak);Doses.Record(1,0,0,Charter::Stiff);
        Doses.Record(1,1,0,Charter::Tinder);Doses.Record(1,2,5,Charter::Weak);
        Doses.Record(2,0,1,Charter::Tinder);Doses.Record(2,1,1,0);
        if(!Require(Doses.Pending.Num()==3 && Doses.Take(0)==(Charter::Weak|Charter::Stiff) &&
           Doses.Take(0)==Charter::Tinder && !Doses.Take(0) && Doses.Pending.Num()==1 &&
           Doses.Summary().Contains(TEXT("战士")),TEXT("one set of effects per diner, including duplicate roles")))return false;
        Doses.Record(3,0,0,Charter::Weak);Doses.Record(3,1,2,Charter::Stiff);
        D.HP=200;
        W.Open(Event::Alchemists,D,Map,Stream.GetCurrentSeed(),Doses);
        if(!Require(W.Living(true)==7 && W.Waves==1,TEXT("alchemist wave")))return false;
        W.Finish(D,Recovery,Stream);
        if(!Require(D.Qty(It::Smoke)+D.Qty(It::Acid)+D.Qty(It::Holy)==5,TEXT("event bonus potions")))return false;
        W.Open(Event::Scouts,D,Map,Stream.GetCurrentSeed(),Doses);
        for(int N=0;N<7;++N)W.Round(D,Map,Stream);
        if(!Require(W.Waves==1,TEXT("wave too early")))return false;
        W.Round(D,Map,Stream);
        if(!Require(W.Waves==2,TEXT("round eight wave")))return false;
        W.Open(Event::Siege,D,Map,Stream.GetCurrentSeed(),Doses);
        for(int N=0;N<16;++N)W.Round(D,Map,Stream);
        if(!Require(W.Waves==3 && W.Units.Num()==11,TEXT("three milestone waves")))return false;
        W.Open(Event::Scouts,D,Map,Stream.GetCurrentSeed(),Doses);
        for(auto& U:W.Units)if(U.Human())W.Hurt(U,500,Stream,true);
        W.Round(D,Map,Stream);
        if(!Require(W.Waves==2 && W.Living(true)==3 && W.Rounds==1,TEXT("advance on early clear")))return false;
        return true;
    }
    // Exercise the same milestone squads twice. Never touch the player's
    // world, rand state or rewards, and never tune the rules to guarantee a win.
    bool CheckMilestonePlay()
    {
        using Event=Charter::EEvent;using It=EItem;
        FState D;
        D.HP=Charter::RoyalHP;
        D.Rooms[OldTrap]=ERoom::Slime;D.Rooms[NewTrap]=ERoom::Fire;
        Charter::FRoom Map[Count];
        Map[4].Base=It::Gargoyle;Map[OldTrap].Base=It::Slime;Map[NewTrap].Base=It::Fire;
        constexpr int Trials=256;
        int Wins[2]={},Life[2]={},Improved=0;
        for(int PairIndex=0;PairIndex<Trials;++PairIndex)
        {
            const int Seed=74807+PairIndex*317;
            const auto Blueprint=Charter::Formation(Event::Siege);
            TArray<int> Expected;
            for(int J=0;J<Blueprint.Num();++J)
                Expected.Append(Charter::FLineup(Blueprint[J],Seed,J).Jobs);
            int Passive=0;
            for(int Option=0;Option<2;++Option)
            {
                FRandomStream Dice(40973+PairIndex);
                Charter::FBattle W;
                W.Open(Event::Siege,D,Map,Seed,Charter::FMealQueue{});
                if(Option)
                {
                    if(!Require(W.Deploy(It::Bomb,Gate,Dice) && W.Deploy(It::Goblins,4,Dice),
                        TEXT("active milestone deployment")))return false;
                }
                for(int J=0;J<240 && W.Units[0].Alive() && (W.Living(true) || W.Waves<3);++J)W.Round(D,Map,Dice);
                int Arrival=0;
                for(const auto& U:W.Units)if(U.Human())
                {
                    if(!Require(Expected.IsValidIndex(Arrival) && int(U.Type)==Expected[Arrival],
                        TEXT("board and actual wave roles differ")))return false;
                    ++Arrival;
                }
                if(!Require(W.Rounds<240 && (!W.Units[0].Alive() || (W.Kills==10 && Arrival==10 && !W.Living(true))),
                            TEXT("milestone must terminate")))return false;
                Wins[Option]+=W.Units[0].Alive();
                Life[Option]+=W.Units[0].HP;
                if(Option)Improved+=W.Units[0].HP>Passive;
                else Passive=W.Units[0].HP;
            }
        }
        UE_LOG(LogGuildTrial,Display,TEXT("Campaign comparison | paired=%d passive=%d hpSum=%d active=%d hpSum=%d improved=%d"),
            Trials,Wins[0],Life[0],Wins[1],Life[1],Improved);
        return true;
    }
