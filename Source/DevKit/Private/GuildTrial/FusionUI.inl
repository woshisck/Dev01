    using D=EPlace;
    using K=EDeal;
    void Badge(int I,double X,double Y,double W,double H,double Opacity=1.)
    {
        if(Portrait(P.BadgeLook(I),X,Y,W,H,Opacity))return;
        if(const auto* Brush=P.ShopArt.Get(I))
            FSlateDrawElement::MakeBox(Out,++Layer,Rect(X,Y,W,H),Brush,ESlateDrawEffect::None,Tint(0xffffff,Opacity));
    }
    void Choose(K Command,const FString& Label,double X,double Y,double W,bool Primary=false,bool Enabled=true,
        double H=49.,double Font=16.)
    {Btn(E::Guild,Label,X,Y,W,H,Primary,Enabled,int(Command),Font);}
    int IconFor(D Which)const
    {
        const int Art[]={InnB::TavernArt,InnB::Cloche,InnB::Bread,InnB::Ale,InnB::AnvilArt,InnB::GardenArt,
            InnB::Cauldron,InnB::BigSlime,InnB::FarmerFace,InnB::Board,InnB::Pantry,InnB::Demon};
        return Art[int(Which)];
    }
    D Suggest()const
    {
        const auto& V=S.Pub;
        if(S.Workshop())return S.WalkingTo;
        const int Order=S.Seller();
        if(V.Ripe && (Order<0 || S.Desk!=D::Guest || V.Orders[Order].Want==InnB::Bread))return D::Bench;
        if(Order>=0)
        {
            const int Want=V.Orders[Order].Want;
            if(!V.Qty[Want] && S.Desk==D::Guest)
            {
                if(Want==InnB::Sword || Want==InnB::Coat)
                    return V.Qty[Want==InnB::Sword?InnB::WornSword:InnB::WornCoat] || (V.Qty[InnB::Iron] && V.Qty[InnB::Hide])?D::Smithy:D::Dealer;
                if(Want==InnB::Ale && (V.Qty[InnB::Malt] || V.Qty[InnB::Wheat]))return D::Rack;
                if(Want==InnB::Potion && V.Qty[InnB::Herb] && V.Day>=3)return D::Lab;
                return D::Dealer;
            }
            return D::Guest;
        }
        if(V.AllDone() && S.NeedFood())return V.Qty[InnB::Dough] || V.Qty[InnB::Flour] || V.Qty[InnB::Wheat]?D::Bench:D::Dealer;
        if(V.Day==2 && V.Crop[0]<0 && !V.Qty[InnB::Wheat])return D::Garden;
        return D::None;
    }
    FString BusinessGuide()const
    {
        const auto& V=S.Pub;
        if(S.Speed==0 && S.CanTime() && !S.Combat())return TEXT("已暂停。空格恢复，按 1 / 2 / 3 选择速度。");
        if(S.Trading())
        {
            if(S.OnStairs())return S.Backstage?TEXT("正在从吧台后门下楼，客人留在前厅。"):TEXT("正在沿楼梯返回吧台。");
            if(S.Witness>=0)return FString::Printf(TEXT("%s正往门里看！按 L 关门，避免暴露。"),S.Watcher());
            if(S.ReportTime>0 && !S.Panel())return S.StaffReport;
            if(P.Overview)return TEXT("点楼梯或按 B 过门。按 H 返回近景。");
            if(S.Fitting)return TEXT("拖动物品布置，双击查看房间。关门施工可避开客人。");
            if(S.FullHouse())return FString::Printf(TEXT("满座预览  ·  %d 座。只展示座位，不计入营业。"),Dining::Seats(S.Data));
            if(S.Building)return TEXT("每侧扩建增加两桌六座。按 F1 查看收放规则。");
            if(S.QueueOrder>=0)return TEXT("看板娘正把选好的商品送到柜台。");
            if(S.Approaching() && S.PlannedJob!=-1)return TEXT("到达工位后自动制作，完成时才会扣除材料。");
            if(S.WalkingTo!=D::None)return FString::Printf(TEXT("正在前往%s。右键可以取消。"),DeskName(S.WalkingTo));
            if(S.WorkLeft>0)return TEXT("制作中。完成后会自动入库。");
            if(S.Desk==D::Board)return TEXT("布告板已暂停时间。按 G 返回。");
            if(S.Desk==D::Stock)return TEXT("这里能查看库存。顾客和工会委托会用掉同一批货。");
            if(S.Desk==D::Lab)return TEXT("把光点拖进金圈，再点炼制。越精细，越不容易被识破。");
            if(S.Desk==D::Nest)return TEXT("喂面包能提升攻击。黏液既能烤面包，也能入药。");
            if(S.Desk==D::Garden)return TEXT("小麦能磨面、制麦芽。月光花留到第 3 天炼药。");
            if(S.Desk==D::Dealer)return TEXT("缺材料可以买，旧装备和收成也能换金币。");
            if(S.Desk==D::Smithy)return V.Qty[InnB::Sword] && V.Day==1?
                TEXT("短剑已修好。按 8 回柜台，把剑交给骑士。"):TEXT("修补地牢带回的旧件，或用铁锭和皮革造一件新的。");
            if(S.Desk==D::Bench)
            {
                if(V.Ripe)return TEXT("昨晚的面包出炉了。点「取出黑面包」。");
                if(V.Baking)return TEXT("面团要发酵一晚。关掉面板，明早回来取面包。");
                if(V.Qty[InnB::Dough])return TEXT("面团揉好了。点「放入发酵柜」，明早收取四份面包。");
                if(!V.Qty[InnB::Flour])return V.Qty[InnB::Wheat]?TEXT("把小麦磨成面粉，再揉面。"):TEXT("向游商买面粉，或去花圃收获小麦。");
                return TEXT("点「制作」揉面团。井水免费，面粉消耗一份。");
            }
            if(S.Desk==D::Rack)
            {
                if(S.Seller()>=0 && V.Orders[S.Seller()].Want==InnB::Ale && V.Qty[InnB::Ale])return TEXT("麦芽酒已备好。按 8 回柜台交付。");
                return V.Qty[InnB::Malt]?FString::Printf(TEXT("一份麦芽加井水可以酿出 %d 杯酒。"),S.YieldOf(1)):TEXT("用小麦制麦芽，再酿成酒。花圃在第 2 天开放。");
            }
            if(S.Desk==D::Guest && S.Seller()>=0)
            {
                const auto& Order=V.Orders[S.Seller()];
                if(!V.Qty[Order.Want] && V.Day>1 && S.Data.Gold<5 && Suggest()==D::Dealer)
                    return TEXT("缺钱时可在花圃免费种小麦，收获后卖给游商。");
                if(!V.Qty[Order.Want])return V.Day==1 && !V.Sales?
                    TEXT("他要的是你捡到的短剑！按 6 去锻造间修好。"):
                    FString::Printf(TEXT("缺%s。点「去补货」，这位客人会等你。"),ItemName(Order.Want));
                return V.Tray==Order.Want?TEXT("货选对了。点击「柜台交付」，看板娘会自己走过去。"):
                    FString::Printf(TEXT("选中%s再交付，或者直接把它拖到客人身上。"),ItemName(Order.Want));
            }
            if(S.Panel())return TEXT("按 Esc 关闭，或直接点下一个工位。");
            if(S.Backstage)return S.CrewBusy()?TEXT("工匠正在施工。按 B 回前厅，或按 8 接单。"):
                TEXT("点工位制作，或选「设备建造」升级。按 B 回前厅。");
            if(S.CrewBusy() && V.AllDone())return TEXT("等工匠完工后就能离开酒馆。");
            if(V.Ripe)return TEXT("面包已出炉。按 4 去烘焙间取货。");
            if(S.Seller()>=0)return V.Day==1 && !V.Sales?
                TEXT("老熟人来买剑了。点击他的订单气泡，或右键点他。"):
                TEXT("客人正在柜台等你。点气泡查看订单。");
            if(!V.AllDone())return V.Sales?TEXT("客人会自己落座。可以先备货，或看看工会布告板。"):
                FString::Printf(TEXT("第 %d 天    %s"),V.Day,V.PeriodHint(V.Day));
            if(S.NeedFood())return V.Qty[InnB::Dough]?TEXT("把面团放进烘焙间的发酵柜，给明早备货。"):
                V.Qty[InnB::Flour]?TEXT("今日订单已完成。按 4 去烘焙间，给明天揉一份面团。"):TEXT("向游商买一份面粉，给明天备货。");
            return V.Quiet()?TEXT("今晚休战。备好货就可以打烊，王座最多恢复 10 点生命。"):
                TEXT("客人都走了。去魔王城，把今天的客人迎进地牢。");
        }
        if(S.Planning())
        {
            if(S.Desk==D::Palace)return TEXT("精粹可以换陷阱、迷雾或生命。金币能换宝箱。");
            if(!S.DoneForDay())return TEXT("可以提前布防。回酒馆完成订单和备货，再来迎敌。");
            if(V.Quiet())return TEXT("今晚没有入侵。回酒馆打烊，房间布局会保留。");
            if(S.Have(It::Coffer) && V.Day==1)return TEXT("把宝箱拖进第一个空房能赚名望，留着则能收战利品。");
            return S.Rich()?TEXT("点击房间投放金袋，查看勇者改道。准备好就迎敌。"):
                TEXT("勇者会记住上次的火焰。收回陷阱，换一间房试试。");
        }
        if(S.RaidActive() && S.Combat())
        {
            if(!S.Speed)return S.Profile>=0?TEXT("已固定勇者信息。右键取消，空格继续。"):
                TEXT("悬停查看今天的交易，点击勇者固定信息。空格继续。");
            if(S.MistLeft>0)return FString::Printf(TEXT("迷雾困住了讨伐队    %.1f 秒"),S.MistLeft);
            if(S.CanCast())return TEXT("按 R 撒灰。勇者在 3 秒内无法击中王座。");
            if(S.Clash>=0 && S.Clash!=Dais)return TEXT("史莱姆优先攻击重甲骑士，对他造成双倍伤害。");
            if(!S.CountAlive(true) && S.CountAlive())return TEXT("幸存者正在撤离。带宝返乡的勇者会为工会扬名。");
            if(V.Day==1 || V.Day==2)return TEXT("按空格暂停，移到勇者身上可以查看他买了什么。");
        }
        return TEXT("");
    }
    void RateControls()
    {
        const E Keys[]={E::Pause,E::Normal,E::Fast,E::Triple};
        const TCHAR* Words[]={TEXT("暂停"),TEXT("1×"),TEXT("2×"),TEXT("3×")};
        const int N=Fusion()?4:3;
        const double W=240./N;
        for(int I=0;I<N;++I)
        {
            const bool Lead=(S.Beat==Step::Pause && I==0) || (S.Beat==Step::Play && I==1);
            const double X=1269.+I*W;
            const bool Hot=Hit(Lead || S.CanTime()?Keys[I]:E::Block,X,831,W,41);
            const bool Active=Lead || S.Speed==I;
            if(Lead)Halo(X,831,W,41,Sun);
            if(Active)Wash(X+1,832,W-2,39,0xffdf95,0xe4aa55,6);
            else if(Hot && S.CanTime())Box(X+1,832,W-2,39,Enamel(),1.,6);
            else if(I && I-1!=S.Speed)Box(X,844,1,17,Light,.2);
            Text(I==1 && S.Beat==Step::Play?TEXT("播放"):Words[I],X+1,850,W-2,14,Active?Ink:Ivory,1,true);
        }
    }
    TArray<FBox2D,TInlineAllocator<9>> Markers;
    bool Stamp(double X,double& Y,double W,double H)
    {
        for(double Offset:{0.,-46.,46.,-92.,92.})
        {
            const double T=Y+Offset;
            if(T<128 || T+H>681)continue;
            const FBox2D Bounds({X-4,T-5},{X+W+4,T+H+5});
            if(Markers.ContainsByPredicate([&](const FBox2D& Box2){return Box2.Intersect(Bounds);}))continue;
            Markers.Add(Bounds);Y=T;return true;
        }
        return false;
    }
    void InnSign(D Spot,bool Main)
    {
        if(S.Desk==Spot || (Downstairs(Spot) && S.Data.Shops.Find(TradeId(Spot))<0))return;
        const V2 Target=WorkPoint(S.Data,Spot);
        const V2 Pt=P.Screen(Target,Spot==D::Dealer?235.:Spot==D::Rack?228.:Spot==D::Lab?190.:178.);
        if(Pt.X<35 || Pt.X>1565 || Pt.Y<55 || Pt.Y>748)return;
        const bool FreshLoaf=Spot==D::Bench && S.Pub.Ripe;
        const bool Pending=Spot==D::Lab && S.Pub.Day<3;
        const FString Label=FreshLoaf?TEXT("面包出炉 ×4"):Pending?TEXT("炼金间 · 第3天"):DeskName(Spot);
        const double W=Label.Len()*18.+53.;
        const double X=FMath::Clamp(Pt.X-W*.5,15.,1585.-W);
        double Y=FMath::Clamp(Pt.Y-33.,136.,646.);
        if(!Stamp(X,Y,W,37))return;
        const bool Highlight=Main || S.WalkingTo==Spot;
        const bool Hot=Hit(E::Guild,X-3,Y-2,W+6,41,int(ShopAction(Spot)));
        if(Hot || Highlight)
        {
            const bool Trader=Spot==D::Dealer;
            const bool Both=Spot==D::Rack || Spot==D::Bench;
            if(Hot)Outline(Target,Trader?V2(51,51):Both?V2(153,83):V2(91,82),Highlight?Sun:Accent(),12,2.);
            Halo(X,Y,W,37,Highlight?Sun:Accent());
        }
        if(Highlight || Hot)
        {
            Box(X,Y+2,W,37,Shadow,.47,6);
            Paper(X,Y,W,37,1.,Highlight?0xffe7bd:0xffffff);
        }
        else
        {
            Frame(X,Y,W,37,Dark,Pending?0x8f7d73:0xc59855,7,Pending?.75:.96);
            Box(X+38,Y+5,W-45,1,Light,.16);
        }
        Badge(FreshLoaf?InnB::Bread:IconFor(Spot),X+2,Y+1,35,35,Pending?.69:1.);
        Text(Label,X+38,Y+18,W-47,14,Hot || Highlight?Ink:Pending?Tawny:Ivory,1,true);
    }
    void GuestLabels()
    {
        const auto& V=S.Pub;
        if(S.Trading() && !S.Building)
        {
            if(S.OnStairs() || P.Overview || S.Fitting)return;
            const D Mark=Suggest();
            if(S.Panel())
            {
                const double L=LeftDesk()?18.:1074.;
                Markers.Add(FBox2D({L,147.},{L+506.,768.}));
            }
            if(!S.Backstage && S.Seller()>=0)
            {
                const auto& O=V.Orders[S.Seller()];
                const V2 Q=P.Screen(FRun::GuestPosition({0,141}),219);
                const bool Offscreen=Q.X<121 || Q.X>1479 || Q.Y<145 || Q.Y>728;
                const double Min=S.Panel() && LeftDesk()?530.:21.,Max=S.Panel() && !LeftDesk()?860.:1369.;
                const double X=FMath::Clamp(Q.X-105.,Min,Max),Y=FMath::Clamp(Q.Y-78.,144.,599.);
                Markers.Add(FBox2D({X-5,Y-6},{X+215,Y+95}));
                const bool Hot=Hit(E::Guild,X,Y,210,79,int(K::Order));
                if(P.DragMeal>=0 || Mark==D::Guest)Halo(X,Y,210,79,P.DragMeal==O.Want?Jade:Sun);
                Frame(X,Y,210,79,Hot?Light:Sand,P.DragMeal==O.Want?Jade:0xb67c37,13,1);
                Box(X+7,Y+7,65,65,0xc69c5b,.42,32);
                Box(X+9,Y+9,61,61,0xfff7df,.95,31);
                Badge(O.Want,X+9,Y+8,62,62);
                Text(Offscreen?TEXT("回柜台   8"):V.Profile(O.Role).Name,X+83,Y+21,112,13,SealInk(),0);
                Text(ItemName(O.Want),X+83,Y+49,114,18,Ink,0,true);
                if(!Offscreen)Path({{X+93,Y+77},{X+105,Y+89},{X+117,Y+77}},0xb67c37,4);
                if(!Offscreen)Path({{X+93,Y+74},{X+105,Y+85},{X+117,Y+74}},Hot?Light:Sand,5);
            }
            for(auto Spot:{D::Bench,D::Rack,D::Smithy,D::Lab,D::Dealer,D::Garden,D::Nest})
            {
                if(Downstairs(Spot)!=S.Backstage)continue;
                if(V.Day<2 && (Spot==D::Nest || Spot==D::Garden))continue;
                InnSign(Spot,Spot==Mark);
            }
            if(!S.Way.IsEmpty())
            {
                const V2 Q=P.Screen(S.Way.Last(),3);
                Path({Q+V2(-11,0),Q+V2(0,-7),Q+V2(11,0),Q+V2(0,7),Q+V2(-11,0)},Sun,2.3);
            }
            KeyDoor();
            if(S.Backstage && S.Data.Shops.Find(1)>=0 && (V.RipeBed(0) || V.RipeBed(1)))Callout(P.Screen(WorkPoint(S.Data,EPlace::Garden),99),TEXT("可以收获"),116,Jade,14);
        }
    }
    #include "GuildTrial/CellarUI.inl"
    void CampaignStrip()
    {
        const auto& V=S.Pub;
        if(S.Trading() && !S.Building)HallTools();
        if(S.Trading() && S.Building)
        {
            for(int I=0;I<2;++I)
            {
                const TCHAR* WingSide=I?TEXT("东"):TEXT("西");
                const FString Title=S.Data.HasWing(I)?FString::Printf(TEXT("收起%s厅   −6 座"),WingSide):
                    FString::Printf(TEXT("扩建%s厅   +6 座"),WingSide);
                Btn(E::Wing,Title,440+I*208,814,197,56,false,true,I,15);
            }
            Btn(E::PreviewSeats,S.FullHouse()?TEXT("结束预览"):TEXT("满座预览"),856,814,148,56,S.FullHouse(),true,-1,15);
            Btn(E::Build,FString::Printf(TEXT("完成布置  ·  %d 座"),Dining::Seats(S.Data)),1016,814,222,56,!S.FullHouse(),true,-1,15);
        }
        if(S.Planning())
        {
            Tool(E::Guild,int(K::Palace),InnB::ChestArt,TEXT("魔王军补给"),445,816,190,56);
            Tool(E::Sandbox,-1,InnB::MapArt,TEXT("沙盒试摆"),648,816,161,56);
            Tool(E::Guild,int(K::OpenCastle),InnB::TavernArt,TEXT("回酒馆"),822,816,151,56,false,!S.Panel());
            Tool(E::Guild,int(K::Raid),InnB::Guard,V.Quiet()?TEXT("今夜休战"):S.DoneForDay()?TEXT("迎接讨伐"):TEXT("先完成营业"),
                986,814,226,60,true,!V.Quiet() && S.DoneForDay() && !S.Panel());
            if(!S.Panel() && (S.Focus<0 || S.Focus>=Count || P.Screen(Cell(S.Focus),100).X<=800))
            {
                const int N=V.Raiders();
                const double Height=81.+FMath::Max(1,N)*45.;
                Plate(20,146,220,Height);
                Badge(InnB::NightMoon,31,151,34,34);
                Text(TEXT("今夜讨伐"),70,168,99,16,Pale,0,true);
                Text(FString::Printf(TEXT("%d 人"),N),166,168,54,15,Accent(),2,true);
                Box(35,189,189,1,Sun,.4);
                if(N==0)Text(TEXT("今夜休战"),36,212,185,15,Ivory);
                for(int I=0;I<N;++I)
                {
                    const auto& O=V.Orders[I];
                    const auto& Bio=V.Profile(O.Role);
                    const double Y=194.+I*45.;
                    Badge(InnB::VisitorFace+O.Role,33,Y,41,41);
                    Text(Bio.Name,81,Y+19,69,15,Ivory,0,true);
                    Text(Bio.Job,150,Y+19,76,13,Accent(),2);
                }
                Text(S.Lure>=0?TEXT("金袋已放置，可收回"):S.Rich()?TEXT("贪财勇者会追逐金袋"):N?TEXT("本次没有贪财勇者"):TEXT("回酒馆打烊休整"),30,146+Height-20,200,12,Tawny);
            }
        }
        if(S.RaidActive() && S.Combat())
        {
            if(V.Qty[InnB::Mist] || S.MistUses)Tool(E::Guild,int(K::ThrowMist),InnB::Mist,FString::Printf(TEXT("迷雾 ×%d"),V.Qty[InnB::Mist]),27,817,175,53,false,!S.MistUses);
            if(V.Qty[InnB::Imp] || S.ImpUses)Tool(E::Guild,int(K::Ambush),InnB::Imp,FString::Printf(TEXT("小恶魔 ×%d"),V.Qty[InnB::Imp]),215,817,180,53,false,!S.ImpUses);
        }
    }
