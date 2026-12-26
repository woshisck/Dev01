    // Room and chair assignment belong to the actual inn. Leave the order
    // index and InnB's legacy two-lane seat number untouched for the raid.
    struct FTrip
    {
        int Slot=-1;
        TArray<V2> To,Out;
        static double Length(const TArray<V2>& RoadPoints)
        {
            double Total=0;
            for(int J=1;J<RoadPoints.Num();++J)Total+=V2::Distance(RoadPoints[J-1],RoadPoints[J]);
            return Total;
        }
        static void Follow(InnB::FGuestPose& Guest,const TArray<V2>& Points,double T)
        {
            double Left=Length(Points)*FMath::Clamp(T,0.,1.);
            for(int K=1;K<Points.Num();++K)
            {
                const V2 Delta=Points[K]-Points[K-1];
                const double D=Delta.Size();
                if(Left<=D || K+1==Points.Num())
                {
                    Guest.Pos=Points[K-1]+Delta*FMath::Clamp(Left/FMath::Max(.01,D),0.,1.);
                    Guest.Face=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
                    return;
                }
                Left-=D;
            }
        }
    };
    TArray<FTrip> Visits;
    static V2 Doorway(){return {0,-478};}
    static V2 CustomerSpot(){return GuestPosition({0,141});}
    bool Occupied(int Slot)const
    {
        for(int J=0;J<Visits.Num();++J)
            if(Visits[J].Slot==Slot && Pub.Orders[J].State!=InnB::EVisit::Gone)return true;
        return false;
    }
    int SeatedCount()const
    {
        int Total=0;
        for(int J=0;J<Pub.Num;++J)if(Pub.Orders[J].State==InnB::EVisit::Eating)++Total;
        return Total;
    }
    bool TableInUse(int Index)const
    {
        if(Index==2)return Seller()>=0 || Occupied(Dining::BarStart) || Occupied(Dining::BarStart+1);
        for(int K=0;K<Dining::Stools;++K)if(Occupied(Dining::Stools*Index+K))return true;
        return false;
    }
    bool ChangeWing(int I)
    {
        if(!Trading() || !Building || I<0 || I>1)return false;
        if(Data.HasWing(I))
        {
            FState Reduced=Data;
            Reduced.WingMask&=~(1<<I);
            if(!FWalk(Reduced,true).Valid(Position))
            {Note(TEXT("请先让店主离开侧厅再收起。"));return false;}
            for(int K=4+I;K<Dining::Tables;K+=2)if(TableInUse(K))
            {Note(TEXT("侧厅里还有客人，请等他们离开。"));return false;}
        }
        Data.WingMask^=1<<I;
        Way.Reset();Focus=-1;
        Note(FString::Printf(TEXT("%s%s   ·   当前 %d 座"),I?TEXT("东厅"):TEXT("西厅"),
            Data.HasWing(I)?TEXT("已扩建"):TEXT("已收起"),Dining::Seats(Data)),2.);
        UE_LOG(LogGuildTrial,Display,TEXT("Fusion dining wings=%d seats=%d"),Data.WingMask,Dining::Seats(Data));
        return true;
    }
    static bool MakeTrip(const FWalk& Map,int Slot,FTrip& Trip)
    {
        const V2 Chair=Dining::Chair(Slot);
        // Walk to the edge of the stool, then sit. Reverse only the last
        // short step. The route to the door need not go via the register.
        const V2 End=Map.Safe(Chair);
        if((End-Chair).Size()>87.)return false;
        Trip.To=Map.Find(CustomerSpot(),End);
        Trip.Out=Map.Find(End,Doorway());
        if(!Trip.To.Num() || !Trip.Out.Num())return false;
        Trip.Slot=Slot;
        Trip.To.Insert(CustomerSpot(),0);
        Trip.To.Add(Chair);
        Trip.Out.Insert(End,0);
        Trip.Out.Insert(Chair,0);
        return true;
    }
    bool AssignChair(int Index)
    {
        const FWalk Map(Data,true);
        auto& Trip=Visits[Index];
        // Spread arrivals between tables before sharing. Opened side halls get
        // patrons immediately, even on days with only two orders.
        TArray<int,TInlineAllocator<Dining::Tables>> Options;
        for(int J=0;J<Dining::Tables;++J)
        {
            const int Table=(J+4)%Dining::Tables;
            if(Dining::Placed(Data,Table))Options.Add(Table);
        }
        const int First=Data.WingMask?Index:Index+(Pub.Day-1)*2;
        for(int K=0;K<Options.Num()*Dining::Stools+2;++K)
        {
            const int Slot=K>=Options.Num()*Dining::Stools?
                Dining::BarStart+K-Options.Num()*Dining::Stools:
                Options[(First+K)%Options.Num()]*Dining::Stools+((Pub.Day-1+K/Options.Num())%Dining::Stools);
            if((Slot>=Dining::BarStart && !Data.Placed[2]) || Occupied(Slot) || !MakeTrip(Map,Slot,Trip))continue;
            auto& O=Pub.Orders[Index];
            O.TableTravel=float(FMath::Max(1.75,FTrip::Length(Trip.To)/343.));
            O.MealTime=7.f;
            O.DoorTravel=float(FMath::Max(2.0,FTrip::Length(Trip.Out)/343.));
            UE_LOG(LogGuildTrial,Display,TEXT("Fusion chair order=%d slot=%d legs=%d/%d"),Index,Slot,Trip.To.Num(),Trip.Out.Num());
            return true;
        }
        return false;
    }
    InnB::FGuestPose GuestPose(int J)const
    {
        using Visit=InnB::EVisit;
        InnB::FGuestPose G;
        const auto& O=Pub.Orders[J];
        if(O.State==Visit::Gone || O.State==Visit::Waiting || !Visits.IsValidIndex(J))return G;
        const auto& Trip=Visits[J];
        G.Role=O.Role;G.Seated=O.State==Visit::Eating;
        G.Walking=!G.Seated && O.State!=Visit::Counter;
        G.Pos=CustomerSpot();
        if(O.State==Visit::In)G.Pos=FMath::Lerp(Doorway(),G.Pos,FMath::Min(1.,O.Age/3.2));
        else if(O.State==Visit::Refused)
        {G.Pos=FMath::Lerp(G.Pos,Doorway(),FMath::Min(1.,O.Age/2.6));G.Face=-90.;}
        else if(O.State==Visit::ToTable)FTrip::Follow(G,Trip.To,O.Age/O.TableTravel);
        else if(O.State==Visit::Out)FTrip::Follow(G,Trip.Out,O.Age/O.DoorTravel);
        else if(G.Seated && Trip.Slot>=0){G.Pos=Dining::Chair(Trip.Slot);G.Face=Dining::Face(Trip.Slot);}
        return G;
    }
