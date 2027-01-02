    bool ValidTarget(I Id,int Room)const
    {
        if(!Active || Room<0 || Room>=Count)return false;
        if(Id==I::Goblins || Id==I::Knight)return GroupsAt(Room)<2;
        if(Id==I::Smoke)return !Zones[Room].Smoke;
        if(Id==I::Acid)return !Zones[Room].Acid;
        if(Id==I::Chain)return !Zones[Room].Seal;
        if(Id==I::Bomb)return Living(true,Room)>0;
        if(Id==I::Holy)return Living(true,Room)+Living(false,Room)>0;
        return false;
    }
    bool Deploy(I Id,int Room,FRandomStream& R)
    {
        if(!ValidTarget(Id,Room) || Id==I::Holy)return false;
        auto& Zone=Zones[Room];
        if(Id==I::Goblins || Id==I::Knight)
        {
            const int Gang=Groups.Add({Id,Room});
            if(Id==I::Goblins)
            {
                for(int J=0;J<4;++J)
                {
                    auto& U=Spawn(EType::Assassin,Room,Gang);
                    const V2 Edge(J%2?269.:-269.,J<2?145.:-145.);
                    U.Origin=Court::Active()?Court::Formation(Room,Edge):Cell(Room)+Vault::Ledger(Edge);
                    U.Walk=.55;
                }
            }
            else Spawn(EType::Knight,Room,Gang);
            Lock();Arrange();
        }
        else if(Id==I::Chain)Zone.Seal=4;
        else if(Id==I::Smoke)Zone.Smoke=true;
        else if(Id==I::Acid)Zone.Acid=true;
        else if(Id==I::Bomb)
        {
            Zone.Flash=.53;
            for(auto& U:Units)if(U.CellId==Room && U.Human())Hurt(U,5,R,true,true);
        }
        Say(Room,Name(Id),0x96dded);return true;
    }
    bool Bless(int Target,FRandomStream& R)
    {
        if(!Active || !Units.IsValidIndex(Target) || !Units[Target].Alive())return false;
        auto& U=Units[Target];
        if(U.Human())
        {
            U.HP+=(U.Info().MaxHP-U.HP)/2;U.Curse=U.Bleed=U.Stun=0;U.Status=0;
            Say(U.CellId,TEXT("圣水   ·   治疗与驱散"));
        }
        else
        {
            Hurt(U,20,R,true);Say(U.CellId,TEXT("圣水   ·   神圣伤害 20"));
        }
        return true;
    }
    bool Trigger(const FState& D,FRoom* Map,int Room,FRandomStream& R)
    {
        if(!Active || !D.Open(Room) || !Living(true,Room))return false;
        auto& F=Map[Room];
        if(F.Used || F.Extra==I::None)return false;
        F.Used=true;Zones[Room].Spring=.74;
        if(F.Extra==I::Rocks)
        {
            for(auto& U:Units)if(U.Human() && U.CellId==Room && U.Alive())
            {
                Hurt(U,12,R);if(!U.Stun)U.Stun=2;
            }
            Say(Room,TEXT("落石   ·   群体眩晕"));
        }
        else
        {
            const int Next=Court::Compass(Room,F.Direction);
            const bool Clear=D.Open(Next) && !D.Shuttered(Room,Next) &&
                             !Zones[Room].Seal && !Zones[Next].Seal;
            TArray<int> Pool;
            for(int J=0;J<Units.Num();++J)if(Units[J].Human() && Units[J].CellId==Room && Units[J].Alive())Pool.Add(J);
            for(int K=0;K<3 && !Pool.IsEmpty();++K)
            {
                const int Choice=R.RandRange(0,Pool.Num()-1);
                auto& U=Units[Pool[Choice]];
                if(Clear)Relocate(U,Next);else if(!U.Stun)U.Stun=2;
                Pool.RemoveAtSwap(Choice);
            }
            Say(Room,Clear?TEXT("悬木   ·   击退"):TEXT("悬木   ·   撞墙眩晕"));
            if(Clear){ArrangePassage();Traps(Map,R);}
        }
        Zones[Room].Flash=.35;Lock();Arrange();return true;
    }
    bool Cast(EOrder Kind,int Target,FRoom* Map,FRandomStream& R)
    {
        const int Key=int(Kind);
        if(!Active || Key<0 || Key>=3 || Cooling[Key])return false;
        if(Kind==EOrder::Claw)
        {
            if(!Units.IsValidIndex(Target))return false;
            auto& U=Units[Target];
            if(!U.Human() || !U.Alive())return false;
            if(!U.Curse)U.Curse=5;
            Hurt(U,10,R,true);Say(U.CellId,TEXT("诅咒之爪   ·   10"),0xe8b7ff);
        }
        else
        {
            if(Target<0 || Target>=Count)return false;
            if(Kind==EOrder::Sand){Zones[Target].Sand=4;Say(Target,TEXT("扬尘   ·   4 回合"));}
            else
            {
                if(!Map[Target].Used || Map[Target].Extra==I::None || Spent>=2)return false;
                Map[Target].Used=false;++Spent;Say(Target,TEXT("加盖已重新就绪"));
            }
        }
        Cooling[Key]=Kind==EOrder::Reload?2:8;return true;
    }
    void Finish(FState& D,TArray<FRecovery>& Recovery,FRandomStream& R)
    {
        if(!Active)return;
        Active=Auto=false;
        for(int J=0;J<Groups.Num();++J)
        {
            const I Id=Groups[J].Id;
            ++D.Qty(Id);
            if(!AliveGroup(J))Recovery.Add({Id,Id==I::Knight?2:1});
        }
        D.HP=Units[0].HP;
        if(!D.HP)return;
        D.HP=FMath::Min(RoyalHP,D.HP+RoyalHP/10);
        if(Event==EEvent::Alchemists)for(int J=0;J<5;++J)
        {
            const int Roll=R.RandRange(1,100);
            Loot.Add(Roll<=35?I::Smoke:Roll<=70?I::Acid:I::Holy);
        }
        D.Gold+=Coins;D.Souls+=Souls;
        for(I Id:Loot)++D.Qty(Id);
    }
