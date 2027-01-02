    int TreasureCell()const
    {
        for(int I=0;I<Count;++I)if(Data.Rooms[I]==ERoom::Treasure)return I;
        return -1;
    }
    bool Rich()const
    {
        for(int I=0;I<Pub.Raiders();++I)
        {
            const auto& V=Pub.Orders[I];
            if(V.Effect==InnB::Greed || Pub.Profile(V.Role).Bait==InnB::Gold)return true;
        }
        return false;
    }
    bool MayLure(int I)const
    {
        return Planning() && !Pub.Quiet() && Rich() && Data.Open(I) && I!=Gate && I!=Dais &&
            Data.Route(Gate,I,Dais).Num() && Data.Route(I,Dais,Gate).Num();
    }
    void PlanRoad()
    {
        Road=Data.Route();
        if(Lure<0 || Testing || !MayLure(Lure))return;
        auto Before=Data.Route(Gate,Lure,Dais);
        auto After=Data.Route(Lure,Dais,Gate);
        Before.Pop();Before.Append(After);Road=MoveTemp(Before);
    }
    void CallLure()
    {
        if(!Planning())return;
        if(Lure==Focus && Lure>=0){++Data.Gold;Lure=-1;Note(TEXT("收回金袋    +1 金币"));}
        else if(MayLure(Focus) && (Lure>=0 || Data.Gold))
        {
            if(Lure<0)--Data.Gold;
            Lure=Focus;Note(TEXT("贪财的勇者会带队追着金袋走。"));Bell=0;
        }
        PlanRoad();Focus=-1;
    }
    void BattleShop(EDeal Act)
    {
        if(!Planning() || Desk!=EPlace::Palace)return;
        if(Act==EDeal::Heal && Data.Souls && Data.HP<HpMax)
        {--Data.Souls;Data.HP=FMath::Min(HpMax,Data.HP+14);Note(TEXT("王座生命已恢复。"));}
        else if(Act==EDeal::BuyMist && Data.Souls)
        {--Data.Souls;++Pub.Qty[InnB::Mist];Note(TEXT("迷雾 +1    让入侵队伍停步 4 秒。"));}
        else if(Act==EDeal::BuyFire && Data.Souls>=2)
        {Data.Souls-=2;++Data.Qty(EItem::Fire);Note(TEXT("喷火陷阱 +1"));}
        else if(Act==EDeal::BuyCoffer && Data.Gold>=2 && TreasureCell()<0 && !Have(EItem::Coffer))
        {Data.Gold-=2;++Data.Qty(EItem::Coffer);Note(TEXT("宝箱 +1    拖入一间空房。"));}
        else return;
        Bag=EBag::Castle;Bell=1;
    }
    void PrepareNight()
    {
        Bag=EBag::Castle;PlanRoad();ResetRaid();Focus=Profile=-1;Desk=EPlace::None;
    }
    void GatherParty()
    {
        for(auto& P:RaidGuest)P=FInvader{};
        for(int I=0;I<Pub.Raiders();++I)
        {
            const auto& O=Pub.Orders[I];
            const auto& V=Pub.Profile(O.Role);
            int Actor=O.Role==0?A:O.Role==2?C:B;
            if(RaidGuest[Actor].Slot>=0)for(int J=0;J<3;++J)if(RaidGuest[J].Slot<0){Actor=J;break;}
            auto& T=RaidGuest[Actor];
            T.Slot=I;T.Role=O.Role;T.Memory=Pub.Guild.KnownFire[O.Role];T.Effect=O.Effect;
            T.HP=V.Hp+4+(O.Paid && O.Want==InnB::Potion?3:0)+(Pub.Crusade()?4:0)+FMath::Min(10,Data.Threat/10*2);
            T.Damage=V.Atk+(Pub.Crusade()?1:0)+FMath::Min(3,Data.Threat/20);
            if(O.Paid && O.Want==InnB::Sword){T.Blade=O.Special;T.Damage+=O.Special?2:1;}
            if(O.Paid && O.Want==InnB::Coat){T.Buckle=O.Special;T.Armour=O.Special?2:1;}
            auto& H=Heroes[Actor];H.Present=true;H.HP=T.HP;H.Sanity=Actor==C?5:-1;
            H.At=Court::Active()?Court::Entry(1.,Lane(Actor)):Cell(Gate)+V2(Lane(Actor),0);H.Turn=Court::Active()?-90:90;H.Potion=T.Memory>=0;
        }
    }
    int FullLife(int I)const{return RaidActive() && I>=0 && I<3?FMath::Max(1,RaidGuest[I].HP):Life(I);}
    int Power(int I)const{return RaidActive() && I>=0 && I<3?RaidGuest[I].Damage:Attack(I);}
    int SlimePower()const{return Live && !Testing?4+Pub.SlimeLevel:5;}
    void BeginNight()
    {
        if(!Planning() || Panel() || !DoneForDay() || Pub.Quiet())return;
        PlanRoad();
        if(Road.Num()<2){Note(TEXT("先打通入口和王座之间的道路。"));return;}
        BeforeNight=Pub;Ward=Data;RetryLure=Lure;
        Night=FNightBook{};QuietNight=GotLoot=false;
        ResetRaid();GatherParty();EntryTime=1.3;MistUses=ImpUses=0;ImpLeft=MistLeft=0;
        Bag=EBag::Shut;Speed=UserRate;Bell=3;SetBeat(EBeat::March);
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion defence day=%d party=%d rooms=%d lure=%d"),Pub.Day,Pub.Raiders(),Road.Num(),Lure);
    }
    void NightSkill(EDeal Act)
    {
        if(!RaidActive() || !Combat() || !CountAlive(true))return;
        if(Act==EDeal::ThrowMist && Pub.Qty[InnB::Mist]>0 && !MistUses)
        {
            --Pub.Qty[InnB::Mist];++MistUses;MistLeft=4.;Bell=6;
            for(int I=0;I<3;++I)if(Heroes[I].Forward())Harm(I,3);
            Note(TEXT("迷雾    全队 −3 生命，停步 4 秒。"));
        }
        if(Act==EDeal::Ambush && Pub.Qty[InnB::Imp]>0 && !ImpUses)
        {
            for(int I=0;I<3;++I)if(Heroes[I].Forward())
            {
                --Pub.Qty[InnB::Imp];++ImpUses;Night.Gold+=2;Bell=4;
                ImpTarget=Heroes[I].At;ImpLeft=1.25;
                Harm(I,5);Note(TEXT("小恶魔伏击    伤害 5，夺回 2 金币。"));break;
            }
        }
    }
    void TurnBack(int I,bool Treasure)
    {
        auto& H=Heroes[I];auto& T=RaidGuest[I];
        if(!H.Forward())return;
        H.Flee=true;H.Shield=false;H.Turn+=180.;T.Retreat=Along;T.Loot=Treasure;
        if(Treasure)
        {
            ++Night.Bags;Pop(H.At,TEXT("带宝返乡"),0xffcb65,243);
            Note(TEXT("勇者找到了宝箱。带宝返乡会给工会涨名望。"),3.);
        }
        else{H.Sanity=0;Pop(H.At,TEXT("理智归零"),0x8acfff,253);}
    }
    void RetreatParty(double Dt)
    {
        for(int I=0;I<3;++I)
        {
            auto& H=Heroes[I];if(!H.Alive() || !H.Flee)continue;
            auto& T=RaidGuest[I];T.Retreat=FMath::Max(Court::Active()?-800.:-160.,T.Retreat-Dt*(Court::Active()?Court::Run:232.));
            const V2 Prev=H.At;H.At=(Court::Active() || T.Retreat>=0)?AlongRoad(T.Retreat,I):Cell(Gate)+V2(Lane(I),T.Retreat);
            H.Turn=Angle(H.At-Prev);
            if(T.Retreat<=(Court::Active()?-799.99:-159.99))
            {
                H.Gone=true;++Result.Escaped;
                if(T.Loot){Night.Reputation+=2;++Pub.Guild.RichReturns;Pub.BonusGuest=1;}
                else ++Night.Staff;
            }
        }
    }
    void MeetRoom(int I,int Id)
    {
        auto& H=Heroes[I];auto& Inv=RaidGuest[I];
        if(!H.Forward())return;
        const auto R=Data.Rooms[Id];
        if(R==ERoom::Treasure)
        {
            Data.Rooms[Id]=ERoom::Floor;TurnBack(I,true);Bell=1;return;
        }
        if(Inv.Effect==InnB::Greed && Id==Lure)
        {
            H.Blind=4.;Pop(H.At,TEXT("贪婪剂生效"),0xffbf6b,281);Inv.Effect=-1;
        }
        if(R.Slime() && Inv.Effect==InnB::Dizzy)
        {
            H.Blind=5.;Pop(H.At,TEXT("眩晕剂生效"),0xc69aff,272);Inv.Effect=-1;
        }
        if(H.Potion && Id==Inv.Memory)
        {
            H.Potion=false;
            if(R.Fire())H.Shield=true;
            else Pop(H.At,TEXT("抗火药扑空"),0xc58aff,252);
        }
        if(R.Fire())Pub.Guild.KnownFire[Inv.Role]=Id;
    }
    void TakeSalvage(int I)
    {
        auto& Fighter=RaidGuest[I];
        Pub.Defeated|=1<<Fighter.Role;
        if(I==A)++Night.Sword;
        else if(I==B)++Night.Mail;
        else ++Night.Staff;
        if(I!=C && Heroes[C].Forward())TurnBack(C,false);
    }
    void FightAgain(bool Change)
    {
        if(!Live || Beat!=EBeat::Results || Result.Won)return;
        Data=Ward;Pub=BeforeNight;Lure=RetryLure;
        SetBeat(EBeat::Castle);PrepareNight();
        if(!Change)BeginNight();
    }
    void TallyNight(bool Peace)
    {
        if(GotLoot)return;
        QuietNight=Peace;
        if(Peace)
        {
            Night=FNightBook{};Result=FResult{};Result.Won=true;Ward=Data;
        }
        Night.Damage=FMath::Max(0,Ward.HP-Data.HP);
        if(Result.Won)
        {
            Result.Coin=4*Result.Kills+Night.Gold;
            Result.Souls=Result.Kills;
            Result.Threat=FMath::Max(-Data.Threat,Peace?-8:Result.Kills*3-Night.Bags*2);
            Pub.Qty[InnB::WornSword]+=Night.Sword;Pub.Qty[InnB::WornCoat]+=Night.Mail;
            Data.Qty(EItem::Staff)+=Night.Staff;
            Data.Gold+=Result.Coin;Data.Souls+=Result.Souls;Data.Threat+=Result.Threat;
            Pub.Fame+=Night.Reputation;
            if(!Peace)++Pub.Guild.Wins;
            const auto Header=QuietNight?TEXT("今夜休整"):Night.Bags?TEXT("带宝返乡，工会名望 +2"):TEXT("王座守住了");
            Pub.Guild.Add({Pub.Day,-1,-1,InnB::Medal,Header,
                FString::Printf(TEXT("售出 %d 单，击退 %d 人，%d 人撤离。"),Pub.Sales,Result.Kills,Result.Escaped)});
            CrownedToday=!WonGuild && Pub.Fame>=30 && Pub.Day>=7;
            WonGuild|=CrownedToday;GotLoot=true;
        }
        Bag=EBag::Shut;SetBeat(EBeat::Results);Speed=1;Bell=Result.Won?1:5;
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion settlement day=%d won=%d killed=%d escaped=%d chests=%d hp=%d fame=%d"),
            Pub.Day,Result.Won,Result.Kills,Result.Escaped,Night.Bags,Data.HP,Pub.Fame);
    }
    void NextBusiness()
    {
        if(!Live || Beat!=EBeat::Results || !GotLoot || !Result.Won)return;
        Data.HP=FMath::Min(HpMax,Data.HP+(QuietNight?10:5));++Pub.Day;
        Lure=-1;Destination=EBeat::Free;SetBeat(EBeat::Crossing);Floats.Reset();ResetRaid();
        EndDay=true;
    }
    void GuildAction(EDeal Act)
    {
        if(!Fusion())return;
        if(int(Act)>=0x10000){CampaignAction(int(Act));return;}
        if(Act==EDeal::StartInn && Beat==EBeat::Book){BeginBusiness(true);return;}
        if(Act==EDeal::Continue && Beat==EBeat::Book){ResumeBusiness();return;}
        if(!Live || Menu || WantReset)return;
        if(Act==EDeal::Close){CloseDesk();return;}
        if(Act>=EDeal::Order && Act<=EDeal::Palace){AskFor(ShopPlace(Act));return;}
        if(Act==EDeal::OpenCastle && (Trading() || Planning()) && CanTransfer())
        {Travel();return;}
        if(Act==EDeal::FinishDay && Trading() && Pub.Quiet() && DoneForDay())
        {CloseDesk();TallyNight(true);return;}
        if(Act==EDeal::Raid){BeginNight();return;}
        if(Act==EDeal::Retry || Act==EDeal::RetryPlan){FightAgain(Act==EDeal::RetryPlan);return;}
        if(Act==EDeal::Pin){CallLure();return;}
        if(Act==EDeal::Claim){NextBusiness();return;}
        if(Planning()){BattleShop(Act);return;}
        if(Combat()){NightSkill(Act);return;}
        GrowShop(Act);
    }
