    // Deterministic domain checks complement the real pointer replay. Neither
    // the player's FRun nor its random stream is modified by these fixtures.
    bool CheckCampaignDays()
    {
        using Q=Charter::ECall;using Pg=Charter::EPage;using It=EItem;using Event=Charter::EEvent;
        FRandomStream Dice(10601);
        Charter::FCalendar Days;
        int SeenSlots=0;
        for(int Day=1;Day<=4000;++Day)
        {
            const int Chance=Days.Chance;
            Days.Dawn(Dice);
            const bool HitRoll=Day>5 && Days.Roll<=Chance;
            const bool Draw=HitRoll && Day%5!=0;
            const int NextChance=(Day<=5 || HitRoll)?25:FMath::Min(Chance+25,100);
            if(!Require(Days.Pending && Days.Day==Day && Days.Special==Draw && Days.Chance==NextChance &&
                ((Day%5==0)==(Days.Ordinary==Event::Siege)) && ((Day%5==3)==(Days.Ordinary==Event::Scouts)) &&
                (Day>5 || !Days.Roll),TEXT("two calendar tracks, preview or guarantee")))return false;
            if(Draw)SeenSlots|=1<<(int(Days.Extra)-int(Event::Search));
            const bool Take=Day%3==0;
            if(!Require(Days.Decide(Take,0) && !Days.Decide(!Take,0) &&
                Days.Today==(Take && Draw?Days.Extra:Days.Ordinary) && !Days.Pending && !Days.Held,
                TEXT("accept or decline once without shifting slots")))return false;
        }
        if(!Require(SeenSlots==15,TEXT("all four authored upper slots")))return false;
        auto Model=MakeUnique<FRun>();auto& J=*Model;
        J.PreviewLessonEnd();J.BeginSeason();
        auto& Y=J.Year;
        auto ClickDay=[&](Q Code,int Arg=0){J.CampaignAction(Charter::Command(Code,Arg));};
        if(!Require(J.Formal() && Y.Page==Pg::News && J.Have(It::Blade) && J.Have(It::BadPlate) && J.Have(It::Wand) &&
                !J.Have(It::Sword) && !J.Have(It::Mail) && !J.Have(It::Staff) && J.Data.HP==200,
                TEXT("real inventory transfer and upgraded throne")))return false;
        J.BeginSeason();Y.Date.Today=Y.Date.Extra=Event::Wreck;Y.Date.Special=true;
        const FState Snapshot=J.Data;
        ClickDay(Q::Hold);ClickDay(Q::Sign);ClickDay(Q::Talk);ClickDay(Q::Visit);
        J.ChangeFloor(true);J.MakeNow(0);ClickDay(Q::Work);ClickDay(Q::Pick,int(It::Bread));ClickDay(Q::Dismiss);
        if(!Require(J.Data==Snapshot && Y.Date.Held && Y.Date.Pending && !Y.Date.Closed &&
                Y.Lab.Input[0]==It::None && Y.Page==Pg::Closed,TEXT("held, read only and kitchen access")))return false;
        J.ChangeFloor(false);ClickDay(Q::Switch);ClickDay(Q::Fix,1);ClickDay(Q::Sign);
        if(!Require(!J.Inn() && !Y.Date.StoodDown && !Y.InBattle() && J.Data==Snapshot,
            TEXT("held inspection must not repair or close")))return false;
        ClickDay(Q::Switch);ClickDay(Q::Board);ClickDay(Q::Decline);
        if(!Require(Y.Date.Today==Event::Quiet && !Y.Date.Held && !Y.Guarded(),TEXT("resume after hold")))return false;
        J.Data.Gold=250;J.Data.Souls=35;
        ClickDay(Q::Visit);ClickDay(Q::Buy,int(It::Wheat));ClickDay(Q::Buy,int(It::Apple));ClickDay(Q::Sell,int(It::Apple));ClickDay(Q::Dismiss);
        if(!Require(J.Data.Gold==247 && J.Data.Qty(It::Wheat)==5 && J.Data.Qty(It::Apple)==1,TEXT("resident supply is one-way")))return false;
        Y.Date.Today=Event::Sale;
        ClickDay(Q::Visit,2);ClickDay(Q::Buy,int(It::Axe));ClickDay(Q::Buy,int(It::Axe));ClickDay(Q::ShopSide,1);ClickDay(Q::Sell,int(It::BadPlate));ClickDay(Q::Dismiss);
        if(!Require(J.Data.Gold==241 && J.Data.Qty(It::Axe)==1 && !J.Have(It::BadPlate),
                      TEXT("black-market discount, fixed sale price and daily stock")))return false;
        if(!Require(!Charter::Buys(Charter::EShop::Pedlar,It::BadBow) && Charter::Buys(Charter::EShop::Pedlar,It::Bow) &&
                !Charter::Buys(Charter::EShop::Supply,It::Bow),TEXT("traders differ")))return false;
        Y.Date.Today=Event::Siege;ClickDay(Q::Sign);ClickDay(Q::Visit);ClickDay(Q::Buy,int(It::Wheat));ClickDay(Q::Dismiss);
        ClickDay(Q::Switch);ClickDay(Q::Sign);
        if(!Require(Y.Date.Raid() && Y.Date.Closed && !Y.Date.StoodDown && !Y.InBattle() && J.Data.Gold==241,
                   TEXT("no skipping combat by signing")))return false;
        ClickDay(Q::Muster);ClickDay(Q::Engage);ClickDay(Q::Switch);ClickDay(Q::Fix,1);ClickDay(Q::Sign);
        if(!Require(!J.Inn() && Y.InBattle() && !Y.Date.StoodDown && !J.Data.Open(1),TEXT("battle locks")))return false;
        Y.War.Units[0].HP=0;J.BattleState();ClickDay(Q::Dismiss);
        return Require(J.Data.HP==0 && !Y.Wins && Y.Page==Pg::Defeat && Y.Date.Raid(),TEXT("defeat terminal"));
    }
    bool CheckCampaignRecipes()
    {
        using It=EItem;using Q=Charter::ECall;
        auto Model=MakeUnique<FRun>();auto& J=*Model;
        J.PreviewLessonEnd();J.BeginSeason();J.Decision(true);J.ChangeFloor(true);
        auto& Y=J.Year;
        auto ClickDay=[&](Q What,int Arg=0){J.CampaignAction(Charter::Command(What,Arg));};
        ClickDay(Q::Work,0);
        const FState Snapshot=J.Data;
        if(!Require(Charter::Dishes[2].Match(It::Ale,1,It::Bread,1) &&
            !Charter::Dishes[2].Match(It::Baby,1,It::Bread,1) &&
            Charter::Dishes[4].Match(It::WeakPotion,1,It::Ale,1),TEXT("priority recipe table")))return false;
        for(It Id:{It::Ale,It::Bread,It::Ale})ClickDay(Q::Pick,int(Id));
        ClickDay(Q::Cook);ClickDay(Q::Cook);
        if(!Require(J.Data==Snapshot && Y.Lab.Mistakes.Num()==1,TEXT("failed pair loss or duplicate")))return false;
        ClickDay(Q::Dismiss);
        for(const auto& F:Charter::Dishes)
        {
            J.Data.Qty(F.First)=F.Left;J.Data.Qty(F.Other)=F.Right;
            const int Before=J.Data.Qty(F.Out);
            ClickDay(Q::Work,int(F.Bench));
            for(int N=0;N<F.Right;++N)ClickDay(Q::Pick,int(F.Other));
            for(int N=0;N<F.Left;++N)ClickDay(Q::Pick,int(F.First));
            ClickDay(Q::Cook);
            if(!Require(!J.Have(F.First) && !J.Have(F.Other) && Y.Known(F) &&
                J.Data.Qty(F.Out)==Before+int(!F.Days) && Y.Lab.Jobs[3].Days==F.Days,
                TEXT("recipes, reverse order, quantities and duration")))return false;
            if(F.Days)
            {
                J.Data.Qty(F.First)=F.Left;J.Data.Qty(F.Other)=F.Right;
                ClickDay(Q::Pick,int(F.Other));ClickDay(Q::Pick,int(F.First));ClickDay(Q::Cook);
                if(!Require(J.Have(F.Other) && J.Have(F.First),TEXT("occupied pot spent ingredients")))return false;
                Y.Lab.Advance(J.Data,Y.NewItems);
                if(!Require(J.Data.Qty(F.Out)==Before+1,TEXT("pot production")))return false;
            }
            ClickDay(Q::Dismiss);
        }
        J.Data.Gold=80;
        J.Data.Qty(It::BadBow)=1;J.Data.Qty(It::Heavy)=1;J.Data.Qty(It::BadRobe)=1;
        J.Data.Qty(It::Shield)=J.Data.Qty(It::BadShield)=1;
        ClickDay(Q::Work,3);
        auto Work=[&](It Id,int Act){ClickDay(Q::SelectGear,int(Id));ClickDay(Q::Process,Act);};
        Work(It::BadRobe,1);Work(It::BadBow,1);Work(It::Heavy,0);Work(It::Wand,0);
        if(!Require(!J.Have(It::BadBow) && !J.Have(It::Heavy) && J.Have(It::Wand) && J.Have(It::BadRobe) &&
            J.Data.Gold==75 && Y.Lab.Jobs[0].Days==1 && Y.Lab.Jobs[1].Days==2,TEXT("two tracks and magical repair ban")))return false;
        ClickDay(Q::Dismiss);ClickDay(Q::Work,4);
        Work(It::BadShield,2);Work(It::Shield,2);Work(It::Blade,2);ClickDay(Q::Dismiss);
        if(!Require(Y.Lab.Jobs[2].Days==1 && Y.Lab.Jobs[2].Amount==2 && Y.Lab.Jobs[2].Metal==2 &&
            !J.Have(It::Shield) && !J.Have(It::BadShield) && J.Have(It::Blade),TEXT("furnace same kind grouping")))return false;
        ClickDay(Q::Sign);ClickDay(Q::Switch);ClickDay(Q::Sign);ClickDay(Q::Sign);
        if(!Require(Y.Lab.Jobs[1].Days==1 && J.Have(It::Bow) && J.Data.Qty(It::Ingot)==2 &&
                  !J.Have(It::Iron) && Y.NewItems.Num()==2,TEXT("one dawn per double sign")))return false;
        ClickDay(Q::EndDay);ClickDay(Q::Agree);ClickDay(Q::Sign);ClickDay(Q::Switch);ClickDay(Q::Sign);
        if(!Require(J.Data.Qty(It::Iron)==3 && Y.NewItems.Num()==1,TEXT("two-day disassembly")))return false;
        for(int Jx=int(It::Bow);Jx<Stock;++Jx)
        {
            const auto Id=It(Jx);
            const auto& Parts=Charter::Yields(Id);
            if(!Require(Charter::Price(Id)>0 && Parts.Left>0 && (Parts.Other!=It::None || !Parts.Right) &&
                ((!Parts.Fee && !Parts.RepairDays) || Charter::Broken(Id)),TEXT("equipment table")))return false;
        }
        return true;
    }
