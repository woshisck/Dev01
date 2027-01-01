    void DeskSeal(bool Book,double V)
    {
        const auto& Date=S.Year.Date;
        const bool Hot=AreaKey(Book?Call::Book:Call::Board,0,24,V,65,63);
        Plate(24,V,65,63,Hot || (!Book && Date.Pending));
        if(Book)Badge(InnB::RecipeNote,33,V+8,46,46);
        else
        {
            Box(36,V+13,41,33,0xc78a54,1.,4);Box(39,V+16,35,26,0x173535,1.,2);
            for(int J=0;J<3;++J)Box(44,V+21+J*7,J==2?13:22,1.6,0xf0f4ca,.84);
            Box(34,V+45,45,4,0xf0c072,1.,1);
            if(Date.Raid())RaidStamp(84,V+6);
            if(Date.Pending){Box(73,V-6,23,23,Wine,1.,12);Text(TEXT("!"),74,V+4,21,14,Ivory,1,true);}
        }
        if(Hot)Text(Book?TEXT("配方簿  N"):TEXT("事件板  G"),96,V+31,108,15,Pale,1,true,1.,true);
    }
    void RaidStamp(double X,double Y)
    {
        Box(X-15,Y-15,30,30,Wine,1.,15);
        Path({{X-7,Y-7},{X+7,Y-7},{X+6,Y+3},{X,Y+9},{X-6,Y+3},{X-7,Y-7}},Sun,1.8);
        Path({{X-10,Y+10},{X+10,Y-10}},Ivory,2.5);
        Path({{X-10,Y+3},{X-3,Y+10}},Pale,2.);
    }
    void DayHeader()
    {
        const auto& Y=S.Year;
        const auto& Date=Y.Date;
        Plate(24,20,305,84);Hit(E::Block,24,20,305,84);
        Badge(S.Inn()?InnB::TavernArt:InnB::Fortress,35,32,62,62);
        Text(FString::Printf(TEXT("第 %d 天   ·   %s"),Date.Day,S.Inn()?S.Backstage?TEXT("后厨"):TEXT("夜鸦酒馆"):TEXT("魔王城")),
             104,46,205,17,Sun,0,true);
        Text(Date.Held?TEXT("事件挂起   ·   仅可查看"):Charter::Headline(Date.Today).Title,105,78,206,14,Date.Raid()?Red:Accent(),0);
        DeskSeal(false,116);
        if(S.Inn())DeskSeal(true,188);
        else Btn(E::Paths,S.ShowPath?TEXT("收起路线"):TEXT("路线预览"),24,190,108,38,false,true,-1,13);
        Plate(1225,20,351,100);Hit(E::Block,1225,20,351,100);
        Badge(InnB::Coin,1235,28,37,37);Text(FString::FromInt(S.Data.Gold),1277,45,61,16,Sun,0,true);
        Rule(1332,33,24);Badge(InnB::Soul,1340,28,36,36);
        Text(FString::FromInt(S.Data.Souls),1380,45,52,16,Lilac,0,true);
        Rule(1433,33,24);
        Text(FString::Printf(TEXT("怀疑度   %d"),Y.Suspicion),1444,45,115,14,Y.Suspicion?Red:Ivory);
        const E Keys[]={E::Pause,E::Normal,E::Fast,E::Triple};
        const TCHAR* Rates[]={TEXT("暂停"),TEXT("1 倍"),TEXT("2 倍"),TEXT("3 倍")};
        for(int J=0;J<4;++J)
        {
            const double X=1237+83*J;
            const bool Hot=Hit(Keys[J],X,71,79,38);
            const bool Current=S.Speed==J;
            Wash(X,71,79,38,Current?Pale:Hot?Enamel():Bark,Current?Sun:Midnight(),5);
            Text(Rates[J],X,89,79,14,Current?Ink:Ivory,1,true);
        }
        if(!S.Inn())
        {
            Plate(1230,131,346,55);
            Badge(InnB::Demon,1241,137,44,44);
            Text(TEXT("魔王"),1291,149,83,14,Pale,0,true);
            Text(FString::Printf(TEXT("%d / 200"),S.Data.HP),1409,149,149,14,Ivory,2,true);
            Gauge(1290,167,265,FMath::Clamp(S.Data.HP/200.,0.,1.),S.Data.HP<60?Red:Pink);
        }
        if(Y.InBattle())BattleBanner();
        else
        {
            const FString Label=Date.Held?TEXT("事件已挂起，点黑板继续决定"):
                (S.Inn()?Date.Closed:Date.StoodDown)?TEXT("已确认   ·   再次点击可撤回"):
                S.Inn() && S.Building?TEXT("点家具收回   ·   拖到亮框放回"):
                Date.Raid()?S.Inn()?TEXT("有讨伐   ·   准备好后前往城堡"):TEXT("确认迎战后，战斗才会开始"):
                S.Inn()?S.Backstage?TEXT("点击工位制作，成品自动入库"):
                FString::Printf(TEXT("今日来客 %d 位   ·   待招待 %d 位"),Y.Bar.Guests.Num(),
                    Y.Bar.Waiting()):
                TEXT("拖进空房建造   ·   再加盖一次");
            Plate(591,26,418,48);Text(Label,604,49,392,15,Date.Raid()?Sun:Ivory,1,true);
            if(S.Inn() && !S.Backstage && !S.Building && !Y.Locked(true) && !S.Modal() && S.NoticeTime<=0.)
            {
                const auto Phrase=Y.Bar.Chatter(S.Age,Date.Day);
                if(Phrase.Len())
                {
                    Box(555,80,490,34,Midnight(),.89,12);
                    Text(Phrase,564,96,472,14,Light,1,true);
                }
            }
        }
    }
    void DayRibbon()
    {
        const auto& Y=S.Year;
        const int Active=Charter::Category(Y.Shelf);
        Plate(23,734,776,147);Hit(E::Block,23,734,776,147);
        for(int J=0;J<4;++J)Choice(Call::Category,J,Charter::Categories[J],35+89*J,745,84,37,Active==J,!Y.InBattle() || J==2,14);
        Rule(399,748,28);
        double At=410;
        for(int J=0;J<7;++J)if(Charter::Category(Ledge(J))==Active)
        {
            const double W=J==6?145.:90.;
            Choice(Call::Shelf,J,Charter::Shelves[J],At,745,W,37,Ledge(J)==Y.Shelf,true,14);At+=W+5.;
        }
        const int Total=Y.Stacks(S.Data),Start=FMath::Min(Y.Offset,FMath::Max(0,Total-7));
        int Index=0;
        It Hovered=It::None;
        for(int J=0;J<Stock && Index<Start+7;++J)
        {
            const auto Id=It(J);
            if(Charter::ShelfOf(Id)!=Y.Shelf)continue;
            for(int N=S.Data.Qty(Id);N>0 && Index<Start+7;N-=10)
            {
                const int Kth=Index++-Start;
                if(Kth<0)continue;
                const double X=67+99*Kth;
                const bool Use=Y.Ready(S.Data,Id)>0;
                const bool FurnitureItem=Id==It::Counter || Id==It::Table;
                const bool Drag=Use && (S.Inn()?S.Building && FurnitureItem:(Active==1 || Active==2));
                const bool Hot=Hit(Drag?E::Item:E::Guild,X,789,93,82,Drag?J:Signal(Id==It::Letter?Call::Read:Call::Examine,J));
                Box(X,789,93,82,Hot || Y.Selected==Id?Enamel():Shadow,.79,6);
                DayGlyph(Id,X+21,793,48);
                Box(X+63,791,28,22,Midnight(),.95,5);
                Text(FString::FromInt(FMath::Min(10,N)),X+63,801,28,12,Sun,1,true);
                Text(Use?Charter::Name(Id):FString::Printf(TEXT("休整 %d 天"),Y.Remaining(Id)),X+4,854,85,13,Use?Ivory:Red);
                if(Hot)Hovered=Id;
            }
        }
        if(!Total)Text(Y.InBattle()?TEXT("暂无可用物品。战前可向大大魔王购买。"):TEXT("这里还没有物品"),92,827,635,15,Tawny);
        if(Total>7)
        {
            Choice(Call::Scroll,-1,TEXT("‹"),32,791,31,77,false,Start>0,23);
            Choice(Call::Scroll,1,TEXT("›"),757,791,31,77,false,Start+7<Total,23);
        }
        if(!S.Modal() && P.Drag==It::None && Hovered!=It::None)
            ClerkCard(Hovered,36,537,416,175);
    }
    void DayControls()
    {
        auto& Y=S.Year;
        if(Y.InBattle()){BattleKeys();return;}
        const bool Town=S.Inn(),Signed=Town?Y.Date.Closed:Y.Date.StoodDown;
        if(Town && S.Building)
        {
            Text(TEXT("从「特殊」拖出桌椅或吧台放回原位"),816,820,486,17,Pale,1,true);
            Btn(E::Build,TEXT("退出建造模式"),1327,804,242,63,true);
            return;
        }
        if(Town)
        {
            if(!S.Backstage)Btn(E::Build,TEXT("布置家具"),1096,748,119,42,false,!Y.Locked(true),-1,14);
            Btn(E::Passage,S.Backstage?TEXT("前厅  B"):TEXT("后厨  B"),821,804,135,63,false,true,-1,16);
            Choice(Call::Visit,0,TEXT("供货商"),968,804,127,63);
        }
        else
        {
            Choice(Call::Visit,3,TEXT("大大魔王"),821,804,135,63);
            if(Y.Date.Raid())Choice(Call::Muster,0,TEXT("迎战"),968,804,127,63,true);
            else Choice(Call::Board,0,TEXT("事件板"),968,804,127,63);
        }
        Choice(Call::Switch,0,Town?TEXT("返回城堡  Tab"):TEXT("前往酒馆  Tab"),1107,804,208,63,Town && Y.Date.Raid());
        if(Y.Date.Raid())RaidStamp(1307,810);
        Choice(Call::Sign,0,Town?Signed?TEXT("撤回结束营业"):TEXT("结束营业"):
               Signed?TEXT("撤回结束坐镇"):TEXT("结束坐镇"),1327,804,242,63,!Signed && !Y.Date.Raid() && !Y.Date.Pending);
        Btn(E::Home,TEXT("镜头复位"),1224,748,128,42,false,true,-1,14);
        Choice(Call::Help,0,TEXT("玩法"),1360,748,99,42);
        Choice(Call::Review,0,TEXT("菜单"),1467,748,102,42);
        Text(FString::Printf(TEXT("酒馆  %s     /     城堡  %s"),Y.Date.Closed?TEXT("已打烊"):TEXT("营业中"),
            Y.Date.StoodDown?TEXT("已结束"):Y.Date.Raid()?TEXT("待迎战"):TEXT("坐镇中")),821,769,Town && !S.Backstage?262:387,15,Light,1,true,1.,true);
    }
