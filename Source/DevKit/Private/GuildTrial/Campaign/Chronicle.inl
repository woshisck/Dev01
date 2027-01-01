    void DailyNews()
    {
        const auto& Y=S.Year;
        const bool Special=Y.Date.Special;
        const auto& Title=Charter::Headline(Y.Date.Today);
        LeafTitle(Special?TEXT("特殊事件"):TEXT("今日播报"),410,198,780,506,FString(),false);
        if(Special)Choice(Call::Hold,0,TEXT("挂起"),1041,231,104,43);
        Text(Title.Title,473,334,654,25,Wine,1,true);
        CopyLines(Title.Body,486,411,628,24,17,Ink,1);
        if(Special)
        {
            Choice(Call::Agree,0,TEXT("接受"),550,587,231,63,true,true,19);
            Choice(Call::Decline,0,TEXT("放弃"),819,587,231,63,false,true,19);
        }
        else Choice(Call::Agree,0,TEXT("好的"),662,587,276,63,true,true,19);
    }
    void EventBoard()
    {
        const auto& Y=S.Year;
        Veil(Shadow,.49);
        Plate(305,73,990,748,true,16);
        Wash(325,92,950,710,0x203832,0x152824,9);
        for(double X:{318.,1281.})for(double V:{86.,807.})Gem(X,V,5.,Sun);
        Text(TEXT("事件板"),360,142,870,25,Pale,1,true);
        Choice(Call::Dismiss,0,TEXT("收起"),1131,117,110);
        Text(FString::Printf(TEXT("第 %d 天    ·    %s"),Y.Date.Day,Charter::Occasion(Y.Date.Today)),360,198,870,16,Accent(),0);
        Line(363,226,874);
        const auto& Event=Charter::Headline(Y.Date.Today);
        Text(Event.Title,361,264,478,20,Ivory,0,true);
        CopyLines(Event.Body,361,310,433,21,14,Light);
        if(Y.Outcome.Len())CopyLines(Y.Outcome,362,437,437,21,14,Sun);
        else if(Charter::IsRaid(Y.Date.Today))
        {
            const FString Status=Y.InBattle()?FString::Printf(TEXT("第 %d 回合  ·  在场 %d 人  ·  已击败 %d 人"),
                Y.War.Rounds,Y.War.Living(true),Y.War.Kills):Y.Date.Resolved?FString(TEXT("已守住城堡")):FString(TEXT("准备就绪后，回城堡点击「迎战」"));
            Text(Status,362,440,439,15,Sun,0,true);
            const auto Waves=Charter::Formation(Y.Date.Today);
            for(int J=0;J<Waves.Num();++J)
            {
                const auto Squad=Charter::FLineup(Waves[J],Y.LineupSeed,J).Text();
                Text(FString::Printf(TEXT("第 %d 波  ·  %d 回合   %s"),J+1,Waves[J].Start,*Squad),363,480+34*J,421,14,Light,0);
            }
        }
        Text(TEXT("近日记事"),362,607,402,16,Accent(),0,true);
        for(int J=0;J<4 && Y.History.IsValidIndex(J);++J)Text(Y.History[J],362,643+34*J,411,14,Ivory,0);
        Rule(808,256,501);
        Text(TEXT("特别留心的事"),847,264,382,19,Lilac,0,true);
        if(!Y.Notes.Num())CopyLines(TEXT("点选客人头上的紫色气泡，听到的线索会记录在这里。"),847,319,373,17,15,Tawny);
        for(int J=0;J<4 && Y.Notes.IsValidIndex(J+Y.Leaf*4);++J)
            CopyLines(Y.Notes[J+Y.Leaf*4],848,312+76.*J,376,19,14,Ivory);
        if(Y.Notes.Num()>4)PageNav(4,Y.Notes.Num(),860,590);
        Text(FString::Printf(TEXT("王座生命  %d / 200     怀疑度  %d"),S.Data.HP,Y.Suspicion),847,654,367,15,Accent(),0);
        const auto& Orders=Y.InBattle()?Y.War.SavedDoses:Y.Doses;
        Text(TEXT("待入场的勇者"),847,690,367,13,Tawny,0,true);
        CopyLines(Orders.Summary(),847,720,373,21,13,Ivory);
    }
    void NightReport()
    {
        const auto& Y=S.Year;
        const auto& Bar=Y.Bar;
        LeafTitle(FString::Printf(TEXT("第 %d 天   ·   日结"),Y.Date.Day),358,99,884,702,
            Charter::Headline(Y.Date.Today).Title,false);
        Text(FString::Printf(TEXT("来客 %d    满意 %d    平淡 %d    不满 %d"),Bar.Guests.Num(),Bar.Count(1),Bar.Count(0),Bar.Count(-1)),414,267,772,17,Ink);
        Text(FString::Printf(TEXT("酒馆营收 %d 金币，已含满意度修正 %+d"),Bar.Earnings,Bar.Tips),414,310,772,16,Umber);
        Text(FString::Printf(TEXT("今日净变动      金币 %+d       灵魂 %+d       怀疑度 %d"),S.Data.Gold-Y.DayGold,S.Data.Souls-Y.DaySouls,Y.Suspicion),
             414,354,772,17,SealInk(),1,true);
        Line(421,399,758);
        Text(TEXT("清晨入库与休整"),420,437,758,18,Ink,1,true);
        if(!Y.NewItems.Num())Text(TEXT("今天没有到期的工单。"),420,532,758,16,Umber);
        for(int J=0;J<5 && Y.NewItems.IsValidIndex(J+Y.Leaf*5);++J)
            Text(Y.NewItems[J+Y.Leaf*5],416,477+33*J,768,15,Umber);
        PageNav(5,Y.NewItems.Num(),665,630);
        Choice(Call::EndDay,0,TEXT("进入下一天"),643,697,314,61,true,true,18);
    }
    void DayMenu()
    {
        LeafTitle(TEXT("暂停"),496,109,608,679);
        Text(TEXT("本次试玩从序章开始，正式日程仅在本局保留。"),531,250,538,15,Umber);
        Choice(Call::Dismiss,0,TEXT("继续游戏"),577,298,446,60,true,true,18);
        Btn(E::Home,TEXT("复位镜头"),577,384,211,56);
        Btn(E::Sound,P.Audio?TEXT("提示音 开"):TEXT("提示音 关"),810,384,213,56);
        Btn(E::Restart,TEXT("重新测试"),577,468,446,56);
        Btn(E::Quit,TEXT("退出试玩"),577,551,446,56);
        Text(TEXT("WASD 移动镜头    Q / E 旋转     滚轮缩放"),544,669,512,15,Umber);
        Text(TEXT("空格暂停    1 / 2 / 3 调速    F1 查看操作"),544,708,512,15,Umber);
    }
    void SeasonGuide()
    {
        if(P.Lesson){P.Hits.Reset();Hit(E::Block,-2000,-2000,6000,6000);}
        LeafTitle(TEXT("正式流程   ·   一天怎么过"),337,85,926,729,TEXT("WASD 或中键移动镜头    Q / E 旋转    滚轮缩放    Home 复位"),false);
        const TCHAR* Titles[]={TEXT("日初"),TEXT("酒馆"),TEXT("地窖"),TEXT("城堡"),TEXT("迎战"),TEXT("日结")};
        const TCHAR* Lines[]={
            TEXT("按 G 看事件板。特殊事件可挂起查看资源，决定后才能操作。"),
            TEXT("点客人，再选一件符合需求的现货出售。紫色气泡里藏着情报。"),
            TEXT("按 B 看后厨，点酒桶或火炉自动入库。按 N 看配方。"),
            TEXT("按 Tab 切换场景，拖道具进空房建造。每个房间可以加盖一次。"),
            TEXT("点「下一回合」或连续推进。拖援军入房，主动激活加盖。"),
            TEXT("分别结束营业和坐镇。只有一侧确认时可撤回。")};
        for(int J=0;J<6;++J)
        {
            Text(Titles[J],385,257+67*J,99,17,SealInk(),1,true);
            Text(Lines[J],501,257+67*J,705,16,Ink,0);
        }
        if(P.Lesson)Btn(E::Lesson,TEXT("明白了"),658,689,284,59,true,true,0);
        else Choice(Call::Dismiss,0,TEXT("明白了"),658,689,284,59,true);
    }
