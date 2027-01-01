    bool CheckCampaignEvents()
    {
        using Q=Charter::ECall;using It=EItem;using Event=Charter::EEvent;
        FRandomStream RandomTest(201);
        int Flags=0;
        for(int J=0;J<Stock;++J)Flags+=int(Charter::Contraband(It(J)));
        if(!Require(Flags==13,TEXT("contraband list")))return false;
        auto Model=MakeUnique<FRun>();auto& J=*Model;
        J.PreviewLessonEnd();J.BeginSeason();auto& Y=J.Year;
        auto ClickDay=[&](Q What,int Arg=0){J.CampaignAction(Charter::Command(What,Arg));};
        auto Search=[&](int Heat)
        {
            Y.Suspicion=Heat;Y.Date.Pending=Y.Date.Special=true;Y.Date.Resolved=false;
            Y.Date.Today=Y.Date.Extra=Event::Search;J.ShowDay(FRun::DayPage::News);ClickDay(Q::Agree);
        };
        auto& Watch=Y.Patrol;
        for(const auto& Tier:Charter::Tiers)
        {
            Search(Tier.MaxValue);
            if(!Require(Watch.Targets.Num()==Tier.Kinds && Watch.Draw.Num()==Tier.Places && Watch.Level.Bribe==Tier.Bribe,
                TEXT("patrol tier thresholds")))return false;
            for(int N=0;N<Watch.Draw.Num();++N)
                if(!Require(Watch.Draw.Find(Watch.Draw[N])==N,TEXT("locations without replacement")))return false;
        }
        ClickDay(Q::Search,2);
        if(!Require(!Y.Date.Resolved && Y.Suspicion==200,TEXT("bribe forbidden")))return false;
        ClickDay(Q::Search,0);
        if(!Require(Y.Date.Resolved && !Y.Suspicion,TEXT("clear suspicion on passing")))return false;
        Search(30);J.Data.Gold=49;ClickDay(Q::Search,2);
        if(!Require(!Y.Date.Resolved && J.Data.Gold==49,TEXT("unaffordable bribe")))return false;
        J.Data.Gold=100;ClickDay(Q::Search,2);
        if(!Require(Y.Date.Resolved && J.Data.Gold==50 && Y.Suspicion==25,TEXT("bribe handling")))return false;
        Search(61);
        const It First=Watch.Targets[0],SecondId=Watch.Targets[1];
        J.Data.Qty(First)=25;J.Data.Qty(SecondId)=3;
        ClickDay(Q::Search,1);ClickDay(Q::Conceal,int(First));ClickDay(Q::Hide,Watch.Draw[0]);
        ClickDay(Q::Conceal,int(SecondId));ClickDay(Q::Hide,Watch.Draw[1]);
        ClickDay(Q::FinishSearch);
        if(!Require(Y.Date.Resolved && Y.Suspicion==71 && !J.Have(First) && J.Data.Qty(SecondId)==3,
                   TEXT("only first hidden type seized, including all stacks")))return false;
        Search(201);
        if(!Require(Y.Date.Escalated && Y.Date.Raid() && Y.Date.Today==Event::Siege,TEXT("patrol escalates")))return false;
        int Paths=0,Bands=0;
        for(int One:{0,1})for(int Two:{2,3,4})for(int Three:{5,6})for(int Four:{7,8,9})
        {
            Charter::FCaravan Trip;
            if(!Require(!Trip.Choose(5,RandomTest) && Trip.Choose(One,RandomTest),TEXT("first column")))return false;
            if(!Trip.Choose(Two,RandomTest) || !Trip.Choose(Three,RandomTest) || !Trip.Choose(Four,RandomTest))continue;
            ++Paths;
            int Heat=50;
            const int Risk=Trip.Alert;
            Bands|=1<<(Risk>=5?2:Risk>=3?1:0);
            const int Items=Trip.Loot.Num(),Cash=Trip.Gold;
            FState BagTest;
            BagTest.Gold=0;
            Trip.Settle(BagTest,Heat,RandomTest);
            const int Expected=50+(Risk>=5?20:Risk>=3?10:0)-(Four==9?5:0);
            if(!Require(Heat==Expected && Trip.Last==10 && Trip.Settle(BagTest,Heat,RandomTest).IsEmpty() &&
                BagTest.Gold==Cash-(Risk>=5 && Items==0?Cash/2:0) && Trip.Loot.Num()==Items-int(Risk>=5 && Items>0),
                TEXT("temporary pack, ledger refund or double settlement")))return false;
        }
        return Require(Paths==12 && Bands==7,TEXT("all caravan routes and thresholds"));
    }
    bool CheckKeep()
    {
        using Q=Charter::ECall;using It=EItem;
        auto Model=MakeUnique<FRun>();auto& J=*Model;
        J.PreviewLessonEnd();J.BeginSeason();J.Decision(true);J.ChangeSide();
        J.Data.Gold=100;J.Data.Souls=80;
        auto& Y=J.Year;
        auto ClickDay=[&](Q What,int Arg=0){J.CampaignAction(Charter::Command(What,Arg));};
        for(It Id:{It::Axe,It::Gargoyle,It::Cage,It::Nest,It::Log,It::Rocks})J.Data.Qty(Id)=1;
        J.DropDay(It::Axe,Gate);J.DropDay(It::Axe,Dais);J.DropDay(It::Axe,1);J.DropDay(It::Rocks,4);
        if(!Require(J.Have(It::Axe) && J.Have(It::Rocks) && !Y.CanDrop(J.Data,It::None,Gate),
                TEXT("protected tiles and no extra before base")))return false;
        ClickDay(Q::Fix,1);ClickDay(Q::Fix,1);
        J.DropDay(It::Axe,1);J.DropDay(It::Gargoyle,1);
        J.DropDay(It::Log,1);ClickDay(Q::Dismiss);
        if(!Require(J.Data.Gold==90 && !J.Have(It::Axe) && J.Have(It::Gargoyle) && J.Have(It::Log),
            TEXT("one base slot or cancel direction")))return false;
        J.DropDay(It::Log,1);ClickDay(Q::Orient,2);J.DropDay(It::Rocks,1);ClickDay(Q::Collect,1);
        if(!Require(Y.Page==FRun::DayPage::Clear && !J.Have(It::Log) && Y.Rooms[1].Direction==2 && J.Have(It::Rocks),
                    TEXT("one extra slot and confirmation")))return false;
        ClickDay(Q::Dismiss);ClickDay(Q::Collect,1);ClickDay(Q::ConfirmClear);
        if(!Require(J.Have(It::Axe) && !J.Have(It::Log) && J.Data.Gold==70 && Y.Rooms[1].Base==It::None,
                TEXT("return base, destroy attachment")))return false;
        J.DropDay(It::Cage,4);Y.Rooms[4].Prisoners=1;ClickDay(Q::Collect,4);
        if(!Require(!J.Have(It::Cage),TEXT("occupied cage")))return false;
        Y.Rooms[4].Prisoners=0;ClickDay(Q::Collect,4);J.DropDay(It::Nest,4);
        J.Data.Souls=9;ClickDay(Q::Collect,4);
        if(!Require(!J.Have(It::Nest) && J.Data.Souls==9 && J.Have(It::Cage),TEXT("insufficient souls")))return false;
        J.Data.Souls=10;ClickDay(Q::Collect,4);
        if(!Require(J.Have(It::Nest) && !J.Data.Souls,TEXT("nest return")))return false;
        J.DropDay(It::Gargoyle,4);ClickDay(Q::Collect,4);
        return Require(J.Have(It::Gargoyle) && J.Data.Gold==70 && J.Data.Route().Num()>0,TEXT("guard return and living route"));
    }
