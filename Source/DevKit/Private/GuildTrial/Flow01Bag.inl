    void AppleGlyph(double X,double Y,double L)
    {
        Path({{X+.49*L,Y+.31*L},{X+.57*L,Y+.08*L}},0xe5ab60,L*.055);
        Box(X+.28*L,Y+.085*L,.24*L,.13*L,0x92cb50,1.,L*.08);
        Box(X+.11*L,Y+.24*L,.77*L,.67*L,0x9d292d,1.,L*.32);
        for(double D:{.13,.41})Box(X+D*L,Y+.21*L,.46*L,.6*L,0xe54932,1.,L*.23);
        Box(X+.22*L,Y+.32*L,.16*L,.135*L,0xffbb85,.92,L*.07);
    }
    void ItemPicture(It Item,double X,double Y,double L)
    {
        const It Base=Kitchen::Base(Item);
        if(Base!=Item)
        {
            ItemPicture(Base,X,Y,L);
            Badge(Kitchen::Sticky(Item)?22:21,X+L*.52,Y-.03*L,.49*L,.49*L);return;
        }
        if(Item==It::Wheat)Badge(InnB::Wheat,X,Y,L,L);
        else if(Item==It::Apple)AppleGlyph(X,Y,L);
        else if(Item==It::Gelatin)
        {
            for(int I=0;I<3;++I)
            {
                const double U=X+L*(.1+I*.08),V=Y+L*(.32-.11*I);
                Box(U,V,L*.63,L*.53,0xe7a965,.94,L*.06);
                Box(U+.02*L,V+.02*L,L*.59,L*.47,0xffeba9,.88,L*.045);
                for(int K=0;K<4;++K)Box(U+(.09+K*.14)*L,V+.05*L,.024*L,.39*L,0xfffcdf,.8);
            }
        }
        else if(Item==It::Letter)Badge(InnB::RecipeNote,X,Y,L,L);
        else if(Item==It::SealedPotion || Item==It::WeakPotion || Item==It::StickyPotion)
            Badge(Item==It::StickyPotion?22:21,X,Y,L,L);
        else if(Item==It::FruitBread || Item==It::FruitBeer)
        {
            Pic(int(Item==It::FruitBeer?It::Ale:It::Bread),X,Y,L,L);
            AppleGlyph(X+L*.51,Y,L*.48);
        }
        else Pic(int(Item),X,Y,L,L);
    }
    void Tile(It Item,double X,double Y,double L,bool Hot=false,int Quantity=-1)
    {
        using FrameKind=Kitchen::EBorder;
        const auto Kind=Kitchen::Border(Item);
        const auto Shade=Kind==FrameKind::Curse?Jade:Kind==FrameKind::Monster?Lilac:
            Kind==FrameKind::Blessing?Red:Hot?Sun:S.Chapter()?0x847773:Bronze;
        if(Hot || Kind!=FrameKind::Plain)Halo(X,Y,L,L,Shade);
        Frame(X,Y,L,L,Dark,Shade,9);
        if(Item==It::Table || Item==It::Counter)
        {
            const bool Bar=Item==It::Counter;
            Box(X+L*.21,Y+L*.42,L*.11,L*.33,Copper,1,2);
            Box(X+L*.68,Y+L*.42,L*.11,L*.33,Copper,1,2);
            Box(X+L*.12,Y+L*.26,L*.76,L*(Bar?.28:.31),Umber,1,Bar?3:L*.17);
            Box(X+L*.12,Y+L*.21,L*.76,L*(Bar?.25:.31),Sun,1,Bar?3:L*.17);
            Text(Good(Item).Name,X+3,Y+L*.81,L-6,L*.16,Ivory,1,true);
        }
        else if(Item==It::Coffer)Badge(InnB::ChestArt,X+2,Y+2,L-4,L-4);
        else ItemPicture(Item,X+3,Y+3,L-6);
        const int Number=Quantity<0?FMath::Min(Kitchen::StackLimit,S.Data.Qty(Item)):Quantity;
        if(Number>1)
        {
            const double W=Number>9?37.:25.;
            Box(X+L-W-1,Y+L-26,W,25,Shadow,.97,5);
            Text(FString::FromInt(Number),X+L-W,Y+L-14,W-1,14,Light,1,true);
        }
    }
    void Detail(It Item)
    {
        const auto& Info=Good(Item);
        const double W=392,H=231,X=FMath::Clamp(P.Mouse.X-98.,15.,1585.-W);
        const double Y=FMath::Clamp(P.Mouse.Y-H-53,95.,790.-H);
        Sheet(X,Y,W,H);Tile(Item,X+23,Y+21,63);
        Text(Info.Name,X+107,Y+48,256,22,Item==It::Stretch?0x713991:Ink,0,true);
        Line(X+22,Y+97,W-44);
        TArray<FString> Parts;
        FString(Info.Description).ParseIntoArrayLines(Parts);
        for(int I=0;I<Parts.Num();++I)Text(Parts[I],X+25,Y+120+I*27,W-50,15,Ink,0);
        if(Info.Price>0 || Item==It::Baby)
        {
            const bool Supply=Item==It::Wheat || Item==It::Gelatin || Item==It::Apple;
            const TCHAR* CostLabel=Supply?TEXT("商人进货价"):Info.Tab==EBag::Chest?
                (S.Chapter()?TEXT("杂物商人收购价"):TEXT("游商收购价")):TEXT("售价");
            const auto Value=Info.Price>0?FString::Printf(TEXT("%s   %d 金币"),CostLabel,Info.Price):FString(TEXT("不可交易"));
            Text(Value,X+25,Y+192,W-50,15,0x8d4c24,0,true);
        }
        else if(Item==It::Letter)Text(TEXT("左键阅读"),X+25,Y+192,W-50,14,Umber,0);
        else if(Item!=It::Slime)Text(TEXT("按住左键拖放"),X+25,Y+192,W-50,14,Umber,0);
    }
    void Ribbon()
    {
        if(S.Formal())return;
        if(S.Beat<Step::Pack || (S.Planning() && S.Panel()))return;
        if(S.Trading() && S.Building && !S.Have(It::Table) && !S.Have(It::Counter))return;
        const bool Open=S.Bag!=EBag::Shut;
        TArray<It> Items;
        TArray<int,TInlineAllocator<Kitchen::Window>> Counts;
        const int MaxStart=S.Chapter() && Open?S.LastStack():0;
        int Offset=FMath::Clamp(S.RibbonStart,0,MaxStart);
        if(Open)for(int I=0;I<Stock;++I)
        {
            if(!S.Have(It(I)) || S.Shelf(It(I))!=S.Bag)continue;
            int N=S.Data.Qty(It(I));
            if(!S.Chapter()){Items.Add(It(I));Counts.Add(N);continue;}
            const int Skip=FMath::Min(Offset,(N+Kitchen::StackLimit-1)/Kitchen::StackLimit);
            N-=Skip*Kitchen::StackLimit;Offset-=Skip;
            while(N>0 && Items.Num()<Kitchen::Window)
            {
                Items.Add(It(I));Counts.Add(FMath::Min(N,Kitchen::StackLimit));N-=Kitchen::StackLimit;
            }
        }
        const bool EmptyPlan=S.Planning() && Open && Items.IsEmpty();
        const double X=23,Y=Open && !EmptyPlan?732.:815.;
        int Num=0;
        const auto Tab=[&](EBag T,int Picture,const TCHAR* Name)
        {
            const double L=X+Num++*131.;
            const bool Hot=Hit(S.AcceptTab(T)?E::Tab:E::Block,L,Y,125,52,int(T));
            const bool Active=S.Bag==T || S.Beat==Step::Pack;
            if(S.Beat==Step::Pack)Halo(L,Y,125,52,Sun);
            Frame(L,Y,125,52,Active?Enamel():Hot?Umber:Bark,Active?Sun:Bronze,9);
            Pic(Picture,L+7,Y+6,46,39);
            if(Active)Box(L+44,Y+48,38,2,Sun,.94,1);
            Text(Name,L+55,Y+25,63,15,Active?Pale:Sand,1,true);
        };
        if(!S.Live || !S.Trading())Tab(EBag::Castle,BoxTab,S.Planning()?TEXT("布防"):HasOnlyCastle()?TEXT("物品栏"):TEXT("城堡"));
        if(S.Chapter())
        {
            if(S.HasPantry || S.HasChest)Tab(EBag::Inn,LootTab,TEXT("仓库"));
        }
        else
        {
            if(S.HasPantry && (!S.Live || S.Trading()))Tab(EBag::Inn,BarTab,TEXT("酒馆"));
            if(S.HasChest && !S.Live)Tab(EBag::Chest,LootTab,TEXT("仓库"));
        }
        if(!Open)return;
        if(EmptyPlan)
        {
            Text(TEXT("暂无道具，前往补给"),X+135,Y+26,200,14,Tawny,1,false,1,true);
            return;
        }
        const double W=S.Planning()?FMath::Max(206.,Items.Num()*92.+16.):FMath::Max(396.,Items.Num()*92.+26.);
        Plate(X,788,W,100);
        if(Items.Num()==1 && S.Planning())
        {
            Text(Good(Items[0]).Name,X+102,821,W-113,15,Pale,1,true);
            Text(Items[0]==It::Coffer?TEXT("拖入空房"):TEXT("拖到亮起的房间"),X+102,851,W-113,13,Accent());
        }
        Hit(E::Block,X,788,W,100);
        if(!Items.Num())Text(TEXT("暂无物品"),X+17,837,W-34,16,Tawny);
        for(int I=0;I<Items.Num();++I)
        {
            const It Item=Items[I];const double L=X+13+92*I;
            const bool Hot=Hit(E::Item,L,797,83,82,int(Item));
            const bool Match=S.Chapter() && S.Sheet==PageKind::None && S.StationOpen() &&
                S.CanMix(Kitchen::Combine(P.Drag,Item,Kitchen::EMethod::Pair));
            const double Size=MaxStart?74.:82.;
            Tile(Item,L,797,Size,Hot || Match,Counts[I]);
            if(P.Drag==Item)Box(L,797,Size,Size,Dark,.54,7);
        }
        if(MaxStart>0)
        {
            const double Thumb=(W-32.)*Kitchen::Window/(Kitchen::Window+MaxStart);
            const double T=FMath::Clamp(double(S.RibbonStart)/MaxStart,0.,1.);
            const bool Hot=Hit(E::ScrollBag,X+16,871,W-32,19);
            Box(X+16,876,W-32,7,Shadow,1.,4);
            Box(X+16+T*(W-32-Thumb),876,Thumb,7,Hot?Pale:Sun,1.,4);
        }
    }
    bool HasOnlyCastle()const{return !S.HasPantry && !S.HasChest;}
    void Skill()
    {
        if(!S.ShowHP || S.Beat==Step::TestEnd)return;
        const bool Cast=S.CanCast();
        if(!S.Combat() && !S.Held())return;
        const bool Hot=Hit(Cast?E::Ash:E::Block,1440,620,137,119);
        if(Cast)Halo(1440,620,137,119,Sun);
        Plate(1440,620,137,115,Cast || Hot);
        Frame(1471,626,75,75,Dark,Cast?Sun:Bronze,6);
        Pic(Powder,1473,628,71,71,Cast?1.:.58);
        if(S.Cooldown>0.)
        {
            Box(1472,627,73,73,Shadow,.62);
            Text(FString::Printf(TEXT("%.1fs"),S.Cooldown),1468,666,81,17,Light,1,true);
        }
        Text(Fusion()?TEXT("撒灰   [R]"):TEXT("撒灰   [1]"),1443,716,130,15,Cast?Sun:Tawny);
        if(Hot || S.Beat==Step::Ash)
        {
            Sheet(1069,623,365,113);
            Text(TEXT("撒灰    ·    冷却 10 秒"),1079,652,325,16,Ink,0,true);
            Text(TEXT("致盲王座厅里所有敌人 3 秒。"),1079,684,325,14,Ink,0);
            Text(TEXT("致盲期间，他们的攻击不会造成伤害。"),1079,710,325,14,Ink,0);
        }
    }
    void Actions()
    {
        if(S.Formal())return;
        if(S.Chapter() && S.Beat==Step::Free)return;
        if(S.Live && !S.Testing){CampaignStrip();Skill();return;}
        if(S.Beat==Step::Warning)Btn(E::Prepare,TEXT("准备接敌"),683,814,234,60,true);
        if(S.Beat==Step::Ready)Btn(E::Attack,TEXT("进入战斗"),683,814,234,60,true);
        if((S.Beat>=Step::Build && S.Beat<=Step::ReadyAgain))
        {
            Btn(E::Build,S.Building?TEXT("退出建造模式"):TEXT("建造模式"),561,816,225,60,
                S.Beat==Step::Build || S.Beat==Step::CloseBuild,!S.Building || S.Beat==Step::CloseBuild);
            Btn(E::Attack,TEXT("进入战斗"),813,816,225,60,S.Beat==Step::ReadyAgain,S.Beat==Step::ReadyAgain);
        }
        if(S.Beat==Step::Free || S.Beat==Step::Castle || S.Beat==Step::Sandbox)
        {
            const bool Test=S.Testing;
            const double L=Test?538:654;
            Btn(S.Inn()?E::Build:E::Sandbox,S.Inn()?S.Building?TEXT("退出建造模式"):TEXT("建造模式"):
                Test?TEXT("退出沙盒"):TEXT("沙盒模式"),L,818,194,56,false);
            if(Test)Btn(E::Test,TEXT("开始测试战斗"),L+206,818,216,56,true,!S.Data.Summoned);
            Btn(E::Restart,TEXT("重新测试"),Test?L+435:L+209,818,174,56);
        }
        Skill();
    }
    void Message()
    {
        if(S.Formal())return;
        if(S.NoticeTime>0 && !S.Panel() && !(S.Chapter() && S.Modal()))
        {
            Plate(550,641,500,46);
            Text(S.Notice,563,663,474,16,Sun);
        }
        if(P.Drag!=It::None)
        {
            Tile(P.Drag,P.Mouse.X-31,P.Mouse.Y-41,65,true);return;
        }
        const auto HitBox=P.At(P.Mouse);
        if(HitBox.Act==E::Item && !S.Modal())Detail(It(HitBox.Param));
    }
