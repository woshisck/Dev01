    // A clear skyline. Station labels live in world space. The persistent
    // controls share the bottom margin, leaving two independent side sheets.
    void Treasury()
    {
        const bool Town=S.Inn(),Run=S.Live && !S.Testing;
        const bool Ribbons=!Run || S.Planning() || (S.Building && !S.FullHouse() && (S.Have(It::Table) || S.Have(It::Counter)));
        const bool Open=Ribbons && S.Bag!=EBag::Shut;
        const double X=19.,Y=Open?609.:Ribbons?694.:767.;
        const TCHAR* Chapter=S.Testing?TEXT("沙盒模式"):Town?TEXT("酒馆初遇"):
            S.Beat==Step::Gather || S.Beat==Step::Rest?TEXT("战后休整"):
            S.Second?TEXT("再度来袭"):S.Beat<Step::Arrive?TEXT("首次布防"):TEXT("初次遇袭");
        Notelet(X,Y,306,116);
        Hit(E::Block,X,Y,306,116);
        if(Fusion())Badge(Town?InnB::TavernArt:InnB::Fortress,X+12,Y+8,54,54);
        const double L=X+(Fusion()?70.:20.);
        Text(Town?(S.Backstage?TEXT("后门工坊"):TEXT("夜鸦酒馆")):TEXT("魔王城"),L,Y+30,95,16,SealInk(),0,true);
        Text(Run?FString::Printf(TEXT("第 %d 天 · %s"),S.Pub.Day,S.Pub.Occasion(S.Pub.Day)):FString(Chapter),
            X+167,Y+30,119,13,Wine,2,true);
        Box(X+20,Y+55,266,1,0x97532c,.45);
        if(Fusion())Badge(InnB::Coin,X+14,Y+67,34,34);
        else Text(TEXT("金币"),X+15,Y+83,45,13,Umber);
        Text(S.Testing?TEXT("无限"):FString::FromInt(S.Data.Gold),X+(Fusion()?50:63),Y+83,46,17,Ink,0,true);
        if(S.HasChest)
        {
            Box(X+99,Y+72,1,21,0x9a602c,.4);
            if(Fusion())Badge(InnB::Soul,X+108,Y+69,29,29);
            else Text(TEXT("魂魄"),X+106,Y+83,46,13,Umber);
            Text(FString::FromInt(S.Data.Souls),X+(Fusion()?140:152),Y+83,39,16,SealInk(),0,true);
        }
        if(S.Endless || Run)
        {
            Box(X+189,Y+72,1,21,0x9a602c,.4);
            Text(FString::Printf(TEXT("威胁  %d"),S.Data.Threat),X+197,Y+83,87,14,Wine,1,true);
        }
        if(Town && Run && !S.Building && !LeftDesk())
        {
            Plate(X+3,Y-37,300,40);
            Hit(E::Block,X+3,Y-37,300,40);
            Badge(InnB::Medal,X+10,Y-36,37,37);
            Text(S.WonGuild?FString::Printf(TEXT("第一 · 名望 %d"),S.Pub.Fame):FString::Printf(TEXT("名望 %d · %d星"),S.Pub.Fame,S.Grade()),X+49,Y-17,123,13,Sun,0,true);
            Rule(X+174,Y-28,21);
            Text(FString::Printf(TEXT("入座 %d / %d"),S.SeatedCount(),Dining::Seats(S.Data)),X+181,Y-17,112,13,Ivory,1,true);
        }
    }
    void Dock()
    {
        const bool ShowLife=S.ShowHP && S.Beat!=Step::TestEnd;
        const bool Time=S.Timed() || (Fusion() && S.CanTime());
        const double Y=Time?771.:825.;
        Plate(1260,Y,321,881-Y);
        Hit(E::Block,1260,Y,321,881-Y);
        if(ShowLife)
        {
            if(Fusion())Badge(S.Inn()?InnB::Hostess:InnB::Demon,1266,Y+4,48,48);
            const double Left=Fusion()?1318.:1276.;
            Text(S.Inn()?TEXT("店主"):TEXT("魔王"),Left,Y+16,47,13,Pale,0,true);
            Text(FString::Printf(TEXT("%d / 50"),S.Data.HP),Left+47,Y+16,74,14,Light,2,true);
            Gauge(Left,Y+33,1440-Left,S.Data.HP/50.,S.Data.HP<20?0xff6258:0xff9384);
        }
        else Text(TEXT("WASD 移动   Q / E 旋转"),1272,Y+27,170,12,Tawny);
        Btn(E::Lesson,TEXT("教程"),1451,Y+8,56,38,false,true,99,13);
        Btn(E::Menu,TEXT("菜单"),1513,Y+8,59,38,false,true,-1,13);
        if(Time)RateControls();
        if(Time || P.Pan.SizeSquared()>2. || FMath::Abs(P.Yaw)>.1 || FMath::Abs(P.Zoom-1.)>.01)
            Btn(E::Home,TEXT("复位"),Time?1513.:1516.,Time?833.:773.,60,39,false,true,-1,13);
    }
    void NoteLines(const FString& Words,double X,double Y,double W)
    {
        // Wrap at a natural phrase break when it fits. Preserve item names and
        // short keyboard prompts as a single line.
        if(Words.Len()<=23){Text(Words,X,Y,W,16,Ink,1,true);return;}
        int Cut=Words.Len()/2;
        for(int D=0;D<=5;++D)
        {
            bool Found=false;
            for(int J:{Cut+D,Cut-D})if(J>0 && J<Words.Len() && FString(TEXT("。！？，、 ")).Contains(Words.Mid(J-1,1)))
            {Cut=J;Found=true;break;}
            if(Found)break;
        }
        Text(Words.Left(Cut).TrimEnd(),X,Y-13,W,15,Ink,1,true);
        Text(Words.Mid(Cut).TrimStart(),X,Y+13,W,15,Ink,1,true);
    }
    void LowerGuide()
    {
        if(S.Formal())return;
        if(S.Modal() || P.Lesson)return;
        const auto Tip=!S.Chapter() && S.Beat==Step::Warning?FString(TEXT("小股勇者即将抵达！点击「准备接敌」。")):Guide();
        if(Tip.IsEmpty())return;
        const double W=FMath::Clamp(Tip.Len()*22.+105.,366.,544.);
        const double Center=S.Chapter() && S.Bag!=EBag::Shut?738.:P.Overview && S.Trading()?767.:739.;
        const double X=800.-W*.5,H=Tip.Len()<=23?64.:79.,Y=Center-H*.5;
        Notelet(X,Y,W,H);
        // A small enamel bookmark and brass rule identify the current task.
        const double Flag=X+12;
        Box(Flag,Y-3,41,H-8,SealInk(),1.,3.);
        for(double U:{Flag+4,Flag+36})Box(U,Y,1,H-17,0xfed089,.68);
        Gem(Flag+20,Center,10,Pale);Gem(Flag+20,Center,4,Sun);
        NoteLines(Tip,X+61,Center-1,W-83);
    }
    void LessonPage()
    {
        if(!P.Lesson)return;
        if(S.Formal()){SeasonGuide();return;}
        Veil(0x150f19,.52);
        P.Hits.Reset();
        Hit(E::Block,0,0,1600,900);
        struct FChapter {const TCHAR* Name;const TCHAR* A;const TCHAR* B;const TCHAR* C;int Icon;};
        const FChapter Cards[]={
            {TEXT("修复魔王城"),TEXT("选中金色边框的废墟，花 10 金币修通道路。"),TEXT("打开物品栏，把陷阱拖到刚修好的空房。"),TEXT("空格暂停。把鼠标移到勇者身上查看装备。"),InnB::Fortress},
            {TEXT("吧台的第一单"),TEXT("按 B 过后门，点酒桶和面包台，走近按 F 取货。"),TEXT("在培育窝取小史莱姆，回前厅后拖到面包上。"),TEXT("把客人要的商品从物品栏拖到他们身上。"),InnB::Cloche},
            {TEXT("夜鸦酒馆开张了"),TEXT("点客人的气泡接单。缺货时选「去补货」。"),TEXT("按 B 从吧台后门进工坊。按 4 到 7 直达各工位。"),TEXT("按 8 回柜台。选中货物交付，或直接拖给客人。"),InnB::TavernArt},
            {TEXT("夜晚的布防"),TEXT("点房间查看可用位置，拖入陷阱或史莱姆。"),TEXT("用精粹补给，进沙盒试摆。回酒馆可继续备货。"),TEXT("迎敌后按空格暂停。到王座厅时按 R 撒灰。"),InnB::Guard},
            {TEXT("为更多客人留座"),TEXT("选择扩建西厅或东厅。每侧增加两张圆桌、六个座位。"),TEXT("选中大厅前桌或吧台可以收起，再拖回亮起的位置。"),TEXT("「满座预览」可检查间距。收起侧厅前，先等客人离开。"),InnB::Hammer},
            {TEXT("炼金与调制"),TEXT("消耗草药和井水可调制红药水，供客人购买。"),TEXT("切换药剂后，把搅拌光点拖到金圈中再炼制。"),TEXT("配成精制药剂后可按配方复做。"),InnB::Cauldron},
            {TEXT("吧台后的秘密工坊"),TEXT("按 B 过门，按 J 布置。双击进房，左右键切房。"),TEXT("收回工位和设备，拖进同一空房。两件可分开放。"),TEXT("开门施工更快。被看见 5 秒威胁加 1，按 L 关门。"),InnB::Hammer}
        };
        static const FString Food=Kitchen::BreadOrder.DragHint()+TEXT("在仓库直接用药水调酒。");
        static const FString Drink=Kitchen::DrinkOrder.DragHint()+TEXT("拖到战士头像，拉丝面包给法师。");
        static const FChapter Journey[]={
            {TEXT("修好进城的路"),Court::Active()?TEXT("点折廊和内厅之间的横厅，花 10 金币修复。"):TEXT("点中间一排的第二间废墟，花 10 金币修复。"),TEXT("点物品栏，把喷火陷阱拖到修好的空房。"),TEXT("点「路线预览」查看通路，右键取消选中。"),InnB::Fortress},
            {TEXT("看清来敌"),TEXT("点暂停，悬停在勇者身上。移开，再点播放。"),TEXT("点「进入战斗」。喷火陷阱对每人只生效一次。"),TEXT("勇者打进王座厅后，按 R 撒灰，致盲 3 秒。"),InnB::Guard},
            {TEXT("让他们记住这顿饭"),TEXT("仓库已有饮食可卖。按 B 看后厨，点工位立即入库。"),*Food,*Drink,InnB::Cloche},
            {TEXT("换掉战士记住的陷阱"),TEXT("在建造模式选中喷火陷阱，花 20 金币收回。"),Court::Active()?TEXT("横厅放大史莱姆，内厅放喷火陷阱。"):TEXT("旧位置放大史莱姆，靠王座那间放喷火陷阱。"),TEXT("退出建造，再点「进入战斗」。留意战士的火抗药水。"),InnB::Guard},
            {TEXT("打烊之前"),TEXT("把饮食拖给桌边客人，调制过的也能卖。"),TEXT("收摊时卖战利品，补充小麦、苹果和吉利丁片。"),TEXT("建造时点桌子或吧台收回，拖到亮起的位置放回。"),InnB::TavernArt},
            {TEXT("前任的坩埚"),TEXT("收起后厨桌上的信，按 N 翻看配方笔记。"),TEXT("左键或右键点坩埚，拖入两种原料各 1 份，点「炼药」。"),TEXT("把苹果和不同原料配对试试。失败会返还所有原料。"),InnB::Cauldron},
            {TEXT("王座旁的水晶球"),TEXT("每两次讨伐充满一次。进入沙盒，立即充满。"),TEXT("点水晶球召唤大大魔王，点他查看进贡界面。"),TEXT("空手送客会变成小史莱姆，下一场战斗后复原。"),InnB::Soul},
            {TEXT("试试另一条路"),Court::Linear()?TEXT("按 L 连通新路，再断开旧路。再按 L 结束连线。"):Court::Active()?TEXT("先走石桥，再修通西侧，看看勇者怎么分流。"):TEXT("先试原路，再修通上排，看看勇者们怎么分流。"),TEXT("每 5 秒进来一队，共 5 队。按空格暂停，1 至 3 调速。"),TEXT("战后恢复开战时的布置，退出沙盒恢复原有家当。"),InnB::Hammer}
        };
        const bool Chapter=S.Chapter();
        const int Total=Chapter?int(UE_ARRAY_COUNT(Journey)):int(UE_ARRAY_COUNT(Cards));
        const int Index=FMath::Clamp(P.Lesson-1,0,Total-1);
        const auto& Page=Chapter?Journey[Index]:Cards[Index];
        constexpr double X=456,Y=319,W=688,H=418;
        Sheet(X,Y,W,H);
        if(Fusion())Badge(Page.Icon,X+36,Y+15,82,82);
        Text(TEXT("夜 鸦 工 会    /    操 作 手 记"),X+130,Y+35,424,12,Wine,1,true);
        Text(Page.Name,X+116,Y+73,456,24,SealInk(),1,true);
        Line(X+37,Y+108,W-74);
        const TCHAR* Notes[]={Page.A,Page.B,Page.C};
        for(int I=0;I<3;++I)
        {
            const double T=Y+146+I*50.;
            Box(X+49,T-15,30,30,SealInk(),1.,15);
            Text(FString::FromInt(I+1),X+49,T-.5,30,15,Pale,1,true);
            Text(Notes[I],X+94,T,W-137,16,Ink,0);
        }
        Line(X+39,Y+278,W-78);
        Text(TEXT("WASD 移动    Q / E 旋转    滚轮缩放    Home 复位    F1 重看"),X+42,Y+305,W-84,13,Umber);
        if(Chapter)
        {
            Text(FString::Printf(TEXT("%d / %d"),Index+1,Total),X+W-115,Y+50,79,14,Umber,1,true);
            Btn(E::Lesson,TEXT("上一页"),X+51,Y+334,148,54,false,Index>0,Index,15);
            Btn(E::Lesson,TEXT("合上    Enter"),X+216,Y+334,256,54,true,true,0,16);
            Btn(E::Lesson,TEXT("下一页"),X+489,Y+334,148,54,false,Index+1<Total,Index+2,15);
            return;
        }
        if(!P.SkipLessons && Fusion())Btn(E::Lesson,TEXT("本次跳过教程"),X+83,Y+334,218,54,false,true,-1,15);
        Btn(E::Lesson,TEXT("知道了    Enter"),X+(P.SkipLessons || !Fusion()?216.:348.),Y+334,256,54,true,true,0,16);
    }
