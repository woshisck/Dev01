    // Small gilded mounts keep the inventory artwork legible against the paper.
    void ShopSeal(int ArtId,double X,double Y,double Size,bool Lit=true)
    {
        const double Radius=Size*.5;
        Box(X,Y,Size,Size,Bronze,Lit?.78:.32,Radius);
        Box(X+1.5,Y+1.5,Size-3,Size-3,Light,1,Radius-1.5);
        Box(X+4,Y+4,Size-8,Size-8,Lit?SealInk():Umber,Lit?.12:.065,Radius-4);
        Badge(ArtId,X+Size*.065,Y+Size*.065,Size*.87,Size*.87,Lit?1.:.62);
    }
    FString MissingSource(int GoodId)const
    {
        const auto& V=S.Pub;
        if(GoodId==InnB::Sword || GoodId==InnB::Coat)
        {
            if(V.Qty[GoodId==InnB::Sword?InnB::WornSword:InnB::WornCoat])return TEXT("锻造间能修好你从地牢捡回的旧件。");
            return TEXT("锻造间需要铁锭和皮革，游商两样都有。");
        }
        if(GoodId==InnB::Ale)return FString::Printf(TEXT("一份麦芽能酿 %d 杯酒，游商也卖现货。"),S.YieldOf(1));
        if(GoodId==InnB::Potion)return TEXT("买草药在炼金间调制，或直接向游商买。");
        return V.Ripe?TEXT("烘焙间有刚出炉的面包。"):TEXT("向游商买现货，或在烘焙间提前一晚备货。");
    }
    void Counter(double X,double Y)
    {
        const auto& V=S.Pub;
        const int Id=V.Talking;if(Id<0 || Id>=V.Num)return;
        const auto& O=V.Orders[Id];const auto& Bio=V.Profile(O.Role);
        ShopSeal(InnB::VisitorFace+O.Role,X,Y-3,78);
        Text(FString::Printf(TEXT("%s  ·  %s"),Bio.Name,Bio.Job),X+90,Y+17,217,19,Ink,0,true);
        Text(FString::Printf(TEXT("%s     验货 %d"),Bio.Habit,V.Detect(O.Role)),X+90,Y+52,213,15,SealInk(),0);
        Choose(K::Talk,O.Talked?TEXT("聊过了"):TEXT("聊一聊"),X+316,Y+14,117,false,!O.Talked,43,15);
        const int Known=V.Guild.KnownFire[O.Role];
        const FString LineText=O.Talked?(Known>=0?(Court::Active()?FString::Printf(TEXT("“我记得%s的喷火器。这回我带了抗火药。”"),Court::Site(Known).Name):FString::Printf(TEXT("“我记得 (%d, %d) 的喷火器。这回我带了抗火药。”"),Known/Cols,Known%Cols)):
            Id>=V.Raiders()?FString(TEXT("“今天只买东西，吃完我就回村。”")):O.Role==2?FString(TEXT("“同伴一倒，我就没法继续战斗了。”")):
            O.Role==1?FString(TEXT("“我想开宝箱，带回去给大家看看。”")):FString(TEXT("“地牢里有金币吗？听见钱响我就去！”"))):
            FString::Printf(TEXT("“来一份%s。%s”"),ItemName(O.Want),Id<V.Raiders()?TEXT("我一会儿还得去魔王城。"):TEXT("今天不用下地牢。"));
        Box(X,Y+86,436,53,SealInk(),.09,8);
        Box(X,Y+92,4,41,SealInk(),.84,2);
        Text(LineText,X+11,Y+112,416,15,Ink);
        for(int I=0;I<=InnB::Coat;++I)
        {
            const double L=X+I*89.;
            const bool Stocked=V.Qty[I]>0,Selected=V.Tray==I,Request=I==O.Want;
            if(Request && Stocked)Halo(L,Y+158,79,106,Selected?Accent():Sun);
            const bool Hot=Hit(Stocked?E::Meal:E::Block,L,Y+158,79,106,I);
            const bool Focused=Selected || Request || (Hot && Stocked);
            Frame(L,Y+158,79,106,Focused?Lacquer():Light,Selected?Accent():Request?Sun:Bronze,8);
            if(Selected || Request)Box(L+13,Y+158,53,4,Selected?Accent():Sun,1,2);
            Badge(I,L+12,Y+164,55,55,Stocked?1.:Request?.77:.43);
            Text(ItemName(I),L+3,Y+226,73,14,Selected?Accent():Request?Sun:Focused?Ivory:Ink,1,true);
            Text(Stocked?FString::Printf(TEXT("× %d"),V.Qty[I]):FString(TEXT("缺货")),L+3,Y+248,73,13,
                Focused?Ivory:Stocked?SealInk():Wine);
        }
        const bool Missing=V.Qty[O.Want]<=0;
        const bool Selected=V.Tray==O.Want;
        Text(FString::Printf(TEXT("订单   %s ×1"),ItemName(O.Want)),X+1,Y+292,194,16,Ink,0,true);
        Text(Missing?TEXT("待补货"):Selected?TEXT("已选中"):TEXT("待选取"),X+184,Y+292,83,14,Missing?Wine:SealInk(),1,true);
        Badge(InnB::Coin,X+294,Y+278,28,28);
        Text(FString::Printf(TEXT("售价 %d 金"),V.SalePrice(O)),X+324,Y+292,109,16,SealInk(),2,true);
        if(Missing)
        {
            Text(MissingSource(O.Want),X,Y+339,432,15,Wine,0);
            Choose(ShopAction(Suggest()),FString::Printf(TEXT("去补货    ·    %s"),DeskName(Suggest())),X,Y+382,V.Day>=4?302:433,true);
            if(V.Day>=4)Choose(K::Refuse,TEXT("婉拒  −1"),X+313,Y+382,120);
        }
        else
        {
            if(V.CanSeason(O))
            {
                const TCHAR* Method=O.Want==InnB::Bread?TEXT("拉丝面包"):O.Want==InnB::Sword?TEXT("薄刃短剑"):TEXT("松扣皮甲");
                Choose(K::Counterfeit,FString::Printf(TEXT("%s %s"),O.Special?TEXT("✓"):TEXT("+"),Method),X,Y+315,146,O.Special,
                    O.Want!=InnB::Bread || V.Qty[InnB::Goo]>0,45,14);
            }
            if(V.CanDose())
            {
                for(int I=0;I<2;++I)
                {
                    const int GoodId=I?InnB::Greed:InnB::Dizzy;
                    Choose(I?K::Greedy:K::Dizzy,FString::Printf(TEXT("%s %d"),ItemName(GoodId),V.Qty[GoodId]),X+151+I*144,Y+315,140,
                        V.Magic==GoodId,V.Qty[GoodId]>0,45,14);
                }
            }
            else if(V.CanSeason(O))Text(O.Want==InnB::Bread?TEXT("花 1 黏液，额外 +4 金、+1 名望"):
                O.Want==InnB::Sword?TEXT("首击更强，随后断刃。多收 3 金。"):TEXT("首击后甲扣脱落。多收 3 金。"),X+154,Y+338,280,14,Umber);
            else Text(O.Exposed?TEXT("药剂已被识破，仍可交原货。"):V.Tray>=0 && !Selected?TEXT("这件货和订单不符，请换一件。"):
                O.Want==InnB::Sword?TEXT("剑会让骑士今晚的攻击力 +1。"):TEXT("挑选商品，再交到客人手中。"),X,Y+338,431,15,Umber,0);
            Choose(K::Serve,Selected?TEXT("柜台交付"):TEXT("先选择商品"),X,Y+382,V.Day>=4?302:433,Selected,Selected);
            if(V.Day>=4)Choose(K::Refuse,TEXT("婉拒  −1"),X+313,Y+382,120);
        }
        if(S.NoticeTime>0)return;
        if(V.Magic>=0)
            Text(FString::Printf(TEXT("隐蔽 %d   /   验货 %d     %s"),V.Cover(V.Magic),V.Detect(O.Role),
                 V.Cover(V.Magic)<V.Detect(O.Role)?TEXT("会被识破"):TEXT("可通过")),X,Y+455,435,14,Wine,1,true);
        else Text(Missing?TEXT("这位客人会留在柜台等你。"):TEXT("也可以从货架把商品直接拖给客人。"),X,Y+458,435,14,Umber);
    }
    void RecipeList(double X,double Y)
    {
        const auto& V=S.Pub;
        const bool Forge=S.Desk==D::Smithy,Nest=S.Desk==D::Nest;
        if(Nest && P.Set.StoryCast)
        {
            Text(TEXT("所有史莱姆共享等级"),X,Y+11,272,16,SealInk(),0,true);
            Btn(E::InspectNest,P.WatchingNest?TEXT("返回工坊"):TEXT("近看史莱姆"),
                X+288,Y-8,145,39,false,P.NestReady(),-1,15);
        }
        else
        {
            Text(Forge?TEXT("修理与锻造"):Nest?TEXT("培育史莱姆"):TEXT("烘焙配方"),X,Y+11,154,16,SealInk(),0,true);
            Text(Forge?TEXT("可用旧件修补，或购买材料"):Nest?TEXT("全部史莱姆共享等级"):TEXT("井水免费取用"),
                X+157,Y+11,275,14,Umber,2);
        }
        int Row=0;
        for(int I=0;I<int(UE_ARRAY_COUNT(MenuBook));++I)
        {
            const auto& R=MenuBook[I];if(R.Site!=S.Desk || R.Output==InnB::Flour)continue;
            const double TopY=Y+40+Row++*85;
            const bool Allowed=S.CanCook(I) && S.MayPlan();
            ShopSeal(R.Output,X,TopY,66,Allowed || S.Job==I);
            Text(R.Label,X+78,TopY+16,152,17,Ink,0,true);
            Text(FString::Printf(TEXT("%.1f 秒"),S.RecipeTime(I)),X+230,TopY+16,57,13,Umber,2);
            const FString Desc=R.Second>=0?FString::Printf(TEXT("%s %d   ·   %s %d"),
                ItemName(R.First),V.Qty[R.First],ItemName(R.Second),V.Qty[R.Second]):
                FString::Printf(TEXT("%s    余 %d"),R.Ingredients,V.Qty[R.First]);
            Text(Desc,X+78,TopY+50,209,14,S.CanCook(I)?SealInk():Umber,0);
            const bool FirstDay=V.Day==1 && ((Forge && !V.Sales && I==3) || (I==0 && S.NeedFood()));
            Btn(E::ProductSlot,S.Job==I?TEXT("制作中"):S.PlannedJob==I?TEXT("已安排"):
                Allowed?S.Approaching()?TEXT("安排制作"):TEXT("制作"):S.CanCook(I)?TEXT("忙碌中"):I==0 && (V.Baking || V.Ripe || V.Qty[InnB::Dough])?
                TEXT("已备面团"):TEXT("缺材料"),X+299,TopY+8,134,49,FirstDay,Allowed,I,15);
            Box(X+78,TopY+76,354,1,Bronze,.5);
        }
        if(Nest)
        {
            Frame(X,Y+128,432,54,Lacquer(),Bronze,9);
            Badge(InnB::BigSlime,X+5,Y+130,49,49);
            Text(FString::Printf(TEXT("大史莱姆  Lv.%d"),V.SlimeLevel),X+65,Y+155,165,16,Accent(),0,true);
            Text(FString::Printf(TEXT("攻击 %d   ·   备用 %d 只"),S.SlimePower(),S.Data.Qty(It::Slime)),X+223,Y+155,196,15,Ivory,2);
            Choose(K::Train,V.SlimeLevel>=3?TEXT("已满级"):TEXT("喂养    −1 面包"),X,Y+195,207,false,V.SlimeLevel<3 && V.Qty[InnB::Bread] && !S.Workshop());
            Choose(K::Collect,V.EarnedGoo?TEXT("今天已采过"):TEXT("采集黏液"),X+221,Y+195,212,false,!V.EarnedGoo && !S.Workshop());
            Choose(K::Call,V.CalledImp?TEXT("小恶魔已经来了"):TEXT("用 1 杯麦芽酒招募小恶魔"),X,Y+269,433,false,!V.CalledImp && V.Qty[InnB::Ale] && !S.Workshop());
            Text(TEXT("小恶魔留下指甲，可在守城时伏击一次。"),X,Y+353,433,15,Umber,0);
            Text(FString::Printf(TEXT("黑面包 %d     麦芽酒 %d     黏液 %d     指甲 %d"),V.Qty[InnB::Bread],V.Qty[InnB::Ale],V.Qty[InnB::Goo],V.Qty[InnB::Nail]),
                X,Y+399,433,16,Ink,0,true);
        }
        else
        {
            if(!Forge)
            {
                Line(X+5,Y+142,420);
                ShopSeal(InnB::Flour,X+10,Y+169,77);
                ShopSeal(InnB::Dough,X+175,Y+169,77);
                ShopSeal(InnB::Bread,X+342,Y+169,77);
                for(int I=0;I<2;++I)
                {
                    const double Start=X+103+I*166.;
                    Path({{Start,Y+205},{Start+51,Y+205},{Start+42,Y+197}},Bronze,2.);
                    Path({{Start+51,Y+205},{Start+42,Y+213}},Bronze,2.);
                }
                Text(FString::Printf(TEXT("面粉 ×%d"),V.Qty[InnB::Flour]),X,Y+265,103,14,Umber);
                Text(FString::Printf(TEXT("面团 ×%d"),V.Qty[InnB::Dough]),X+161,Y+265,103,14,Umber);
                Text(FString::Printf(TEXT("黑面包 ×%d"),V.Qty[InnB::Bread]),X+330,Y+265,103,14,Umber);
                Frame(X+1,Y+297,430,52,SealInk(),Bronze,7);
                Text(V.Ripe?TEXT("面包已出炉，取货后能再次备料。"):V.Baking?TEXT("面团发酵中，明早收取 4 份黑面包。"):
                    TEXT("每晚发酵 1 份面团，清晨烤出 4 份面包。"),X+12,Y+322,408,14,Pale);
                if(V.Ripe || V.CanLoad())
                    Choose(V.Ripe?K::TakeBread:K::Load,S.PlannedJob< -1?TEXT("已安排"):V.Ripe?TEXT("取出黑面包 ×4"):TEXT("放入发酵柜"),
                        X,Y+376,215,true,S.MayPlan());
                else if(V.Baking)Choose(K::Close,TEXT("返回工坊"),X,Y+376,215,true,!S.Workshop());
                else Btn(E::ProductSlot,S.Job==9?TEXT("磨粉中"):S.PlannedJob==9?TEXT("已安排"):
                    FString::Printf(TEXT("磨面粉 ×%d  ·  小麦 %d"),S.YieldOf(9),V.Qty[InnB::Wheat]),X,Y+376,215,49,false,S.MayPlan() && S.CanCook(9),9,15);
            }
            else if(S.Seller()>=0)Choose(K::Order,TEXT("回到订单"),X,Y+387,215,V.Qty[V.Orders[S.Seller()].Want]>0,!S.Workshop());
            Choose(K::Dealer,TEXT("向游商买材料"),X+224,Y+(Forge?387:376),209,false,!S.Workshop());
        }
    }
    void Brewery(double X,double Y)
    {
        const auto& V=S.Pub;
        const bool Ordered=S.Seller()>=0 && V.Orders[S.Seller()].Want==InnB::Ale;
        Text(TEXT("麦芽酒配方"),X,Y+11,158,16,SealInk(),0,true);
        Text(FString::Printf(TEXT("库存  %d 杯"),V.Qty[InnB::Ale]),X+239,Y+11,193,15,Umber,2);
        const int Inputs[]={InnB::Wheat,InnB::Malt,InnB::Ale};
        for(int I=0;I<3;++I)
        {
            const int Id=Inputs[I];const double L=X+11+I*164.;
            ShopSeal(Id,L,Y+45,80);
            Text(FString::Printf(TEXT("%s  ×%d"),ItemName(Id),V.Qty[Id]),L-11,Y+149,103,14,Ink);
            if(I<2)
            {
                Path({{L+97,Y+84},{L+147,Y+84},{L+138,Y+76}},Bronze,2.);
                Path({{L+147,Y+84},{L+138,Y+92}},Bronze,2.);
            }
        }
        Line(X+3,Y+177,425);
        for(int J=0;J<2;++J)
        {
            const int I=J?1:8;
            const auto& Recipe=MenuBook[I];
            const double TopY=Y+201+J*76.;
            Text(J?FString::Printf(TEXT("酿麦芽酒 ×%d"),S.YieldOf(I)):FString(Recipe.Label),X,TopY+9,227,16,Ink,0,true);
            Text(J?TEXT("麦芽 1  +  井水    ·    1.8 秒"):TEXT("小麦 1    ·    1.2 秒"),X,TopY+41,244,14,Umber,0);
            Btn(E::ProductSlot,S.Job==I?TEXT("制作中"):S.PlannedJob==I?TEXT("已安排"):!S.CanCook(I)?
                (J?TEXT("缺麦芽"):TEXT("缺小麦")):S.Approaching()?TEXT("安排制作"):J?TEXT("开始酿酒"):TEXT("加工"),
                X+264,TopY,169,51,J?Ordered || V.Qty[InnB::Malt]:!V.Qty[InnB::Malt],S.CanCook(I) && S.MayPlan(),I,15);
        }
        Line(X+3,Y+349,425);
        if(V.Day>=2)Choose(K::Garden,TEXT("去花圃种小麦"),X,Y+371,208,false,!S.Workshop());
        else Choose(K::Bench,TEXT("去烘焙间"),X,Y+371,208,false,!S.Workshop());
        if(S.Seller()>=0)Choose(K::Order,TEXT("回到订单"),X+223,Y+371,209,Ordered && V.Qty[InnB::Ale],!S.Workshop());
        else Choose(K::Dealer,TEXT("去游商处"),X+223,Y+371,209,false,!S.Workshop());
    }
    void Cultivate(double X,double Y)
    {
        const auto& V=S.Pub;
        for(int I=0;I<2;++I)
        {
            const double L=X+I*222.;
            const int GoodId=V.Crop[I];
            Frame(L,Y,209,144,Lacquer(),V.RipeBed(I)?Sun:Bronze);
            Badge(GoodId<0?InnB::GardenArt:GoodId,L+67,Y+3,75,75);
            Text(GoodId<0?TEXT("空地"):V.RipeBed(I)?FString::Printf(TEXT("%s  可收获"),ItemName(GoodId)):
                FString::Printf(TEXT("%s   %.1f 秒"),ItemName(GoodId),V.GrowTime(GoodId)-V.Growth[I]),L+7,Y+96,195,15,Pale);
            Health({L+104,Y+121},GoodId<0?0.:V.Growth[I]/V.GrowTime(GoodId),Accent(),164);
        }
        Choose(K::SowGrain,TEXT("播种小麦  14s"),X,Y+166,209,V.CanSow(),V.CanSow());
        Choose(K::SowFlower,TEXT("种月光花  20s"),X+222,Y+166,209,false,V.CanSow());
        const bool Ripe=V.RipeBed(0) || V.RipeBed(1);
        Choose(K::Harvest,TEXT("收获已成熟的作物"),X,Y+236,432,Ripe,Ripe);
        Text(FString::Printf(TEXT("小麦 ×%d     面粉 ×%d     麦芽 ×%d"),V.Qty[InnB::Wheat],V.Qty[InnB::Flour],V.Qty[InnB::Malt]),X,Y+319,433,17,Ink,1,true);
        Choose(K::Grind,FString::Printf(TEXT("用 1 小麦磨 %d 面粉"),S.YieldOf(9)),X,Y+355,209,false,V.Qty[InnB::Wheat]>0);
        Choose(K::Malt,TEXT("用 1 小麦制麦芽"),X+222,Y+355,209,false,V.Qty[InnB::Wheat]>0);
    }
    void Alchemy(double X,double Y)
    {
        const auto& V=S.Pub;
        const bool Dizzy=V.Blend==InnB::Dizzy;
        Badge(V.Blend,X,Y-4,64,64);
        Text(ItemName(V.Blend),X+76,Y+14,193,18,Ink,0,true);
        Text(Dizzy?TEXT("遇史莱姆时无法攻击"):TEXT("遇金袋改道并分心"),X+76,Y+47,201,14,Umber,0);
        Choose(K::ChangeBlend,Dizzy?TEXT("改做贪婪剂"):TEXT("改做眩晕剂"),X+282,Y+3,149,false,!S.Workshop());
        const double L=X+28,T=Y+78,W=375,H=135;
        Frame(L,T,W,H,Lacquer(),Bronze,10);
        for(int I=1;I<5;++I)
        {
            Box(L+I*W/5,T+4,1,H-8,0xf2d9b1,.13);
            Box(L+4,T+I*H/5,W-8,1,0xf2d9b1,.13);
        }
        const V2 Aim(L+W*V.GrindGoal(),T+H*(1.-V.StirGoal()));
        const V2 Cursor(L+W*V.Powder,T+H*(1.-V.Swirl));
        Box(Aim.X-33,Aim.Y-21,66,42,Sun,.95,21);Box(Aim.X-30,Aim.Y-18,60,36,Lacquer(),1.,18);
        Box(Cursor.X-12,Cursor.Y-12,24,24,V.FineBrew()?Accent():Lilac,1,12);
        Box(Cursor.X-6,Cursor.Y-6,12,12,Light,.96,6);
        Hit(S.Workshop()?E::Block:E::BrewPad,L,T,W,H);
        Text(FString::Printf(TEXT("研磨 %02d      搅拌 %02d     %s"),int(V.Powder*100),int(V.Swirl*100),
            V.FineBrew()?TEXT("精制 · 95"):TEXT("粗制 · 55")),X,Y+233,432,16,Ink,1,true);
        Text(FString::Printf(TEXT("月光花 %d    +    %s %d"),V.Qty[InnB::Bloom],ItemName(V.Catalyst()),V.Qty[V.Catalyst()]),X,Y+265,433,15,Umber);
        Choose(K::Brew,TEXT("炼制一瓶"),X,Y+289,205,V.FineBrew(),V.Ingredients() && !S.Workshop() && V.Powder>=.1 && V.Swirl>=.1);
        Choose(K::Copy,TEXT("按精制配方复做"),X+221,Y+289,211,false,V.Ingredients() && !S.Workshop() && (V.RecipeBook&V.RecipeBit()));
        Line(X+3,Y+351,427);
        Badge(InnB::Potion,X,Y+365,56,56);
        Text(FString::Printf(TEXT("红药水 ×%d   ·   草药余 %d"),V.Qty[InnB::Potion],V.Qty[InnB::Herb]),X+61,Y+392,222,14,Ink,0,true);
        Btn(E::ProductSlot,S.Job==2?TEXT("调制中"):S.PlannedJob==2?TEXT("已安排"):FString::Printf(TEXT("调红药水 ×%d"),S.YieldOf(2)),X+284,Y+367,147,48,false,S.CanCook(2) && S.MayPlan(),2,14);
    }
