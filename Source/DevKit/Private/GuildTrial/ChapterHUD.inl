    // Shared HUD for the six chapters. Keep the room centre clear and anchor
    // every world tooltip to the same projected point as its mouse target.
    using PageKind=Kitchen::EPage;
    FString ChapterTip()const
    {
        if(!S.Speed && S.CanTime() && S.Inn())return TEXT("时间已暂停。按空格继续移动和营业。");
        if(S.Beat==Step::Pause)return TEXT("点击右上角「暂停」，再把鼠标移到勇者身上。");
        if(S.Beat==Step::Spark)return TEXT("道路已连通。点击「路线预览」可查看门与门之间的通路。");
        if(S.Data.Summoned)return TEXT("点击大大魔王，查看可以用灵魂换取的守卫。");
        if(S.Beat==Step::Sandbox)return TEXT("拖动守卫和陷阱布防。测试时每 5 秒来一队，共 5 队。");
        if(S.Beat==Step::March && S.Testing)
        {
            if(S.CanCast())return TEXT("勇者攻进王座厅了！按 R 致盲厅内所有敌人。");
            return S.Speed?TEXT("每名勇者独立选路。法师目睹同伴阵亡时会逃跑。"):TEXT("已暂停。按空格继续测试。");
        }
        if(S.Beat==Step::March && !S.Second && S.Road.IsValidIndex(S.RoomIndex) && S.Road[S.RoomIndex]==OldTrap)
            return TEXT("喷火陷阱对每位首次入房的勇者造成 10 点伤害。");
        if(S.Beat==Step::Free)
        {
            if(S.Building)return TEXT("点击圆桌或吧台收回，拖到亮起的固定位置放回。");
            if(S.Backstage)
            {
                if(!S.HasLetter())return TEXT("面包桌上有一封信，点开看看。");
                return TEXT("左键或右键点工位制作，成品自动入包。点坩埚炼药。");
            }
            return S.HasLetter()?TEXT("拖动饮食招待桌边客人，按 B 看后厨。"):TEXT("按 B 把镜头移到后厨。那里有坩埚和一封信。");
        }
        if(!S.StationOpen())return {};
        if(S.NeededStation()>=0 && !S.Backstage && !S.HasPantry)
            return S.InProgress()?TEXT("后厨正在制作。做好后自动放入酒馆背包。"):TEXT("用 WASD 把镜头移到后厨，或按 B 直接查看。");
        if(S.Backstage && S.Beat==Step::Ale && !S.Batches[0].Pending)
            return TEXT("左键或右键点酒桶酿麦酒。每点一次做一杯，成品自动入包。");
        if(S.Backstage && !S.Batches[1].Made && !S.Batches[1].Pending)
            return TEXT("点烤炉或面包桌烤面包。酿酒和烘焙可以同时进行。");
        if(S.Backstage && Kitchen::TwoMugs && !S.Knows(It::Stretch) && !S.Knows(It::WeakAle) &&
            S.Data.Qty(It::Ale)+S.Batches[0].Pending<2)
            return TEXT("再点酒桶酿一杯。一杯做拉丝面包，另一杯留给战士。");
        if(!S.Knows(It::Stretch))
        {
            const auto& Order=Kitchen::BreadOrder;
            if(!S.Have(Order.Left) || !S.Have(Order.Right))
                return S.InProgress()?TEXT("后厨正在制作。做好后会自动入包。"):
                    FString::Printf(TEXT("%s点击工位补齐%s和%s。"),S.Backstage?TEXT(""):TEXT("按 B 查看后厨，"),Good(Order.Left).Name,Good(Order.Right).Name);
            if(Kitchen::TwoMugs && !S.Happy(A) && !S.Have(It::WeakAle) && S.Data.Qty(It::Ale)==1)
                return Order.DragHint()+(S.Batches[0].Pending?TEXT("第二杯正在酿制。"):TEXT("再点酒桶酿一杯给战士。"));
            return Order.DragHint()+(S.Backstage?TEXT("另一杯留给战士。"):
                TEXT("普通餐点能赚钱，但满足不了他们。"));
        }
        if(!S.Happy(A) && !S.Have(It::WeakAle))
        {
            if(!S.Have(It::Ale))return S.Batches[0].Pending?TEXT("麦酒正在酿制，做好会自动入包。"):
                S.Backstage?TEXT("点酒桶再酿一杯麦酒，留给战士。"):TEXT("需要再酿一杯麦酒。按 B 查看后厨，点酒桶制作。");
            if(S.Have(It::SealedPotion))return S.Bag==EBag::Chest?TEXT("按住虚弱药水，拖到亮起的「酒馆」标签。"):TEXT("打开「仓库」，试着把药水和饮食混合。");
            return FString(TEXT("在酒馆栏中，"))+Kitchen::DrinkOrder.DragHint();
        }
        if(S.Backstage)return TEXT("把饮食拖到左侧客人头像上，也可按 B 回前厅交付。");
        if(S.Happy(A))return TEXT("把紫色边框的拉丝面包拖给法师。");
        if(S.Happy(C))return TEXT("把绿色边框的虚弱麦酒拖给战士。");
        return TEXT("战士要虚弱麦酒，法师要拉丝面包。拖到客人身上即可。");
    }
    void JourneyTotals()
    {
        const bool Town=S.Inn(),Test=S.Testing;
        const bool Free=S.Finished();
        const bool Rate=S.Timed() || S.CanTime();
        const TCHAR* Place=Town?(S.Backstage?TEXT("夜鸦后厨"):TEXT("夜鸦酒馆")):TEXT("魔王城");
        const TCHAR* Stage=Test?TEXT("沙盒模式"):Free?TEXT("测试流程结束"):
            Town?TEXT("阶段三   ·   初次营业"):(S.Second || S.Beat==Step::Audience)?TEXT("阶段四   ·   再度讨伐"):
            S.Beat<Step::Arrive?TEXT("阶段一   ·   首次布防"):TEXT("阶段二   ·   初次遇袭");
        Notelet(20,19,316,78);Hit(E::Block,20,19,316,78);
        Badge(Town?InnB::TavernArt:InnB::Fortress,33,28,58,58);
        Text(Place,101,44,210,19,SealInk(),0,true);
        Text(Stage,102,71,214,14,Umber,0);
        const double X=1260.;
        Plate(X,20,320,Rate?107:59);Hit(E::Block,X,20,320,Rate?107:59);
        Badge(InnB::Coin,X+11,29,39,39);
        Text(Test?TEXT("无限"):FString::FromInt(S.Data.Gold),X+56,47,55,17,Sun,0,true);
        if(S.HasChest)
        {
            Rule(X+103,37,22);Badge(InnB::Soul,X+113,30,36,36);
            Text(FString::Printf(TEXT("灵魂 %d"),S.Data.Souls),X+152,47,70,14,Lilac,0,true);
            Rule(X+222,37,22);
            Text(FString::Printf(TEXT("威胁 %d"),S.Data.Threat),X+230,47,79,14,S.Data.Threat?Red:Tawny,1,true);
        }
        else Text(TEXT("金币"),X+95,47,101,15,Tawny,0);
        if(Rate)
        {
            const E Keys[]={E::Pause,E::Normal,E::Fast,E::Triple};
            const TCHAR* Names[]={TEXT("暂停"),TEXT("播放"),TEXT("2 倍"),TEXT("3 倍")};
            for(int I=0;I<4;++I)
            {
                const bool Teach=(S.Beat==Step::Pause && !I) || (S.Beat==Step::Play && I==1);
                const bool Allow=Teach || S.CanTime();
                const double L=X+10.+I*76.;
                const bool Hot=Hit(Allow?Keys[I]:E::Block,L,77,72,39);
                if(Teach)Halo(L,77,72,39,Sun);
                const bool Active=Teach || (S.Speed==I && S.Beat!=Step::Pause && S.Beat!=Step::Play);
                Wash(L,77,72,39,Active?Pale:Hot && Allow?Enamel():Ink,Active?Sun:Midnight(),6.);
                Text(Names[I],L+1,96,70,15,Active?Ink:Allow?Ivory:Fog,1,true);
            }
        }
        if(!Town && !S.Combat() && !S.Held() && S.Road.Num()>1 && !S.Modal() && S.Beat!=Step::TestEnd)
            Btn(E::Paths,S.ShowPath?TEXT("收起路线"):TEXT("路线预览"),26,109,134,39,false,true,-1,14);
        if(S.Beat==Step::Warning)
        {
            const double Alpha=.5+.5*FMath::Cos(S.Age*PI/3.);
            Box(600,188,400,58,Shadow,.74*Alpha,8.);
            Text(TEXT("小股勇者即将抵达！"),606,216,388,23,Sun,1,true,Alpha,true);
        }
        if(Test && S.Combat())
        {
            Plate(22,108,304,58);
            Text(FString::Printf(TEXT("第 %d / 5 队     场内 %d     击败 %d"),S.Teams,S.WaveAlive(),S.Result.Kills),26,132,296,15,Ivory,1,true);
            Gauge(37,151,274,FMath::Min(1.,S.WaveTime/20.),Jade);
        }
    }
    void JourneyControls()
    {
        if(S.ShowHP && S.Beat!=Step::TestEnd)
        {
            Plate(1260,761,320,56);Hit(E::Block,1260,761,320,56);
            const bool Gel=S.Data.Disguised && !S.Inn();
            Portrait(Gel?FGame::GelPortrait:S.Inn()?FGame::RavenStage::Hostess:FGame::RavenStage::Regent,1269,766,45,45);
            Text(Gel?TEXT("小史莱姆"):S.Inn()?TEXT("看板娘"):TEXT("魔王"),1326,779,99,15,Pale,0,true);
            Text(FString::Printf(TEXT("%d / 50"),S.Data.HP),1461,779,101,14,Light,2,true);
            Gauge(1326,798,237,S.Data.HP/50.,S.Data.HP<20?Red:Pink);
        }
        Btn(E::Home,TEXT("镜头复位"),1262,832,113,44,false,true,-1,14);
        Btn(E::Lesson,TEXT("教程"),1383,832,93,44,false,true,99,14);
        Btn(E::Menu,TEXT("菜单"),1484,832,94,44,false,true,-1,14);
        if(S.Data.Recipes && S.Inn() && !S.Building && !S.OnStairs() && !S.Modal())
        {
            const bool Glow=S.Marked;
            if(Glow)Halo(25,108,175,45,Sun);
            Btn(E::Recipes,TEXT("配方笔记  N"),25,108,175,45,Glow,true,-1,15);
        }
        if(S.Beat==Step::Free)
        {
            if(!S.Backstage && !S.OnStairs())
                Btn(E::Build,S.Building?TEXT("退出建造模式"):TEXT("建造模式"),711,818,167,56,false,true,-1,15);
            Btn(E::Restart,TEXT("重新测试"),890,818,151,56,false,!S.OnStairs(),-1,15);
            Btn(E::ComingSoon,TEXT("开始正式流程"),1052,818,182,56,false,!S.OnStairs(),-1,15);
        }
    }
    void OrderBubbles()
    {
        if(S.Beat==Step::Memory){Speech(A,TEXT(""),431,true);return;}
        if(S.Beat==Step::PotionLine){Speech(A,TEXT("我已经准备好了火抗药水……万无一失。"),421);return;}
        if(S.Beat==Step::MageLine){Speech(C,TEXT("这次我也来帮你。"),218);return;}
        if(S.Beat<Step::Ale || S.Beat>Step::Thank)return;
        const V2 L=P.Screen(S.Heroes[A].At,228.),R=P.Screen(S.Heroes[C].At,261.);
        const double Sign=R.X>=L.X?1.:-1.;
        for(int I:{A,C})
        {
            const V2 Person=I==A?L:R;
            const double Direction=I==A?-Sign:Sign;
            const double Sideways=Direction*FMath::Clamp(97.-.5*FMath::Abs(L.X-R.X),26.,88.);
            const double X=FMath::Clamp(Person.X+Sideways-79.,8.,1434.),Y=FMath::Clamp(Person.Y-69.,143.,622.);
            if(!S.Happy(I))
            {
                const bool Match=I==A?Kitchen::Drink(P.Drag):Kitchen::Food(P.Drag);
                if(Match)Halo(X,Y,158,48,Jade);
                Frame(X,Y,158,48,Sand,Match?Jade:Bronze,10);
                Pic(int(I==A?It::Ale:It::Bread),X+6,Y+5,38,38);
                Text(I==A?TEXT("来点喝的"):TEXT("我好饿"),X+44,Y+23,108,15,Ink,1,true);
                Path({{X+72,Y+47},{Person.X,Person.Y-4},{X+86,Y+47}},Sand,3.);
                Hit(E::Go,X,Y,158,51,I);
            }
            if(S.AnswerLeft[I]>0.)
            {
                const double W=FMath::Clamp(34.+S.Answer[I].Len()*20.,96.,363.);
                const double LX=FMath::Clamp(X+79+Direction*.5*(W-158)-.5*W,12.,1588.-W);
                const double LY=Y-(S.Happy(I)?0.:56.);
                Frame(LX,LY,W,45,Dark,Jade,10);
                Text(S.Answer[I],LX+6,LY+22,W-12,14,Ivory,1,true);
            }
        }
    }
    void BatchLabel(int I)
    {
        const auto& Job=S.Batches[I];
        const auto Item=Product(I);
        const bool Brewing=Job.Pending>0;
        const bool Target=!Brewing && I!=2 && S.NeededStation()==I;
        const bool Ready=!Brewing && S.Time-Job.FinishedAt<1.5;
        const V2 At=P.WorkSurface(I);
        const V2 Anchor=P.Screen(At,I==0?199.:143.);
        if(Anchor.X<0 || Anchor.X>1600 || Anchor.Y<30 || Anchor.Y>864)return;
        constexpr double W=214.,H=60.;
        const double X=FMath::Clamp(Anchor.X-W*.5,12.,1588.-W);
        const double Y=FMath::Clamp(Anchor.Y-67.+(I==1 && S.Finished() && !S.HasLetter()?88.:0.),133.,607.);
        const bool Hot=Hit(E::Take,X,Y,W,H,I) || P.Station(P.Mouse)==I;
        const uint32 Tone=Brewing || Ready?Jade:Sun;
        if(Target || Hot || Brewing)
        {
            Outline(At,I==2?V2(135.,85.):V2(181.,84.),Tone,11.,2.8);
            if(Target || Hot)Halo(X,Y,W,H,Tone);
        }
        Frame(X,Y,W,H,Dark,Tone,9);
        ItemPicture(Item,X+9,Y+8,42.);
        const TCHAR* Title=I==0?TEXT("酿麦酒"):I==1?TEXT("烤面包"):TEXT("培育小史莱姆");
        Text(Title,X+59,Y+18,149,16,Light,0,true);
        const auto Sub=Brewing?FString::Printf(TEXT("%.1f 秒    待做 %d"),Job.Left,Job.Pending):
            Ready?FString::Printf(TEXT("已入包    库存 %d"),S.Data.Qty(Item)):
            FString::Printf(TEXT("%.1f 秒    每次 1 份"),FRun::Duration(I));
        Text(Sub,X+59,Y+41,149,13,Tone,0);
        if(Brewing)Box(X+5,Y+H-5,(W-10)*S.BatchProgress(I),4.,Jade,1.,2.);
    }
    void ServeFromKitchen(int I)
    {
        const bool Free=S.Finished(),Done=!Free && S.Happy(I);
        const bool Match=!Done && (Free?(Kitchen::Food(P.Drag)||Kitchen::Drink(P.Drag)):I==A?Kitchen::Drink(P.Drag):Kitchen::Food(P.Drag));
        const double X=24.,Y=181.+(I==A?0.:83.);
        const bool Hot=Hit(E::Go,X,Y,198,73,I);
        if(Match)Halo(X,Y,198,73,Jade);
        Frame(X,Y,198,73,Dark,Match || Done?Jade:Hot?Sun:Bronze,9);
        if(!Portrait(P.Set.Figures[I].Look,X+8,Y+9,54,54))Pic(I==A?Fighter:Wizard,X+8,Y+9,54,54);
        Text(Free?(I==A?TEXT("左桌客人"):TEXT("右桌客人")):I==A?TEXT("盔甲战士"):TEXT("法师"),X+70,Y+22,124,15,Light,0,true);
        Text(Done?TEXT("已满足"):Match?TEXT("松开交付"):Free?TEXT("接受饮食"):I==A?TEXT("来点喝的"):TEXT("我好饿"),
             X+70,Y+49,123,14,Match || Done?Jade:Sun,0);
    }
    void JourneyKitchen()
    {
        if(S.MayPass())
        {
            const bool Ready=!S.Backstage && !S.Endless && S.NeededStation()>=0 && !S.HasPantry;
            Btn(E::Passage,S.Backstage?TEXT("看前厅  B"):TEXT("看后厨  B"),S.Data.Recipes?211:25,108,142,45,Ready,true,-1,15);
        }
        if(S.Backstage)
        {
            if(S.StationOpen())
            {
                for(int I=0;I<3;++I)BatchLabel(I);
                for(int I:{A,C})ServeFromKitchen(I);
            }
            if(S.Beat==Step::Free)
            {
                if(!S.HasLetter())
                {
                    const V2 L=P.Screen(FRun::LetterSpot(),120.);
                    Btn(E::ReadLetter,TEXT("拆开来信"),L.X-63,L.Y-37,126,41,true,true,-1,15);
                }
                const V2 Q=P.Screen(FRun::PotSpot(),165.);
                Btn(E::OpenPot,TEXT("坩埚炼药"),Q.X-72,FMath::Clamp(Q.Y-51.,154.,640.),144,43,S.HasLetter(),true,-1,15);
            }
            return;
        }
        OrderBubbles();
        if(S.Beat==Step::Free)
        {
            const V2 Q=P.Screen(Tavern().Trader,204.);
            Btn(E::Trade,TEXT("杂物商人"),Q.X-74,Q.Y-55,148,44,false,true,-1,15);
            if(P.Drag!=It::None && (Kitchen::Drink(P.Drag) || Kitchen::Food(P.Drag)))
                for(int I:{A,C})
                {
                    const auto End=P.Screen(S.Heroes[I].At,162.);
                    Halo(End.X-49,End.Y-69,98,132,Jade);Hit(E::Go,End.X-49,End.Y-69,98,132,I);
                }
        }
    }
    void ChapterCastle()
    {
        if(S.CrystalHere() && !S.Combat() && !S.Modal() && !S.Held() && S.Beat!=Step::TestEnd)
        {
            const auto Orb=P.Screen(FRun::OrbSpot(),129.);
            const bool Charged=S.Endless && !S.Data.CrystalRaids;
            if(!S.Data.Summoned)
                Btn(E::Crystal,Charged?TEXT("召唤大大魔王"):FString::Printf(TEXT("水晶球   %d / 2"),2-S.Data.CrystalRaids),
                    FMath::Clamp(Orb.X-72.,10.,1434.),FMath::Clamp(Orb.Y-56.,151.,638.),153,39,Charged,!S.Building,-1,14);
            if(S.PatronHere())
            {
                const auto Q=P.Screen(FRun::VisitorSpot(),218.);
                if(S.Data.Summoned)Btn(E::Patron,TEXT("大大魔王"),Q.X-72,Q.Y-59,144,45,true,true,-1,15);
                else Callout(Q-V2(0,44),TEXT("哼！"),89,Lilac,19);
            }
        }
        TArray<V2,TInlineAllocator<15>> Positions;
        for(const auto& Unit:S.Invaders)if(Unit.H.Alive())
        {
            const V2 Anchor=P.Screen(Unit.H.At,Unit.Kind==C?262.:224.);
            V2 Q=Anchor;
            for(int N=0;N<Positions.Num();++N)
            {
                if(!Positions.ContainsByPredicate([&](V2 Other)
                    {return FMath::Abs(Q.X-Other.X)<51. && FMath::Abs(Q.Y-Other.Y)<26.;}))break;
                Q.X+=(N%2?1.:-1.)*(N+1)*53.;
            }
            Positions.Add(Q);
            if(!Q.Equals(Anchor))Path({Q,Anchor+V2(0.,9.)},Light,1.,.58);
            Health(Q,Unit.H.HP/double(Life(Unit.Kind)),Unit.H.Flee?Blue:Unit.H.Blind>0.?Lilac:Red,48);
            Text(FString::Printf(TEXT("%c%d"),TCHAR('A'+Unit.Kind),Unit.Team+1),Q.X-25,Q.Y-14,50,12,Light,1,true,1.,true);
        }
    }
