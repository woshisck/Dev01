    using D=EPlace;
    using K=EDeal;
    void Badge(int I,double X,double Y,double W,double H,double Opacity=1.)
    {
        if(const auto* Brush=P.ShopArt.Get(I))
            FSlateDrawElement::MakeBox(Out,++Layer,Rect(X,Y,W,H),Brush,ESlateDrawEffect::None,Tint(0xffffff,Opacity));
    }
    void Choose(K Command,const FString& Label,double X,double Y,double W,bool Primary=false,bool Enabled=true,
        double H=49.,double Font=16.)
    {Btn(E::Guild,Label,X,Y,W,H,Primary,Enabled,int(Command),Font);}
    int IconFor(D Which)const
    {
        const int Art[]={InnB::TavernArt,InnB::Cloche,InnB::GrindArt,InnB::Bread,InnB::AnvilArt,InnB::GardenArt,
            InnB::Cauldron,InnB::BigSlime,InnB::FarmerFace,InnB::Board,InnB::Pantry,InnB::Demon};
        return Art[int(Which)];
    }
    D Suggest()const
    {
        const auto& V=S.Pub;
        if(S.Workshop())return S.WalkingTo;
        const int Order=S.Seller();
        if(V.Ripe && (Order<0 || S.Desk!=D::Guest || V.Orders[Order].Want==InnB::Bread))return D::Rack;
        if(Order>=0)
        {
            const int Want=V.Orders[Order].Want;
            if(!V.Qty[Want] && S.Desk==D::Guest)
            {
                if(Want==InnB::Sword || Want==InnB::Coat)
                    return V.Qty[Want==InnB::Sword?InnB::WornSword:InnB::WornCoat] || (V.Qty[InnB::Iron] && V.Qty[InnB::Hide])?D::Smithy:D::Dealer;
                if((Want==InnB::Ale && V.Qty[InnB::Malt]) || (Want==InnB::Potion && V.Qty[InnB::Herb]))return D::Bench;
                return D::Dealer;
            }
            return D::Guest;
        }
        if(V.AllDone() && S.NeedFood())return V.Qty[InnB::Dough]?D::Rack:V.Qty[InnB::Flour]?D::Bench:D::Dealer;
        if(V.Day==2 && V.Crop[0]<0 && !V.Qty[InnB::Wheat])return D::Garden;
        return D::None;
    }
    FString BusinessGuide()const
    {
        const auto& V=S.Pub;
        if(S.Speed==0 && S.CanTime() && !S.Combat())return TEXT("已暂停。空格恢复，按 1 / 2 / 3 选择速度。");
        if(S.Trading())
        {
            if(S.Building)return TEXT("点击家具收回。拖回亮起的位置后退出布置。");
            if(S.QueueOrder>=0)return TEXT("看板娘正把选好的商品送到柜台。");
            if(S.WalkingTo!=D::None)return FString::Printf(TEXT("正在前往%s。右键可以取消。"),DeskName(S.WalkingTo));
            if(S.WorkLeft>0)return TEXT("制作中。完成后会自动入库。");
            if(S.Desk==D::Board)return TEXT("布告板已暂停时间。点右上角或按 G 返回。");
            if(S.Desk==D::Stock)return TEXT("这里能查看库存。顾客和工会委托会用掉同一批货。");
            if(S.Desk==D::Lab)return TEXT("把光点拖进金圈，再点炼制。越精细，越不容易被识破。");
            if(S.Desk==D::Nest)return TEXT("喂面包能提升攻击。黏液既能烤面包，也能入药。");
            if(S.Desk==D::Garden)return TEXT("小麦能磨面、制麦芽。月光花留到第 3 天炼药。");
            if(S.Desk==D::Dealer)return TEXT("缺材料可以买，旧装备和收成也能换金币。");
            if(S.Desk==D::Smithy)return V.Qty[InnB::Sword] && V.Day==1?
                TEXT("短剑已修好。点骑士的气泡，再把剑拖给他。"):TEXT("修补地牢带回的旧件，或用铁锭和皮革造一件新的。");
            if(S.Desk==D::Bench && S.NeedFood())return V.Qty[InnB::Dough]?
                TEXT("面团揉好了。点击下方「去发酵室」。"):TEXT("点「揉面团」。井水免费，面粉会消耗一份。");
            if(S.Desk==D::Rack)return V.Ripe?TEXT("昨晚的面包出炉了。点「取出黑面包」。"):
                V.Baking?TEXT("发酵要等一晚。关掉面板，去魔王城布防。"):TEXT("面团送进发酵室，明早就有 4 份黑面包。");
            if(S.Desk==D::Guest && S.Seller()>=0)
            {
                const auto& Order=V.Orders[S.Seller()];
                if(!V.Qty[Order.Want] && V.Day>1 && S.Data.Gold<5 && Suggest()==D::Dealer)
                    return TEXT("缺钱时可在花圃免费种小麦，收获后卖给游商。");
                if(!V.Qty[Order.Want])return V.Day==1 && !V.Sales?
                    TEXT("他要的正是你捡到的短剑！去右下角的铁匠台修好。"):
                    FString::Printf(TEXT("缺%s。点「去补货」，这位客人会等你。"),ItemName(Order.Want));
                return V.Tray==Order.Want?TEXT("货选对了。点击「柜台交付」，看板娘会自己走过去。"):
                    FString::Printf(TEXT("选中%s再交付，或者直接把它拖到客人身上。"),ItemName(Order.Want));
            }
            if(S.Panel())return TEXT("点右上角关闭，或直接点下一个工作地点。");
            if(V.Ripe)return TEXT("右上角的黑面包烤好了，先去取货。");
            if(S.Seller()>=0)return V.Day==1 && !V.Sales?
                TEXT("老熟人来买剑了。点击他的订单气泡，或右键点他。"):
                TEXT("客人正在柜台等你。点气泡查看订单。");
            if(!V.AllDone())return V.Sales?TEXT("客人会自己落座。可以先备货，或看看工会布告板。"):
                FString::Printf(TEXT("第 %d 天    %s"),V.Day,V.PeriodHint(V.Day));
            if(S.NeedFood())return V.Qty[InnB::Dough]?TEXT("把面团放进右上方的发酵室，给明早备货。"):
                V.Qty[InnB::Flour]?TEXT("今日订单已完成。点左上工作台，给明天揉一份面团。"):TEXT("向游商买一份面粉，给明天备货。");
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
        for(int I=0;I<4;++I)
        {
            const bool Lead=(S.Beat==Step::Pause && I==0) || (S.Beat==Step::Play && I==1);
            const double X=1268.+I*79.;
            Btn(Keys[I],I==1 && S.Beat==Step::Play?TEXT("播放"):Words[I],X,88,72,42,Lead || S.Speed==I,Lead || S.CanTime(),-1,15);
        }
    }
    void InnSign(D Spot,bool Main)
    {
        const V2 Target=WorkPoint(Spot);
        const V2 Pt=P.Screen(Target,Spot==D::Dealer?215.:Spot==D::Rack?244.:178.);
        if(Pt.X<40 || Pt.X>1560 || Pt.Y<53 || Pt.Y>832)return;
        const bool AtRack=Spot==D::Rack && S.Pub.Ripe;
        // The trader stands directly in front of the slime pen. Keep both labels
        // outside the two silhouettes, even when zooming the camera.
        const double L=AtRack?168:140,Offset=Spot==D::Dealer?(Pt.X>800?118.:-118.):0.;
        const double X=FMath::Clamp(Pt.X-L*.5+Offset,20.,1580.-L),Y=FMath::Clamp(Pt.Y-33.,137.,741.);
        const bool Highlight=Main || S.WalkingTo==Spot || S.Desk==Spot;
        if(Highlight)Outline(Target,Spot==D::Dealer?V2(51,51):V2(97,89),Sun,12,3.);
        const bool Hot=Hit(E::Guild,X,Y,L,43,int(ShopAction(Spot)));
        if(Highlight)Halo(X,Y,L,43,Sun);
        Frame(X,Y,L,43,Highlight?0x74432b:Hot?Umber:Dark,Highlight?Sun:Bronze,8,.96);
        Badge(IconFor(Spot),X+5,Y+2,39,39);
        Text(AtRack?TEXT("面包出炉 ×4"):DeskName(Spot),X+46,Y+21,L-53,15,Highlight?Pale:Ivory,1,true);
    }
    void GuestLabels()
    {
        const auto& V=S.Pub;
        if(S.Trading() && !S.Building)
        {
            const D Mark=Suggest();
            for(auto Spot:{D::Bench,D::Rack,D::Smithy,D::Dealer,D::Garden,D::Nest,D::Lab})
            {
                if(V.Day<2 && (Spot==D::Nest || Spot==D::Garden))continue;
                if(Spot==D::Lab && V.Day<3)continue;
                InnSign(Spot,Spot==Mark);
            }
            if(S.Seller()>=0)
            {
                const auto& O=V.Orders[S.Seller()];
                const V2 Q=P.Screen(FRun::GuestPosition({0,141}),219);
                const double X=FMath::Clamp(Q.X-105.,21.,1369.),Y=FMath::Clamp(Q.Y-78.,144.,688.);
                const bool Hot=Hit(E::Guild,X,Y,210,79,int(K::Order));
                if(P.DragMeal>=0 || Mark==D::Guest)Halo(X,Y,210,79,P.DragMeal==O.Want?Jade:Sun);
                Frame(X,Y,210,79,Hot?Light:Sand,P.DragMeal==O.Want?Jade:Bronze,11,1);
                Badge(O.Want,X+9,Y+8,62,62);
                Text(V.Profile(O.Role).Name,X+77,Y+21,115,14,Umber,0);
                Text(ItemName(O.Want),X+77,Y+50,118,18,Ink,0,true);
                Path({{X+92,Y+76},{X+105,Y+88},{X+118,Y+76}},Sand,6);
            }
            if(!S.Way.IsEmpty())
            {
                const V2 Q=P.Screen(S.Way.Last(),3);
                Path({Q+V2(-11,0),Q+V2(0,-7),Q+V2(11,0),Q+V2(0,7),Q+V2(-11,0)},Sun,2.3);
            }
            if(V.RipeBed(0) || V.RipeBed(1))Callout(P.Screen(Herbs,99),TEXT("可以收获"),116,Jade,14);
        }
    }
    void CampaignStrip()
    {
        const auto& V=S.Pub;
        if(S.Trading() && !S.Building)
        {
            const bool Busy=S.Workshop();
            Frame(23,806,335,74,Dark,Bronze,8);
            Badge(InnB::Medal,31,813,57,57);
            Text(FString::Printf(TEXT("工会名望  %d"),V.Fame),96,830,154,16,Sun,0,true);
            Text(S.WonGuild?TEXT("天下第一"):FString::Printf(TEXT("%d 星"),S.Grade()),246,830,92,15,Pale);
            Health({211,851},FMath::Clamp(V.Fame/30.,0.,1.),Sun,221);
            Choose(K::Stock,TEXT("仓库"),381,816,123,false,!Busy,56);
            Choose(K::Board,TEXT("工会 · G"),516,816,139,false,!Busy,56);
            Btn(E::Build,TEXT("摆家具"),667,816,118,56,false,!Busy,-1,16);
            Frame(804,815,194,58,Dark,Bronze,8);
            Text(FString::Printf(TEXT("成交  %d / %d"),V.Sales,V.Num),812,843,178,17,Jade,1,true);
            const bool Rest=V.Quiet() && S.DoneForDay();
            const FString TitleText=Rest?TEXT("打烊休整"):S.DoneForDay()?TEXT("前往魔王城"):TEXT("提前布防 · Tab");
            Choose(Rest?K::FinishDay:K::OpenCastle,TitleText,1011,816,237,S.DoneForDay(),!Busy && !S.Panel(),56);
            if(V.Day>=4 && !V.AllDone() && !Busy && !S.Panel())Choose(K::CloseDay,TEXT("停止接单"),1096,755,151,false,true,41,14);
        }
        if(S.Trading() && S.Building)Btn(E::Build,TEXT("退出家具布置"),646,816,282,56,true);
        if(S.Planning())
        {
            Choose(K::Palace,TEXT("魔王军补给"),458,817,182,false,true,54);
            Btn(E::Sandbox,TEXT("沙盒试摆"),652,817,157,54,false,true,-1,16);
            Choose(K::OpenCastle,TEXT("回酒馆"),821,817,147,false,!S.Panel(),54);
            Choose(K::Raid,V.Quiet()?TEXT("今夜休战"):S.DoneForDay()?TEXT("迎接讨伐"):TEXT("先完成营业"),
                980,817,224,true,!V.Quiet() && S.DoneForDay() && !S.Panel(),54);
            Frame(20,173,253,102,Dark,Bronze,8);
            Text(FString::Printf(TEXT("今夜讨伐    %d 人"),V.Raiders()),35,199,221,17,Pale,0,true);
            FString Names;
            for(int I=0;I<V.Raiders();++I){if(I)Names+=TEXT("  ·  ");Names+=V.Profile(V.Orders[I].Role).Name;}
            Text(Names.IsEmpty()?TEXT("休整日"):Names,35,231,221,15,Ivory,0);
            Text(S.Lure>=0?TEXT("金袋已放置，可收回"):S.Rich()?TEXT("贪财勇者会追逐金袋"):TEXT("没有贪财的勇者"),35,257,221,13,Tawny,0);
        }
        if(S.RaidActive() && S.Combat())
        {
            if(V.Qty[InnB::Mist] || S.MistUses)Choose(K::ThrowMist,FString::Printf(TEXT("迷雾 ×%d"),V.Qty[InnB::Mist]),27,817,175,false,!S.MistUses,53);
            if(V.Qty[InnB::Imp] || S.ImpUses)Choose(K::Ambush,FString::Printf(TEXT("小恶魔 ×%d"),V.Qty[InnB::Imp]),215,817,180,false,!S.ImpUses,53);
        }
    }
