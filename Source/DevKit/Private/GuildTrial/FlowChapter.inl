    // The public game and PIE run this chapter. Only named regression replays
    // and the separate practice desks use the pre-merge scripts.
    bool Chapter()const
    {
        return Fusion() && !Live && !GuildLaunch::Entry().ReplayStory;
    }
    using EPage=Kitchen::EPage;
    EPage Sheet=EPage::None;
    EItem Discovery=EItem::None,RecipeFocus=EItem::None,LastBrew=EItem::None;
    Kitchen::FMeasure Measures[3];
    int Section=0,RibbonStart=0,AudienceStep=0;
    uint32 Sold[3]={};
    bool Marked=false,ShowPath=false;
    double AnswerLeft[3]={},Farewell=0.;
    FString Answer[3];
    bool StationOpen()const{return Chapter() && ((Beat>=EBeat::Ale && Beat<=EBeat::ServeC) || Beat==EBeat::Free);}
    bool Finished()const{return Chapter() && Endless && (Beat==EBeat::Free || Beat==EBeat::Castle);}
    bool Knows(EItem I)const{return (Data.Recipes&Kitchen::Bit(I))!=0;}
    bool Accepted(int I,EItem Item)const{return (Sold[I]&Kitchen::Bit(Item))!=0;}
    bool Happy(int I)const{return Accepted(I,I==A?EItem::WeakAle:EItem::Stretch);}
    bool TableGuest(int Who)const{return Beat==EBeat::Free && Chapter() && (Who==A || Who==C);}
    bool HasLetter()const{return Have(EItem::Letter);}
    static V2 PotSpot(){return {771.,585.};}
    static V2 LetterSpot(){return {-345.,-366.};}
    static V2 OrbSpot(){return Cell(Dais)+Vault::Ledger({264.,50.});}
    static V2 VisitorSpot(){return Cell(Dais)+Vault::Ledger({-151.,-70.});}
    bool PotReady()const{return Chapter() && Beat==EBeat::Free && Backstage && !Building && !Modal();}

    // These jobs belong to the workstation, independent of the host's path.
    // The inventory is credited only when the timer reaches the end of a batch.
    struct FBatch
    {
        int Pending=0;
        double Left=0.,FinishedAt=-100.;
        bool Made=false;
    };
    FBatch Batches[3];
    static double Duration(int I){return I==0?2.:I==1?2.4:1.5;}
    double BatchProgress(int I)const{return Batches[I].Pending?1.-Batches[I].Left/Duration(I):0.;}
    int InProgress()const{return Batches[0].Pending+Batches[1].Pending+Batches[2].Pending;}
    void StartBatch(int I)
    {
        if(!Chapter() || !Available(I) || Modal())return;
        auto& Batch=Batches[I];
        if(Batch.Pending>=Kitchen::StackLimit){Note(TEXT("这批已经排满 10 份，做好一份就能再加。"));return;}
        if(!Batch.Pending)Batch.Left=Duration(I);
        ++Batch.Pending;Bell=0;Focus=Profile=-1;
        if(Speed==0)Note(TEXT("已排入制作。按空格恢复时间。"));
        UE_LOG(LogGuildTrial,Display,TEXT("Kitchen start | station=%d queued=%d stock=%d"),I,Batch.Pending,Data.Qty(Product(I)));
    }
    void AdvanceKitchen(double Dt)
    {
        if(!Chapter() || !Inn() || !InProgress())return;
        FString Received;
        for(int I=0;I<3;++I)
        {
            auto& Batch=Batches[I];
            if(!Batch.Pending)continue;
            Batch.Left-=Dt;
            if(Batch.Left>1.e-7)continue;
            --Batch.Pending;
            Batch.Left=Batch.Pending?Duration(I)+Batch.Left:0.;
            Batch.FinishedAt=Time;Batch.Made=true;
            const auto Item=Product(I);
            ++Data.Qty(Item);HasPantry=true;Bell=1;
            // Never change tabs while the player is dragging the one story potion.
            if(StationOpen() && !Building && (Bag==EBag::Shut || Bag==EBag::Inn))ShowItem(Item);
            if(!Received.IsEmpty())Received+=TEXT("   ");
            Received+=FString::Printf(TEXT("%s +1"),Good(Item).Name);
            UE_LOG(LogGuildTrial,Display,TEXT("Kitchen ready | station=%d queued=%d stock=%d"),I,Batch.Pending,Data.Qty(Item));
        }
        if(Received.IsEmpty())return;
        if(Beat>=EBeat::Ale && Beat<=EBeat::Baby)
        {
            const auto Next=!Batches[0].Made?EBeat::Ale:!Batches[1].Made?EBeat::Bread:
                !Batches[2].Made?EBeat::Baby:EBeat::Mix;
            if(Next!=Beat)SetBeat(Next);
        }
        Note(Received+TEXT("    已入包"),1.4);
    }
    int StackCount(EBag Tab)const
    {
        int N=0;
        for(int I=0;I<Stock;++I)if(Good(EItem(I)).Tab==Tab)
            N+=(Data.Goods[I]+Kitchen::StackLimit-1)/Kitchen::StackLimit;
        return N;
    }
    int LastStack()const{return FMath::Max(0,StackCount(Bag)-Kitchen::Window);}
    void ShowItem(EItem Item)
    {
        const auto Tab=Good(Item).Tab;
        if(Bag!=Tab)RibbonStart=0;
        Bag=Tab;
        int End=0;
        for(int I=0;I<=int(Item);++I)if(Good(EItem(I)).Tab==Tab)
            End+=(Data.Goods[I]+Kitchen::StackLimit-1)/Kitchen::StackLimit;
        RibbonStart=FMath::Clamp(RibbonStart,FMath::Max(0,End-Kitchen::Window),FMath::Max(0,End-1));
    }
    void Discover(EItem Out,bool Popup)
    {
        const auto* F=Kitchen::Formula(Out);
        if(!F)return;
        const bool New=!Knows(Out);
        Data.Recipes|=Kitchen::Bit(Out);Marked=true;RecipeFocus=Out;Section=int(F->Section);
        if(Popup && New){Discovery=Out;Sheet=EPage::Discovery;}
    }
    void OpenNotes()
    {
        if(!Chapter() || Modal() || !Data.Recipes || Building || OnStairs())return;
        Sheet=EPage::Notes;Marked=false;Focus=Profile=-1;
    }
    void SelectSection(int Index)
    {
        if(Sheet!=EPage::Notes || Index<0 || Index>3)return;
        Section=Index;RecipeFocus=EItem::None;
        for(const auto& F:Kitchen::Formulas)if(int(F.Section)==Section && Knows(F.Output)){RecipeFocus=F.Output;break;}
    }
    void TakeBottle()
    {
        if(!StationOpen() || !Have(EItem::SealedPotion) || Modal())return;
        --Data.Qty(EItem::SealedPotion);++Data.Qty(EItem::WeakPotion);
        ShowItem(EItem::WeakPotion);Bell=1;
        Note(TEXT("虚弱药水已放入酒馆栏，拖到麦酒上试试。"));
    }
    void CheckOrders()
    {
        if(Beat<EBeat::Ale || Beat>EBeat::ServeC || (Beat<EBeat::Mix && !Knows(EItem::Stretch)))return;
        const EBeat Next=Happy(A) && Happy(C)?EBeat::Thank:!Knows(EItem::Stretch)?EBeat::Mix:!Happy(A)?EBeat::ServeA:EBeat::ServeC;
        if(Next!=Beat)SetBeat(Next);
        if(Next==EBeat::Thank){Bag=EBag::Shut;Backstage=false;Focus=Profile=-1;}
    }
    bool CanMix(EItem Out)const
    {
        return Out!=EItem::None && (Beat==EBeat::Free || Out==Kitchen::BreadOrder.Output || Out==Kitchen::DrinkOrder.Output);
    }
    void Blend(EItem L,EItem R)
    {
        if(!StationOpen() || Modal() || !Have(L) || !Have(R) || L==R)return;
        const EItem Out=Kitchen::Combine(L,R,Kitchen::EMethod::Pair);
        if(Out==EItem::None){Note(TEXT("这两样东西不能直接混合。"));return;}
        if(!CanMix(Out))
        {Note(TEXT("先给战士调杯虚弱麦酒。别浪费唯一的药水。"));return;}
        --Data.Qty(L);--Data.Qty(R);++Data.Qty(Out);Bell=1;
        const bool First=!Knows(Out);
        Discover(Out,false);ShowItem(Out);CheckOrders();
        if(First && Out==EItem::Stretch && !Knows(EItem::WeakAle))
            Note(TEXT("拉丝面包做好了！先前的药水也许现在能派上用场？"),4.);
        else Note(FString::Printf(TEXT("合成成功    %s  +1"),Good(Out).Name));
    }
    void Speak(int Who,const FString& Words){Answer[Who]=Words;AnswerLeft[Who]=3.;}
    void Serve(EItem Item,int Who)
    {
        if(!StationOpen() || OnStairs() || Building || Modal() || !Have(Item) || (Who!=A && Who!=C))return;
        const bool Free=Beat==EBeat::Free;
        const bool Drink=Kitchen::Drink(Item),Food=Kitchen::Food(Item);
        if(!Food && !Drink){Note(TEXT("只能向客人出售饮食。"));return;}
        if(!Free)
        {
            if(Happy(Who)){Note(TEXT("这位客人已经满足了。"));return;}
            if(Who==A?!Drink:!Food){Note(Who==A?TEXT("战士只要饮品。"):TEXT("法师想吃点东西。"));return;}
            if(Accepted(Who,Item))
            {
                Speak(Who,Who==A?TEXT("有没有更带劲的东西？"):TEXT("我还想吃"));
                if(Backstage)Note(Answer[Who]);
                return;
            }
        }
        auto& Guest=Heroes[Who];
        Guest.Weak|=Kitchen::Weak(Item);Guest.Stiff|=Kitchen::Sticky(Item);
        --Data.Qty(Item);Data.Gold+=Good(Item).Price;Bell=1;NoticeTime=0.;
        RibbonStart=FMath::Min(RibbonStart,LastStack());
        const bool FromKitchen=Backstage;
        if(!FromKitchen)Pop(Guest.At,FString::Printf(TEXT("+%d 金币"),Good(Item).Price),0xffd378,124);
        if(!Free)
        {
            Sold[Who]|=Kitchen::Bit(Item);
            Speak(Who,Who==A?(Happy(A)?TEXT("这杯好像和之前的都不一样"):TEXT("好喝")):
                (Happy(C)?TEXT("这是什么？比我以前吃过的还要好！"):TEXT("好吃")));
            CheckOrders();
        }
        if(FromKitchen)
        {
            const TCHAR* Name=Free?(Who==A?TEXT("左桌"):TEXT("右桌")):(Who==A?TEXT("战士"):TEXT("法师"));
            Note(FString::Printf(TEXT("%s    %s    +%d 金币"),Name,Good(Item).Name,Good(Item).Price));
        }
    }
    void RestingGuests()
    {
        for(int I:{A,C})
        {
            auto& H=Heroes[I];H.Present=true;H.HP=Life(I);H.Sanity=I==C?5:-1;
            const int Seat=(I==A?2:3)*Dining::Stools+(I==A?1:2);
            H.At=Dining::Chair(Seat);H.Turn=Dining::Face(Seat);
        }
        EntryTime=5.;
    }
    void BuyIngredient(EItem Item)
    {
        if(!Chapter() || !Shop || Beat!=EBeat::Free || (Item!=EItem::Gelatin && Item!=EItem::Apple))return;
        if(Data.Gold<Good(Item).Price){Note(TEXT("金币不足。"));return;}
        Data.Gold-=Good(Item).Price;++Data.Qty(Item);Bell=1;
        Note(FString::Printf(TEXT("%s  +1    已放入酒馆栏"),Good(Item).Name));
    }
    void ReadLetter()
    {
        if(!Chapter() || !Inn() || Beat!=EBeat::Free || Modal() || (!Backstage && !HasLetter()) || OnStairs() || Building)return;
        Way.Reset();Sheet=EPage::Letter;Focus=Profile=-1;
    }
    void OpenPot()
    {
        if(!PotReady())return;
        Way.Reset();Sheet=EPage::Cauldron;Bag=EBag::Inn;LastBrew=EItem::None;
        RibbonStart=0;Focus=Profile=-1;
    }
    void Refund(int Slot=-1)
    {
        for(int I=0;I<3;++I)if(Slot<0 || Slot==I)
        {
            auto& M=Measures[I];
            if(M.Total)Data.Qty(M.Type)+=M.Total;
            M={};
        }
        RibbonStart=FMath::Min(RibbonStart,LastStack());
    }
    void AddMeasure(EItem Item,int Slot)
    {
        if(Sheet!=EPage::Cauldron || !Have(Item) || Slot<0 || Slot>=3)return;
        if(!Kitchen::Ingredient(Item)){Note(TEXT("这件物品不能入锅。"));return;}
        for(int I=0;I<3;++I)if(Measures[I].Type==Item){Slot=I;break;}
        auto& M=Measures[Slot];
        if(M.Total && M.Type!=Item){Note(TEXT("请放进空位，或点击槽位取回。"));return;}
        if(M.Total>=Kitchen::MeasureLimit){Note(TEXT("每种原料最多 5 份。"));return;}
        M.Type=Item;++M.Total;--Data.Qty(Item);LastBrew=EItem::None;NoticeTime=0.;
        RibbonStart=FMath::Min(RibbonStart,LastStack());Bell=0;
    }
    void Brew()
    {
        if(Sheet!=EPage::Cauldron)return;
        EItem One=EItem::None,Two=EItem::None;
        int N=0;
        for(const auto& M:Measures)if(M.Total)
        {
            if(!N)One=M.Type;else Two=M.Type;
            N+=M.Total;
        }
        const auto Out=N==2?Kitchen::Combine(One,Two,Kitchen::EMethod::Pot):EItem::None;
        if(Out==EItem::None || (Out==EItem::WeakPotion && !HasLetter()))
        {
            Refund();LastBrew=EItem::None;
            Note(Out==EItem::WeakPotion?TEXT("合成失败，先读后厨的信。原料已退回。"):TEXT("合成失败，原料已全部退回。"),3.);return;
        }
        for(auto& M:Measures)M={};
        LastBrew=Out;++Data.Qty(Out);Bell=1;ShowItem(Out);
        Note(FString::Printf(TEXT("炼制成功    %s  +1"),Good(Out).Name));
        Discover(Out,true);
    }
    void CloseSheet()
    {
        const auto Prior=Sheet;Sheet=EPage::None;NoticeTime=0.;
        if(Prior==EPage::Cauldron)Refund();
        if(Prior==EPage::Discovery && Discovery!=EItem::WeakPotion)Sheet=EPage::Cauldron;
        if(Prior==EPage::Letter && !HasLetter())
        {
            Data.Qty(EItem::Letter)=1;ShowItem(EItem::Letter);Bell=1;
            Discover(EItem::WeakPotion,true);
        }
    }
    bool CrystalHere()const{return Chapter() && Data.HasCrystal && !Inn() && Beat!=EBeat::Crossing && Beat!=EBeat::Audience;}
    bool PatronHere()const{return Chapter() && ((Beat==EBeat::Audience && AudienceStep<4) || Data.Summoned || Farewell>0.);}
    void NextAudience()
    {
        if(Beat!=EBeat::Audience)return;
        ++AudienceStep;Age=0.;
        if(AudienceStep==2){++Data.Qty(EItem::Slime);Bag=EBag::Castle;Bell=1;}
        if(AudienceStep==4){Bag=EBag::Shut;Bell=0;}
        if(AudienceStep==5){Data.HasCrystal=true;Data.CrystalRaids=2;Bell=1;}
        if(AudienceStep>=6){Second=true;SetBeat(EBeat::Return);Spawn(true);}
    }
    void Summon()
    {
        if(!CrystalHere() || Modal() || Combat() || Held() || Building || Data.Summoned || Farewell>0.)return;
        if(!Endless || Data.CrystalRaids>0){Sheet=EPage::CrystalHelp;return;}
        if(Beat!=EBeat::Castle && Beat!=EBeat::Sandbox)return;
        Data.Summoned=true;Bell=0;Focus=Profile=-1;
        Note(TEXT("点击大大魔王，与他交谈。"));
    }
    void DismissPatron()
    {
        if(Sheet!=EPage::Offering || !Data.Summoned)return;
        CloseSheet();Data.Summoned=false;Data.Disguised=true;Data.CrystalRaids=2;
        Farewell=1.6;Bell=6;Note(TEXT("空手送客，被变成了小史莱姆。下次讨伐结束后复原。"),4.);
    }
    void RaidCharge()
    {
        Data.Disguised=false;
        Data.CrystalRaids=FMath::Max(0,Data.CrystalRaids-1);
    }
