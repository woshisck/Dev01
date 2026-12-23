    // Flow C uses the tavern, real-time movement, crafting and save isolation
    // of the day/night trial. Only its event calendar and decisions differ.
    int FireSlot=-1, OldFire=-1, GuardAt=-1, Pin=-1;
    int HeatTonight=0, PaidPrice=0;
    // Readers only have access to yesterday's board. A first-hand sighting
    // supersedes a borrowed guide and only its owner remembers that sighting.
    int MorningTip=-1, TipAuthor=-1;
    bool ReadTip(int Role)const
    {
        return Chronicle && Day>=3 && Guild.KnownFire[Role]<0 && MorningTip>=0 && TipAuthor!=Role;
    }
    int FireIntel(int Role)const{return ReadTip(Role)?MorningTip:Guild.KnownFire[Role];}
    bool Careful(int Role)const{return Chronicle && (Guild.WaryMask&(1<<Role));}
    bool Foundry=false, CommissionDone=false;
    static int Weekday(int D){return (D-1)%7;}
    static int InvasionSize(int D)
    {
        constexpr int Counts[]={1,2,3,0,1,3,0};
        return Counts[Weekday(D)];
    }
    bool Quiet()const{return Chronicle && !InvasionSize(Day);}
    bool Crusade()const{return Chronicle && Weekday(Day)==5;}
    static const TCHAR* Occasion(int D)
    {
        const TCHAR* Names[]={TEXT("初探"),TEXT("复仇"),TEXT("组队"),TEXT("休整"),TEXT("侦察"),TEXT("讨伐"),TEXT("集市")};
        return Names[Weekday(D)];
    }
    static const TCHAR* PeriodHint(int D)
    {
        const TCHAR* Notes[]={
            TEXT("骑士来探路。看清他最先踩到哪间房。"),
            TEXT("老客会在记住的位置提前喝抗火药。"),
            TEXT("三人来刷本。月光花配黏液或指甲可炼药。"),
            TEXT("没有入侵。备货、养魔物，或接一张工会单。"),
            TEXT("侦察兵踩点。今晚试阵，给明天留点家底。"),
            TEXT("讨伐队穿重甲，生命 +4、攻击 +1。"),
            TEXT("集市免战。交一份特供，看看这周的口碑。")};
        return Notes[Weekday(D)];
    }
    const FProfile& Profile(int Role)const
    {
        static constexpr FProfile Knight={TEXT("雷克"),TEXT("重装骑士"),TEXT("贪财"),Gold,18,5,2};
        return Chronicle && Role==0?Knight:Guests[Role];
    }
    static const TCHAR* RoomTitle(int Slot)
    {
        return Slot==0?TEXT("上路"):Slot==1?TEXT("下路"):Slot==2?TEXT("王座前厅"):TEXT("未知");
    }
    int Stars()const{return Fame>=30?3:Fame>=20?2:Fame>=10?1:0;}
    int NextStar()const{return Fame>=20?30:Fame>=10?20:10;}
    static int Roster(int D,FVisit (&List)[4])
    {
        for(auto& Order:List)Order=FVisit{};
        const int W=Weekday(D);
        // The attackers always occupy the first slots; a closure still brings the same party.
        if(W==0){List[0]={0,Bread,0};List[1]={1,Ale,1};List[2]={2,Bread,0};}
        if(W==1){List[0]={0,Sword,0};List[1]={1,Bread,1};List[2]={2,Coat,0};List[3]={3,Ale,1};}
        if(W==2){List[0]={0,Ale,0};List[1]={1,Bread,1};List[2]={2,Potion,0};List[3]={3,Sword,1};}
        if(W==3){List[0]={1,Bread,0};List[1]={3,Ale,1};List[2]={0,Coat,0};}
        if(W==4){List[0]={2,Ale,0};List[1]={3,Sword,1};List[2]={1,Bread,0};List[3]={0,Coat,1};}
        if(W==5){List[0]={3,Coat,0};List[1]={0,Ale,1};List[2]={2,Potion,0};List[3]={1,Bread,1};}
        if(W==6){List[0]={1,Bread,0};List[1]={0,Coat,1};List[2]={3,Ale,0};List[3]={2,Potion,1};}
        return W==0 || W==3?2:3;
    }
    void ArrangeWeek()
    {
        GuardAt=Pin=-1;OldFire=FireSlot;HeatTonight=Guild.Heat;
        CommissionDone=false;MorningTip=Guild.Published;TipAuthor=Guild.Reporter;
        BurstAge=ReactionAge=30;ExpectedFire=SeenFire=-1;
        const int Demand=Roster(Day,Orders);
        Num=FMath::Clamp(Demand+int(NewGuest)-int(ShutDays>=2),FMath::Max(2,InvasionSize(Day)),4);
        if(Quiet())Life=FMath::Min(MaxLife,Life+5);
    }
    FString ChronicleTalk(int I)const
    {
        const auto& O=Orders[I];
        if(O.Lied)return TEXT("上路有隐藏掉落？好，我按你说的走！");
        if(I>=Raiders())return O.Role==1?TEXT("有那种会拉丝的面包吗？我要发到公会群里！"):
            Quiet()?TEXT("今天休副本，大家都来围观攻略了。"):TEXT("我只补货，明天再来打本。");
        int RoomId=FireIntel(O.Role);
        if(ReadTip(O.Role))
            return FString::Printf(TEXT("我抄了%s的攻略，在%s喝火抗！"),Profile(TipAuthor).Name,RoomTitle(RoomId));
        if(RoomId>=0)
        {
            if(RoomId==0)return TEXT("上路会喷火。我这次进门就喝火抗，稳了！");
            if(RoomId==1)return TEXT("下路那团火我记得！到门口就喝火抗。");
            return TEXT("王座前厅才有火，我把药留到那儿。");
        }
        if(O.Role==0)return TEXT("我走上路直冲王座。这个本的首杀归我！");
        if(O.Role==1)return TEXT("我只想开个箱。拿到宝我就回去写攻略！");
        if(O.Role==2)return TEXT("我最怕迷雾。真要迷路，我就撤回去报信。");
        return TEXT("我看了攻略，钱袋在哪儿我就往哪儿去。");
    }
    bool CanSeason(const FVisit& O)const
    {
        return Chronicle && Day>=2 && !O.Exposed && (O.Want==Bread || O.Want==Sword || O.Want==Coat);
    }
    int SalePrice(const FVisit& O)const
    {
        return Goods[O.Want].Price+(Chronicle && O.Special?(O.Want==Bread?4:3):0);
    }
    void Season()
    {
        if(!Counter() || !Chronicle)return;
        auto& O=Orders[Talking];
        if(!CanSeason(O))return;
        if(!O.Special && O.Want==Bread && !Qty[Goo])
        {Say(TEXT("去魔王宫的培育窝采黏液，或卖普通面包。"),3);return;}
        O.Special=!O.Special;
        if(O.Special && Qty[O.Want]>0)Tray=O.Want;
        NoticeTime=0;
    }
    void OnTrade(FVisit& O)
    {
        if(!Chronicle)return;
        if(!O.Special && !O.Exposed && O.Effect<0)Guild.WaryMask&=~(1<<O.Role);
        if(!O.Special)return;
        if(O.Want==Bread)
        {
            --Qty[Goo];++Guild.Tastes;++Fame;
            Guild.Add({Day,O.Role,-1,Bread,TEXT("这面包怎么能拉这么长？"),
                TEXT("本来想退货，结果一桌都来抢。工会名望 +1。")});
        }
    }
    // The guild orders spend the same stock used at the counter and in combat.
    static int Requested(int D)
    {
        constexpr int Request[]={Bread,Wheat,Ale,Goo,Potion,Coat,Bread};
        return Request[Weekday(D)];
    }
    static int QuantityFor(int D){return Requested(D)==Bread || Requested(D)==Ale?2:1;}
    int PayFor(int D)const{return (Weekday(D)==6?14:Requested(D)==Coat?12:7)+2*Stars();}
    int ContractGood()const{return Requested(Day);}
    int ContractNeed()const{return QuantityFor(Day);}
    int ContractPay()const{return PayFor(Day);}
    bool CanPin()const{return Chronicle && !RaidWon && !Quiet() && KeepDesk().Place!=EPlace::Keep && Day>=2 &&
        (InBar() || Planning() || AtPalace());}
    bool CanContract()const
    {
        return Chronicle && Day>=2 && !CommissionDone && InBar() && !Busy() && !InvasionPaused() &&
            !Other.Busy() && Panel==EPanel::None && Qty[ContractGood()]>=ContractNeed();
    }
    void DeliverContract()
    {
        if(!CanContract())return;
        Qty[ContractGood()]-=ContractNeed();Coins()+=ContractPay();Revenue+=ContractPay();
        ++Fame;++Guild.Contracts;CommissionDone=true;
        Guild.Add({Day,-1,-1,Parcel,TEXT("委托交付 · 好评"),
            FString::Printf(TEXT("收到%s × %d。报酬 %d 金，名望 +1。"),Goods[ContractGood()].Name,ContractNeed(),ContractPay())});
    }
    int MoveCost()const{return OldFire>=0 && FireSlot!=OldFire?2:0;}
    int PlanCost()const{return CostOf(Blueprint)+(Chronicle?MoveCost():0);}
    bool CanLaunch()const
    {
        return ReadyToFight() && Planning() && Foundry && FireSlot>=0 && !Quiet() &&
            CoinsAvailable()>=PlanCost() && (GuardAt<0 || Qty[Slime]>0);
    }
    int CoinsAvailable()const{return Qty[Gold];}
    void FitFire(int R)
    {
        if(!Chronicle || !Planning() || !Foundry || R<0 || R>2 || (Day==1 && R!=0))return;
        if(R==1 && (!Restored || Blueprint)){Say(TEXT("下路已有设施，先留空。"));return;}
        FireSlot=R;
        Say(OldFire>=0 && R!=OldFire?TEXT("改建花 2 金，开战才扣款。"):TEXT("喷火器就位。进入房间扣 7 点生命。"));
    }
    void PlanGuard(int R)
    {
        if(!Chronicle || !Planning() || !Foundry || R<0 || R>1 || !Qty[Slime])return;
        if(R==1 && !Restored){Say(TEXT("先修复下路。"));return;}
        GuardAt=GuardAt==R?-1:R;
        Say(GuardAt<0?TEXT("已撤回史莱姆。"):TEXT("开战自动投放，触发一次伏击。"));
    }
    void RestDay()
    {
        if(!Quiet() || !ReadyToFight() || Busy())return;
        if(InBar())SwitchView();
        // Keep the paid layout for tomorrow. No charge or phantom chest on a rest day.
        FireSlot=OldFire;Blueprint=PriorBuild;GuardAt=-1;
        RaidLoss=RaidSpending=0;
        for(int& Amount:RaidLoot)Amount=0;
        RaidWon=true;
        Guild.Add({Day,-1,-1,DaySun,Weekday(Day)==6?TEXT("集市收摊，明天见！"):TEXT("休整完毕，后天有讨伐队"),
            FString::Printf(TEXT("整天无人攻城。成交 %d 单，进账 %d 金。"),Sales,Revenue)});
        Go(EPlace::Palace);
    }
