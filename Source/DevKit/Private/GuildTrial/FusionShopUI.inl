    FString MissingSource(int GoodId)const
    {
        const auto& V=S.Pub;
        if(GoodId==InnB::Sword || GoodId==InnB::Coat)
        {
            if(V.Qty[GoodId==InnB::Sword?InnB::WornSword:InnB::WornCoat])return TEXT("铁匠台能修好你从地牢捡回的旧件。");
            return TEXT("铁匠台需要铁锭和皮革，游商两样都有。");
        }
        if(GoodId==InnB::Ale)return TEXT("工作台能用麦芽酿两杯酒，游商也卖现货。");
        if(GoodId==InnB::Potion)return TEXT("买草药在工作台调制，或直接向游商买。");
        return V.Ripe?TEXT("右上方发酵室有现成的面包。"):TEXT("向游商买现货，或在发酵室提前一晚备货。");
    }
    void Counter(double X,double Y)
    {
        const auto& V=S.Pub;
        const int Id=V.Talking;if(Id<0 || Id>=V.Num)return;
        const auto& O=V.Orders[Id];const auto& Bio=V.Profile(O.Role);
        Badge(InnB::VisitorFace+O.Role,X,Y,78,78);
        Text(FString::Printf(TEXT("%s   ·   %s"),Bio.Name,Bio.Job),X+94,Y+18,230,19,Ink,0,true);
        Text(FString::Printf(TEXT("%s   /   验货 %d"),Bio.Habit,V.Detect(O.Role)),X+94,Y+55,213,15,Umber,0);
        Choose(K::Talk,O.Talked?TEXT("聊过了"):TEXT("聊一聊"),X+316,Y+14,117,false,!O.Talked,43,15);
        const int Known=V.Guild.KnownFire[O.Role];
        const FString LineText=O.Talked?(Known>=0?FString::Printf(TEXT("“我记得 (%d, %d) 的喷火器。这回我带了抗火药。”"),Known/Cols,Known%Cols):
            Id>=V.Raiders()?FString(TEXT("“今天只买东西，吃完我就回村。”")):O.Role==2?FString(TEXT("“同伴一倒，我就没法继续战斗了。”")):
            O.Role==1?FString(TEXT("“我想开宝箱，带回去给大家看看。”")):FString(TEXT("“地牢里有金币吗？听见钱响我就去！”"))):
            FString::Printf(TEXT("“来一份%s。%s”"),ItemName(O.Want),Id<V.Raiders()?TEXT("我一会儿还得去魔王城。"):TEXT("今天不用下地牢。"));
        Frame(X,Y+86,436,53,0xf7e6c5,0xb78b52,7);
        Text(LineText,X+10,Y+112,416,15,Ink);
        for(int I=0;I<=InnB::Coat;++I)
        {
            const double L=X+I*89.;
            const bool Stocked=V.Qty[I]>0,Selected=V.Tray==I,Request=I==O.Want;
            if(Request && Stocked)Halo(L,Y+158,79,106,Sun);
            const bool Hot=Hit(Stocked?E::Meal:E::Block,L,Y+158,79,106,I);
            Frame(L,Y+158,79,106,Selected?0x314f46:Hot && Stocked?Umber:Bark,Selected?Jade:Request?Sun:Bronze,7);
            Badge(I,L+10,Y+161,58,58,Stocked?1:.37);
            Text(ItemName(I),L+3,Y+225,73,14,Request?Sun:Ivory,1,true);
            Text(FString::Printf(TEXT("× %d"),V.Qty[I]),L+3,Y+247,73,13,Stocked?Light:Tawny);
        }
        const bool Missing=V.Qty[O.Want]<=0;
        const bool Selected=V.Tray==O.Want;
        Text(FString::Printf(TEXT("%s ×1     售价 %d 金币"),ItemName(O.Want),V.SalePrice(O)),X,Y+290,432,17,Ink,0,true);
        if(Missing)
        {
            Text(MissingSource(O.Want),X,Y+333,432,16,Wine,0);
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
        if(V.Magic>=0)
            Text(FString::Printf(TEXT("隐蔽 %d   /   验货 %d     %s"),V.Cover(V.Magic),V.Detect(O.Role),
                 V.Cover(V.Magic)<V.Detect(O.Role)?TEXT("会被识破"):TEXT("可通过")),X,Y+455,435,14,Wine,1,true);
        else if(S.NoticeTime<=0)Text(Missing?TEXT("这位客人会留在柜台等你。"):TEXT("也可以从货架把商品直接拖给客人。"),X,Y+454,435,14,Umber);
    }
    void RecipeList(double X,double Y)
    {
        const auto& V=S.Pub;
        const bool Forge=S.Desk==D::Smithy,Nest=S.Desk==D::Nest;
        Text(Forge?TEXT("修好旧件，或买材料造新装备。"):Nest?TEXT("史莱姆窝    ·    全部怪物共享等级"):TEXT("水井就在旁边，井水免费。"),
            X,Y+13,437,16,Umber,0);
        int Row=0;
        for(int I=0;I<int(UE_ARRAY_COUNT(MenuBook));++I)
        {
            const auto& R=MenuBook[I];if(R.Site!=S.Desk)continue;
            const double TopY=Y+40+Row++*85;
            const bool Allowed=S.CanCook(I) && !S.Workshop();
            Badge(R.Output,X,TopY+1,65,65);
            Text(R.Label,X+78,TopY+16,201,17,Ink,0,true);
            const FString Desc=R.Second>=0?FString::Printf(TEXT("%s    %d / %d"),R.Ingredients,V.Qty[R.First],V.Qty[R.Second]):
                FString::Printf(TEXT("%s    余 %d"),R.Ingredients,V.Qty[R.First]);
            Text(Desc,X+78,TopY+50,209,14,Umber,0);
            const bool FirstDay=V.Day==1 && ((Forge && !V.Sales && I==3) || (I==0 && S.NeedFood()));
            Btn(E::ProductSlot,S.Job==I?TEXT("制作中"):Allowed?TEXT("制作"):I==0 && (V.Baking || V.Ripe || V.Qty[InnB::Dough])?
                TEXT("已备面团"):TEXT("缺材料"),X+299,TopY+8,134,49,FirstDay,Allowed,I,15);
            Line(X,TopY+76,432);
        }
        if(Nest)
        {
            Text(FString::Printf(TEXT("大史莱姆    Lv.%d    攻击 %d    ·    备用 %d 只"),V.SlimeLevel,S.SlimePower(),S.Data.Qty(It::Slime)),
                X,Y+160,432,17,Ink,0,true);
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
                Text(TEXT("把面团放进发酵室，过一夜能收 4 份黑面包。"),X,Y+322,433,15,Umber);
                Choose(K::Rack,TEXT("去发酵室"),X,Y+376,215,V.Qty[InnB::Dough]>0,!S.Workshop());
            }
            else if(S.Seller()>=0)Choose(K::Order,TEXT("回到订单"),X,Y+387,215,V.Qty[V.Orders[S.Seller()].Want]>0,!S.Workshop());
            Choose(K::Dealer,TEXT("向游商买材料"),X+224,Y+(Forge?387:376),209,false,!S.Workshop());
        }
    }
    void Ferment(double X,double Y)
    {
        const auto& V=S.Pub;
        Badge(V.Ripe?InnB::Bread:InnB::Dough,X+137,Y+2,154,154);
        Text(V.Ripe?TEXT("黑面包出炉了！"):V.Baking?TEXT("面团正在慢慢发酵"):TEXT("留一份面团过夜"),X,Y+185,435,21,Ink,1,true);
        Text(FString::Printf(TEXT("库存    面团 %d    /    黑面包 %d"),V.Qty[InnB::Dough],V.Qty[InnB::Bread]),X,Y+236,435,16,Umber);
        Text(V.Ripe?TEXT("取货后可再次放入一份面团。"):TEXT("每晚一批。次日早晨取出 4 份黑面包。"),X,Y+279,435,15,Umber);
        if(!V.Ripe && !V.Baking && !V.CanLoad())Choose(K::Bench,TEXT("先去工作台揉面"),X+30,Y+349,375,true);
        else if(V.Baking)Choose(K::Close,TEXT("备货完成，返回酒馆"),X+30,Y+349,375,true);
        else Choose(V.Ripe?K::TakeBread:K::Load,V.Ripe?TEXT("取出黑面包 ×4"):TEXT("送入发酵室"),X+30,Y+349,375,true,!S.Workshop());
    }
    void Cultivate(double X,double Y)
    {
        const auto& V=S.Pub;
        for(int I=0;I<2;++I)
        {
            const double L=X+I*222.;
            const int GoodId=V.Crop[I];
            Frame(L,Y,209,144,Bark,Bronze);
            Badge(GoodId<0?InnB::GardenArt:GoodId,L+67,Y+3,75,75);
            Text(GoodId<0?TEXT("空地"):V.RipeBed(I)?FString::Printf(TEXT("%s  可收获"),ItemName(GoodId)):
                FString::Printf(TEXT("%s   %.1f 秒"),ItemName(GoodId),V.GrowTime(GoodId)-V.Growth[I]),L+7,Y+96,195,15,Pale);
            Health({L+104,Y+121},GoodId<0?0.:V.Growth[I]/V.GrowTime(GoodId),Jade,164);
        }
        Choose(K::SowGrain,TEXT("播种小麦  14s"),X,Y+166,209,V.CanSow(),V.CanSow());
        Choose(K::SowFlower,TEXT("种月光花  20s"),X+222,Y+166,209,false,V.CanSow());
        const bool Ripe=V.RipeBed(0) || V.RipeBed(1);
        Choose(K::Harvest,TEXT("收获已成熟的作物"),X,Y+236,432,Ripe,Ripe);
        Text(FString::Printf(TEXT("小麦 ×%d     面粉 ×%d     麦芽 ×%d"),V.Qty[InnB::Wheat],V.Qty[InnB::Flour],V.Qty[InnB::Malt]),X,Y+319,433,17,Ink,1,true);
        Choose(K::Grind,TEXT("用 1 小麦磨面粉"),X,Y+355,209,false,V.Qty[InnB::Wheat]>0);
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
        const double L=X+28,T=Y+88,W=375,H=192;
        Frame(L,T,W,H,0x251f2b,0x855b45,10);
        for(int I=1;I<5;++I)
        {
            Box(L+I*W/5,T+4,1,H-8,0xf2d9b1,.13);
            Box(L+4,T+I*H/5,W-8,1,0xf2d9b1,.13);
        }
        const V2 Aim(L+W*V.GrindGoal(),T+H*(1.-V.StirGoal()));
        const V2 Cursor(L+W*V.Powder,T+H*(1.-V.Swirl));
        Box(Aim.X-33,Aim.Y-21,66,42,Sun,.75,21);Box(Aim.X-30,Aim.Y-18,60,36,Chestnut,1.,18);
        Box(Cursor.X-12,Cursor.Y-12,24,24,V.FineBrew()?Jade:Lilac,1,12);
        Box(Cursor.X-6,Cursor.Y-6,12,12,Light,.96,6);
        Hit(S.Workshop()?E::Block:E::BrewPad,L,T,W,H);
        Text(FString::Printf(TEXT("研磨 %02d      搅拌 %02d     %s"),int(V.Powder*100),int(V.Swirl*100),
            V.FineBrew()?TEXT("精制 · 95"):TEXT("粗制 · 55")),X,Y+303,432,16,Ink,1,true);
        Text(FString::Printf(TEXT("月光花 %d    +    %s %d"),V.Qty[InnB::Bloom],ItemName(V.Catalyst()),V.Qty[V.Catalyst()]),X,Y+345,433,15,Umber);
        Choose(K::Brew,TEXT("炼制一瓶"),X,Y+376,205,V.FineBrew(),V.Ingredients() && !S.Workshop() && V.Powder>=.1 && V.Swirl>=.1);
        Choose(K::Copy,TEXT("按精制配方复做"),X+221,Y+376,211,false,V.Ingredients() && !S.Workshop() && (V.RecipeBook&V.RecipeBit()));
    }
