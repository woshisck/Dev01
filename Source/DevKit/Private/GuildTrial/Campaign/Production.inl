    void MakeStaple(int Index)
    {
        if(!Inn() || !Backstage || Index<0 || Index>2 || !Authorize())return;
        if(Index<2)
        {
            if(!Have(EItem::Wheat)){Note(TEXT("小麦用完了。回前厅找常驻供货商补货。"));return;}
            --Data.Qty(EItem::Wheat);
        }
        const auto Id=Product(Index);
        ++Data.Qty(Id);MadeAt[Index]=Time;Bell=1;Year.Reveal(Id,Data);
        Note(FString::Printf(TEXT("%s   +1   ·   已入%s"),Charter::Name(Id),Charter::Shelves[int(Year.Shelf)]));
    }
    void OpenWork(int Arg)
    {
        if(!Inn() || !Backstage || Arg<0 || Arg>5)return;
        Year.Desk=Charter::EBench(Arg);Year.Lab.Reset();
        ShowDay(Year.Desk<Charter::EBench::Bench?DayPage::Kitchen:DayPage::Forge);
    }
    void MixDay()
    {
        auto& Y=Year;
        auto& Lab=Y.Lab;
        if(Lab.Input[0]==EItem::None || Lab.Input[1]==EItem::None){Note(TEXT("选两种原料，重复点击可加量。"));return;}
        for(int J=0;J<2;++J)if(Data.Qty(Lab.Input[J])<Lab.Num[J]){Note(TEXT("原料不足。"));return;}
        const auto Key=Lab.Pair(Y.Desk);
        for(const auto& F:Charter::Dishes)
        {
            if(F.Bench!=Y.Desk || !F.Match(Lab.Input[0],Lab.Num[0],Lab.Input[1],Lab.Num[1]))continue;
            if(F.Days && Lab.Jobs[3].Days){Note(TEXT("坩埚正在炼药，明早可以再用。"));return;}
            const bool New=!Y.Known(F);
            Lab.Known.Add(F.Out);
            Data.Qty(F.First)-=F.Left;Data.Qty(F.Other)-=F.Right;Bell=1;
            if(F.Days)
            {
                Lab.Jobs[3]={F.Out,Charter::EJob::Potion,F.Days,1,0};
                Note(FString::Printf(TEXT("开始炼制%s，日结后自动入库。"),Charter::Name(F.Out)));
            }
            else
            {
                ++Data.Qty(F.Out);Y.Reveal(F.Out,Data);
                Note(FString::Printf(TEXT("%s   +1   %s"),Charter::Name(F.Out),New?TEXT("已点亮新配方！"):TEXT("已入库")));
            }
            Lab.Reset();return;
        }
        Lab.Mistakes.Add(Key);
        Note(TEXT("这个组合没有成功。已标记，原料未扣除。"));
    }
    void RunSmith(int Arg)
    {
        using Method=Charter::EJob;
        auto& Y=Year;
        const auto Id=Y.Selected;
        if(Arg<0 || Arg>2 || !Charter::Gear(Id) || !Have(Id))return;
        const auto Mode=Method(Arg);
        if(Y.Desk!=(Mode==Method::Melt?Charter::EBench::Furnace:Charter::EBench::Bench))return;
        const auto& Spec=Charter::Yields(Id);
        if(Mode==Method::Repair && (!Spec.Fee || Spec.Fee>Data.Gold)){Note(TEXT("无法修理或金币不足。"));return;}
        const int Lane=Y.Lab.Lane(Id,Mode);
        if(Lane<0){Note(Mode==Method::Melt?TEXT("同炉只能叠加同类装备。"):TEXT("两条工作轨都在忙。"));return;}
        auto& Slot=Y.Lab.Jobs[Lane];
        --Data.Qty(Id);Bell=0;
        if(Mode==Method::Melt)
        {
            Slot.Id=Charter::Sound(Id);Slot.Mode=Mode;Slot.Days=1;
            ++Slot.Amount;Slot.Metal+=Spec.Ingots;
            Note(FString::Printf(TEXT("本炉共 %d 件。日结后获得 %d 个金属锭。"),Slot.Amount,Slot.Metal));
        }
        else
        {
            const int Days=Mode==Method::Repair?Spec.RepairDays:Spec.Days;
            if(Mode==Method::Repair)Data.Gold-=Spec.Fee;
            Slot={Id,Mode,Days,1,0};
            if(!Days){Note(TEXT("拆解完成   ")+Slot.Finish(Data));Slot=Charter::FJob{};}
            else Note(FString::Printf(TEXT("开始%s%s    工期 %d 天"),Charter::Methods[Arg],Charter::Name(Id),Days));
        }
        if(!Have(Id))Y.Selected=EItem::None;
        int CountGear=0;
        for(int J=int(EItem::Bow);J<=int(EItem::BadRobe);++J)if(Data.Goods[J])++CountGear;
        Y.Leaf=FMath::Min(Y.Leaf,FMath::Max(0,CountGear-1)/Charter::PerPage);
    }
    void WorkshopAction(DayCall Act,int Arg)
    {
        using Cmd=DayCall;
        auto& Y=Year;
        if(!Inn())return;
        if(Act==Cmd::Work){OpenWork(Arg);return;}
        if(Act==Cmd::SelectGear && Y.Page==DayPage::Forge)
        {
            if(Arg>=0 && Arg<Stock && Charter::Gear(EItem(Arg)) && Have(EItem(Arg)))Y.Selected=EItem(Arg);
            return;
        }
        if(!Authorize())return;
        if(Act==Cmd::Process && Y.Page==DayPage::Forge){RunSmith(Arg);return;}
        if(Y.Page!=DayPage::Kitchen)return;
        auto& Lab=Y.Lab;
        if(Act==Cmd::Prepare && Arg>=0 && Arg<Charter::DishCount)
        {
            const auto& F=Charter::Dishes[Arg];
            if(Y.Desk!=F.Bench || !Y.Known(F))return;
            Lab.Input[0]=F.First;Lab.Input[1]=F.Other;Lab.Num[0]=F.Left;Lab.Num[1]=F.Right;
            return;
        }
        if(Act==Cmd::Remove && Arg>=0 && Arg<2)
        {
            if(Lab.Num[Arg]>0 && !--Lab.Num[Arg])Lab.Input[Arg]=EItem::None;
            return;
        }
        if(Act==Cmd::Pick && Arg>=0 && Arg<Stock)
        {
            const EItem Id=EItem(Arg);
            if(!Charter::Ingredient(Y.Desk,Id) || !Have(Id))return;
            const int J=Lab.Input[0]==Id?0:Lab.Input[1]==Id?1:Lab.Input[0]==EItem::None?0:1;
            if(Lab.Input[J]!=EItem::None && Lab.Input[J]!=Id){Note(TEXT("点击已选物品移除一份，再换材料。"));return;}
            if(Lab.Num[J]>=FMath::Min(Data.Qty(Id),5)){Note(TEXT("该材料已加到上限。"));return;}
            Lab.Input[J]=Id;++Lab.Num[J];return;
        }
        if(Act==Cmd::Cook)MixDay();
    }
