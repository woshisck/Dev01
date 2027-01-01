    // Formal days belong only to the merged journey. No time, money or
    // campaign state is written into the old numbered playtest's morning file.
    using DayPage=Charter::EPage;
    using DayCall=Charter::ECall;
    Charter::FSeason Year;
    bool Formal()const{return Year.Active;}
    void ShowDay(DayPage Next)
    {
        Year.Page=Next;Year.LastHover=-1;Year.Leaf=0;Year.Selected=EItem::None;
        Sheet=Next==DayPage::Closed?EPage::None:Next==DayPage::Recipes?EPage::Notes:EPage::Campaign;
        NoticeTime=0.;
        if(Sheet!=EPage::None)Year.War.Auto=false;
    }
    void EndPage()
    {
        switch(Year.Page)
        {
        case DayPage::News:case DayPage::Win:case DayPage::Defeat:case DayPage::Night:case DayPage::Daybreak:
        case DayPage::Search:case DayPage::Caravan:return;
        case DayPage::Closed:return;
        default:break;
        }
        Year.Drop=EItem::None;Year.Unit=-1;Year.Lab.Reset();Year.Aim=-1;ShowDay(DayPage::Closed);
    }
    bool Authorize()
    {
        if(Year.Date.Pending){Note(TEXT("请先决定今日事件"));return false;}
        if(Year.Date.Checkpoint()){Note(TEXT("请先在事件板处理今日遭遇。"));return false;}
        if(Year.Locked(Inn())){Note(Inn()?TEXT("已结束营业，再点一次即可撤回。"):TEXT("已结束坐镇，再点一次即可撤回。"));return false;}
        return true;
    }
    void NewDawn()
    {
        auto& Y=Year;
        Y.Date.Dawn(Y.Rng);
        for(auto& Room:Y.Rooms)Room.Used=false;
        Y.LineupSeed=int32(Y.Rng.GetUnsignedInt());
        Y.Bar.Open(Y.Rng);Y.War=Charter::FBattle{};Y.DayGold=Data.Gold;Y.DaySouls=Data.Souls;
        Y.Selected=Y.Drop=EItem::None;Y.Aim=Y.Unit=Y.Area=Y.Guest=-1;
        Y.Outcome.Reset();Y.SetShelf(Charter::EShelf::Meals);
        Backstage=Building=Data.Summoned=false;Way.Reset();
        Position=FWalk(Data,true).Safe(HostSpot);Facing=-90;
        SetBeat(EBeat::Free);
        ShowDay(DayPage::News);
        UE_LOG(LogGuildTrial,Display,TEXT("Campaign dawn | day=%d ordinary=%s special=%d roll=%d next=%d"),
            Y.Date.Day,Charter::Headline(Y.Date.Ordinary).Title,Y.Date.Special,Y.Date.Roll,Y.Date.Chance);
    }
    // Opt-in local inspection via the existing main launcher. This is a
    // sample end of the tutorial, never a grant on the real campaign path.
    void PreviewLessonEnd()
    {
        if(!Chapter() || Beat!=EBeat::Book || Formal())return;
        FirstService();Endless=true;SetBeat(EBeat::Free);
        Position=HostSpot;Facing=-90.;Data.Gold=24;Data.Souls=2;Data.Threat=10;
        Data.Anchor=Data.HasCrystal=true;
        Data.Qty(EItem::Sword)=Data.Qty(EItem::Staff)=Data.Qty(EItem::Mail)=1;
        Data.Rooms[OldTrap]=ERoom::Slime;Data.Rooms[NewTrap]=ERoom::Fire;
        Data.Recipes|=Kitchen::Bit(EItem::Stretch)|Kitchen::Bit(EItem::WeakAle);
        Road=Data.Route();
    }
    void BeginSeason()
    {
        if(!Finished() || Beat!=EBeat::Free || Modal() || Testing || Formal())return;
        auto& Y=Year;
        Y.Active=true;Y.Rng.Initialize(FMath::Rand());
        ResetRaid();ResetCellar();
        for(int J=0;J<Count;++J)Monster[J]=Data.Rooms[J].Slime()?125.:0.;
        for(auto& H:Heroes)H=FHero{};
        Floats.Reset();Invaders.Reset();Farewell=0.;
        ServedSinceTrade=ClosingShop=Data.Disguised=Data.Summoned=false;
        Bag=EBag::Shut;Menu=Shop=WantReset=Preview=false;
        Data.HP=Charter::RoyalHP;Speed=UserRate=FMath::Clamp(UserRate,1,3);
        // Carry the real chapter inventory, and make its three trophies usable
        // at the smith instead of duplicating them under a new name.
        auto Convert=[&](EItem Old,EItem Now){Data.Qty(Now)+=Data.Qty(Old);Data.Qty(Old)=0;};
        Convert(EItem::Sword,EItem::Blade);Convert(EItem::Mail,EItem::BadPlate);Convert(EItem::Staff,EItem::Wand);
        Convert(EItem::SealedPotion,EItem::WeakPotion);
        for(const auto& Dish:Charter::Dishes)if(Knows(Dish.Out))Y.Lab.Known.Add(Dish.Out);
        for(int J=0;J<Count;++J)
        {
            const auto& Room=Data.Rooms[J];
            auto& Post=Y.Rooms[J];
            if(Room.Fire())Post.Base=EItem::Fire;
            if(Room.Slime())
            {
                if(Room.Fire()){++Data.Qty(EItem::Slime);Data.Rooms[J]=ERoom::Fire;}
                else Post.Base=EItem::Slime;
            }
        }
        // Use the installed cellar and the existing kitchen camera. New work
        // orders are independent of all temporary tutorial locks.
        NewDawn();
    }
    void Decision(bool Take)
    {
        auto& Y=Year;
        if(Y.Page!=DayPage::News || !Y.Date.Decide(Take,Y.Suspicion))return;
        const auto Id=Y.Date.Today;
        Y.History.Insert(FString::Printf(TEXT("第 %d 天    %s"),Y.Date.Day,Charter::Headline(Id).Title),0);
        if(Y.History.Num()>60)Y.History.Pop();
        if(Id==Charter::EEvent::Search)
        {
            Y.Patrol.Begin(Y.Suspicion,Data,Y.Rng);ShowDay(DayPage::Search);return;
        }
        if(Id==Charter::EEvent::Wreck){Y.Roadside=Charter::FCaravan{};ShowDay(DayPage::Caravan);return;}
        ShowDay(DayPage::Closed);
        if(Y.Date.Raid())Note(Y.Date.Escalated?TEXT("怀疑度超过 200，改为里程碑讨伐！"):TEXT("今日有讨伐，准备好后回城堡迎战。"),3.6);
    }
    void ChangeSide()
    {
        if(Year.InBattle()){Note(TEXT("战斗结束前无法离开城堡。"));return;}
        if(Modal())return;
        const bool ToCastle=Inn();
        Way.Reset();Backstage=Building=ShowPath=Data.Summoned=false;
        Year.Area=Year.Aim=-1;Year.Drop=EItem::None;RoomView=-1;
        SetBeat(ToCastle?EBeat::Castle:EBeat::Free);
        Year.SetShelf(ToCastle?Charter::EShelf::Base:Charter::EShelf::Meals);
        Bag=EBag::Shut;Bell=0;
    }
    void DaySign()
    {
        auto& Y=Year;
        if(Y.Guarded()){Authorize();return;}
        if(Y.InBattle() || (Y.Date.Closed && Y.Date.StoodDown))return;
        if(!Inn() && Y.Date.Raid()){Note(TEXT("今日尚有讨伐未完成，请前往城堡迎战"),3.);return;}
        bool& Flag=Inn()?Y.Date.Closed:Y.Date.StoodDown;
        Flag=!Flag;
        if(!Flag){Note(Inn()?TEXT("已恢复营业"):TEXT("已重新坐镇"));return;}
        Building=false;Year.Drop=EItem::None;Year.Area=-1;
        if(!Y.Date.Closed || !Y.Date.StoodDown)
        {
            Note(Inn()?TEXT("已结束营业。去城堡结束坐镇，或再次点击撤回。"):
                       TEXT("已结束坐镇。回酒馆结束营业，或再次点击撤回。"),3.3);return;
        }
        // Only this transition advances a full day. Acknowledge does not tick again.
        Y.NewItems.Reset();Y.Lab.Advance(Data,Y.NewItems);
        for(auto& Entry:Y.Recovery)if(--Entry.Days==0)Y.NewItems.Add(FString(Charter::Name(Entry.Id))+TEXT("已结束休整"));
        Y.Recovery.RemoveAll([](const auto& Entry){return Entry.Days<=0;});
        ShowDay(DayPage::Night);
        UE_LOG(LogGuildTrial,Display,TEXT("Campaign settled | day=%d gold=%d souls=%d jobs=%d"),Y.Date.Day,Data.Gold,Data.Souls,Y.NewItems.Num());
    }

    #include "GuildTrial/Campaign/Service.inl"
    #include "GuildTrial/Campaign/Production.inl"
    #include "GuildTrial/Campaign/Defence.inl"

    void CampaignAction(int Packed)
    {
        using Cmd=DayCall;
        const auto Act=Charter::Decode(Packed);
        const int Arg=Charter::Argument(Packed);
        if(Act==Cmd::Begin){BeginSeason();return;}
        if(!Formal() || Menu || WantReset)return;
        auto& Y=Year;
        switch(Act)
        {
        case Cmd::Agree:Decision(true);break;
        case Cmd::Decline:if(Y.Date.Special)Decision(false);break;
        case Cmd::Hold:
            if(Y.Page==DayPage::News && Y.Date.Special)
            {Y.Date.Held=true;ShowDay(DayPage::Closed);Note(TEXT("事件已挂起。点击左侧黑板继续决定。"));}
            break;
        case Cmd::Board:ShowDay(Y.Date.Pending?DayPage::News:DayPage::Board);break;
        case Cmd::Review:ShowDay(DayPage::Pause);break;
        case Cmd::Resolve:if(Y.Date.Resolved && Y.Page==DayPage::Caravan)ShowDay(DayPage::Closed);break;
        case Cmd::Log:ShowDay(DayPage::Log);break;
        case Cmd::Switch:ChangeSide();break;
        case Cmd::Sign:DaySign();break;
        case Cmd::Dismiss:EndPage();break;
        case Cmd::Help:ShowDay(DayPage::Guide);break;
        case Cmd::EndDay:if(Y.Page==DayPage::Night)NewDawn();break;
        case Cmd::Category:
            if(Arg>=0 && Arg<4 && (!Y.InBattle() || Arg==2))
                Y.SetShelf(Arg==0?Charter::EShelf::Meals:Arg==1?Charter::EShelf::Base:Arg==2?Charter::EShelf::Allies:Charter::EShelf::Special);
            break;
        case Cmd::Shelf:
            if(Arg>=0 && Arg<8 && (!Y.InBattle() || Charter::Category(Charter::EShelf(Arg))==2))Y.SetShelf(Charter::EShelf(Arg));
            break;
        case Cmd::Scroll:Y.Offset=FMath::Clamp(Y.Offset+Arg,0,FMath::Max(0,Y.Stacks(Data)-7));break;
        case Cmd::ShopPage:Y.Leaf=FMath::Max(0,Y.Leaf+Arg);Y.Selected=EItem::None;break;
        case Cmd::Read:ShowDay(DayPage::Letter);break;
        case Cmd::Book:if(Inn()){Y.Tab=0;ShowDay(DayPage::Recipes);}break;
        case Cmd::Section:if(Arg>=0 && Arg<=3)Y.Tab=Arg;break;
        default:
            if(Act>=Cmd::Visit && Act<=Cmd::Serve)CounterAction(Act,Arg);
            else if(Act>=Cmd::Work && Act<=Cmd::Process)WorkshopAction(Act,Arg);
            else if(Act>=Cmd::Search && Act<=Cmd::Salvage)IncidentAction(Act,Arg);
            else DefenceAction(Act,Arg);
            break;
        }
    }
