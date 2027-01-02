    // Party movement, damage and retreat run in simulation seconds. Hit freeze
    // suspends the exact current attack clocks, including any leftover cooldown.
    void ResetRaid()
    {
        ResetWaves();
        TrialRoom=WatchRoom=-1;TrialHold=0.;
        for(auto& H:Heroes)H=FHero{};
        for(int I=0;I<Count;++I)
        {
            Monster[I]=Data.Rooms[I].Slime()?40:0;
            Jets[I]=Bounce[I]=0.;
        }
        Result=FResult{};Floats.Reset();Clash=-1;RoomIndex=0;Seen=false;
        Drank=HasStaff=false;
        Cooldown=Dust=KingHit=KingStrike=EntryTime=Along=RunBack=EnemyClock=DefenderClock=0.;
        Speed=Live?UserRate:1;
    }
    void Spawn(bool Again)
    {
        ResetRaid();
        for(int I=0;I<3;++I)
        {
            if(!Testing && I!=A && I!=(Inn() || Again?C:B))continue;
            auto& H=Heroes[I];H.Present=true;H.HP=Life(I);H.Sanity=I==C?5:-1;
            H.Potion=Again && !Testing && Data.Anchor && I==A;
            H.Weak=Again && Chapter() && !Testing && I==A && Accepted(A,EItem::WeakAle);
            H.At=Inn()?(Fusion()?V2(I==A?-49:49,-523):V2(I==A?-80:80,623)):Court::Active()?Court::Entry(0.,Lane(I)):Cell(Gate)+V2(Lane(I),-161);
        }
    }
    double Lane(int I)const
    {
        return (Testing || Live)?(1-I)*88.:(I==A?62.:-62.);
    }
    // Stagger the second traveller along the same measured line. In
    // particular a pair marching west should not share a silhouette or
    // touch the pressure plate on the very same frame. Keep their pace.
    double EscortDistance(int I,double Travel)const
    {
        if(I==A || Testing || Live || I<0 || I>2)return Travel;
        return FMath::Max(-800.,Travel-94.);
    }
    int CountAlive(bool OnlyForward=false)const
    {
        int N=0;for(const auto& H:Heroes)if(OnlyForward?H.Forward():H.Alive())++N;
        return N;
    }
    void SetTime(int Value)
    {
        if(Beat==EBeat::Pause && Value==0){Speed=0;SetBeat(EBeat::Inspect);}
        else if(Beat==EBeat::Play && Value==1){Speed=1;SetBeat(EBeat::Ready);}
        else if(CanTime())
        {
            Speed=Value;
            if(Fusion() && Value>0)
            {
                UserRate=Value;
                if(RaidActive())Profile=-1;
            }
        }
    }
    void Watch(int I)
    {
        if(Beat==EBeat::Inspect && (I==A || I==B))Seen=true;
        if(Beat==EBeat::Inspect && Seen && I!=A && I!=B)SetBeat(EBeat::Play);
    }
    void StartBattle()
    {
        if(!(Beat==EBeat::Ready || Beat==EBeat::ReadyAgain || Beat==EBeat::Sandbox))return;
        if(Chapter() && (Modal() || Data.Summoned)){Note(TEXT("请先恭送大大魔王。"));return;}
        ShowPath=false;
        if(Chapter() && Testing){StartWaves();return;}
        const int Selected=Testing && CanDress(RoomView)?RoomView:-1;
        auto Path=Data.Route();
        if(Selected>=0 && !Path.Contains(Selected))Path=Data.Route(Gate,Selected);
        if(Path.Num()<2){Note(TEXT("道路没有连通，请先修复房间。"));return;}
        Road=MoveTemp(Path);
        if(Testing){BeforeTest=Data;Spawn(false);EntryTime=1.3;}
        for(int I=0;I<3;++I)if(Heroes[I].Present)Heroes[I].At=Court::Active()?Court::Entry(1.+EscortDistance(I,0.)/800.,Lane(I)):Cell(Gate)+V2(Lane(I),0);
        if(Chapter())
        {
            // Both authored boards have exactly one corridor. Draw separately
            // even here, and reserve the shared spline for that forced path.
            for(auto& H:Heroes)if(H.Present)
            {
                H.Itinerary=Explore(Data,PathRoll);
                UE_LOG(LogGuildTrial,Verbose,TEXT("Flow journey | personal route of %d rooms"),H.Itinerary.Num());
            }
        }
        if(Selected>=0)BeginTrial(Selected);
        Bag=EBag::Shut;Speed=FMath::Max(Speed,1);Bell=3;
        SetBeat(EBeat::March);
    }
    V2 AlongRoad(double Distance,int I)const
    {
        const auto& Trail=I>=0 && I<3 && Heroes[I].Itinerary.Num()?Heroes[I].Itinerary:Road;
        if(Court::Active())return Court::Follow(Trail,EscortDistance(I,Distance),Lane(I));
        if(Trail.Num()<2)return Cell(Gate);
        const double T=FMath::Clamp(Distance/Side,0.,double(Trail.Num()-1));
        const int K=FMath::Min(FMath::FloorToInt(T),Trail.Num()-2);
        const V2 D=Cell(Trail[K+1])-Cell(Trail[K]);
        if(Vault::Enabled())
        {
            const double F=T-K,L=Lane(I);
            V2 P=Vault::Walk(Trail[K],Trail[K+1],F,L);
            // Come out of the gateway in the same order we entered it, then
            // gently turn the formation only in the middle of a clear room.
            const V2 In=K?Vault::Walk(Trail[K-1],Trail[K],1.,L):Cell(Gate)+V2(L*.73*Side/Vault::PitchX,0.);
            const V2 Joint=Vault::Walk(Trail[K],Trail[K+1],0.,L);
            P+=(In-Joint)*(1.-Vault::Smooth(F/.27));
            // Clear the jambs before spreading out in front of the defender.
            const int To=Trail[K+1];
            if(F>.578 && (To==Dais || Data.Rooms[To].Slime()))
            {
                const V2 Back=(Cell(Trail[K])-Cell(To)).GetSafeNormal();
                const V2 Tangent(Back.Y,-Back.X);
                const V2 Enemy=To==Dais?-Back*74.:Vault::Guard();
                const V2 FaceOff=Enemy+Back*137.+Tangent*L*.88;
                const double Blend=Vault::Smooth((F-.578)/.135)*(1.-Vault::Smooth((F-.737)/.263));
                P=FMath::Lerp(P,Cell(To)+Vault::Ledger(FaceOff),Blend);
            }
            return P;
        }
        // Rotate lanes around a corner over the last metre. The three silhouettes
        // remain separated even when viewed from directly above the entry.
        V2 N(D.Y/Side,-D.X/Side);
        if(K+2<Trail.Num() && T-K>.70)
        {
            const V2 Next=Cell(Trail[K+2])-Cell(Trail[K+1]);
            N=FMath::Lerp(N,V2(Next.Y/Side,-Next.X/Side),((T-K)-.7)/.3).GetSafeNormal();
        }
        if(K==0 && D.X>0 && T<.30)N=FMath::Lerp(V2(1,0),N,T/.30).GetSafeNormal();
        // Stagger along the eastbound corridor. A helmet, the mage's hat
        // and their damage numbers would otherwise occupy the same pixels.
        const V2 Formation(N.X-N.Y*.93,-N.Y);
        return Cell(Trail[K])+D*(T-K)+Formation*Lane(I);
    }
    static double Angle(V2 D){return FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));}
    void MoveParty()
    {
        for(int I=0;I<3;++I)
        {
            auto& H=Heroes[I];if(!H.Forward())continue;
            H.At=AlongRoad(Along,I);
            const V2 Ahead=AlongRoad(Along+3,I)-H.At;
            H.Turn=Angle(Vault::Enabled()?Vault::Site(Ahead):Ahead);
        }
    }
    void Defeat(int I)
    {
        auto& H=Heroes[I];H.HP=0;H.Shield=false;H.Fall=.001;++Result.Kills;
        if(TrialRoom>=0)FallenAt[I]=Along;
        if(RaidActive()){TakeSalvage(I);return;}
        if(I==C || !Heroes[C].Forward())return;
        auto& Mage=Heroes[C];
        if(Chapter() && CellAt(H.At)!=CellAt(Mage.At))return;
        Mage.Sanity=0;Mage.Flee=true;Mage.Shield=false;
        RunBack=Along;StaffPoint=Mage.At;HasStaff=true;Mage.Turn+=180.;
        Pop(Mage.At,TEXT("−5  理智"),0x74cfff,245);
        if(!Testing){SetBeat(EBeat::Panic);Speed=0;Bell=5;}
        else Note(TEXT("法师目睹了同伴倒下，理智归零，开始逃离。"));
    }
    void Harm(int I,int Amount)
    {
        auto& H=Heroes[I];
        if(!H.Alive())return;
        H.HP=FMath::Max(0,H.HP-Amount);H.Hurt=.32;
        Pop(H.At,FString::Printf(TEXT("−%d"),Amount),0xff9879,I==C?371.:340.);
        if(H.HP==0)Defeat(I);
    }
    void CrossDoors()
    {
        // Each actor crosses the door in its own time. In particular the two
        // bursts in the first raid are not collapsed into one party damage event.
        for(int I=0;I<3;++I)
        {
            auto& H=Heroes[I];if(!H.Forward())continue;
            const int CellId=CellAt(H.At);
            if(!Data.Open(CellId) || (TrialRoom>=0 && CellId!=TrialRoom))continue;
            if(CellId!=OldTrap && (H.Visited & (1<<OldTrap))!=0)H.Shield=false;
            const uint16 Mark=uint16(1<<CellId);
            if((H.Visited & Mark)!=0)continue;
            if(Court::Active() && Data.Rooms[CellId].Fire() &&
               !Court::InsideTrigger(H.Itinerary.Num()?H.Itinerary:Road,CellId,EscortDistance(I,Along)))continue;
            H.Visited|=Mark;
            if(RaidActive())MeetRoom(I,CellId);
            if(!Data.Rooms[CellId].Fire())continue;
            Jets[CellId]=1.05;Bell=4;
            UE_LOG(LogGuildTrial,Display,TEXT("Flow01 fire actor=%d room=%d hpBefore=%d immune=%d"),I,CellId,H.HP,H.Shield);
            if(H.Shield)
            {
                H.Shield=false;Pop(H.At,TEXT("火焰免疫"),0x98ebef,340.);
            }
            else Harm(I,10);
        }
    }
    void Cast()
    {
        if(!CanCast())return;
        for(auto& H:Heroes)if(H.Forward() && (!Chapter() || CellAt(H.At)==Dais))H.Blind=3.;
        for(auto& Unit:Invaders)if(Unit.H.Forward() && Unit.Room==Dais)Unit.H.Blind=3.;
        Cooldown=10.;Dust=1.12;Bell=6;
        if(Beat==EBeat::Ash){SetBeat(EBeat::March);Speed=1;}
        Note(TEXT("撒灰命中    致盲 3 秒"),1.6);
    }
    void Fight(double Dt)
    {
        if(!CountAlive(true))return;
        const bool IsKing=Clash==Dais;
        DefenderClock+=Dt;EnemyClock+=Dt;
        if(DefenderClock>=1.-1.e-6)
        {
            DefenderClock-=1.;
            // Metal is first in the priority list. The slime gets the bonus,
            // the king does not. Damage is never changed to force a tutorial win.
            for(int I:{A,B,C})if(Heroes[I].Forward())
            {
                if(IsKing)KingStrike=.38;
                else Bounce[Clash]=.42;
                const int Hit=IsKing?5:SlimePower()*(I==A?2:1);
                const int Guard=RaidActive()?RaidGuest[I].Armour:0;
                Harm(I,FMath::Max(1,Hit-Guard));
                break;
            }
        }
        if(Held() || EnemyClock<AttackInterval-1.e-6)return;
        EnemyClock-=AttackInterval;
        for(int I=0;I<3;++I)
        {
            auto& H=Heroes[I];if(!H.Forward())continue;
            H.Swing=.39;
            if(H.Blind>1.e-6){++Result.Blocks;Pop(H.At,TEXT("未命中"),0xefe2ff,340.);continue;}
            const double Hit=Chapter()?H.Power(I):Power(I);
            if(IsKing)Data.HP=FMath::Max(0,Data.HP-FMath::RoundToInt(Hit));
            else Monster[Clash]=FMath::Max(0.,Monster[Clash]-Hit);
            if(RaidActive())
            {
                auto& T=RaidGuest[I];
                if(!T.Spent && (T.Blade || T.Buckle))
                {
                    T.Spent=true;
                    if(T.Blade)T.Damage=FMath::Max(1,T.Damage-4);
                    if(T.Buckle)T.Armour=-1;
                    Pop(H.At,T.Blade?TEXT("薄刃断裂"):TEXT("甲扣脱落"),0xffcd70,263);
                }
            }
            const V2 Point=Cell(Clash)+V2(IsKing?68.:48.,I*31.-20.);
            Pop(Point,FString::Printf(TEXT("−%g"),Hit),0xff9a7b,158.+(I*32));
            if(IsKing)
            {
                KingHit=.36;
                if(!Testing && !Second && !ShowHP)
                {
                    ShowHP=true;Speed=0;Bell=6;SetBeat(EBeat::Ash);return;
                }
            }
            if(IsKing?Data.HP<=0:Monster[Clash]<=0.){Clash=-1;break;}
        }
    }
    void EndRaid()
    {
        Result.Won=Data.HP>0;
        if(RaidActive()){TallyNight(false);return;}
        if(Testing)
        {
            if(TrialRoom>=0)
            {
                UE_LOG(LogGuildTrial,Display,TEXT("Frostgate drill room=%d preset=%d defeated=%d withdrew=%d passed=%d defenderHP=%d"),
                    TrialRoom,int(Data.Rooms[TrialRoom].Preset()),Result.Kills,Result.Escaped,3-Result.Kills-Result.Escaped,int(Monster[TrialRoom]));
                Road=BeforeTest.Route();
            }
            Data=BeforeTest;
            if(Chapter()){RaidCharge();Invaders.Reset();Road=Data.Route();}
            for(int I=0;I<Count;++I){Monster[I]=Data.Rooms[I].Slime()?40:0;Jets[I]=Bounce[I]=0.;}
            for(auto& H:Heroes)H=FHero{};
            Floats.Reset();Clash=-1;HasStaff=false;Dust=Cooldown=KingHit=KingStrike=0;
            Speed=1;SetBeat(EBeat::TestEnd);Bell=Result.Won?1:5;
            return;
        }
        if(Chapter())RaidCharge();
        Result.Coin=Second?15:20;Result.Souls=1;Result.Threat=Second && Result.Escaped?10:0;
        Speed=1;SetBeat(EBeat::Defeated);
    }
    bool PickingUp()const
    {
        return (Beat==EBeat::Defeated && !Second) || Beat==EBeat::Gather;
    }
    double PickupTravel()const
    {
        if(!PickingUp())return 0.;
        const double T=FMath::Clamp((Age-(Second?1.32:2.17))/.84,0.,1.);
        return T*T*(3.-2.*T);
    }
    void CollectLoot()
    {
        Data.Gold+=Result.Coin;Data.Souls+=Result.Souls;Data.Threat+=Result.Threat;
        if(Second){++Data.Qty(EItem::Mail);++Data.Qty(EItem::Staff);HasStaff=false;}
        else {++Data.Qty(EItem::Sword);if(Chapter())++Data.Qty(EItem::WeakPotion);}
        HasChest=true;Bag=Chapter()?EBag::Inn:EBag::Chest;Bell=1;
        for(auto& H:Heroes)H.Gone=true;
    }
    void Dismiss()
    {
        if(Beat==EBeat::TestEnd)
        {
            ResetRaid();Bag=EBag::Castle;SetBeat(EBeat::Sandbox);return;
        }
        if(Beat!=EBeat::Results)return;
        if(Live){NextBusiness();return;}
        Data.HP=FMath::Min(HpMax,Data.HP+HpMax/10);
        if(Second){SetBeat(EBeat::Gather);Endless=true;}
        else SetBeat(EBeat::ToInn);
    }
    void AdvanceRaid(double Dt)
    {
        if(Chapter() && Testing){AdvanceWaves(Dt);return;}
        if(TrialFinished(Dt))return;
        if(RaidActive())
        {
            ImpLeft=FMath::Max(0.,ImpLeft-Dt);
            RetreatParty(Dt);
            if(MistLeft>0 && CountAlive(true))
            {
                MistLeft=FMath::Max(0.,MistLeft-Dt);
                return;
            }
        }
        else if(Heroes[C].Flee && !Heroes[C].Gone)
        {
            RunBack=FMath::Max(Court::Active()?-800.:-160.,RunBack-Dt*(Court::Active()?Court::Run:182.));
            auto& H=Heroes[C];
            const V2 Prev=H.At;
            H.At=(Court::Active() || RunBack>=0)?AlongRoad(RunBack,C):Cell(Gate)+V2(Lane(C),RunBack);
            H.Turn=Angle(H.At-Prev);
            if(RunBack<=(Court::Active()?-799.99:-159.99)){H.Gone=true;++Result.Escaped;}
        }
        if(Clash>=0)Fight(Dt);
        else if(CountAlive(true) && RoomIndex<Road.Num())
        {
            // Stop just short of the remembered door only after the previous
            // room is clear. Drink once even if its contents have changed.
            const int Here=Road[RoomIndex];
            const double NextDoor=Court::Active()?Court::Door(Road,RoomIndex):(RoomIndex+.5)*Side;
            const bool Danger=(Here==Dais || Monster[Here]>0);
            const double Engage=Court::Active()?Court::Stand(Road,RoomIndex):RoomIndex*Side-(Testing || Live?109.:126.);
            const bool Potion=!Live && Heroes[A].Forward() && Heroes[A].Potion && !Drank &&
                Road.IsValidIndex(RoomIndex+1) && Road[RoomIndex+1]==OldTrap;
            const double Stop=Danger?Engage:Potion?NextDoor-94.:NextDoor;
            Along=FMath::Min(Stop,Along+Dt*(Court::Active()?Court::Pace:MarchSpeed));
            MoveParty();CrossDoors();
            if(Along>=Stop-1.e-5)
            {
                if(Danger)
                {
                    Clash=Here;EnemyClock=DefenderClock=0.;
                    for(auto& H:Heroes)if(H.Forward())
                    {
                        const V2 Toward=(Court::Active()?Court::Nest(Here):Cell(Here))-H.At;
                        H.Turn=Angle(Vault::Enabled()?Vault::Site(Toward)+(Here==Dais?V2::ZeroVector:Vault::Guard()):Toward);
                    }
                }
                else if(Potion)
                {
                    Heroes[A].Shield=true;Heroes[A].Potion=false;
                    Drank=true;SetBeat(EBeat::Drink);Bell=0;return;
                }
                else if(Road.IsValidIndex(RoomIndex+1))++RoomIndex;
            }
        }
        if(CheckTrialDoor())return;
        if(!Held() && (!CountAlive() || Data.HP<=0))EndRaid();
    }
    void MoveGuests(double Dt)
    {
        EntryTime+=Dt;
        const double T=FMath::Min(1.,EntryTime/(Inn()?4.2:Court::Active()?800./Court::Pace:1.4));
        for(int I=0;I<3;++I)
        {
            auto& H=Heroes[I];if(!H.Present)continue;
            if(Inn())
            {
                const double S=I==A?-1.:1.;
                // Follow the centre aisle; split before reaching the inner table.
                if(Fusion())
                {
                    const V2 Start(S*49,-523),Middle(S*83,71);
                    const V2 P=T<.8?FMath::Lerp(Start,Middle,T/.8):FMath::Lerp(Middle,Tavern().Seats[I],(T-.8)/.2);
                    H.Turn=T>=1.?90.:Angle(P-H.At);H.At=P;continue;
                }
                const V2 Start(S*67,616),Mid(S*235,422),End(S*235,41);
                const V2 P=T<.3?FMath::Lerp(Start,Mid,T/.3):T<.80?
                    FMath::Lerp(Mid,End,(T-.3)/.50):FMath::Lerp(End,Tavern().Seats[I],(T-.80)/.20);
                H.Turn=T>=1.?-90.:Angle(P-H.At);H.At=P;
            }
            else if(Court::Active()){H.At=Court::Entry(T*(1.+EscortDistance(I,0.)/800.),Lane(I));H.Turn=Court::Linear()?0.:-90.;}
            else H.At=Cell(Gate)+V2(Vault::Enabled()?Lane(I)*.73*Side/Vault::PitchX:Lane(I),-161.*(1.-T));
        }
        if(T>=1.)
        {
            if(Inn() && Chapter())FirstService();
            else SetBeat(Inn()?EBeat::Ale:Second?EBeat::Build:EBeat::Pause);
        }
    }
    void TickStep(double Dt)
    {
        Time+=Dt; Age+=Dt;
        for(auto& Remaining:AnswerLeft)Remaining=FMath::Max(0.,Remaining-Dt);
        Farewell=FMath::Max(0.,Farewell-Dt);
        Glow=FMath::Max(0.,Glow-Dt);NoticeTime-=Dt;PickTime-=Dt;
        if(OnStairs())WalkPassage(Dt);
        else if(Inn() && !Building && Way.Num()>0)
        {
            const V2 Dir=Way[0]-Position;
            Facing=Angle(Dir);
            if(Dir.Size()<=Dt*338.){Position=Way[0];Way.RemoveAt(0);}
            else Position+=Dir.GetSafeNormal()*(Dt*338.);
        }
        if(Trading())MarketTick(Dt);
        if(!TimeStopped())
        {
            const double Sim=Dt*(Combat()?Speed:1);
            for(auto& H:Heroes)
            {
                H.Hurt=FMath::Max(0.,H.Hurt-Sim);
                H.Swing=FMath::Max(0.,H.Swing-Sim);
                H.Blind=FMath::Max(0.,H.Blind-Sim);
                if(H.Fall>0)H.Fall+=Sim;
            }
            for(auto& X:Floats)X.Remaining-=Sim;
            Floats.RemoveAll([](const FFloat& X){return X.Remaining<=0;});
            for(int I=0;I<Count;++I){Jets[I]=FMath::Max(0.,Jets[I]-Sim);Bounce[I]=FMath::Max(0.,Bounce[I]-Sim);}
            Cooldown=FMath::Max(0.,Cooldown-Sim);Dust=FMath::Max(0.,Dust-Sim);
            KingStrike=FMath::Max(0.,KingStrike-Sim);KingHit=FMath::Max(0.,KingHit-Sim);
        }
        if(Formal()){CampaignTick(Dt);return;}
        switch(Beat)
        {
        case EBeat::Book: if(Page<5 && Age>=3.)PageNext();break;
        case EBeat::Spark:
            if(Age>=1.1){++Data.Qty(EItem::Fire);SetBeat(EBeat::Pack);}break;
        case EBeat::Arrive:case EBeat::Return:case EBeat::Sit:MoveGuests(Dt);break;
        case EBeat::March:case EBeat::Escape:if(Speed>0)AdvanceRaid(Dt*Speed);break;
        case EBeat::Defeated:
            if(Second && Age>=1.22){SetBeat(EBeat::Results);Bell=1;}
            else if(!Second)
            {
                Heroes[B].Gone=Age>.14;
                Heroes[A].Gone=Age>1.22;
                if(Age>=3.02){CollectLoot();SetBeat(EBeat::Priest);}
            }
            break;
        case EBeat::Priest:if(Age>=3.8)SetBeat(EBeat::Results);break;
        case EBeat::Gather:
            Heroes[A].Gone=true;
            if(Age>=2.17){CollectLoot();SetBeat(EBeat::Rest);}
            break;
        case EBeat::Panic:
            // Finish the knockdown pose without advancing either combat clock.
            Heroes[A].Fall=FMath::Min(.46,Heroes[A].Fall+Dt);
            break;
        case EBeat::Crossing:if(Age>=2.8)Arrive();break;
        case EBeat::Thank:if(Age>=3.4)SetBeat(EBeat::Memory);break;
        case EBeat::PotionLine:if(Age>=3.8)SetBeat(EBeat::MageLine);break;
        case EBeat::MageLine:
            if(Age>=2.85)
            {
                SetBeat(EBeat::ToCastle);
                if(Chapter())OpenTrade();
            }
            break;
        case EBeat::Drink:if(Age>=2.35)SetBeat(EBeat::March);break;
        default:break;
        }
    }
    void Tick(double Dt)
    {
        if(Menu || WantReset || Shop || Sheet!=EPage::None){NoticeTime-=Dt;return;}
        if(Fitting){NoticeTime-=Dt;return;} // Like castle placement, editing does not spend service time.
        if(Fusion() && ((CanTime() && Speed==0) || (Live && Desk==EPlace::Board)))
        {if(Formal())NoticeTime-=Dt;return;}
        // Speed changes simulation time only. Keep book pages, hover and camera
        // movement in wall time. Combat clocks already apply Speed internally.
        double Factor=1.;
        if(Fusion() && Beat!=EBeat::Book && Beat!=EBeat::Crossing && !Held())
            Factor=CanTime() && !Combat()?Rate():(Chapter()?1.:1.13);
        for(double T=FMath::Min(Dt,.25)*Factor;T>1.e-7;)
        {
            const double D=FMath::Min(T,1./120.);
            TickStep(D);T-=D;
        }
    }
