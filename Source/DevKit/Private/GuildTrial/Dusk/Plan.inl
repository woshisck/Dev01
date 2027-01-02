// The Night Court plates are already in centimetres. These are the measured
// thresholds, gallery junctions and clear fighting positions in the source XY
// plane (+Y is south). Save indices remain stable; they are not coordinates.
namespace Court
{
    inline bool Active()
    {
        static const bool Use=[]()
        {
            const auto* Args=FCommandLine::Get();
            if(!GuildLaunch::Entry().Merged || FParse::Param(Args,TEXT("DuskCompact")) ||
                FParse::Param(Args,TEXT("VesperClassic")) || FParse::Param(Args,TEXT("MoonGallery")) ||
                FParse::Param(Args,TEXT("SlateRooms")) || FParse::Param(Args,TEXT("CastleWatch")) ||
                FParse::Param(Args,TEXT("RavenGelPractice")) || FParse::Param(Args,TEXT("FrostgatePractice")))return false;
            if(FPackageName::DoesPackageExist(TEXT("/Game/Building/HarborKit/NightCourt/L_NightCourt")))return true;
            UE_LOG(LogGuildTrial,Error,TEXT("Night Court | missing L_NightCourt; only legacy preview available. Sync NightCourt before reviewing gameplay."));
            if(GEngine)GEngine->AddOnScreenDebugMessage(-1,120.f,FColor::Yellow,
                TEXT("缺少 NightCourt 地图，当前仅为旧版预览。请同步完整 NightCourt 目录后重启。"));
            return false;
        }();
        return Use;
    }
    struct FSite
    {
        const TCHAR* Name;
        int Lens;                 // source camera index, -1 for new passage
        V2 Mid,Half;              // architectural footprint
        V2 Mark;                  // unobstructed route point
        V2 Nest;                  // defender / contact position
        V2 Across;                // three abreast across the march direction
    };
    inline const FSite& Exhibition(int I)
    {
        static const FSite All[]={
            {TEXT("北门室"),5,{3400,-600},{600,600},{3400,-600},{3400,-900},{.707,-.707}},
            {TEXT("穿堂"),4,{2200,-600},{600,600},{2200,-600},{2175,-600},{0,-1}},
            {TEXT("锁书阁"),1,{-1400,-5400},{600,400},{-1360,-5150},{-1200,-5152},{0,1}},
            {TEXT("西折廊"),-1,{-2600,-800},{600,400},{-2600,-600},{-2625,-665},{.707,-.707}},
            {TEXT("折廊"),6,{3400,-2600},{600,600},{3400,-2600},{3355,-2650},{.707,-.707}},
            {TEXT("横厅"),7,{2000,-2600},{800,600},{2000,-2600},{1960,-2600},{0,-1}},
            {TEXT("内厅"),8,{400,-2600},{800,600},{360,-2600},{290,-2610},{.707,-.707}},
            {TEXT("王座之间"),0,{600,-5200},{600,600},{600,-5285},{600,-5285},{1,0}},
            {TEXT("缚兽牢庭"),2,{-2600,-2600},{600,600},{-2445,-2198},{-2360,-2188},{0,1}},
            {TEXT("分岔廊"),-1,{-1400,-3800},{600,600},{-1400,-3800},{-1400,-3860},{1,0}},
            {TEXT("直廊"),3,{800,-600},{800,600},{880,-600},{845,-600},{0,-1}},
            {TEXT("兽门廊"),-1,{-1400,-2400},{600,400},{-1400,-2200},{-1360,-2250},{.707,.707}}
        };
        static_assert(UE_ARRAY_COUNT(All)==Count);
        return All[FMath::Clamp(I,0,Count-1)];
    }
    // Both layouts read the same original assets. The old tour remains
    // available for art comparisons but never supplies the main game's grid.
    inline bool Linear()
    {
        static const bool OriginalTour=FParse::Param(FCommandLine::Get(),TEXT("DuskGalleries"));
        return Active() && !OriginalTour;
    }
    constexpr int WingCount=11,Spare=11;
    inline int Sites(){return Linear()?WingCount:Count;}
    inline bool Listed(int I){return I>=0 && I<Sites();}
    inline V2 Normal(int SideId)
    {
        const V2 Cardinal[]={{1.,0.},{0.,1.},{-1.,0.},{0.,-1.}};
        return Cardinal[SideId&3];
    }
    // 3 x 3 construction court. Slot 11 remains in twelve-slot saves and
    // belongs only to the long tour. No playable square is resized to fit.
    inline const FSite& LineSite(int I)
    {
        static const FSite Bays[]={
            {TEXT("北门室"),5,{-2600,0},{600,600},{-2600,0},{-2600,-300},{0,1}},
            {TEXT("穿堂"),4,{-200,1200},{600,600},{-200,1200},{-225,1200},{0,1}},
            {TEXT("锁书阁"),1,{-1400,-1400},{600,400},{-1400,-1180},{-1200,-1152},{0,1}},
            {TEXT("西折廊"),-1,{-1400,1000},{600,400},{-1400,1200},{-1425,1135},{0,1}},
            {TEXT("折廊"),6,{-1400,0},{600,600},{-1400,0},{-1445,-50},{0,1}},
            {TEXT("横厅"),7,{0,0},{800,600},{0,0},{-40,0},{0,1}},
            {TEXT("内厅"),8,{1600,0},{800,600},{1600,0},{1490,-10},{0,1}},
            {TEXT("王座之间"),0,{3000,0},{600,600},{3000,-35},{3000,-85},{0,1}},
            {TEXT("缚兽牢庭"),2,{1400,-1600},{600,600},{1400,-1198},{1640,-1188},{0,1}},
            {TEXT("分岔廊"),-1,{-200,-1600},{600,600},{-200,-1600},{-200,-1660},{0,1}},
            {TEXT("直廊"),3,{1600,1200},{800,600},{1680,1200},{1645,1200},{0,1}},
            {TEXT("兽门廊"),-1,{9000,0},{600,400},{9000,200},{9040,150},{0,1}}
        };
        static_assert(UE_ARRAY_COUNT(Bays)==Count);
        return Bays[FMath::Clamp(I,0,Count-1)];
    }
    inline const FSite& Site(int I){return Linear()?LineSite(I):Exhibition(I);}
    // The face on a four-metre module lies on its centreline. Opposing
    // openings must share one exact world line. Never stretch a model.
    constexpr int Spine=0x000f,AllRows=0x3fff;
    enum EEdit { EditDoors=920,RestoreSpine,LeaveEdit,InspectBay=960 };
    inline V2 Hub(){return Linear()?V2(200,-200):V2(400,-2900);}
    inline V2 Local(V2 P){return P-Hub();}
    inline V2 Drawing(V2 P){return P+Hub();}
    inline V2 Point(int I){return Local(Site(I).Mark);}
    inline V2 Core(int I){return Local(Site(I).Mid);}
    inline V2 Nest(int I){return Local(Site(I).Nest);}
    // Separate working strips for the two actual footprints. In the library
    // and the pen the mechanism is set across the narrow southern aisle.
    inline V2 Torch(int I)
    {
        static const V2 Slots[]={
            {3400,-600},{2470,-600},{-1620,-5175},{-2320,-650},
            {3640,-2640},{2300,-2600},{670,-2600},{600,-5200},
            {-2700,-2200},{-1100,-3800},{1190,-600},{-1650,-2200}
        };
        static_assert(UE_ARRAY_COUNT(Slots)==Count);
        const int K=FMath::Clamp(I,0,Count-1);
        return Local(Slots[K]+Site(K).Mid-Exhibition(K).Mid);
    }
    inline V2 Arrival(){return Linear()?V2(1.,0.):V2(0.,-1.);}
    inline V2 Rail(){return Linear()?V2(0.,1.):V2(1.,0.);}
    inline V2 Origin(){return Core(Gate)-Arrival()*800.;}
    inline V2 Entry(double U,double Lane)
    {
        return FMath::Lerp(Origin()+Rail()*(Lane*.59),Point(Gate)+Site(Gate).Across*(Lane*.82),FMath::Clamp(U,0.,1.));
    }
    inline bool Within(int I,V2 P,double Pad=0.)
    {
        const V2 Delta=P-Core(I),R=Site(I).Half;
        return FMath::Abs(Delta.X)<=R.X+Pad && FMath::Abs(Delta.Y)<=R.Y+Pad;
    }
    inline int Pick(V2 P)
    {
        for(int I=0;I<Sites();++I)if(Within(I,P))return I;
        return INDEX_NONE;
    }
    inline FString Dimension(int I)
    {
        const auto H=Site(I).Half;
        return FString::Printf(TEXT("%.0f × %.0f 米"),H.X/50.,H.Y/50.);
    }
    // A link contains a centreline and the two *actual* sills. The endpoints
    // are shared even when traversing in reverse. Additional waypoints keep
    // people off the library desk, the animal pen and the dais candlesticks.
    struct FLink
    {
        int A,B,Out,In;
        V2 Nodes[11]{};
        double At[11]{},Length=0.;
        int N=0;
        FLink(int L,int R,int StartDoor,int EndDoor,std::initializer_list<V2> Track)
            :A(L),B(R),Out(StartDoor),In(EndDoor)
        {
            auto Add=[&](V2 P)
            {
                check(N<int(UE_ARRAY_COUNT(Nodes)));
                if(N)Length+=(P-Nodes[N-1]).Size();
                At[N]=Length;Nodes[N++]=P;
            };
            Add(Point(A));
            for(V2 P:Track)Add(Local(P));
            Add(Point(B));
            check(Out>0 && In>=Out && In<N-1);
        }
        int Other(int I)const{return I==A?B:I==B?A:INDEX_NONE;}
        double Enter(int From)const{return From==A?At[In]:Length-At[Out];}
        V2 Exit(int From)const{return Nodes[From==A?Out:In];}
        V2 Sample(int From,double Along,double Lane)const
        {
            double D=From==A?Along:Length-Along;
            D=FMath::Clamp(D,0.,Length);
            int J=1;
            while(J<N-1 && At[J]<D)++J;
            // Keep each party line on the same side of a doorway. Corner
            // offsets meet at a common point, then fan out into the next bay.
            const auto Bank=[&](int K)
            {
                if(Linear())
                {
                    const auto Delta=Nodes[Out]-Core(A),R=Site(A).Half;
                    const bool Wide=FMath::Abs(Delta.X/R.X)>FMath::Abs(Delta.Y/R.Y);
                    // Both ends of a link must agree on their physical lane,
                    // including a turn into a perpendicular side hall.
                    const V2 Axis=Wide?V2(0.,1.):V2(1.,0.);
                    if(K==0 || K==N-1)
                    {
                        const int SiteId=K==0?A:B;
                        return Site(SiteId).Across*(Wide?.77:.66)+Axis*(Wide?0.:.14);
                    }
                    return Axis*.61;
                }
                if(!K)return Site(A).Across*.82;
                if(K==N-1)return Site(B).Across*.82;
                const V2 Face=(Nodes[K]-Nodes[K-1]).GetSafeNormal()+(Nodes[K+1]-Nodes[K]).GetSafeNormal();
                const V2 Tangent=Face.GetSafeNormal();
                return V2(-Tangent.Y,Tangent.X)*.56;
            };
            const double T=(D-At[J-1])/FMath::Max(.0001,At[J]-At[J-1]);
            const V2 Centre=FMath::Lerp(Nodes[J-1],Nodes[J],T);
            const V2 Sideways=FMath::Lerp(Bank(J-1),Bank(J),T);
            return Centre+Lane*Sideways;
        }
    };
    struct FPair {int First,Last;};
    // Save-stable IDs. The first four are the default door schedule. The
    // other ten are optional links between neighbouring plots, not waypoints.
    inline const FPair* Pairs()
    {
        static constexpr FPair List[]={
            {Gate,4},{4,OldTrap},{OldTrap,NewTrap},{NewTrap,Dais},
            {4,2},{2,9},{9,8},{8,NewTrap},
            {4,3},{3,1},{1,10},{10,NewTrap},
            {9,OldTrap},{OldTrap,1}
        };
        static_assert((1<<UE_ARRAY_COUNT(List))-1==AllRows);
        return List;
    }
    constexpr int Choices=14;
    inline int LinkId(int A0,int B0)
    {
        for(int J=0;J<Choices;++J)
        {
            const auto& Pair=Pairs()[J];
            if((Pair.First==A0 && Pair.Last==B0) || (Pair.First==B0 && Pair.Last==A0))return J;
        }
        return INDEX_NONE;
    }
    inline int MaskOf(int L,int R){const int Id=LinkId(L,R);return Id<0?0:1<<Id;}
    inline int SideOf(int Room,V2 Sill)
    {
        const auto Delta=Sill-Core(Room),H=Site(Room).Half;
        return FMath::Abs(Delta.X/H.X)>FMath::Abs(Delta.Y/H.Y)?(Delta.X>0.?0:2):(Delta.Y>0.?1:3);
    }
    inline FLink PlanDoor(int First,int Last)
    {
        const auto& L=Site(First);
        const auto& R=Site(Last);
        const V2 D=R.Mid-L.Mid;
        const bool Horizontal=FMath::Abs(D.X)>=L.Half.X+R.Half.X;
        const int Dir=Horizontal?(D.X>0.?0:2):(D.Y>0.?1:3);
        const V2 Face=Normal(Dir),Tangent=Horizontal?V2(0.,1.):V2(1.,0.);
        const auto OnAxis=[&](V2 V){return V2::DotProduct(V,Tangent);};
        const double Tight=FMath::Max(OnAxis(L.Mid-L.Half),OnAxis(R.Mid-R.Half));
        const double Loose=FMath::Min(OnAxis(L.Mid+L.Half),OnAxis(R.Mid+R.Half));
        const double Pref=OnAxis(L.Mark+R.Mark)*.5;
        check(Loose-Tight>=400.);
        double At=Tight+200.,Best=1.e10;
        for(double X=Tight+200.;X<Loose;X+=400.)
        {
            // Keep the glazed lancets over the transept and the aisle
            // in front of the bookcase. Only a plain bay is exchangeable.
            const bool Window=Dir==1 && Last==OldTrap && FMath::Abs(X)<350.;
            const double Price=FMath::Abs(Pref-X)+(Window?5000.:0.);
            if(Price<Best){At=X;Best=Price;}
        }
        // Preserve the clear south aisle in rooms with a desk or beast pen.
        if(Horizontal && (First==8 || Last==8 || First==2 || Last==2))At=Loose-200.;
        const V2 Near=L.Mid+L.Half*Face+Tangent*(At-OnAxis(L.Mid));
        const V2 Far=R.Mid-R.Half*Face+Tangent*(At-OnAxis(R.Mid));
        check(FMath::IsNearlyZero(FMath::Fmod(At-OnAxis(L.Mid-L.Half)-200.,400.)) &&
              FMath::IsNearlyZero(FMath::Fmod(At-OnAxis(R.Mid-R.Half)-200.,400.)));
        check(V2::DotProduct(Far-Near,Face)>=0.);
        // Enter the last 1.6 m squarely, including deep-set returns.
        // Centre only after clearing both doorposts.
        const double Before=FMath::Min(160.,.45*V2::DotProduct(Near-L.Mark,Face));
        const double After=FMath::Min(160.,.45*V2::DotProduct(R.Mark-Far,Face));
        const V2 Approach=Near-Face*Before,Depart=Far+Face*After;
        if(Near.Equals(Far,.01))return FLink(First,Last,2,2,{Approach,Near,Depart});
        return FLink(First,Last,2,3,{Approach,Near,Far,Depart});
    }
    inline const TArray<FLink>& BuildLine()
    {
        static const auto Board=[]()
        {
            TArray<FLink> Graph;
            for(int J=0;J<Choices;++J)Graph.Add(PlanDoor(Pairs()[J].First,Pairs()[J].Last));
            return Graph;
        }();
        return Board;
    }
    inline const TArray<FLink>& Links()
    {
        if(Linear())return BuildLine();
        static const TArray<FLink> Streets={
            {0,4,1,2,{{3400,-1200},{3400,-2000}}},
            {4,5,1,1,{{2800,-2600}}},
            {5,6,1,1,{{1200,-2600}}},
            {6,7,2,4,{{200,-2920},{200,-3200},{200,-3800},{241,-4600},{251,-4850},{420,-5070},{600,-5100}}},
            {0,1,1,1,{{2800,-600}}},
            {1,10,1,1,{{1600,-600}}},
            {10,3,1,2,{{0,-600},{-2000,-600}}},
            {3,8,1,2,{{-2600,-1200},{-2600,-2000},{-2600,-2198}}},
            {8,11,1,1,{{-2000,-2200}}},
            {11,9,1,2,{{-1400,-2800},{-1400,-3200}}},
            {9,2,1,2,{{-1400,-4400},{-1400,-5000},{-1400,-5150}}},
            {2,7,2,3,{{-1010,-5200},{-800,-5200},{0,-5200},{190,-5200},{440,-5220}}},
            {9,7,1,3,{{-800,-3800},{200,-3800},{241,-4600},{251,-4850},{420,-5070},{600,-5100}}}
        };
        return Streets;
    }
    inline const FLink* Edge(int L,int R)
    {
        for(const auto& E:Links())if((E.A==L && E.B==R)||(E.B==L && E.A==R))return &E;
        return nullptr;
    }
    inline TArray<int,TInlineAllocator<4>> Exits(int I)
    {
        TArray<int,TInlineAllocator<4>> Neighbours;
        if(Active())
        {
            for(const auto& E:Links())if(E.Other(I)>=0)Neighbours.Add(E.Other(I));
        }
        else for(int J:{I+1,I+Cols,I-1,I-Cols})
            if(J>=0 && J<Count && FMath::Abs(I%Cols-J%Cols)+FMath::Abs(I/Cols-J/Cols)==1)Neighbours.Add(J);
        return Neighbours;
    }
    inline int Compass(int I,int D)
    {
        constexpr int Legacy[]={1,Cols,-1,-Cols};
        if(!Active())
        {
            const int J=I+Legacy[D&3];
            return Exits(I).Contains(J)?J:INDEX_NONE;
        }
        for(const auto& E:Links())if(E.Other(I)>=0)
        {
            const V2 V=E.Exit(I)-Core(I);
            const auto Half=Site(I).Half;
            const int Heading=FMath::Abs(V.X/Half.X)>=FMath::Abs(V.Y/Half.Y)?(V.X>0.?0:2):(V.Y>0.?1:3);
            if(Heading==D)return E.Other(I);
        }
        return INDEX_NONE;
    }
    inline V2 Walk(int L,int R,double Fraction,double Lane)
    {
        if(const auto* E=Edge(L,R))return E->Sample(L,Fraction*E->Length,Lane);
        return Point(L);
    }
    inline double TravelTo(const TArray<int>& Path,int K)
    {
        double Total=0.;
        for(int J=0;J<K && J+1<Path.Num();++J)if(const auto* E=Edge(Path[J],Path[J+1]))Total+=E->Length;
        return Total;
    }
    inline double Door(const TArray<int>& Path,int K)
    {
        const double Walked=TravelTo(Path,K);
        if(K+1<Path.Num())if(const auto* E=Edge(Path[K],Path[K+1]))return Walked+E->Enter(Path[K]);
        return Walked;
    }
    inline int Current(const TArray<int>& Path,double Travel)
    {
        int I=0;
        while(I+1<Path.Num() && Travel>=Door(Path,I)-.01)++I;
        return I;
    }
    inline double Stand(const TArray<int>& Path,int K)
    {
        if(K<1)return 0.;
        return FMath::Max(Door(Path,K-1)+34.,TravelTo(Path,K)-(Path[K]==Dais?136.:151.));
    }
    inline bool InsideTrigger(const TArray<int>& Path,int Room,double Along)
    {
        const int K=Path.Find(Room);
        if(K<=0)return true;
        // Let the heels clear the arch. A guardian waiting in a short
        // vestibule must never prevent the room effect from firing.
        return Along+.01>=FMath::Min(Door(Path,K-1)+134.,Stand(Path,K));
    }
    inline V2 Follow(const TArray<int>& Path,double Distance,double Lane)
    {
        if(Distance<0.)return Entry(1.+Distance/800.,Lane);
        for(int J=0;J+1<Path.Num();++J)
        {
            if(const auto* E=Edge(Path[J],Path[J+1]))
            {
                if(Distance<=E->Length || J+2==Path.Num())return E->Sample(Path[J],Distance,Lane);
                Distance-=E->Length;
            }
        }
        return Point(Path.Num()?Path.Last():Gate);
    }
    inline double DaisHeight(V2 P)
    {
        const V2 Q=Drawing(P)-Site(Dais).Mid;
        for(int K=3;K>=0;--K)
        {
            const double Width=340.-27.*K;
            if(FMath::Abs(Q.X)<=Width && Q.Y<=-135.-32.*K && FMath::Abs(Q.X)+Q.Y<=Width-181.-32.*K)
                return 12.*(K+1);
        }
        return 0.;
    }
    // The pen occupies the north and centre of Beast. The book table blocks
    // the middle aisle in Library. Use the clear stone by their south doors.
    inline V2 Formation(int I,V2 Delta)
    {
        if(I==2 || I==8)
        {
            const auto Base=Core(I);
            const double X=FMath::Clamp(Delta.X,-394.,394.);
            const double Y=I==2?218.+FMath::Clamp(Delta.Y*.48,-59.,52.):
                404.+FMath::Clamp(Delta.Y*.48,-61.,62.);
            return Base+V2(X,Y);
        }
        if(I==Dais)return Point(I)+V2(Delta.Y,(Linear()?136.:240.)-Delta.X);
        const bool Elbow=I==3 || I==11;
        const V2 H=Site(I).Half-V2(144.,Elbow?166.:114.);
        V2 P=Point(I)-Core(I)+Delta;
        if(Elbow)P.Y=80.+Delta.Y;
        return Core(I)+V2(FMath::Clamp(P.X,-H.X,H.X),FMath::Clamp(P.Y,-H.Y,H.Y));
    }
    // A simulation second is one metre of marching at 1x. Combat rounds
    // use a separate running animation clock for their resolved transitions.
    constexpr double Pace=MarchSpeed,Run=182.,RoundRun=421.;
}
