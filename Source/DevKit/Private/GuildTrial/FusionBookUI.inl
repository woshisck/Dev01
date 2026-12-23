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
                Badge(F.Id,L,T+14,53,53);
                Text(FString::Printf(TEXT("%s   ×%d"),ItemName(F.Id),S.Pub.Qty[F.Id]),L+62,T+14,145,14,Ink,0,true);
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
                if(GoodId<0)Pic(int(It::Staff),X,T,62,62);else Badge(GoodId,X,T,62,62);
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
            Badge(GoodId,L,T,47,47,N?1.:.46);
            Text(ItemName(GoodId),L+51,T+11,87,13,Ink,0);
            Text(FString::Printf(TEXT("×%d"),N),L+51,T+34,83,14,N?Moss:Umber,0,true);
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
        Text(FString::Printf(TEXT("名望  %d   /   30"),V.Fame),X+241,Y+12,193,16,Moss,2,true);
        for(int J=0;J<7;++J)
        {
            const int N=(Day-1)/7*7+J+1;
            const double L=X+63.*J;const bool Current=Day==N;
            Frame(L,Y+43,56,73,Current?Sun:Bark,Bronze,7,1);
            Text(V.Occasion(N),L+3,Y+61,50,13,Current?Ink:Ivory);
            Text(V.InvasionSize(N)?FString::Printf(TEXT("%d 人"),V.InvasionSize(N)):TEXT("免战"),L+4,Y+94,48,13,Current?Ink:Jade,1,true);
        }
        Text(S.WonGuild?TEXT("工会登顶！可以继续经营下一周。"):TEXT("每 10 点名望升一星。守满七天且达到三星即可登顶。"),X,Y+143,434,14,Umber);
        Line(X,Y+170,434);
        const int GoodId=V.ContractGood(),Amount=V.ContractNeed();
        Badge(GoodId,X,Y+184,61,61);
        Text(FString::Printf(TEXT("委托   %s ×%d"),ItemName(GoodId),Amount),X+73,Y+202,206,16,Ink,0,true);
        Text(FString::Printf(TEXT("报酬 %d 金   ·   名望 +1"),V.ContractPay()),X+73,Y+233,202,14,Umber,0);
        Choose(K::Contract,Day<2?TEXT("明日开放"):V.CommissionDone?TEXT("已交付"):V.CanContract()?TEXT("交付委托"):TEXT("库存不足"),
            X+280,Y+189,152,V.CanContract(),V.CanContract());
        Line(X,Y+266,434);
        Text(TEXT("冒险家的留言"),X,Y+291,430,16,Ink,0,true);
        for(int J=0;J<FMath::Min(2,V.Guild.Posts.Num());++J)
        {
            const auto& Post=V.Guild.Posts[J];const double TopY=Y+325+62.*J;
            Text(FString::Printf(TEXT("第 %d 天   %s"),Post.Day,*Post.Title),X,TopY,432,15,Wine,0,true);
            Text(Post.Body,X,TopY+27,432,14,Umber,0);
        }
    }
    void PalaceStore(double X,double Y)
    {
        Text(FString::Printf(TEXT("精粹 %d    金币 %d     王座生命 %d / 50"),S.Data.Souls,S.Data.Gold,S.Data.HP),X,Y+19,431,16,Ink,1,true);
        const auto ShowItem=[&](int I,int Icon,const TCHAR* TitleText,const TCHAR* Desc,K Act,const TCHAR* Cost,bool Can)
        {
            const double T=Y+57+97.*I;
            Badge(Icon,X,T,68,68);
            Text(TitleText,X+79,T+13,202,17,Ink,0,true);
            Text(Desc,X+79,T+51,202,14,Umber,0);
            Choose(Act,Cost,X+287,T+7,147,false,Can);
        };
        ShowItem(0,InnB::Heart,TEXT("修复王座"),TEXT("恢复 14 点生命"),K::Heal,TEXT("1 精粹"),S.Data.Souls>0 && S.Data.HP<HpMax);
        ShowItem(1,InnB::Mist,TEXT("迷雾"),TEXT("阻滞全队 4 秒，伤害 3"),K::BuyMist,TEXT("1 精粹"),S.Data.Souls>0);
        ShowItem(2,InnB::Spikes,TEXT("喷火陷阱"),TEXT("首次入房时伤害 10"),K::BuyFire,TEXT("2 精粹"),S.Data.Souls>1);
        ShowItem(3,InnB::ChestArt,TEXT("工会宝箱"),TEXT("带宝撤离能为工会扬名"),K::BuyCoffer,TEXT("2 金币"),
            S.Data.Gold>=2 && S.TreasureCell()<0 && !S.Have(It::Coffer));
    }
    void TradePanel()
    {
        if(!S.Panel())return;
        const auto Kind=S.Desk;
        const bool Right=Kind==D::Board || Kind==D::Stock || Kind==D::Bench || Kind==D::Garden || Kind==D::Lab;
        const double X=Right?1080.:23.,Y=157.,L=X+29,T=Y+96;
        Sheet(X,Y,495,601);
        Hit(E::Block,X-1,Y-1,497,603);
        Badge(IconFor(Kind),X+26,Y+14,56,56);
        Text(DeskName(Kind),X+94,Y+42,256,22,Ink,0,true);
        Choose(K::Close,TEXT("关闭"),X+374,Y+21,95,false,!S.Workshop(),42,15);
        Line(X+24,Y+77,445);
        switch(Kind)
        {
        case D::Guest:Counter(L,T);break;
        case D::Bench:case D::Smithy:case D::Nest:RecipeList(L,T);break;
        case D::Rack:Ferment(L,T);break;
        case D::Garden:Cultivate(L,T);break;
        case D::Lab:Alchemy(L,T);break;
        case D::Dealer:MerchantMenu(L,T);break;
        case D::Stock:Storage(L,T);break;
        case D::Board:GuildBoard(L,T);break;
        case D::Palace:PalaceStore(L,T);break;
        default:break;
        }
        if(S.WorkLeft>0)
        {
            Health({L+217,T+458},1.-S.WorkLeft/S.WorkDuration,Moss,427);
            Text(FString::Printf(TEXT("制作中    %.1f 秒"),S.WorkLeft),L,T+481,431,13,Umber);
        }
        else if(S.NoticeTime>0)Text(S.Notice,L,T+456,435,15,Moss,1,true);
        if(P.DragMeal>=0)Badge(P.DragMeal,P.Mouse.X-39,P.Mouse.Y-47,75,75);
    }
    void ConfigureRoom(int I)
    {
        const auto Room=S.Data.Rooms[I];
        const bool Broken=Room==ERoom::Broken,Free=Room==ERoom::Floor;
        const bool Trap=Room==ERoom::Fire || Room==ERoom::Slime || Room==ERoom::Treasure;
        const bool Knows=S.Pub.Guild.KnownFire[0]==I;
        const double X=P.Screen(Cell(I),100).X>800?30:1210,Y=289;
        Sheet(X,Y,360,302);Hit(E::Block,X,Y,360,302);
        Text(FString::Printf(TEXT("%s   (%d, %d)"),RoomName(Room),I/Cols,I%Cols),X+19,Y+39,322,18,Ink,1,true);
        Line(X+23,Y+69,314);
        const TCHAR* Label=Broken?TEXT("修复后可能出现新的捷径。"):Free?TEXT("把下方的一件道具拖进这个空房。"):
            Room==ERoom::Treasure?TEXT("首名勇者带宝撤离，工会名望 +2。"):
            Room==ERoom::Fire?TEXT("初次入房伤害 10，抗火药可抵挡。"):
            Room==ERoom::Slime?TEXT("攻击重甲骑士时造成双倍伤害。"):Room==ERoom::Throne?TEXT("王座失守后，能按原布置再战。"):TEXT("入侵队伍从这里出发。");
        Text(Label,X+18,Y+97,324,15,Umber);
        Text(Knows?TEXT("骑士记得这里曾经有火。"):S.Road.Contains(I)?TEXT("在当前行进路线上"):TEXT("当前路线没有经过这里"),X+18,Y+131,324,14,Knows?Wine:Moss);
        if(Broken)Btn(E::Repair,TEXT("修复  10 金币"),X+30,Y+164,300,48,true,S.Data.Gold>=RepairCost);
        else if(Trap)Btn(E::Recover,TEXT("收回道具"),X+30,Y+164,300,48,false);
        else Choose(K::Close,TEXT("关闭"),X+30,Y+164,300,false,true,48);
        Choose(K::Pin,S.Lure==I?TEXT("收回金袋  +1"):!S.Rich()?TEXT("没有贪财的勇者"):TEXT("在此投放金袋   −1"),
            X+30,Y+225,300,S.Rich() && !Broken,S.MayLure(I) && (S.Lure>=0 || S.Data.Gold>0),46);
    }
    void DayResults()
    {
        const auto& V=S.Pub;const auto& R=S.Result;
        const bool Weekly=V.Day%7==0 && R.Won,Won=S.CrownedToday && R.Won;
        Sheet(435,106,730,683);
        Badge(Won?InnB::Diadem:Weekly?InnB::Medal:R.Won?InnB::TavernArt:InnB::Rubble,753,124,94,94);
        Text(!R.Won?TEXT("王座失守"):Won?TEXT("夜鸦工会，天下第一！"):Weekly?TEXT("集市散场   ·   一周回顾"):
            S.QuietNight?TEXT("今夜休整"):S.Night.Bags?TEXT("宝物换来了名声"):TEXT("王座守住了"),465,247,671,26,Ink,1,true);
        Text(FString::Printf(TEXT("第 %d 天    ·    %s     /     成交 %d 单     /     收入 %d 金"),V.Day,V.Occasion(V.Day),V.Sales,V.Revenue),
            466,295,667,16,Umber);
        Line(489,325,622);
        auto Row=[&](int I,const TCHAR* TitleText,const FString& Value)
        {
            Text(TitleText,499,363+I*49.,143,16,Umber,0);
            Text(Value,640,363+I*49.,454,17,Ink,2,true);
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
