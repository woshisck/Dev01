    // Each expedition owns its route, memory, clock and withdrawal. A plan is
    // drawn on spawn because the board is immutable until the raid is over.
    // Choosing among unseen neighbours each time is equivalent to rolling at
    // the door. The stack retraces dead ends, never teleporting past a trap.
    static TArray<int> Explore(const FState& Board,FRandomStream& Stream)
    {
        // The first linear trial follows the shortest built sequence. Side
        // classrooms cannot swallow the entire party on a random walk.
        if(Court::Linear())return Board.Route();
        TArray<int> Walked={Gate},Stack={Gate};
        uint16 SeenRooms=1<<Gate;
        while(Stack.Num() && Walked.Last()!=Dais)
        {
            const int Here=Stack.Last();
            int Doors[4],N=0;
            for(int J:Court::Exits(Here))
            {
                if(!Board.Open(J) || Board.Shuttered(Here,J) || (SeenRooms&(1<<J)))continue;
                Doors[N++]=J;
            }
            if(N)
            {
                const int Next=Doors[Stream.RandRange(0,N-1)];
                SeenRooms|=uint16(1<<Next);Stack.Add(Next);Walked.Add(Next);
            }
            else
            {
                Stack.Pop(EAllowShrinking::No);
                if(Stack.Num())Walked.Add(Stack.Last());
            }
        }
        return Walked;
    }
    struct FScout
    {
        FHero H;
        int Kind=0,Team=0,Room=Gate;
        TArray<int> Trail;
        double Travel=-150.,AttackTime=0.;
        bool Melee=false;
        double Span()const{return Court::Active()?Court::TravelTo(Trail,Trail.Num()-1):(Trail.Num()-1)*Side;}
        V2 Where(const FState& Board)const
        {
            const double LaneOffset=(1-Kind)*88.;
            if(Court::Active())return Court::Follow(Trail,Travel,LaneOffset);
            if(Travel<=0. || Trail.Num()<2)return Cell(Gate)+V2(LaneOffset*.73*Side/Vault::PitchX,Travel);
            const double T=Travel/Side;
            const int K=FMath::Min(FMath::FloorToInt(T),Trail.Num()-2);
            V2 P=Vault::Walk(Trail[K],Trail[K+1],T-K,LaneOffset);
            const V2 In=K?Vault::Walk(Trail[K-1],Trail[K],1.,LaneOffset):Cell(Gate)+V2(LaneOffset*.73*Side/Vault::PitchX,0.);
            const int To=Trail[K+1];
            const double F=T-K;
            // Walk through the actual doorway before closing on the guardian.
            // The lane offset spreads the party around the target, even when
            // they enter from the off-centre stairs instead of the west gate.
            if(F>.578 && (To==Dais || Board.Rooms[To].Slime()))
            {
                const V2 Back=(Cell(Trail[K])-Cell(To)).GetSafeNormal();
                const V2 Target=To==Dais?V2::ZeroVector:Vault::Guard();
                const V2 At=Target+Back*(To==Dais?109.:149.)+V2(Back.Y,-Back.X)*LaneOffset*.92;
                P=FMath::Lerp(P,Cell(To)+Vault::Ledger(At),
                    Vault::Smooth((F-.578)/.135)*(1.-Vault::Smooth((F-.737)/.263)));
            }
            return FMath::Lerp(In,P,Vault::Smooth(F/.21));
        }
    };
    constexpr static int TeamCount=5;
    constexpr static double WaveGap=5.;
    TArray<FScout> Invaders;
    FRandomStream PathRoll=FRandomStream(FMath::Rand());
    int Teams=0,Breaches=0;
    double WaveTime=0.,GuardClock[Count]={};
    void ResetWaves()
    {
        Invaders.Reset();Teams=Breaches=0;WaveTime=0.;
        for(double& Clock:GuardClock)Clock=0.;
    }
    void AddWave()
    {
        for(int I=0;I<3;++I)
        {
            auto& Unit=Invaders.AddDefaulted_GetRef();
            if(Court::Active())Unit.Travel=-800.;
            Unit.Kind=I;Unit.Team=Teams;Unit.Trail=Explore(Data,PathRoll);
            auto& H=Unit.H;
            H.Present=true;H.HP=Life(I);H.Sanity=I==C?5:-1;
            H.At=Unit.Where(Data);H.Visited=uint16(1<<Gate);
        }
        ++Teams;
        UE_LOG(LogGuildTrial,Display,TEXT("Flow journey | team=%d t=%.3f actors=%d"),Teams,WaveTime,Invaders.Num());
    }
    void StartWaves()
    {
        if(Data.Route().Num()<2){Note(TEXT("先连通入口和王座厅。"));return;}
        BeforeTest=Data;Road=Data.Route();ResetRaid();Bag=EBag::Shut;
        Invaders.Reserve(3*TeamCount);AddWave();SetBeat(EBeat::March);Bell=3;
    }
    int WaveAlive()const
    {
        int N=0;for(const auto& U:Invaders)if(U.H.Alive())++N;
        return N;
    }
    void HitScout(FScout& Unit,int Damage)
    {
        auto& H=Unit.H;
        if(!H.Alive())return;
        H.HP=FMath::Max(0,H.HP-Damage);H.Hurt=.32;
        Pop(H.At,FString::Printf(TEXT("−%d"),Damage),0xff9879,238.+Unit.Kind*41.);
        if(H.HP>0)return;
        ++Result.Kills;H.Fall=.001;Unit.Melee=false;
        for(auto& Friend:Invaders)
        {
            auto& Ally=Friend.H;
            if(Friend.Team!=Unit.Team || Friend.Room!=Unit.Room || !Ally.Forward() || Ally.Sanity<=0)continue;
            Ally.Sanity=0;Ally.Flee=true;Friend.Melee=false;
            Pop(Ally.At,TEXT("−5  理智"),0x74cfff,288.);
        }
    }
    bool Guarded(int CellId)const{return CellId==Dais?Data.HP>0:Monster[CellId]>0.;}
    void StepScout(FScout& Unit,double Dt)
    {
        auto& H=Unit.H;
        H.Hurt=FMath::Max(0.,H.Hurt-Dt);H.Swing=FMath::Max(0.,H.Swing-Dt);
        H.Blind=FMath::Max(0.,H.Blind-Dt);
        if(H.Fall>0.){H.Fall+=Dt;if(H.Fall>1.5)H.Gone=true;}
        if(!H.Alive())return;
        const V2 Old=H.At;
        if(H.Flee)
        {
            Unit.Travel-=Dt*(Court::Active()?Court::Run:182.)*H.Pace();
            if(Unit.Travel<=(Court::Active()?-800.:-150.)){H.Gone=true;++Result.Escaped;return;}
        }
        else
        {
            const int CellIndex=Court::Active()?Court::Current(Unit.Trail,Unit.Travel):FMath::Clamp(FMath::FloorToInt(Unit.Travel/Side+.5),0,Unit.Trail.Num()-1);
            const int Here=Unit.Trail[CellIndex];
            const double Target=Court::Active()?Court::Stand(Unit.Trail,CellIndex):CellIndex*Side-108.;
            Unit.Melee=Guarded(Here) && Unit.Travel>=Target-1.e-6;
            if(Unit.Melee)
            {
                const V2 To=Court::Active()?Court::Nest(Here)-H.At:Vault::Site(Cell(Here)-H.At)+(Here==Dais?V2::ZeroVector:Vault::Guard());
                H.Turn=Angle(To);
                return;
            }
            Unit.AttackTime=0.;
            Unit.Travel=FMath::Min(Guarded(Here)?Target:Unit.Span(),Unit.Travel+Dt*(Court::Active()?Court::Pace:MarchSpeed)*H.Pace());
            if(Unit.Travel>=Unit.Span()-1.e-6 && Data.HP<=0)
            {H.Gone=true;++Breaches;return;}
        }
        H.At=Unit.Where(Data);
        if(!H.At.Equals(Old))H.Turn=Angle(Vault::Site(H.At-Old));
        const int Here=CellAt(H.At);
        if(!Data.Open(Here))return;
        Unit.Room=Here;
        if(H.Visited&(1<<Here))return;
        if(Court::Active() && !H.Flee && Data.Rooms[Here].Fire() && !Court::InsideTrigger(Unit.Trail,Here,Unit.Travel))return;
        H.Visited|=uint16(1<<Here);
        if(Data.Rooms[Here].Fire()){Jets[Here]=1.05;Bell=4;HitScout(Unit,10);}
    }
    int WaveTarget(int R)const
    {
        int Target=INDEX_NONE;
        for(int I=0;I<Invaders.Num();++I)
        {
            const auto& U=Invaders[I];
            if(U.Room!=R || !U.Melee || !U.H.Forward())continue;
            if(R==Dais || U.Kind==A)return I;
            if(Target==INDEX_NONE)Target=I;
        }
        return Target;
    }
    void WaveMelee(double Dt)
    {
        Clash=-1;
        for(int R=0;R<Count;++R)
        {
            if(!Guarded(R))continue;
            const int Choice=WaveTarget(R);
            if(Choice==INDEX_NONE){GuardClock[R]=0.;continue;}
            auto& Target=Invaders[Choice];
            const bool Throne=R==Dais;
            if(Throne || Clash<0)Clash=R;
            GuardClock[R]+=Dt;
            if(GuardClock[R]>=1.-1.e-6)
            {
                GuardClock[R]-=1.;
                if(Throne)KingStrike=.38;else Bounce[R]=.42;
                HitScout(Target,Throne?5:SlimePower()*(Target.Kind==A?2:1));
            }
            for(auto& U:Invaders)if(U.Melee && U.Room==R && U.H.Forward())
            {
                U.AttackTime+=Dt*U.H.Pace();
                if(U.AttackTime<AttackInterval-1.e-6)continue;
                U.AttackTime-=AttackInterval;U.H.Swing=.39;
                if(U.H.Blind>0.){++Result.Blocks;Pop(U.H.At,TEXT("未命中"),0xefe2ff,241.);continue;}
                const double Hit=U.H.Power(U.Kind);
                if(Throne){KingHit=.36;Data.HP=FMath::Max(0,Data.HP-FMath::RoundToInt(Hit));}
                else Monster[R]=FMath::Max(0.,Monster[R]-Hit);
                Pop(Cell(R),FString::Printf(TEXT("−%g"),Hit),0xff9a7b,147.+U.Kind*32.);
                if(!Guarded(R))break;
            }
        }
    }
    void AdvanceWaves(double Dt)
    {
        WaveTime+=Dt;
        for(auto& U:Invaders)StepScout(U,Dt);
        WaveMelee(Dt);
        if(Teams<TeamCount && WaveTime>=Teams*WaveGap-1.e-6)AddWave();
        if(Teams==TeamCount && !WaveAlive())
        {
            UE_LOG(LogGuildTrial,Display,TEXT("Flow journey | waves finished t=%.2f kills=%d escaped=%d breaches=%d health=%d"),
                WaveTime,Result.Kills,Result.Escaped,Breaches,Data.HP);
            EndRaid();
        }
    }
