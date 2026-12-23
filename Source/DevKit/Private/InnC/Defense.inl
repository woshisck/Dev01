    void FireMark(double X,double Y,double D)
    {
        // Three offset tongues remain legible at the small room-label scale.
        const double K=D/64.;
        Disk(X,Y,D,0x532c28,0xff8852);
        for(int I=-1;I<=1;++I)
        {
            const double X0=X+I*11*K,H=(I?21:37)*K;
            for(int T=0;T<10;++T)
            {
                double F=T*.1,W=K*(17.-15.*F);
                Box(X0-W*.5+K*F*4,Y+11*K-H*F,W,4.8*K,I?0xff893f:0xff633c,1,2*K);
            }
        }
        Disk(X,Y+9*K,22*K,0xffc459,0xffc459);
        Disk(X+2*K,Y+12*K,11*K,0xfff6c3,0xfff6c3);
    }
    void QuestFeedback(int Choice,bool Early,int Way,int& Art,int& Target,FString& Verb)
    {
        if(S.FireSlot==2 || S.ExpectedFire==2)
        {
            auto Pt=Vault(293,0);
            const double Y=Pt.Y-164;
            Tile(Pt.X-101,Y-21,202,42,Deep,S.FireSlot==2?Honey:Line,18);
            if(S.FireSlot==2)FireMark(Pt.X-76,Y,36);else Icon(Potion,Pt.X-76,Y,35);
            Mid(S.FireSlot!=2?TEXT("原火房"):S.ExpectedFire==2?TEXT("前厅 · 免伤"):TEXT("前厅  -7"),Pt.X-52,Y,143,15,Sun);
        }
        if(S.ExpectedFire>=0 && S.Leg!=ELeg::Down)
        {
            Tile(35,506,322,69,Deep,S.Sipped?Line:Iris,15);
            Icon(Potion,75,540,53,S.Sipped?.45f:1.f);
            Label(S.Sipped?S.Fooled?TEXT("火抗已白喝"):TEXT("抵挡了喷火"):TEXT("火抗  ·  ")+FString(S.RoomTitle(S.ExpectedFire)),118,538,214,16,S.Sipped?Muted:Iris,0,true);
        }
        if(S.ReactionAge<4.7f && !S.Reaction.IsEmpty())
        {
            Tile(34,597,446,97,Bg,S.Fooled?Sun:Line,17);
            if(S.ReactionIcon==Spikes)FireMark(87,645,66);
            else Icon(S.ReactionIcon,87,645,73);
            Label(S.Opponent().Name,144,625,289,15,Sun,0,true);
            Label(S.Reaction,144,663,315,16,Paper);
        }
        if(Early)
        {
            const double K=FMath::Clamp((-305.-S.Hero.X)/269.,0.,1.);
            const auto Pt=Vault(-305,0,31);
            Bar(Pt.X-65,Pt.Y+99,130,K,K<.24?Pink:Lake,6);
            if(Choice<0 && !S.Retreat(Way) && S.Effect<0)
            {
                Art=S.Opponent().Bait;Target=-1;
                Verb=!S.Restored?TEXT("观察第一间房"):Way==0?TEXT("将走上路"):TEXT("将走下路");
                if(S.Qty[Slime] && S.CanPlace(Slime,Way)){Art=Slime;Verb=TEXT("可追加伏击");}
            }
        }
        if(S.Frightened){Art=Mist;Target=-1;Verb=TEXT("逃回村报信");}
    }
    void Landmark(int Slot)
    {
        const bool GateRoom=Slot==2,Lower=Slot==1;
        const auto V=GateRoom?Vault(293,0):Vault(0,Room(Slot).Y);
        const int Tool=P.PlanCard>=0?P.PlanCard:P.PlanChoice;
        bool Active=Tool==3?(Slot==0 || (S.Day>1 && (!Lower || (S.Restored && S.Blueprint==0)))) :
            Tool==4?(!GateRoom && (!Lower||S.Restored)):Tool>0?Lower && S.Restored:false;
        const bool Hover=AreaHit(GateRoom?ECmd::Gate:Lower?ECmd::Lower:ECmd::Upper,
            V.X-(GateRoom?78:135),V.Y-92,GateRoom?156:270,184);
        if(Active || Hover)Ring(V.X,V.Y,GateRoom?84:121,1,Active?Hover?Cream:Lake:Line,Active?4.f:2.f);
        bool Broken=Lower?!S.Restored:!GateRoom && !S.Foundry;
        bool FireHere=S.FireSlot==Slot;
        double Y=V.Y+(Lower?81:GateRoom?-108:-112);
        double L=V.X-112;
        const uint32 Tone=FireHere?Honey:Broken?Muted:Lower?Blue:Lake;
        Tile(L,Y-24,224,48,Deep,Active?Lake:Tone,18);
        if(FireHere)FireMark(L+30,Y,39);else Icon(Broken?Rubble:Lower && S.Blueprint==1?ChestArt:Lower && S.Blueprint==2?Spikes:MapArt,L+30,Y,39);
        const TCHAR* Here=FireHere?TEXT("喷火  -7"):Broken?TEXT("待修复"):Lower && S.Blueprint==1?TEXT("宝箱  ×1"):
            Lower && S.Blueprint==2?TEXT("尖刺  -5"):S.GuardAt==Slot?TEXT("伏击"):TEXT("空房");
        Mid(Active && Hover?(P.PlanCard>=0?TEXT("松手放置"):TEXT("点此放置")):FString(S.RoomTitle(Slot))+TEXT(" · ")+Here,L+53,Y,163,15,Active?Lake:Tone);
        if(S.GuardAt==Slot){Disk(L+225,Y,51,Coast,Lake);Icon(Slime,L+225,Y,46);}
        if(S.Quiet())return;
        if(Broken && ((!Lower && !S.Foundry) || (Lower && S.Day>1)))
            Btn(ECmd::Fix,TEXT("修复 · 免费"),V.X-105,V.Y-27,210,54,Sun,true,true,Hammer);
        if(S.Day==1 && Lower)return;
        int Known=0;
        for(int I=0;I<S.Raiders();++I)
        {
            const auto& O=S.Orders[I];
            if(S.FireIntel(O.Role)!=Slot || !O.Talked)continue;
            const double X=GateRoom?V.X-100:V.X-215,T=V.Y-66+67*Known++;
            Disk(X,T,59,Grape,Iris);Icon(VisitorFace+O.Role,X,T,59);
            Disk(X+30,T+7,42,Deep,Sun);Icon(Potion,X+30,T+6,38);
            if(FMath::Abs(P.Cursor.X-X)<54 && FMath::Abs(P.Cursor.Y-T)<33)
                Hint(Potion,FString(S.Profile(O.Role).Name)+(S.ReadTip(O.Role)?TEXT("抄了攻略"):TEXT("记得这里有火")),TEXT("到这里就会喝掉唯一的一瓶火抗药。"));
        }
    }
    void RaidPlan()
    {
        using C=ECmd;
        if(S.Quiet())
        {
            PanelBox(368,114,864,148,Iris);Icon(GardenArt,451,184,106);
            Label(TEXT("今日休战  ·  王座恢复 5 点生命"),538,163,631,22,Lake,0,true);
            Label(S.PeriodHint(S.Day),539,211,612,16,Paper);
            PanelBox(258,747,1084,119);
            Btn(C::Nursery,TEXT("去魔王宫培育"),287,773,325,65,Iris,true,true,Jar);
            Btn(C::Guild,TEXT("查看日程"),638,773,320,65,Paper,false,true,MapArt);
            Btn(C::VisitBar,TEXT("返回酒馆"),988,773,322,65,Sun,true,true,TavernArt);
            return;
        }
        const bool Ready=S.ReadyToFight();
        const int N=S.Raiders();
        const int Tool=P.PlanCard>=0?P.PlanCard:P.PlanChoice;
        PanelBox(32,114,406,193,0x8e72ad);Icon(Pixie,97,186,111);
        Label(TEXT("露露  /  ")+FString(S.Occasion(S.Day))+TEXT("日"),168,156,252,18,Lake,0,true);
        const TCHAR* Note=!S.Foundry?TEXT("上路塌了，点修复。"):
            S.FireSlot<0?TEXT("把喷火器拖进上路。"):S.Day==1?TEXT("骑士会记住火房。"):
            !S.Restored?TEXT("下路也可以修了。"):
            S.HeatTonight?TEXT("小心！上次有人报信。"):TEXT("紫色标记是旧情报。");
        Label(Note,168,201,247,16,Paper);
        Label(S.NoticeTime>0?S.Notice:Tool==3?(S.Day==1?TEXT("第一晚只能放在修好的上路。"):TEXT("选一间房，挪动喷火器。")):Tool==4?TEXT("选上路或下路，预先埋伏。"):
            S.Day==1?TEXT("勇者抵达王座后，可挡下一击。"):TEXT("旧位置不变，火抗会免掉 7 点伤害。"),53,266,364,15,Sun);
        if(S.HasTrap)Btn(C::Nursery,TEXT("魔王宫 · 培育"),48,331,282,61,Iris,false,true,Jar);
        PanelBox(1182,105,385,74+N*62,0x866197);
        Label(TEXT("预计路线"),1208,139,168,19,Iris,0,true);
        Mid(S.HeatTonight?TEXT("攻击 +")+Num(S.HeatTonight):TEXT("今晚  ")+Num(N)+TEXT(" 人"),1397,139,142,15,S.HeatTonight?Pink:Muted);
        for(int I=0;I<N;++I)
        {
            const auto& O=S.Orders[I];const int M=S.FireIntel(O.Role);
            const double Y=193+I*62;
            Icon(VisitorFace+O.Role,1232,Y,58);
            Label(S.Profile(O.Role).Name,1277,Y-14,85,17,Paper,0,true);
            Label(M>=0?(O.Talked?FString(TEXT("药留"))+S.RoomTitle(M):FString(TEXT("带了火抗药"))):O.Special?TEXT("特殊商品"):O.Effect>=0?Name(O.Effect):S.Profile(O.Role).Habit,1277,Y+16,152,14,Muted);
            Icon(O.Effect>=0?O.Effect:M>=0?int(Potion):S.Profile(O.Role).Bait,1444,Y,43);
            Mid(S.RoomTitle(S.PredictFor(I)),1471,Y,78,15,Blue);
        }
        if(S.Foundry)PathPreview(S.PredictFor(0));
        for(int I=0;I<3;++I)Landmark(I);
        PanelBox(36,741,1528,133);
        Icon(Coin,83,793,42);Label(Num(S.Coins()),113,792,79,17,Sun,0,true);
        Label(TEXT("扣 ")+Num(S.PlanCost())+TEXT(" 金"),64,837,118,14,Muted);
        Btn(C::MoveFire,S.OldFire<0?TEXT("放喷火器"):TEXT("挪喷火器"),191,772,216,68,Sun,Tool==3,S.Foundry);
        FireMark(205,784,41);
        if(S.Day>=2)
        {
            Btn(C::SetGuard,TEXT("伏击"),424,772,174,68,Lake,Tool==4,S.Qty[Slime]>0,Slime);
            Btn(C::BuildChest,S.CostOf(1)?TEXT("宝箱 2 金"):TEXT("宝箱 免费"),615,772,213,68,Sun,S.Blueprint==1,S.Restored,ChestArt);
            Btn(C::BuildSpikes,S.CostOf(2)?TEXT("尖刺 2 金"):TEXT("尖刺"),842,772,197,68,Pink,S.Blueprint==2,S.Restored,Spikes);
            Btn(C::RestorePlan,TEXT("撤销"),1054,772,146,68,Paper);
            if(S.Blueprint && S.Restored)Btn(C::ClearRoom,TEXT("腾空下路"),1256,613,251,55,Blue,false,true,Rubble);
            else if(S.GuardAt>=0)Mid(TEXT("再放一次即可撤回"),1200,643,345,15,Lake);
        }
        else
        {
            Mid(!Ready?TEXT("回到酒馆，接完两单，再把面团放进发酵室。"):
                !S.Foundry?TEXT("点击上路废墟修复房间。"):S.FireSlot<0?TEXT("点喷火器或拖到修好的房间。"):
                TEXT("今晚只有上路。雷克会把见到的东西写进攻略。"),447,806,738,18,Paper);
        }
        if(!Ready)Btn(C::VisitBar,S.BarDesk().Place==EPlace::Morning?TEXT("回去开门"):TEXT("回到酒馆"),1220,771,313,70,Sun,true,true,TavernArt);
        else Btn(C::Fight,S.Coins()<S.PlanCost()?TEXT("金币不足"):S.FireSlot<0?TEXT("等待布防"):TEXT("开始防守"),1220,771,313,70,Lake,true,S.CanLaunch(),Fortress);
    }
