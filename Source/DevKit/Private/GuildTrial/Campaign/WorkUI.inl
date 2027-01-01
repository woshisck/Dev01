    void FormulaLine(const Charter::FDish& F,double X,double Y,double W,bool Small=false)
    {
        const bool Known=S.Year.Known(F);
        const double L=Small?43.:65.;
        if(Known)DayGlyph(F.Out,X+9,Y+8,L);
        else
        {
            Box(X+9,Y+8,L,L,0x49372b,.95,10);
            Text(TEXT("?"),X+9,Y+7+L*.5,L,23,Sun,1,true);
        }
        Text(Charter::Name(F.Out),X+L+24,Y+18,W-L-36,Small?15:18,Ink,0,true);
        Text(Known?FString::Printf(TEXT("%s   ·   %s"),Charter::Benches[int(F.Bench)],F.Days?TEXT("工期一天"):TEXT("即时")):TEXT("未发现   ·   两种原料"),
             X+L+24,Y+(Small?43:52),W-L-36,Small?13:15,Umber,0);
        if(!Small && Known)
        {
            DayGlyph(F.First,X+15,Y+97,51);DayGlyph(F.Other,X+215,Y+97,51);
            Text(Charter::Units(F.First,F.Left),X+72,Y+121,111,14,Umber,0);
            Text(TEXT("+"),X+184,Y+121,25,17,Umber);
            Text(Charter::Units(F.Other,F.Right),X+270,Y+121,W-282,14,Umber,0);
            CopyLines(Charter::Copy(F.Out),X+16,Y+186,W-35,20,14,SealInk());
        }
        if(!Known && !Small)Text(TEXT("在对应工位试出配方后，材料会记在这里。"),X+13,Y+129,W-28,14,Umber);
    }
    void Cookbook()
    {
        const auto& Y=S.Year;
        Veil(Shadow,.51);Sheet(223,117,577,663);Sheet(800,117,577,663);
        Box(789,138,22,620,0x654120,.23,8);
        Text(TEXT("夜鸦配方簿"),273,181,466,24,SealInk(),1,true);
        Text(Charter::Sections[Y.Tab],865,181,451,23,SealInk(),1,true);
        for(int J=0;J<4;++J)
        {
            const double X=Y.Tab==J?1332.:1355.;
            Choice(Call::Section,J,Charter::Sections[J],X,229+J*94,152,77,Y.Tab==J);
        }
        int PageNo=0;
        for(const auto& Dish:Charter::Dishes)if(Dish.Section==Y.Tab)
        {
            const double X=279.+573.*PageNo++;
            Line(X,227,451);
            FormulaLine(Dish,X+16,289,421);
            Line(X,542,451);
            if(Y.Known(Dish))
            {
                Text(FString::Printf(TEXT("持有 %d 份     ·     售价 %d 金币"),S.Data.Qty(Dish.Out),Charter::Price(Dish.Out)),X,599,455,16,Umber);
                Text(Charter::Marks(Dish.Out),X,649,455,15,Wine);
            }
        }
        Text(TEXT("在工位试错不会损失原料"),298,721,436,15,Umber);
        Choice(Call::Dismiss,0,TEXT("收起配方簿  N"),958,688,247,54,true);
    }
    void MakePage()
    {
        const auto& Y=S.Year;
        const auto& Lab=Y.Lab;
        const bool Potion=Y.Desk==Charter::EBench::Distil;
        LeafTitle(Charter::Benches[int(Y.Desk)],241,68,1118,756,
            Potion?TEXT("炼药需要一天，日结后自动入库。"):TEXT("点击原料加一份，点击选中槽减一份。失误不会扣除材料。"));
        Text(TEXT("可用原料"),290,223,438,16,SealInk(),0,true);
        int Row=0;
        for(int J=0;J<Stock;++J)
        {
            const auto Id=It(J);
            if(!Charter::Ingredient(Y.Desk,Id))continue;
            const int ColIndex=Row%4;
            const double X=289+ColIndex*116,V=260+(Row/4)*128;
            const bool Hot=AreaKey(Call::Pick,J,X,V,105,118);
            Box(X,V,105,118,Hot?Enamel():Umber,Hot?.25:.1,7);
            DayGlyph(Id,X+24,V+6,58);
            Text(Charter::Name(Id),X+5,V+79,95,13,Ink);
            Text(FString::Printf(TEXT("×%d"),S.Data.Qty(Id)),X+6,V+101,93,13,S.Have(Id)?SealInk():Wine,1,true);
            ++Row;
        }
        Text(TEXT("已选材料"),291,550,437,16,SealInk(),0,true);
        for(int J=0;J<2;++J)
        {
            const double X=293+J*246;
            Box(X,586,206,95,Umber,.14,7);AreaKey(Call::Remove,J,X,586,206,95);
            const auto Id=Lab.Input[J];
            if(Id!=It::None)
            {
                DayGlyph(Id,X+11,606,51);
                Text(Charter::Name(Id),X+70,615,125,15,Ink);
                Text(FString::Printf(TEXT("×%d"),Lab.Num[J]),X+70,650,125,15,S.Data.Qty(Id)>=Lab.Num[J]?SealInk():Wine);
            }
            else Text(TEXT("待添加"),X,633,206,15,Umber);
        }
        Text(TEXT("+"),504,634,31,19,Umber);
        const bool Tried=Lab.Mistakes.Contains(Lab.Pair(Y.Desk));
        if(Tried)Text(TEXT("这组材料试过了，请更换种类或数量。"),291,737,455,15,Wine);
        else Choice(Call::Cook,0,Potion?TEXT("开始炼药"):TEXT("制作"),333,717,371,56,true,
                    Lab.Num[0] && Lab.Num[1] && !(Potion && Lab.Jobs[3].Days),17);
        Rule(780,219,545);
        Text(TEXT("配方   ·   点选已知条目备料"),812,223,498,16,SealInk(),0,true);
        Row=0;
        for(int J=0;J<Charter::DishCount;++J)
        {
            const auto& Dish=Charter::Dishes[J];
            if(Dish.Bench!=Y.Desk)continue;
            const double V=261+Row++*99;
            const bool Known=Y.Known(Dish);
            const bool Hot=Known && AreaKey(Call::Prepare,J,811,V,489,90);
            Box(811,V,489,90,Hot?Enamel():Umber,Hot?.21:.077,7);
            FormulaLine(Dish,821,V+12,202,true);
            if(Known)Text(Charter::Units(Dish.First,Dish.Left)+TEXT(" + ")+Charter::Units(Dish.Other,Dish.Right),1032,V+43,255,13,Umber);
        }
        if(Potion && Lab.Jobs[3].Days)
            Text(FString::Printf(TEXT("%s正在炼制，明天入库"),Charter::Name(Lab.Jobs[3].Id)),822,707,473,16,Wine);
        else Text(FString::Printf(TEXT("试错已标记 %d 组"),Lab.Mistakes.Num()),822,707,473,14,Umber);
    }
    void SmithPage()
    {
        const auto& Y=S.Year;
        const bool Melt=Y.Desk==Charter::EBench::Furnace;
        LeafTitle(Charter::Benches[int(Y.Desk)],234,64,1132,762,Melt?
            TEXT("同一种装备可以混合完好与破损品。叠加不增加工期，非金属会烧成灰。"):
            TEXT("两条工作轨道独立推进。当前开放拆解与修理。"));
        if(Y.Desk==Charter::EBench::Anvil)
        {
            Badge(InnB::AnvilArt,725,322,150,150);
            Text(TEXT("铁砧与篡改暂未开放。请在工作台处理战利品。"),368,547,864,18,Umber);return;
        }
        TArray<It> Stocked;
        for(int J=int(It::Bow);J<=int(It::BadRobe);++J)if(S.Data.Goods[J])Stocked.Add(It(J));
        for(int J=0;J<Charter::PerPage;++J)
        {
            const int Index=J+Y.Leaf*Charter::PerPage;
            if(!Stocked.IsValidIndex(Index))break;
            const auto Id=Stocked[Index];
            const double V=218+J*80.;
            const bool Hot=AreaKey(Call::SelectGear,int(Id),288,V,381,73);
            Box(288,V,381,73,SealInk(),Id==Y.Selected?.28:Hot?.17:.07,7);
            DayGlyph(Id,302,V+9,55);
            Text(Charter::Name(Id),376,V+23,192,16,Ink,0,true);
            Text(Charter::Marks(Id),376,V+52,275,12,Umber,0);
            Text(FString::Printf(TEXT("×%d"),S.Data.Qty(Id)),567,V+24,83,14,Ink,2,true);
        }
        if(!Stocked.Num())Text(TEXT("还没有可加工的装备"),298,445,372,18,Umber);
        PageNav(Charter::PerPage,Stocked.Num(),344,729);
        Rule(700,222,539);
        const auto Id=Y.Selected;
        if(Charter::Gear(Id))
        {
            const auto& Spec=Charter::Yields(Id);
            Text(Charter::Name(Id),745,246,550,22,SealInk(),0,true);
            if(Melt)
            {
                Text(Spec.Ingots?Charter::Units(It::Ingot,Spec.Ingots):FString(TEXT("只会烧成灰烬，无法得到金属锭。")),
                     745,321,540,17,Spec.Ingots?Ink:Wine,0);
                const bool Fit=Y.Lab.Lane(Id,Charter::EJob::Melt)>=0;
                Choice(Call::Process,2,Fit?TEXT("投入一件    ·    1 天"):TEXT("本炉已有其他装备"),746,397,527,57,true,Fit);
            }
            else
            {
                FString Parts=Charter::Units(Spec.First,Spec.Left);
                if(Spec.Right)Parts+=TEXT("   ")+Charter::Units(Spec.Other,Spec.Right);
                Text(FString(TEXT("拆解产出     "))+Parts,745,311,546,16,Ink,0);
                const bool Free=Y.Lab.Lane(Id,Charter::EJob::Dismantle)>=0;
                Choice(Call::Process,0,Spec.Days?FString::Printf(TEXT("拆解    ·    %d 天"),Spec.Days):FString(TEXT("立即拆解")),
                    744,361,532,56,true,Free);
                Choice(Call::Process,1,Spec.Fee?FString::Printf(TEXT("修理    ·    %d 金币    /    %d 天"),Spec.Fee,Spec.RepairDays):
                    FString(Charter::Broken(Id)?TEXT("法术装备无法修理"):TEXT("装备完好")),744,432,532,56,false,
                    Free && Spec.Fee && Spec.Fee<=S.Data.Gold);
            }
        }
        else Text(TEXT("选择左侧装备查看加工结果。"),737,351,549,17,Umber);
        Line(740,531,549);
        for(int J=Melt?2:0;J<(Melt?3:2);++J)
        {
            const auto& Job=Y.Lab.Jobs[J];
            const double V=592.+(J%2)*87.;
            Text(Melt?TEXT("熔炉"):J?TEXT("工作轨二"):TEXT("工作轨一"),737,V,117,15,SealInk(),0,true);
            const FString State=Job.Days?FString::Printf(TEXT("%s%s ×%d    还需 %d 天"),Charter::Methods[int(Job.Mode)],
                Charter::Name(Job.Id),Job.Amount,Job.Days):FString(TEXT("空闲"));
            Text(State,863,V,398,15,Umber,0);
            if(Melt && Job.Days)Text(FString::Printf(TEXT("预计还原 %d 个金属锭"),Job.Metal),863,V+45,386,15,Wine,0);
        }
    }
