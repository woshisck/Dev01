    void PatrolPage()
    {
        const auto& Y=S.Year;
        const auto& F=Y.Patrol;
        LeafTitle(TEXT("定期盘查"),218,72,1164,749,
            FString::Printf(TEXT("怀疑度 %d    ·    搜查 %d 类违禁品    ·    抽查 %d 处家具    ·    持有 %d 金币"),
                Y.Suspicion,F.Level.Kinds,F.Draw.Num(),S.Data.Gold),false);
        if(!F.Hiding)
        {
            Text(TEXT("怎么应付稽查队？"),330,258,940,20,Ink,1,true);
            const TCHAR* Labels[]={TEXT("配合检查"),TEXT("隐秘藏匿"),TEXT("贿赂打发")};
            const TCHAR* Copy[]={TEXT("按种类检查仓库。没有查到就清空怀疑度。"),
                TEXT("把违禁品藏起来。每件家具只能藏一种，稽查队会随机搜查。"),
                TEXT("支付金币，怀疑度减少 5 点。不会获得过关奖励。")};
            for(int J=0;J<3;++J)
            {
                const double X=277+J*356;
                Box(X,319,332,304,Umber,.09,9);
                Badge(J==0?InnB::Reveal:J==1?InnB::ChestArt:InnB::Coin,X+126,343,79,79);
                CopyLines(Copy[J],X+21,459,290,14,14,Umber,1);
                const FString Name=J!=2?FString(Labels[J]):F.Level.Bribe<0?FString(TEXT("无法行贿")):
                    FString::Printf(TEXT("行贿  %d 金币"),F.Level.Bribe);
                Choice(Call::Search,J,Name,X+30,546,271,52,J==0,J!=2 || (F.Level.Bribe>=0 && S.Data.Gold>=F.Level.Bribe));
            }
            Text(TEXT("一旦被查获，将没收首种被发现的全部库存，并增加 10 点怀疑度。"),302,716,994,16,Wine);
            return;
        }
        Text(TEXT("先选一种违禁品，再选一件家具。空手点击可取回。"),264,233,1072,16,Wine);
        int N=0;
        for(int J=0;J<Stock;++J)
        {
            const auto Id=It(J);
            if(!S.Have(Id) || !Charter::Contraband(Id))continue;
            const double X=274+253*(N%2),V=272+61*(N/2);
            const int Cached=F.Where(Id);
            Choice(Call::Conceal,J,FString::Printf(TEXT("%s ×%d  %s"),Charter::Name(Id),S.Data.Qty(Id),
                Cached>=0?TEXT("已藏"):TEXT("")),X,V,242,53,F.Carry==Id);
            ++N;
        }
        if(!N)Text(TEXT("仓库中没有违禁品。"),274,451,477,16,Umber);
        Rule(804,276,395);
        for(int J=0;J<int(UE_ARRAY_COUNT(F.Cache));++J)
        {
            const auto Id=F.Cache[J];
            const bool Built=J>=3 || S.Data.Placed[J];
            Choice(Call::Hide,J,FString::Printf(TEXT("%s     /     %s"),Charter::Hides[J],Built?Charter::Name(Id):TEXT("未摆放")),
                   836,272+J*67,484,58,Id!=It::None,Built);
        }
        Choice(Call::Search,1,TEXT("换个办法"),467,722,249,54);
        Choice(Call::FinishSearch,0,TEXT("藏匿结束"),845,722,337,54,true);
    }
    void CartPage()
    {
        const auto& RouteGame=S.Year.Roadside;
        LeafTitle(TEXT("遇袭的商队残骸"),86,63,1428,771,TEXT("沿相连的路线搜寻，抵达出口后自动结算。"),false);
        Text(FString(TEXT("临时背包    "))+RouteGame.Pack(),149,225,954,16,SealInk(),0,true);
        Text(FString::Printf(TEXT("警戒值    %d"),RouteGame.Alert),1132,225,309,18,RouteGame.Alert>=5?Wine:Ink,2,true);
        auto At=[](int J){return V2(250.+Charter::Sites[J].Column*274.,321.+Charter::Sites[J].Row*116.);};
        for(int J=0;J<10;++J)for(int To=J+1;To<11;++To)if(Charter::Sites[J].Exits&(1<<To))
        {
            const bool Walked=(RouteGame.Path&(1<<J)) && (RouteGame.Path&(1<<To));
            Path({At(J),At(To)},Walked?Moss:Bronze,Walked?5.:2.,Walked?1.:.54);
        }
        int Look=RouteGame.Last;
        for(int J=0;J<11;++J)
        {
            const auto Q=At(J);
            const auto& Site=Charter::Sites[J];
            const bool Seen=(RouteGame.Path&(1<<J))!=0,Ready=RouteGame.Allows(J);
            const bool Hot=Hit(Ready?E::Guild:E::Block,Q.X-107,Q.Y-42,214,84,Signal(Call::Salvage,J));
            if(Hot)Look=J;
            if(Seen || Ready)Plate(Q.X-107,Q.Y-42,214,84,Hot || Seen);
            else Box(Q.X-107,Q.Y-42,214,84,0xd2b48a,1.,7);
            const bool On=Seen || Ready;
            Text(Site.Title,Q.X-96,Q.Y-15,192,15,On?Ivory:Ink,1,true);
            Text(J==10?TEXT("自动结算"):FString::Printf(TEXT("警戒 %+d"),Site.Alert),Q.X-96,Q.Y+17,192,14,On?Sun:Umber);
        }
        Line(149,629,1295);
        Text(RouteGame.Last==10?S.Year.Outcome:Look>=0?FString(Charter::Sites[Look].Hint):FString(TEXT("悬停查看收益，点击选择一条路径。")),
            155,674,1290,18,Ink,1,true);
        if(RouteGame.Last==10)Choice(Call::Resolve,0,TEXT("带回酒馆"),656,729,292,57,true);
        else Text(TEXT("0–2  全额带回        3–4  怀疑度 +10        5 以上  丢弃最高价值物品，怀疑度 +20"),
            158,751,1284,16,Wine);
    }
    void PostPage()
    {
        const bool Clear=S.Year.Page==Leaf::Clear;
        LeafTitle(Clear?TEXT("收回强化房间？"):TEXT("悬木朝向"),470,226,660,448);
        if(Clear)
        {
            const auto& Post=S.Year.Rooms[S.Year.Area];
            Text(FString::Printf(TEXT("收回%s，消耗 %d %s。"),Charter::Name(Post.Base),Post.Fee(),Post.Souls()?TEXT("灵魂"):TEXT("金币")),520,388,560,17,Ink);
            Text(TEXT("加盖将被销毁，组件与原料都不返还。"),520,453,560,17,Wine,1,true);
            Choice(Call::Dismiss,0,TEXT("保留"),535,550,235,59);
            Choice(Call::ConfirmClear,0,TEXT("确定收回"),831,550,235,59,true);
        }
        else
        {
            Text(TEXT("击退方向固定。邻室是废墟或通道封闭时改为眩晕。"),508,369,584,16,Ink);
            for(int J=0;J<4;++J)
            {
                const int From=S.Year.Area,To=Court::Compass(From,J);
                const bool Open=S.Data.Open(To) && !S.Data.Shuttered(From,To);
                const auto Desc=Open?(Court::Active()?FString(Court::Site(To).Name):FString::Printf(TEXT("第 %02d 室"),To+1)):FString(TEXT("撞墙眩晕"));
                Choice(Call::Orient,J,FString::Printf(TEXT("%s  ·  %s"),Charter::Compass[J],*Desc),530+280*(J%2),435+86*(J/2),258,65);
            }
        }
    }
    void MusterPage()
    {
        const auto Plan=Charter::Formation(S.Year.Date.Today);
        LeafTitle(TEXT("确认迎战"),389,163,822,582,Charter::Headline(S.Year.Date.Today).Title);
        for(int J=0;J<Plan.Num();++J)
        {
            const auto& Row=Plan[J];
            const auto Squad=Charter::FLineup(Row,S.Year.LineupSeed,J).Text();
            Text(FString::Printf(TEXT("第 %d 波   ·   第 %d 回合   ·   %d 人"),J+1,Row.Start,Row.Size),455,337+J*59,307,16,Ink,0,true);
            Text(Squad,779,337+J*59,361,16,Umber,0);
        }
        Text(TEXT("前一波全灭会提前入场。战斗中无法回酒馆或更换房间。"),440,548,720,16,Wine);
        Choice(Call::Dismiss,0,TEXT("继续整备"),504,618,257,60);
        Choice(Call::Engage,0,TEXT("确认开战"),840,618,257,60,true);
    }
    void WarLog()
    {
        const auto& List=S.Year.War.Diary;
        LeafTitle(TEXT("守城记录"),370,91,860,717,TEXT("回合    ·    房间     /     最新在前"));
        for(int J=0;J<11 && List.IsValidIndex(List.Num()-1-J-S.Year.Leaf*11);++J)
            Text(List[List.Num()-1-J-S.Year.Leaf*11],443,255+J*39,715,16,Ink,0);
        PageNav(11,List.Num(),672,715);
    }
    void UnitPage()
    {
        const auto& Y=S.Year;
        const auto& W=Y.War;
        const bool Claw=Y.Aim==1,Holy=Y.Drop==It::Holy;
        const int Room=Y.Area;
        LeafTitle(FString::Printf(TEXT("%s   ·   %s"),Court::Active()?Court::Site(Room).Name:*FString::Printf(TEXT("第 %02d 室"),Room+1),Claw?TEXT("诅咒之爪"):Holy?TEXT("受祝圣水"):TEXT("战况")),
            244,73,1112,754,FString::Printf(TEXT("勇者 %d   /   总阻挡 %d    ·    临时援军 %d / 2 组"),
            W.Living(true,Room),W.Defence(Room),W.GroupsAt(Room)));
        int N=0;
        for(int J=0;J<W.Units.Num();++J)
        {
            const auto& U=W.Units[J];
            if(!U.Alive() || U.CellId!=Room || (Claw && !U.Human()))continue;
            const int Row=N++-Y.Leaf*Charter::PerPage;
            if(Row<0 || Row>=Charter::PerPage)continue;
            const double V=215+Row*82;
            Box(298,V,1001,75,Umber,.09,7);
            Text(U.Info().Title,318,V+22,153,16,U.Human()?Wine:Moss,0,true);
            Text(FString::Printf(TEXT("生命 %d / %d"),U.HP,U.Info().MaxHP),318,V+51,153,13,Umber,0);
            Text(FString::Printf(TEXT("攻击 %d   护甲 %d   %s   %s"),U.Has(Charter::Weak)?U.Info().Power/2:U.Info().Power,U.Human() && W.Zones[Room].Acid?0:U.Info().Armor,
                 Charter::Speeds[U.Info().Tempo],U.Human()?U.Held?TEXT("交战"):TEXT("行进中"):TEXT("守城")),487,V+22,525,15,Ink,0);
            const auto State=U.Human()?FString::Printf(TEXT("驻留 %d / %d   %s"),U.Stride/4,U.Info().Stay,*U.Ailments()):
                 FString::Printf(TEXT("阻挡 %d   %s"),U.Info().Block,*U.Ailments());
            Text(State,487,V+50,567,14,Umber,0);
            if(Claw || Holy)Choice(Call::Unit,J,Claw?TEXT("施咒"):U.Human()?TEXT("治疗并驱散"):TEXT("神圣伤害 20"),1093,V+13,185,49,true);
        }
        if(!N)Text(TEXT("当前没有交战单位。"),326,425,948,17,Umber);
        PageNav(Charter::PerPage,N,666,727);
    }
    void BattleReport()
    {
        const auto& W=S.Year.War;
        const bool Won=S.Year.Page==Leaf::Win;
        LeafTitle(Won?TEXT("守城成功"):TEXT("王座陷落"),390,131,820,636,Charter::Headline(W.Event).Title,false);
        Text(FString::Printf(TEXT("经过 %d 回合   ·   共 %d 波    击败 %d 名勇者"),W.Rounds,W.Waves,W.Kills),443,309,714,18,Ink,1,true);
        if(!Won)
        {
            Text(TEXT("魔王已倒下。此次经营结束。"),443,430,714,18,Wine);
            Btn(E::Restart,TEXT("重新测试"),661,619,278,59,true);return;
        }
        Text(FString::Printf(TEXT("收获 %d 金币   ·   %d 灵魂    /    魔王生命 %d"),W.Coins,W.Souls,S.Data.HP),433,366,734,16,SealInk(),1,true);
        FString StockLine;
        for(auto Id:W.Loot)StockLine+=FString(Charter::Name(Id))+TEXT("   ");
        CopyLines(StockLine.Len()?StockLine:FString(TEXT("本场没有掉落装备。")),449,439,702,30,15,Umber,1);
        const auto Unlock=S.Year.Wins==1 && S.Year.Milestones==1?TEXT("解锁诅咒之爪与快速重置"):
            S.Year.Wins==1?TEXT("解锁新技能   ·   诅咒之爪"):S.Year.Milestones==1 && W.Event==Charter::EEvent::Siege?
            TEXT("解锁新技能   ·   快速重置"):TEXT("守卫已经归位，援军已回到背包。");
        Text(Unlock,458,575,684,17,SealInk(),1,true);
        Choice(Call::Proceed,0,TEXT("继续坐镇"),651,650,298,58,true);
    }
