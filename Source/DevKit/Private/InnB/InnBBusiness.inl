    // Shop, room and alchemy decisions persist through the whole day. Only
    // invasion effects live in FStock and are rolled back by a failed defence.
    int ShutDays=0;
    static constexpr int StarGoal=10;
    int StarProgress()const{return FMath::Min(StarGoal,Fame);}
    int FameRisk()const{return FMath::Min(Fame,FMath::Min(ShutDays+1,3));}
    bool StarterPack=false;
    bool HasColony()const{return HasTrap && (Day>1 || Qty[Slime]>0);}
    void CloseForWork()
    {
        Fame-=FameRisk();++ShutDays;
    }
    bool Restored=false;
    int Blueprint=0,PriorBuild=0;
    int CostOf(int Type)const{return Type==1?(Day==2?0:2):Type==2 && PriorBuild!=2?2:0;}
    bool OrderSold=false,ClosedToday=false,NewGuest=false,EarnedGoo=false,CalledImp=false;
    int Fine[2]={},RecipeBook=0;
    int Crop[2]={-1,-1};
    float Growth[2]={};
    bool Daylight()const{return BarDesk().Place==EPlace::Shop || BarDesk().Place==EPlace::Morning;}
    bool Planning()const{return Place==EPlace::Plan;}
    bool Counter()const{return Panel==EPanel::Guest && Talking>=0;}
    int WaitingForSale()const
    {
        for(int i=0;i<Num;++i)if(Orders[i].State==EVisit::Counter)return i;
        return -1;
    }
    bool Returner(int Role)const{return (Defeated&(1<<Role))!=0;}
    void Feedback(int ItemId,const FString& Str)
    {
        Made=ItemId;ActionAge=0;Say(Str,3.f);
    }
    void OpenDay()
    {
        static_cast<FDesk&>(*this)=FDesk{};
        Other=FDesk{};Other.Place=EPlace::Plan;
        Go(Day==1?EPlace::Shop:EPlace::Morning);
        RaidWon=ChestUsed=false;Index=0;Path=-1;Leg=ELeg::Door;Placed[0]=Placed[1]=0;
        PriorBuild=Blueprint==2?2:0;Blueprint=PriorBuild;
        Escape=Triggered=false;SpikeAge=SlimeAge=ImpAge=EffectAge=HeroHitAge=KingHitAge=20;
        StarterPack=false;
        Sales=Revenue=Costs=Slain=Lures=Hits=Escaped=Stolen=0;Magic=-1;Made=-1;
        FarmerAge=0;GotCard=false;FreshBread=false;PaidAge=20;PaidTable=-1;
        OrderSold=ClosedToday=EarnedGoo=CalledImp=false;
        if(Baking){Ripe=true;Baking=false;}
        for(int j=0;j<2;++j)if(Crop[j]>=0)Growth[j]=GrowTime(Crop[j]);
        if(Day==3)
        {
            // One starter batch for players who skipped cultivation. Only missing samples are supplied.
            for(int I:{Bloom,Nail,Goo})if(!Qty[I]){++Qty[I];StarterPack=true;}
        }
        NewGuest=BonusGuest>0;BonusGuest=0;
        Num=Day==1?2:Day==2?3:FMath::Clamp(3+int(NewGuest)-int(ShutDays>=2),2,4);
        if(Day==1){Orders[0]={0,Bread,0};Orders[1]={1,Ale,1};}
        else if(Day==2){Orders[0]={1,Bread,0};Orders[1]={3,Sword,1};Orders[2]={2,Coat,0};}
        else {Orders[0]={0,Ale,0};Orders[1]={1,Bread,1};Orders[2]={2,Potion,0};Orders[3]={3,Sword,1};}
        Recipe=Dough;Position={0,356};Face=-90.;
        if(Day>=2 && HasTrap)Qty[Slime]=FMath::Max(Qty[Slime],1);
        if(Chronicle)ArrangeWeek();
    }
    void Decide(bool OpenShop)
    {
        if(Place!=EPlace::Morning || Busy() || (Tutorial() && !OpenShop))return;
        ClosedToday=!OpenShop;
        if(ClosedToday)
        {
            CloseForWork();
            for(int i=0;i<Num;++i)Orders[i].Change(EVisit::Gone);
            Go(EPlace::Dusk);FarmerAge=3;
        }
        else Go(EPlace::Shop);
    }
    void Customers(float Dt)
    {
        bool Taken[2]={},Occupied=false;
        for(int i=0;i<Num;i++)
        {
            auto& O=Orders[i];O.Age+=Dt;
            if(O.State==EVisit::Gone)continue;
            if(!Occupied && (DynamicSeating || !Taken[O.Seat]) && (!i || Orders[i-1].State>=EVisit::ToTable) && O.State==EVisit::Waiting)
                O.Change(EVisit::In);
            if(O.State==EVisit::In && O.Age>=3.2f)O.Change(EVisit::Counter);
            if(O.State==EVisit::ToTable && O.Age>=O.TableTravel)O.Change(EVisit::Eating);
            if(O.State==EVisit::Eating && O.Age>=O.MealTime)O.Change(EVisit::Out);
            if((O.State==EVisit::Out || O.State==EVisit::Refused) && O.Age>=O.DoorTravel)O.Change(EVisit::Gone);
            if(O.State==EVisit::In || O.State==EVisit::Counter || (O.State==EVisit::Refused && O.Age<1.8f))Occupied=true;
            if(O.State!=EVisit::Gone)Taken[O.Seat]=true;
        }
        if(AllDone() && !Busy() && Panel==EPanel::None)
        {
            Go(EPlace::Dusk);FarmerAge=0;
            if(!Sales)CloseForWork();
        }
    }
    FString Gossip(int I)const
    {
        if(Chronicle)return ChronicleTalk(I);
        const auto& O=Orders[I];
        if(I>=Raiders() && Day>3)return TEXT("今天只补货，我明天再来开荒。");
        if(I>=Raiders() && Day>=2)return O.Role==2?TEXT("先把甲修好。明天换我去喝药打本。"):TEXT("我今天不下本，买完剑就去看直播。");
        if(O.Lied)return TEXT("收到，今晚直奔上路！这攻略我收藏了。");
        if(Returner(O.Role))return Remember[O.Role]==0?
            TEXT("我刚复活。上路把我坑惨了，这次改走下路。"):TEXT("我看了死亡回放，这次肯定走上路！");
        if(Day==1)return O.Role==0?TEXT("新 BOSS 的首杀归我！有金币就喊我。"):TEXT("阿洛一个人去开荒？我要看他的直播。");
        if(O.Role==1)return TEXT("今晚只开箱，出货我就回工会发攻略。");
        if(O.Role==3)return TEXT("给我一把好剑，今晚去刷 BOSS。");
        if(O.Role==2)return TEXT("药水我会验货哦。气味太重的可别给我。");
        return TEXT("这次组队，一人负责开箱，一人打 BOSS。");
    }
    int Detect(int Role)const{return FMath::Min(95,(Role==2?85:Role==1?65:50)+(Careful(Role)?20:0));}
    int Cover(int I)const{return I==Greed||I==Dizzy?(Fine[I-Greed]?95:55):0;}
    bool Food(int I)const{return I==Bread||I==Ale||I==Potion;}
    bool CanDose()const{return Day>=3 && Counter() && Talking<Raiders() && Food(Orders[Talking].Want) && !Orders[Talking].Exposed;}
    void Dose(int WhichDose)
    {
        if(!CanDose())return;
        if(Magic==WhichDose || WhichDose<0){Magic=-1;return;}
        if(Qty[WhichDose])Magic=WhichDose;
        else {Panel=EPanel::Lab;Blend=WhichDose;Powder=Swirl=0;Magic=-1;Talking=Tray=-1;Slots=0;}
    }
    void UseDose(int I,bool Order=false)
    {
        // The army accepts any grade. Reserve the best bottle for a customer who can identify it.
        if(Fine[I-Greed]>0 && (!Order || Fine[I-Greed]==Qty[I]))--Fine[I-Greed];
        --Qty[I];
    }
    bool ServeCounter()
    {
        if(!CanServe() || Place!=EPlace::Shop)return false;
        auto& O=Orders[Talking];
        if(Chronicle && O.Special && O.Want==Bread && !Qty[Goo])
        {O.Special=false;Say(TEXT("黏液已用掉，改卖普通面包。"));return false;}
        if(Magic>=0)
        {
            if(!CanDose() || Qty[Magic]<=0)return false;
            const bool Fail=Cover(Magic)<Detect(O.Role);
            UseDose(Magic);
            if(Fail)
            {
                Magic=-1;O.Exposed=true;O.Special=false;Fame=FMath::Max(0,Fame-1);
                if(Chronicle)Guild.WaryMask|=1<<O.Role;
                NoticeTime=0;return false; // The persistent inspector message replaces the transient toast.
            }
            O.Effect=Magic;
        }
        if(!O.Exposed)++Fame;
        OnTrade(O);PaidPrice=SalePrice(O);
        ShutDays=0;O.Paid=true;O.Change(EVisit::ToTable);PaidTable=O.Seat;PaidAge=0;
        ++Sales;--Qty[Tray];Revenue+=PaidPrice;Coins()+=PaidPrice;
        ClearPanel();NoticeTime=0;return true;
    }
    bool CanSow()const{return Crop[0]<0 || Crop[1]<0;}
    static float GrowTime(int I){return I==Wheat?14.f:20.f;}
    bool RipeBed(int J)const{return Crop[J]>=0 && Growth[J]>=GrowTime(Crop[J]);}
    void Sow(int I)
    {
        if(!CanSow())return;
        int K=Crop[0]<0?0:1;Crop[K]=I;Growth[K]=0;NoticeTime=0;
    }
    void HarvestPlants()
    {
        int N=0;
        for(int j=0;j<2;j++)if(RipeBed(j))
        {
            int I=Crop[j];Qty[I]+=2;N+=2;Crop[j]=-1;Growth[j]=0;
        }
        if(N)Say(FString::Printf(TEXT("收获 %d 份作物，地块可以再种了。"),N),2);
    }
    void ProcessGrain(int I)
    {
        if(!Qty[Wheat])return;
        --Qty[Wheat];++Qty[I];Say(FString::Printf(TEXT("%s +1"),Goods[I].Name),2);
    }
    int Catalyst()const{return Blend==Greed?Nail:Goo;}
    bool Ingredients()const{return Qty[Bloom] && Qty[Catalyst()];}
    double GrindGoal()const{return Blend==Dizzy?.66:.36;}
    double StirGoal()const{return Blend==Dizzy?.76:.57;}
    bool FineBrew()const{return FMath::Abs(Powder-GrindGoal())<.115 && FMath::Abs(Swirl-StirGoal())<.115;}
    int RecipeBit()const{return Blend==Dizzy?1:2;}
    void StartBrew(bool Copy)
    {
        if(!Ingredients() || Busy() || Panel!=EPanel::Lab || Day<3)return;
        if(Copy && !(RecipeBook&RecipeBit()))return;
        if(!Copy && (Swirl<.10 || Powder<.10))return;
        if(Copy){Swirl=StirGoal();Powder=GrindGoal();}
        Task=ETask::Brew;Work=Elapsed=0;NoticeTime=0;
    }
    void CompleteBrew()
    {
        if(!Ingredients())return;
        --Qty[Bloom];--Qty[Catalyst()];++Qty[Blend];
        if(FineBrew()){++Fine[Blend-Greed];RecipeBook|=RecipeBit();}
        Made=Blend;ActionAge=0;
    }
    void Tend()
    {
        if(!AtPalace() || !HasColony() || EarnedGoo)return;
        EarnedGoo=true;Qty[Goo]+=SlimeLevel;Feedback(Goo,TEXT("黏液已入库，配月光花能炼眩晕剂。"));
    }
    void Adopt()
    {
        if(!AtPalace() || Day<2 || CalledImp || !Qty[Ale])return;
        CalledImp=true;--Qty[Ale];++Qty[Imp];++Qty[Nail];Feedback(Nail,TEXT("小恶魔加入！获得指甲和伏击卡各一份。"));
    }
    void Prepare()
    {
        if(!CanEndShop() || Busy())return;
        SwitchView();
        if(Quiet())RestDay();
        else if(Day==1 && !Chronicle)BeginRaid();
    }
    void Build(int Type)
    {
        if(!Planning())return;
        if(Chronicle)
        {
            if(Quiet())return;
            if(!Foundry && Type==0){Foundry=true;Say(TEXT("地基修好了。把喷火器放进上路。"));return;}
            if(Type && FireSlot==1){Say(TEXT("先把下路的喷火器挪走。"));return;}
        }
        if(!Restored)
        {
            if(Type!=0)return;
            Restored=true;Blueprint=0;
            Say(TEXT("修复完成！拖动设施到下路。"));return;
        }
        if(Type==0){Blueprint=0;return;}
        if(Coins()<CostOf(Type)){Say(TEXT("需要 2 金。可以跳过布置。"));return;}
        Blueprint=Type;
    }
