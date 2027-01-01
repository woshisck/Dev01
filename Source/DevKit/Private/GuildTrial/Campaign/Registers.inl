    void HallMarks()
    {
        const auto& Y=S.Year;
        // Labels are chosen in screen space. Protect both the other labels
        // and the click target on each seated model at every zoom and yaw.
        TArray<FBox2D,TInlineAllocator<24>> Busy;
        Busy.Emplace(V2(0,0),V2(1600,114));
        Busy.Emplace(V2(0,112),V2(108,267));
        auto Reserve=[&](V2 Mark)
        {
            Busy.Emplace(Mark-V2(86,119),Mark+V2(86,61));
        };
        Reserve(P.Screen(Tavern().Trader,99.));
        if(Charter::Trader(Y.Date.Today) && !Y.Date.Pending)Reserve(P.Screen(Charter::Envoy(),99.));
        for(int J=0;J<Y.Bar.Guests.Num();++J)if(Y.Bar.Guests[J].Seated(S.Time))
        {
            const V2 Body=P.Screen(Charter::GuestAt(S.Data,J),70.);
            Busy.Emplace(Body-V2(31,37),Body+V2(31,36));
        }
        for(int J=0;J<Y.Bar.Guests.Num();++J)
        {
            const auto& Gt=Y.Bar.Guests[J];
            if(!Gt.Seated(S.Time))continue;
            const auto Center=P.Screen(Charter::GuestAt(S.Data,J),70.);
            if(Center.X<10 || Center.X>1590 || Center.Y<60 || Center.Y>832)continue;
            const bool HasOrder=Gt.Remaining!=0;
            const bool Clue=!Gt.Tip.IsEmpty() && !Gt.Heard;
            const double X=Center.X,Y0=Center.Y;
            const double Head=Clue?34.:4.;
            V2 Position;
            double Best=MAX_dbl;
            for(double Height:{-105.,-158.,48.,-22.,100.,-208.})
            for(double HorizontalOffset:{0.,-62.,62.,-121.,121.,-178.,178.})
            {
                const V2 Spot(FMath::Clamp(X-68.+HorizontalOffset,25.,1436.),FMath::Clamp(Y0+Height,Head+117.,678.));
                const FBox2D Bounds(Spot-V2(Clue?20.:4.,Head),Spot+V2(Clue?160.:140.,47.));
                double Cost=(Spot+V2(68.,98.)-Center).SizeSquared();
                for(const auto& Old:Busy)if(Bounds.Intersect(Old))Cost+=1.e6;
                if(Cost<Best){Best=Cost;Position=Spot;}
            }
            Busy.Emplace(Position-V2(Clue?20.:4.,Head),Position+V2(Clue?160.:140.,47.));
            const double U=Position.X,Y1=Position.Y;
            if(FMath::Abs(X-U-68.)>70. || Y1>Y0 || Y0-Y1>135.)
                Path({{U+68.,Y1+22.},Center+V2(0.,-18.)},Tawny,1.3);
            const bool Hot=AreaKey(Call::Talk,J,X-39,Y0-60,78,119);
            if(HasOrder || S.Time-Gt.Departed<3.)
            {
                const bool Over=AreaKey(Call::Talk,J,U,Y1,136,43);
                Plate(U,Y1,136,43,Hot || Over);
                if(HasOrder)
                {
                    DayGlyph(Gt.Remaining==2?It::Ale:It::Bread,U+7,Y1+6,31);
                    if(Gt.Remaining==3)DayGlyph(It::Ale,U+34,Y1+6,31);
                }
                const double Margin=HasOrder?(Gt.Remaining==3?67.:41.):6.;
                Text(HasOrder?(Gt.Remaining==3?TEXT("都来点"):Gt.Request()):Gt.Reply,U+Margin,Y1+20,130-Margin,14,HasOrder?Ivory:Accent());
            }
            if(Clue)
            {
                const double X0=U+(J==0?-14.:110.);
                const bool Listen=AreaKey(Call::Gossip,J,X0,Y1-30,45,42);
                Box(X0,Y1-30,44,41,0x56296b,.98,19);
                Text(TEXT("…"),X0,Y1-12,44,20,Lilac,1,true);
                if(Listen)Text(TEXT("听听情报"),X0-34,Y1-51,112,14,Lilac,1,true,1.,true);
            }
        }
        auto Stall=[&](V2 At,int MerchantId)
        {
            const auto Mark=P.Screen(At,99.);
            if(Mark.X<20 || Mark.X>1580 || Mark.Y<45 || Mark.Y>771)return;
            AreaKey(Call::Visit,MerchantId,Mark.X-43,Mark.Y-61,86,124);
            Choice(Call::Visit,MerchantId,Charter::Merchants[MerchantId],Mark.X-80,Mark.Y-113,160,42);
        };
        Stall(Tavern().Trader,0);
        if(Charter::Trader(Y.Date.Today) && !Y.Date.Pending)Stall(Charter::Envoy(),Y.Date.Today==Charter::EEvent::Pedlar?1:2);
    }
    void CellarMarks()
    {
        // Physical targets are projected first. During a rotation or a zoom
        // the small labels must never be covered by a neighbouring machine.
        auto Model=[&](E Act,int Arg,V2 Spot,double W,double H,double Z)
        {
            const V2 Center=P.Screen(Spot,Z);
            const double Scale=FMath::Clamp((P.Screen(Spot+V2(98.,0.),Z)-Center).Size()/53.,.77,1.95);
            Hit(Act,Center.X-W*Scale*.5,Center.Y-H*Scale*.5,W*Scale,H*Scale,Arg);
        };
        // The old left-hand brewery is now an empty room. Do not route
        // floor clicks there to the chapter's large brewing hit volumes.
        Model(E::Block,-1,{-660.,452.},745.,410.,113.);
        Model(E::Take,1,Charter::Stove(),161.,180.,137.);
        Model(E::Take,0,Charter::Casks(),139.,98.,68.);
        Model(E::Take,2,Tavern().Stations[2],82.,108.,74.);
        Model(E::Guild,Signal(Call::Book),Charter::Books(),135.,104.,99.);
        for(int J=0;J<6;++J)
        {
            const auto Bench=Charter::EBench(J);
            Model(J==2?E::OpenPot:E::Guild,J==2?-1:Signal(Call::Work,J),Charter::Workspace(Bench),
                  J==2?172.:J==0?199.:J==5?96.:155.,J==4?135.:J==5?84.:103.,J==4?141.:100.);
        }
        auto Marker=[&](int Id,const TCHAR* Label,double W,double Offset)
        {
            const auto Pos=P.Screen(Id==6?Charter::Books():Charter::Workspace(Charter::EBench(Id)),103.);
            if(Pos.X<10 || Pos.X>1590 || Pos.Y<0 || Pos.Y>830)return;
            const bool Pot=Id==2;
            const int Arg=Pot?-1:Id==6?Signal(Call::Book):Signal(Call::Work,Id);
            Btn(Pot?E::OpenPot:E::Guild,Label,FMath::Clamp(Pos.X-W*.5,19.,1581.-W),
                FMath::Clamp(Pos.Y+Offset,109.,668.),W,41,false,true,Arg,15);
        };
        Marker(0,TEXT("料理台"),128,-64.);
        Marker(1,TEXT("炼金桌"),127,-39.);
        Marker(2,S.Year.Lab.Jobs[3].Days?TEXT("坩埚 · 炼制中"):TEXT("坩埚"),145,-52.);
        Marker(3,TEXT("工作台"),137,-44.);
        Marker(4,TEXT("熔炉"),112,-51.);
        Marker(5,TEXT("铁砧 · 未开放"),144,18.);
        Marker(6,TEXT("书架"),94,21.);
        const auto Disabled=P.Screen({-529.,494.},8.);
        if(Disabled.X>105 && Disabled.X<1495 && Disabled.Y>156 && Disabled.Y<672)
        {
            Plate(Disabled.X-89,Disabled.Y-21,178,42);
            Text(TEXT("空房间"),Disabled.X-89,Disabled.Y,178,15,Tawny);
        }
        for(int J=0;J<3;++J)
        {
            const V2 At=J==0?Charter::Casks():J==1?Charter::Stove():Tavern().Stations[2];
            const V2 Spot=P.Screen(At,J==0?64.:J==1?162.:88.);
            if(Spot.X<0 || Spot.X>1600 || Spot.Y<5 || Spot.Y>803)continue;
            const double W=J==2?191.:181.;
            const double X=FMath::Clamp(Spot.X-W*.5,12.,1588.-W);
            const double V=FMath::Clamp(Spot.Y+(J==0?17.:J==2?-82.:-79.),112.,665.);
            const auto Id=Product(J);
            const bool Ready=S.Time-S.MadeAt[J]<1.5;
            const auto Action=J==0?TEXT("酿麦酒"):J==1?TEXT("烤面包"):TEXT("培育小史莱姆");
            const auto Sub=Ready?FString::Printf(TEXT("已入库   现有 %d"),S.Data.Qty(Id)):
                J==2?FString::Printf(TEXT("池中培育   库存 %d"),S.Data.Qty(Id)):
                FString::Printf(TEXT("耗 1 小麦   余 %d"),S.Data.Qty(It::Wheat));
            const bool Over=Hit(E::Take,X,V,W,58,J);
            const auto HitNow=P.At(P.Mouse);
            const bool Hover=Over || (HitNow.Act==E::Take && HitNow.Param==J);
            if(Ready || Hover)Outline(At,J==2?V2(72,79):V2(128,88),Ready?Jade:Sun,11.,2.8);
            Frame(X,V,W,58,Hover?Enamel():Dark,Ready?Jade:Sun,8);
            DayGlyph(Id,X+7,V+8,39.);
            Text(Action,X+51,V+16,W-56,15,Ivory,0,true);
            Text(Sub,X+51,V+39,W-56,13,Ready?Jade:Sun,0);
        }
    }
    void OrderList()
    {
        const auto& Y=S.Year;
        if(!Y.Bar.Guests.IsValidIndex(Y.Guest))return;
        const auto& Gt=Y.Bar.Guests[Y.Guest];
        const auto Person=P.Screen(Charter::GuestAt(S.Data,Y.Guest),85.);
        const int RowsShown=FMath::Clamp(Y.Menu.Num()-Y.Leaf*Charter::PerPage,1,Charter::PerPage);
        const double H=116.+RowsShown*60.+(Y.Menu.Num()>Charter::PerPage?53.:0.);
        const bool Right=Person.X<894.;
        const double X=FMath::Clamp(Person.X+(Right?46.:-339.),30.,1270.);
        const double V=FMath::Clamp(Person.Y-103.,126.,802.-H);
        Veil(Shadow,.24);
        AreaKey(Call::Dismiss,0,-2000,-2000,6000,6000);
        Plate(X,V,293,H,true);Hit(E::Block,X,V,293,H);
        Text(Charter::Roles[Gt.Role],X+17,V+26,169,17,Sun,0,true);
        Text(Gt.Request(),X+17,V+59,245,14,Accent(),0);
        Choice(Call::Dismiss,0,TEXT("收起"),X+206,V+15,72,38,false,true,13);
        if(Y.Menu.Num()==0)
        {
            Text(TEXT("没有合适的存货"),X+17,V+104,259,16,Ivory);
            Text(TEXT("按 B 去后厨补货"),X+17,V+138,259,14,Tawny);
        }
        for(int J=0;J<RowsShown;++J)
        {
            const int Row=J+Y.Leaf*Charter::PerPage;
            if(!Y.Menu.IsValidIndex(Row))continue;
            const auto Id=Y.Menu[Row];
            if(Id==It::None)continue;
            const double Top=V+82+J*60;
            const bool Hot=AreaKey(Call::Offer,int(Id),X+11,Top,271,55);
            Box(X+11,Top,271,55,Id==Y.Selected?Enamel():Hot?Lacquer():Dark,.97,7);
            DayGlyph(Id,X+17,Top+7,40);
            Text(Charter::Name(Id),X+69,Top+27,151,15,Ivory,0,true);
            Text(FString::Printf(TEXT("×%d"),S.Data.Qty(Id)),X+214,Top+27,52,14,Tawny,2);
        }
        if(Y.Menu.Num()>Charter::PerPage)PageNav(Charter::PerPage,Y.Menu.Num(),X+11,V+H-62);
        if(Y.Selected==It::None)return;
        const double U=Right?X+304:X-377;
        const auto Id=Y.Selected;
        ClerkCard(Id,U,V,367,251);
        Hit(E::Block,U,V,367,251);
        Text(FString::Printf(TEXT("售价  %d 金币"),S.Quote(Y.Guest,Id)),U+19,V+209,149,16,Sun,0,true);
        Choice(Call::Serve,int(Id),TEXT("出售"),U+183,V+184,165,49,true);
    }
    void TradeBook()
    {
        const auto& Y=S.Year;
        const auto Kind=Y.Store;
        const bool CanSell=Kind==Charter::EShop::Pedlar || Kind==Charter::EShop::Black;
        const bool Sale=Kind==Charter::EShop::Black && Y.Date.Today==Charter::EEvent::Sale;
        const FString Head=FString::Printf(TEXT("%s%s"),Charter::Merchants[int(Kind)],Sale?TEXT("  ·  清仓半价"):TEXT(""));
        LeafTitle(Head,260,66,1080,763,FString::Printf(TEXT("持有   %d 金币     /     %d 灵魂"),S.Data.Gold,S.Data.Souls));
        if(CanSell)
        {
            Choice(Call::ShopSide,0,TEXT("买入"),303,95,102,42,!Y.Selling);
            Choice(Call::ShopSide,1,TEXT("卖出"),412,95,102,42,Y.Selling);
        }
        const auto ForSale=Charter::Offers(Kind);
        const auto Owned=Y.SellList(S.Data);
        const int N=Y.Selling?Owned.Num():ForSale.Num();
        const int Start=Y.Leaf*Charter::PerPage;
        if(!N)Text(TEXT("目前没有对方收购的东西。"),344,433,910,17,Umber);
        for(int J=0;J<Charter::PerPage && Start+J<N;++J)
        {
            const auto Id=Y.Selling?Owned[Start+J]:ForSale[Start+J].Id;
            const Charter::FOffer Offer=Y.Selling?Charter::FOffer{Id,Charter::Price(Id)}:ForSale[Start+J];
            const int Left=Y.Selling?S.Data.Qty(Id):Y.Left(Offer);
            const int Price=Y.Selling?Offer.Cost:Y.Cost(Offer);
            const bool Enabled=Left!=0 && (Y.Selling || (Offer.Souls?S.Data.Souls:S.Data.Gold)>=Price);
            const double V=195+J*87;
            Box(298,V,1002,80,Umber,.069,7);
            DayGlyph(Id,315,V+11,57);
            Text(Charter::Name(Id),390,V+24,219,17,Ink,0,true);
            Text(Y.Selling?Charter::Marks(Id):FString::Printf(TEXT("持有 ×%d%s"),S.Data.Qty(Id),
                Left<0?TEXT(""):*FString::Printf(TEXT("     余 %d"),Left)),390,V+55,219,13,Umber,0);
            CopyLines(Charter::Copy(Id),619,V+24,353,19,13,Umber);
            Text(FString::Printf(TEXT("%d %s"),Price,Offer.Souls?TEXT("灵魂"):TEXT("金币")),983,V+39,131,15,Offer.Souls?0x512d70:Wine,1,true);
            Choice(Y.Selling?Call::Sell:Call::Buy,int(Id),Left==0?TEXT("售罄"):Y.Selling?TEXT("出售"):TEXT("买入"),
                   1130,V+15,152,50,false,Enabled);
        }
        PageNav(Charter::PerPage,N,302,745);
        const FString Desc=Y.Locked(S.Inn())?TEXT("今日已确认，只可查看"):Kind==Charter::EShop::Supply?TEXT("常驻供货商只售卖原料"):
            Kind==Charter::EShop::Pedlar?TEXT("收购食物、饮品与完好装备"):Kind==Charter::EShop::Black?TEXT("违禁品、破损装备也可出售"):TEXT("看清金币和灵魂两种标价");
        Text(Desc,605,763,676,15,Umber,2);
    }
