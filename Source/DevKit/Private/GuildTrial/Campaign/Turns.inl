    // All simulation input is an order or one completed round. Animation and
    // real-time camera movement never contribute to a hit, timer or movement budget.
    void Hurt(FUnit& Target,int Power,FRandomStream& R,bool Pierces=false,bool FireDamage=false)
    {
        if(!Target.Alive() || Power<=0)return;
        const int Room=Target.CellId;
        if(FireDamage && Target.Has(Tinder))Power=Power*3/2;
        const int Armor=Pierces || (Target.Human() && Zones[Room].Acid)?0:Target.Info().Armor;
        const int Hit=FMath::Max(1,Power-Armor);
        Target.HP=FMath::Max(0,Target.HP-Hit);
        Target.Hit=.35;
        Target.HitWait=Court::Linear() && Zones[Room].Fuse>0.?Target.Crossing():
            FMath::Min(Target.Crossing(),Zones[Room].Fuse);
        if(Target.Alive())return;
        Target.Fall=.5;
        Say(Room,FString::Printf(TEXT("%s倒下"),Target.Info().Title),Target.Human()?0xfce38b:0xff8579);
        if(Target.Curse)
        {
            int Picked=0;
            FUnit* Next=nullptr;
            for(auto& U:Units)if(U.CellId==Room && U.Alive() && U.Human()==Target.Human() && R.RandRange(1,++Picked)==1)Next=&U;
            if(Next && !Next->Curse)Next->Curse=5;
        }
        if(!Target.Human())return;
        ++Kills;
        const auto& Pool=Spoils[int(Target.Type)];
        Coins+=R.RandRange(Pool.MinGold,Pool.MaxGold);
        Souls+=R.RandRange(Pool.MinSouls,Pool.MaxSouls);
        int Roll=R.RandRange(1,100);
        for(int J=0;J<3;++J)
        {
            if(Roll<=Pool.Weight[J])
            {
                const I Id=I(int(Pool.Equipment[J])+(R.RandRange(1,100)<=70?1:0));
                Loot.Add(Id);break;
            }
            Roll-=Pool.Weight[J];
        }
    }
    void Accrue(FRandomStream& R)
    {
        // Snapshot before damage: a newly transmitted curse cannot also tick on this pulse.
        struct FPulse {int Cost;bool Cursed;};
        TArray<FPulse,TInlineAllocator<24>> Costs;
        for(auto& U:Units)
        {
            U.Skipped=false;U.Reacted=false;
            if(U.Heal>0)--U.Heal;
            Costs.Add({(U.Bleed?2:0)+(U.Curse?1:0),U.Curse>0});
            if(U.Bleed)--U.Bleed;
        }
        for(int J=0;J<Units.Num();++J)if(Costs[J].Cost>0)
        {
            auto& U=Units[J];
            if(!U.Alive())continue;
            Hurt(U,Costs[J].Cost,R,true);
            if(Costs[J].Cursed && U.Curse)--U.Curse;
        }
    }
    void Hatch(const FRoom* Map)
    {
        for(int J=0;J<Count;++J)if(Map[J].Base==I::Nest)
        {
            int Found=0;
            for(const auto& U:Units)if(U.Alive() && U.Type==EType::Imp && U.CellId==J)++Found;
            if(Found<4)Spawn(EType::Imp,J);
        }
    }
    void Traps(const FRoom* Map,FRandomStream& R)
    {
        for(int J=0;J<Count;++J)
        {
            auto& Zone=Zones[J];
            const I Base=Map[J].Base;
            if((Base!=I::Fire && Base!=I::Axe) || Rounds<Zone.NextTrap || !Living(true,J))continue;
            Zone.Fuse=0.;
            if(Court::Active())
            {
                double Earliest=TNumericLimits<double>::Max();
                for(const auto& U:Units)if(U.Alive() && U.Human() && U.CellId==J)
                    Earliest=FMath::Min(Earliest,U.Crossing());
                Zone.Fuse=Earliest;
            }
            if(Zone.Fuse<=0.)Zone.Flash=.53;
            if(Base==I::Fire)
            {
                Say(J,TEXT("喷火器   ·   群体火伤"),0xffae67);
                for(auto& U:Units)if(U.Human() && U.CellId==J)Hurt(U,7,R,true,true);
                Zone.NextTrap=Rounds+2;
            }
            else
            {
                int Pick=R.RandRange(1,Living(true,J));
                for(auto& U:Units)if(U.Human() && U.Alive() && U.CellId==J && --Pick==0)
                {
                    if(!U.Bleed && R.RandRange(0,1))U.Bleed=2;
                    Say(J,U.Bleed?TEXT("摆锤斧   ·   流血"):TEXT("摆锤斧   ·   劈砍"));
                    Hurt(U,8,R);break;
                }
                Zone.NextTrap=Rounds+1;
            }
        }
    }
    void Lock()
    {
        int Limits[Count]={};
        for(const auto& U:Units)if(U.Alive())Limits[U.CellId]+=U.Info().Block;
        for(auto& U:Units)if(U.Alive() && U.Human())
        {
            U.Held=Limits[U.CellId]>0;
            if(U.Held)--Limits[U.CellId];
        }
    }
    int Patient(int Healer,FRandomStream& R)const
    {
        const auto& Priest=Units[Healer];
        if(Priest.Type!=EType::Priest || Priest.Heal || Zones[Priest.CellId].Smoke)return -1;
        int Least=MAX_int32,Target=-1,Equal=0;
        for(int J=0;J<Units.Num();++J)
        {
            const auto& U=Units[J];
            if(J==Healer || !U.Human() || !U.Alive() || U.CellId!=Priest.CellId || U.HP>=U.Info().MaxHP/4 || U.HP>Least)continue;
            if(U.HP<Least){Equal=0;Least=U.HP;}
            if(R.RandRange(1,++Equal)==1)Target=J;
        }
        return Target;
    }
    int Opponent(const FUnit& U)const
    {
        if(U.Human() && !U.Held)return -1;
        int Pick=-1;
        for(int J=0;J<Units.Num();++J)
        {
            const auto& Other=Units[J];
            if(Other.CellId!=U.CellId || !Other.Alive() || U.Human()==Other.Human() || (Other.Human() && !Other.Held))continue;
            if(Pick<0 || Other.HP<Units[Pick].HP)Pick=J;
        }
        return Pick;
    }
    void Duel(FRandomStream& R)
    {
        // An initiative band declares each swing before any of its damage is
        // applied. A lethal counterblow at equal speed is thus still possible.
        for(auto& U:Units)if(U.Alive())
        {
            U.Skipped=U.Stun>0;
            if(U.Skipped){--U.Stun;continue;}
            if(Opponent(U)>=0 || U.Type==EType::Priest)
                U.Charge+=Rates[U.Info().Tempo]*(U.Has(Stiff)?3:4)/4;
        }
        struct FStrike {int Source,Target;bool Light;};
        TArray<FStrike> Queue;
        for(int SpeedBand=4;SpeedBand>=0;--SpeedBand)
        {
            for(int Swing=0;Swing<3;++Swing)
            {
                Queue.Reset();
                for(int J=0;J<Units.Num();++J)
                {
                    auto& U=Units[J];
                    if(!U.Alive() || U.Info().Tempo!=SpeedBand || U.Skipped || U.Charge<24)continue;
                    U.Charge-=24;
                    int Target=Patient(J,R);
                    const bool Heal=Target>=0;
                    if(!Heal)Target=Opponent(U);
                    if(Target>=0)Queue.Add({J,Target,Heal});
                }
                for(const auto& Hit:Queue)
                {
                    auto& Attacker=Units[Hit.Source];
                    auto& Victim=Units[Hit.Target];
                    if(!Victim.Alive())
                    {
                        if(Hit.Light)continue;
                        const int NewTarget=Opponent(Attacker);
                        if(NewTarget<0)continue;
                        AttackOne(Attacker,Units[NewTarget],R);
                    }
                    else if(Hit.Light)
                    {
                        const int Restored=Victim.Info().MaxHP/5;
                        Victim.HP=FMath::Min(Victim.Info().MaxHP,Victim.HP+Restored);
                        Attacker.Heal=4;Attacker.Reacted=true;Attacker.Slash=.42;
                        Say(Attacker.CellId,FString::Printf(TEXT("圣光术   +%d"),Restored),0x9beed7);
                    }
                    else AttackOne(Attacker,Victim,R);
                }
            }
        }
    }
    void AttackOne(FUnit& Attacker,FUnit& Victim,FRandomStream& R)
    {
        Attacker.Slash=.42;Attacker.Reacted=true;
        if(Attacker.Human() && Zones[Attacker.CellId].Sand && R.RandRange(0,1))
        {Say(Attacker.CellId,TEXT("扬尘   ·   挥空"));return;}
        const int Value=Attacker.Info().Power;
        const int Before=Victim.HP;
        Hurt(Victim,Attacker.Has(Weak)?Value/2:Value,R,Attacker.Type==EType::Mage);
        Record(Victim.CellId,FString::Printf(TEXT("%s 攻击 %s    −%d   ·   剩余 %d"),
            Attacker.Info().Title,Victim.Info().Title,Before-Victim.HP,Victim.HP));
    }
    void Relocate(FUnit& U,int To)
    {
        U.From=U.CellId;U.Origin=U.Position;U.CellId=To;
        const auto* Link=Court::Active()?Court::Edge(U.From,To):nullptr;
        U.Walk=U.Duration=Link?Link->Length/Court::RoundRun:.55;
        if(Link && Court::Linear())
        {
            U.Through(0,1);
            U.Position=Court::Point(To);
        }
        if(Link)Anim=FMath::Max(Anim,U.Walk);
        U.StepTime=0.;U.Stride=0;U.Held=false;U.Charge=0;
    }
    void ArrangePassage()
    {
        if(!Court::Linear())return;
        for(auto& U:Units)if(U.Alive() && U.Walk>0. && U.From!=U.CellId && U.Walk==U.Duration)
        {
            int N=0,I=0;
            for(const auto& V:Units)
                if(V.Alive() && V.From==U.From && V.CellId==U.CellId && V.Walk>0. && V.Walk==V.Duration)
                {
                    if(&U==&V)I=N;
                    ++N;
                }
            U.Through(I,N);
        }
    }
    void March(const FState& D)
    {
        // Snapshot capacity before movement: later entrants can't borrow slots
        // just vacated by the same group. Passing heroes still took room effects.
        for(auto& U:Units)if(U.Human() && U.Alive() && !U.Skipped && U.CellId!=Dais)
        {
            if(U.Held || U.Reacted)continue;
            U.Stride+=U.Has(Stiff)?3:4;
            const bool Overflow=Defence(U.CellId)>0;
            if(!Overflow && U.Stride<U.Info().Stay*4)continue;
            if(Zones[U.CellId].Seal)continue;
            const auto Route=D.Route(U.CellId);
            if(Route.Num()<2 || Zones[Route[1]].Seal)continue;
            Relocate(U,Route[1]);
        }
        ArrangePassage();
    }
    void Round(const FState& D,const FRoom* Map,FRandomStream& R)
    {
        if(!Active || Units.IsEmpty() || !Units[0].Alive())return;
        ++Rounds;
        const auto Plan=Formation(Event);
        if(Waves<Plan.Num() && (Rounds>=Plan[Waves].Start || !Living(true)))Join();
        Accrue(R);
        Hatch(Map);
        Traps(Map,R);
        Lock();
        Duel(R);
        March(D);
        // New occupants spring a ready trap without waiting for a real-time tick.
        Traps(Map,R);
        if(!Living(true) && Waves<Plan.Num())Join();
        Lock();Arrange();
        for(auto& V:Cooling)if(V>0)--V;
        for(auto& Zone:Zones){if(Zone.Sand)--Zone.Sand;if(Zone.Seal)--Zone.Seal;}
        Anim=Court::Active()?FMath::Max(.86,Anim):.86;
    }
