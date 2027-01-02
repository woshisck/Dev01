    void MerchantMenu(double X,double Y)
    {
        const bool Sell=S.CartPage!=0;
        Choose(K::PrevPage,TEXT("采购材料"),X,Y,209,!Sell,true,43);
        Choose(K::NextPage,TEXT("出售战利品"),X+224,Y,209,Sell,!Sell,43);
        if(!Sell)
        {
            for(int I=0;I<int(UE_ARRAY_COUNT(Cart));++I)
            {
                const auto& F=Cart[I];
                const double L=X+(I%2)*222.,T=Y+62+(I/2)*91.;
                ShopSeal(F.Id,L,T+10,54,S.Data.Gold>=F.Price);
                Text(ItemName(F.Id),L+62,T+14,98,15,Ink,0,true);
                Text(FString::Printf(TEXT("×%d"),S.Pub.Qty[F.Id]),L+158,T+14,45,14,SealInk(),2,true);
                Btn(E::ProductSlot,FString::Printf(TEXT("买入   %d 金"),F.Price),L+61,T+34,145,39,false,S.Data.Gold>=F.Price,I+100,14);
            }
        }
        else
        {
            const K Acts[]={K::SellBlade,K::SellMail,K::SellStaff,K::SellWheat,K::SellFlower};
            const int Price[]={5,5,10,1,1};
            const int Slots[]={InnB::WornSword,InnB::WornCoat,-1,InnB::Wheat,InnB::Bloom};
            for(int I=0;I<5;++I)
            {
                const int GoodId=Slots[I],N=GoodId<0?S.Data.Qty(It::Staff):S.Pub.Qty[GoodId];
                const double T=Y+60+74.*I;
                if(GoodId<0)Pic(int(It::Staff),X,T,58,58);else ShopSeal(GoodId,X,T,58,N>0);
                Text(FString::Printf(TEXT("%s   ×%d"),GoodId<0?TEXT("橡木法杖"):ItemName(GoodId),N),X+77,T+30,191,17,Ink,0,true);
                const bool Keep=I==0 && S.Pub.Day==1 && !S.Pub.Sales && !S.Pub.Qty[InnB::Sword];
                Choose(Acts[I],Keep?TEXT("订单预留"):FString::Printf(TEXT("卖出   %d 金"),Price[I]),X+276,T+9,155,false,N>0 && !Keep,44);
            }
        }
    }
    void Storage(double X,double Y)
    {
        const auto& V=S.Pub;
        int Index=0;
        for(int GoodId:{InnB::Bread,InnB::Ale,InnB::Potion,InnB::Sword,InnB::Coat,InnB::WornSword,InnB::WornCoat,
            InnB::Wheat,InnB::Malt,InnB::Flour,InnB::Dough,InnB::Iron,InnB::Hide,InnB::Herb,InnB::Bloom,
            InnB::Goo,InnB::Nail,InnB::Dizzy,InnB::Greed,InnB::Imp,InnB::Mist})
        {
            const double L=X+(Index%3)*147.,T=Y+(Index/3)*56.;
            const int N=V.Qty[GoodId];
            if(N)Box(L-2,T-1,141,50,SealInk(),.075,6);
            Badge(GoodId,L,T+2,43,43,N?1.:.42);
            Text(ItemName(GoodId),L+49,T+12,88,13,N?Ink:Umber,0);
            Text(FString::Printf(TEXT("×%d"),N),L+49,T+35,83,14,N?SealInk():Umber,0,N>0);
            ++Index;
        }
        Line(X,Y+397,430);
        Text(FString::Printf(TEXT("法杖 %d   /   备用史莱姆 %d   /   喷火器 %d   /   宝箱 %d"),S.Data.Qty(It::Staff),
            S.Data.Qty(It::Slime),S.Data.Qty(It::Fire),S.Data.Qty(It::Coffer)),X,Y+426,432,15,Ink,1,true);
    }
    void GuildBoard(double X,double Y)
    {
        const auto& V=S.Pub;
        const int Day=V.Day;
        Text(FString::Printf(TEXT("第 %d 周   ·   %s"),(Day-1)/7+1,V.Occasion(Day)),X,Y+12,226,18,Ink,0,true);
        Text(FString::Printf(TEXT("名望  %d   /   30"),V.Fame),X+241,Y+9,193,15,SealInk(),2,true);
        for(int J=0;J<3;++J)
        {
            const double L=X+268+56.*J;
            Box(L,Y+26,53,5,Bronze,.36,2);
            Box(L,Y+26,53*FMath::Clamp((V.Fame-J*10)/10.,0.,1.),5,SealInk(),1,2);
        }
        for(int J=0;J<7;++J)
        {
            const int N=(Day-1)/7*7+J+1;
            const double L=X+63.*J;const bool Current=Day==N;
            const int Raiders=V.InvasionSize(N);
            Frame(L,Y+46,56,69,Current?Lacquer():Light,Current?Sun:Bronze,7,1);
            Text(V.Occasion(N),L+3,Y+64,50,13,Current?Ivory:Ink,1,Current);
            Box(L+11,Y+80,34,1,Current?Sun:Bronze,.66);
            Text(Raiders?FString::Printf(TEXT("%d 人"),Raiders):TEXT("免战"),L+4,Y+96,48,13,
                Current?Accent():Raiders?Umber:SealInk(),1,true);
        }
        Text(S.WonGuild?TEXT("工会登顶！可以继续经营下一周。"):TEXT("每 10 点名望升一星。守满七天且达到三星即可登顶。"),X,Y+143,434,14,Umber);
        Line(X,Y+170,434);
        const int GoodId=V.ContractGood(),Amount=V.ContractNeed();
        ShopSeal(GoodId,X,Y+184,61);
        Text(FString::Printf(TEXT("委托   %s ×%d"),ItemName(GoodId),Amount),X+73,Y+202,206,16,Ink,0,true);
        Text(FString::Printf(TEXT("报酬 %d 金   ·   名望 +1"),V.ContractPay()),X+73,Y+233,202,14,SealInk(),0);
        Choose(K::Contract,Day<2?TEXT("明日开放"):V.CommissionDone?TEXT("已交付"):V.CanContract()?TEXT("交付委托"):TEXT("库存不足"),
            X+280,Y+189,152,V.CanContract(),V.CanContract());
        Line(X,Y+266,434);
        Badge(InnB::ChatArt,X,Y+275,32,32);
        Text(TEXT("冒险家的留言"),X+41,Y+291,390,16,SealInk(),0,true);
        for(int J=0;J<FMath::Min(2,V.Guild.Posts.Num());++J)
        {
            const auto& Post=V.Guild.Posts[J];const double TopY=Y+325+62.*J;
            Box(X,TopY-11,69,25,SealInk(),.12,5);
            Text(FString::Printf(TEXT("第 %d 天"),Post.Day),X+4,TopY+1,61,12,SealInk(),1,true);
            Text(Post.Title,X+81,TopY,350,15,Ink,0,true);
            Text(Post.Body,X+2,TopY+28,430,14,Umber,0);
        }
    }
    void PalaceStore(double X,double Y)
    {
        Frame(X,Y-3,434,44,Lacquer(),Bronze,8);
        Badge(InnB::Soul,X+9,Y+4,30,30);
        Text(FString::Printf(TEXT("精粹 %d"),S.Data.Souls),X+44,Y+19,81,15,Accent(),0,true);
        Badge(InnB::Coin,X+135,Y+4,30,30);
        Text(FString::Printf(TEXT("金币 %d"),S.Data.Gold),X+171,Y+19,90,15,Sun,0,true);
        Badge(InnB::Heart,X+268,Y+5,28,28);
        Text(FString::Printf(TEXT("王座 %d / %d"),S.Data.HP,HpMax),X+301,Y+19,124,15,Ivory,0,true);
        const auto ShowItem=[&](int I,int Icon,const TCHAR* TitleText,const TCHAR* Desc,K Act,const TCHAR* Cost,bool Can)
        {
            const double T=Y+57+97.*I;
            ShopSeal(Icon,X,T,67,Can);
            Text(TitleText,X+79,T+17,195,17,Can?SealInk():Ink,0,true);
            Text(Desc,X+79,T+49,198,14,Umber,0);
            if(I<3)Box(X+78,T+80,354,1,Bronze,.55);
            Choose(Act,Cost,X+287,T+7,147,false,Can);
        };
        ShowItem(0,InnB::Heart,TEXT("修复王座"),TEXT("恢复 14 点生命"),K::Heal,TEXT("1 精粹"),S.Data.Souls>0 && S.Data.HP<HpMax);
        ShowItem(1,InnB::Mist,TEXT("迷雾"),TEXT("阻滞全队 4 秒，伤害 3"),K::BuyMist,TEXT("1 精粹"),S.Data.Souls>0);
        ShowItem(2,InnB::Spikes,TEXT("喷火陷阱"),TEXT("首次入房时伤害 10"),K::BuyFire,TEXT("2 精粹"),S.Data.Souls>1);
        ShowItem(3,InnB::ChestArt,TEXT("工会宝箱"),TEXT("带宝撤离能为工会扬名"),K::BuyCoffer,TEXT("2 金币"),
            S.Data.Gold>=2 && S.TreasureCell()<0 && !S.Have(It::Coffer));
    }
    bool LeftDesk()const
    {
        const auto Spot=S.Desk;
        return S.Panel() && Spot!=D::Board && Spot!=D::Stock && Spot!=D::Bench && Spot!=D::Garden && Spot!=D::Rack;
    }
    void TradePanel()
    {
        if(!S.Panel())return;
        const auto Kind=S.Desk;
        const bool Right=!LeftDesk();
        const double X=Right?1080.:23.,Y=157.,L=X+29,T=Y+96;
        Sheet(X,Y,495,601);
        Hit(E::Block,X-1,Y-1,497,603);
        ShopSeal(IconFor(Kind),X+26,Y+12,58);
        Text(DeskName(Kind),X+96,Y+41,254,22,SealInk(),0,true);
        Choose(K::Close,S.Approaching()?TEXT("取消"):TEXT("关闭"),X+374,Y+21,95,false,!S.Workshop() || S.Approaching(),42,15);
        Line(X+24,Y+77,445);
        switch(Kind)
        {
        case D::Guest:Counter(L,T);break;
        case D::Bench:case D::Smithy:case D::Nest:RecipeList(L,T);break;
        case D::Rack:Brewery(L,T);break;
        case D::Garden:Cultivate(L,T);break;
        case D::Lab:Alchemy(L,T);break;
        case D::Dealer:MerchantMenu(L,T);break;
        case D::Stock:Storage(L,T);break;
        case D::Board:GuildBoard(L,T);break;
        case D::Palace:PalaceStore(L,T);break;
        default:break;
        }
        if(S.Approaching())
        {
            Box(L,T+444,435,37,SealInk(),.1,6);
            Text(S.PlannedJob!=-1?TEXT("已安排，到达后自动开始。右键取消。"):TEXT("正前往工位，可先选配方。右键取消。"),
                L+7,T+462,421,14,SealInk(),1,true);
        }
        else if(S.WorkLeft>0)
        {
            Health({L+217,T+458},1.-S.WorkLeft/S.WorkDuration,Moss,427);
            Text(FString::Printf(TEXT("制作中    %.1f 秒"),S.WorkLeft),L,T+481,431,13,Umber);
        }
        else if(S.NoticeTime>0)
        {
            Box(L,T+444,435,37,SealInk(),.09,6);
            Text(S.Notice,L+7,T+462,421,15,SealInk(),1,true);
        }
        else if(Workroom(Kind))
        {
            const D Rooms[]={D::Bench,D::Rack,D::Smithy,D::Lab};
            const TCHAR* Tabs[]={TEXT("4 烘焙"),TEXT("5 酿酒"),TEXT("6 锻造"),TEXT("7 炼金")};
            for(int I=0;I<4;++I)
                Btn(E::WorkshopView,Tabs[I],L+I*110,T+441,103,39,Kind==Rooms[I],
                    Rooms[I]!=D::Lab || S.Pub.Day>=3,int(Rooms[I]),13);
        }
        if(P.DragMeal>=0)Badge(P.DragMeal,P.Mouse.X-39,P.Mouse.Y-47,75,75);
    }
    void ConfigureRoom(int I)
    {
        const auto Room=S.Data.Rooms[I];
        if(S.CanDress(I)){DefencePanel(I,true);return;}
        const bool Broken=Room==ERoom::Broken;
        const bool Knows=S.Pub.Guild.KnownFire[0]==I;
        const double X=P.Screen(Cell(I),100).X>800?20:1336,Y=289;
        Sheet(X,Y,244,302);Hit(E::Block,X,Y,244,302);
        Text(Court::Active()?Court::Site(I).Name:RoomName(Room),X+21,Y+33,125,17,SealInk(),0,true);
        Box(X+150,Y+19,73,29,Lacquer(),1,6);
        Text(Court::Active()?FString::Printf(TEXT("%.0f×%.0fm"),Court::Site(I).Half.X/50.,Court::Site(I).Half.Y/50.):FString::Printf(TEXT("(%d, %d)"),I/Cols,I%Cols),X+153,Y+33,67,14,Accent(),1,true);
        Line(X+18,Y+57,208);
        const TCHAR* Label=Broken?TEXT("修复后可能开辟捷径。"):
            Room==ERoom::Treasure?TEXT("首名勇者带宝撤离，"):
            Room==ERoom::Throne?TEXT("失守后可按原布置再战。"):TEXT("入侵队伍从这里出发。");
        const TCHAR* RoomHint=Room==ERoom::Treasure?TEXT("工会名望 +2。"):TEXT("");
        Text(Label,X+18,Y+(*RoomHint?78:90),208,14,Ink);
        Text(RoomHint,X+18,Y+102,208,14,Ink);
        Text(Knows?TEXT("骑士记得这里曾有火。"):S.Road.Contains(I)?TEXT("在当前行进路线上"):TEXT("当前路线未经过这里"),X+18,Y+135,208,14,Knows?Wine:SealInk(),1,true);
        if(Broken)Btn(E::Repair,TEXT("修复  10 金币"),X+18,Y+164,208,48,true,S.Data.Gold>=RepairCost);
        else if(Room==ERoom::Treasure)Btn(E::Recover,TEXT("收回宝箱"),X+18,Y+164,208,48,false,true,int(It::Coffer));
        else Choose(K::Close,TEXT("关闭"),X+18,Y+164,208,false,true,48);
        Choose(K::Pin,S.Lure==I?TEXT("收回金袋  +1"):!S.Rich()?TEXT("没有贪财的勇者"):TEXT("投放金袋   −1"),
            X+18,Y+225,208,S.Rich() && !Broken,S.MayLure(I) && (S.Lure>=0 || S.Data.Gold>0),46);
    }
    void DayResults()
    {
        const auto& V=S.Pub;const auto& R=S.Result;
        const bool Weekly=V.Day%7==0 && R.Won,Won=S.CrownedToday && R.Won;
        Sheet(435,106,730,683);
        ShopSeal(Won?InnB::Diadem:Weekly?InnB::Medal:R.Won?InnB::TavernArt:InnB::Rubble,752,124,96);
        for(double WingDir:{-1.,1.})
        {
            const double Tip=800+WingDir*70;
            Path({{Tip,172},{Tip+WingDir*13,164},{Tip+WingDir*26,172},{Tip+WingDir*13,180},{Tip,172}},Bronze,1.6);
            Path({{Tip+WingDir*26,172},{Tip+WingDir*131,172}},Bronze,1.4,.82);
            Path({{Tip+WingDir*37,178},{Tip+WingDir*92,178}},Bronze,1.,.65);
        }
        Text(!R.Won?TEXT("王座失守"):Won?TEXT("夜鸦工会，天下第一！"):Weekly?TEXT("集市散场   ·   一周回顾"):
            S.QuietNight?TEXT("今夜休整"):S.Night.Bags?TEXT("宝物换来了名声"):TEXT("王座守住了"),465,247,671,26,R.Won?SealInk():Wine,1,true);
        Frame(486,278,628,48,Lacquer(),Bronze,9);
        Text(FString::Printf(TEXT("第 %d 天  ·  %s"),V.Day,V.Occasion(V.Day)),501,302,188,16,Ivory,1,true);
        Box(701,288,1,28,Bronze,.9);
        Text(FString::Printf(TEXT("成交  %d 单"),V.Sales),708,302,173,16,Accent(),1,true);
        Box(891,288,1,28,Bronze,.9);
        Badge(InnB::Coin,919,287,30,30);
        Text(FString::Printf(TEXT("收入  %d 金"),V.Revenue),955,302,138,16,Sun,0,true);
        const int Marks[]={InnB::Fortress,!R.Won?InnB::Heart:S.QuietNight?InnB::NightMoon:InnB::ChestArt,
            InnB::Parcel,InnB::Medal,Weekly?InnB::Diadem:InnB::DaySun};
        auto Row=[&](int I,const TCHAR* TitleText,const FString& Value)
        {
            const double MidY=365+I*49.;
            if(I%2)Box(487,MidY-22,626,44,SealInk(),.07,6);
            Badge(Marks[I],497,MidY-17,34,34);
            Text(TitleText,542,MidY,98,16,SealInk(),0,true);
            Text(Value,649,MidY,448,16,Ink,2,true);
        };
        const FString Loss=S.Night.Damage?FString::Printf(TEXT("王座 −%d"),S.Night.Damage):FString(TEXT("王座无损"));
        Row(0,TEXT("地牢"),FString::Printf(TEXT("击败 %d 人    撤退 %d 人    %s"),R.Kills,R.Escaped,*Loss));
        if(R.Won)
        {
            const int MorningHeal=FMath::Min(HpMax-S.Data.HP,S.QuietNight?10:5);
            Row(1,S.QuietNight?TEXT("休整"):TEXT("战利品"),S.QuietNight?
                FString::Printf(TEXT("威胁 %+d    %s"),R.Threat,MorningHeal?
                    *FString::Printf(TEXT("明早王座生命 +%d"),MorningHeal):TEXT("王座生命已满")):
                FString::Printf(TEXT("金币 +%d   精粹 +%d   威胁 %+d"),R.Coin,R.Souls,R.Threat));
            Row(2,TEXT("回收入库"),FString::Printf(TEXT("旧剑 ×%d     旧甲 ×%d     法杖 ×%d"),S.Night.Sword,S.Night.Mail,S.Night.Staff));
            Row(3,TEXT("工会名望"),FString::Printf(TEXT("%d 星     %d / 30    带宝归来 +%d"),S.Grade(),V.Fame,S.Night.Reputation));
            Row(4,Weekly?TEXT("累计成绩"):TEXT("明日安排"),Weekly?FString::Printf(TEXT("守住 %d 夜    委托 %d 次    带宝 %d 人"),
                V.Guild.Wins,V.Guild.Contracts,V.Guild.RichReturns):
                FString::Printf(TEXT("%s   ·   %s%s"),V.Occasion(V.Day+1),V.Baking?TEXT("面包出炉   "):TEXT(""),V.BonusGuest?TEXT("追加一位客人"):V.PeriodHint(V.Day+1)));
            Line(490,600,621);
            Text(Won?TEXT("这座小村庄有了王国第一的冒险家工会。还可以继续营业。"):
                S.WonGuild?TEXT("天下第一的招牌挂好了。明天继续招待老朋友。"):
                TEXT("每 10 点名望升一星。守满七天，拿到三星，成为天下第一。"),477,637,646,15,Moss);
            Choose(K::Claim,Weekly?TEXT("下一周继续营业"):TEXT("清点完毕，迎接明天"),628,689,344,true,true,58,18);
        }
        else
        {
            Row(1,TEXT("王座生命"),TEXT("0 / 50"));
            Text(TEXT("没守住。换个陷阱位置，或给队伍留一个宝箱。"),473,504,654,17,Wine);
            Text(TEXT("重试将恢复开战时的库存和王座生命。"),473,552,654,16,Umber);
            Choose(K::RetryPlan,TEXT("重新布防"),505,664,277,true,true,60,18);
            Choose(K::Retry,TEXT("原布置再战"),811,664,277,false,true,60,18);
        }
    }
