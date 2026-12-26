    FString CardHint(int I)
    {
        if(I==Slime)return TEXT("伏击伤害  ")+Num(S.SlimeDamage());
        if(I==Gold||I==Mist||I==Imp)return Goods[I].Desc;
        if(I==Ale)return TEXT("引开好酒的勇者。");
        if(I==Bread||I==Dough||I==Flour)return TEXT("麦香吸引贪吃的勇者。");
        return TEXT("贵重物品也能用作诱饵。");
    }
    FVector2D Vault(double X,double Y,double Height=14.)const
    {
        return P.Project(P.Set.RoomPoint(X,Y,Height));
    }
    void PathPreview(int Way)
    {
        if(S.Leg>ELeg::Branch)return;
        const uint32 Color=Way==0?Lake:Blue;
        for(int i=0;i<9;i++)
        {
            double T=FMath::Fmod(S.Clock*.32+i/9.,1.);
            if(T>.79 || T<.03 || (S.Leg==ELeg::Branch && S.Hero.X>-305+305*T))continue;
            const auto Dot=FStage::BridgePoint({-305.+305.*T,Room(Way).Y*T});
            auto V=Vault(Dot.X,Dot.Y);
            float R=float(4.+FMath::Sin(T*PI)*3.);
            Box(V.X-R-2,V.Y-R-2,2*R+4,2*R+4,Deep,.65f,R+2);
            Box(V.X-R,V.Y-R,2*R,2*R,Color,1,R);
        }
    }
    void RoomTarget(int R,int Card,int Way)
    {
        const auto Pt=Vault(0,Room(R).Y);
        const double X=Pt.X,Y=Pt.Y;
        const bool Can=S.CanPlace(Card,R);
        const bool H=AreaHit(R?ECmd::Lower:ECmd::Upper,X-169,Y-113,338,222);
        const bool Lock=S.Leg==ELeg::Branch && R==S.Path;
        const bool Aim=Card>=0;
        const uint32 Hue=Aim?(Can?Lake:Fade):Way==R?Sun:Line;
        if(Can || (H && (Aim || S.Placed[R])))
        {
            if(Can)Box(X-154,Y-104,308,196,Coast,H?.34f:.14f,29);
            for(int A:{-1,1})for(int B:{-1,1})
            {
                float L=float(X+A*153),T=float(Y+B*98);
                Stroke({{L-A*29,T},{L,T},{L,T-B*25}},Hue,H?5.f:3.f);
            }
        }
        double Ty=Y+(R?77:-116);
        if(R==0 && FMath::Abs(S.Hero.X)<203 && S.Hero.Y<-97 && (!Aim || S.Chronicle))Ty-=51;
        const bool Recall=H && !Aim && S.Placed[R];
        Tile(X-118,Ty-22,236,44,Deep,Hue,18);
        if(H && Aim)Mid(Can?(P.Drag>=0?TEXT("松手放入"):TEXT("点击放入")):TEXT("不能放这里"),X-109,Ty,218,16,Can?Lake:Pink);
        else if(Recall)Mid(Lock?TEXT("路线已定"):TEXT("点击收回"),X-109,Ty,218,15,Lock?Muted:Lake);
        else if(S.Chronicle && (S.FireSlot==R || (R==1 && !S.Restored)))
        {
            if(S.FireSlot==R)
            {
                FireMark(X-83,Ty,37);
                Mid(S.ExpectedFire==R?TEXT("火抗  ·  免伤"):TEXT("喷火  -7"),X-61,Ty,144,15,S.ExpectedFire==R?Lake:Sun);
            }
            else Mid(TEXT("尚未修复"),X-100,Ty,200,15,Muted);
        }
        else
        {
            const bool Trap=S.HasSpikes(R);
            if(Trap||S.Retreat(R))Icon(Trap?Spikes:ChestArt,X-84,Ty,42);
            const bool Ambush=S.Chronicle && ((S.Placed[R]&(2|2048)) || (S.Leg==ELeg::Room && S.Path==R && (S.SlimeAge<2.f || S.ImpAge<2.f)));
            Mid(Trap?TEXT("尖刺  -5"):S.Retreat(R)?TEXT("带宝撤离"):Ambush?TEXT("魔物伏击"):TEXT("普通房"),X-(Trap||S.Retreat(R)?61:104),Ty,Trap||S.Retreat(R)?125:200,15,Trap?Pink:Blue);
            if(Way==R && S.Leg<=ELeg::Branch)TickMark(float(X+91),float(Ty),Lake);
        }
        int J=0;
        for(int I=0;I<Count;I++)if(S.Placed[R]&Goods[I].Bit)
        {
            const double Ux=X+150+54*J++;
            Disk(Ux,Ty,51,Coast,Lake);Icon(I,Ux,Ty,44);
        }
    }
    void Hand(int Choice)
    {
        int Show[Count],N=0;
        for(int I:{int(Gold),int(Slime),int(Imp),int(Mist),int(Bread),int(Ale),int(Flour),int(Potion),int(Sword),int(Coat),int(Iron),int(Dough)})
            if(S.Qty[I] || I==Gold || (I==Slime&&S.HasTrap)) Show[N++]=I;
        const double Step=FMath::Min(151.,1088./N);
        const double L=800.-Step*N*.5;
        for(int j=0;j<N;j++)
        {
            int I=Show[j];
            const double X=L+Step*(j+.5);
            const bool Fav=I==S.Opponent().Bait && S.Leg==ELeg::Door && S.Qty[I];
            const bool H=S.Qty[I]>0 && AreaHit(Pick(I),X-Step*.5+3,738,Step-6,152);
            const double Y=751-(Choice==I?19:H?13:0);
            const uint32 Rim=Choice==I?Lake:H?Cream:Fav?Sun:Line;
            Box(X-Step*.5+4,Y+4,Step-8,132,Deep,1,19);
            Tile(X-Step*.5+4,Y,Step-8,131,Choice==I?Coast:Fav?0x452f27:I==Slime?0x163232:Bg,Rim,18);
            Icon(I,X,Y+52,H?86:77,S.Qty[I]?1.f:.36f);
            if(Fav)
            {
                Disk(X-Step*.5+23,Y+13,33,Wood,Sun);
                Icon(Heart,X-Step*.5+23,Y+13,26);
            }
            const double Qx=X+Step*.5-20;
            Tile(Qx-25,Y+4,44,28,Deep,Rim,12);
            Mid(Num(S.Qty[I]),Qx-25,Y+18,44,14,S.Qty[I]?Paper:Pink);
            Mid(I==Slime?TEXT("伏击 -")+Num(S.SlimeDamage()):FString(Name(I)),X-Step*.5+9,Y+108,Step-18,16,S.Qty[I]?Paper:Fade);
            if(H && Choice<0)Hint(I,Goods[I].Name,CardHint(I));
        }
    }
    void Salvage()
    {
        Mid(TEXT("战利品已入仓"),1215,140,334,17,Lake);
        int Drops[4]={0},N=0;
        for(int I:{WornSword,WornCoat,Herb})if(S.Drops(I))Drops[N++]=I;
        Drops[N++]=Soul;
        for(int J=0;J<N;++J)
        {
            const int I=Drops[J];
            const double X=1382.+(J-(N-1)*.5)*115.;
            const double Pop=FMath::Sin(PI*FMath::Clamp((S.Age-.09*J)/.40,0.,1.));
            Icon(I,X-14,197-5*Pop,62+12*Pop);
            Mid(TEXT("+1"),X+16,197,38,16,I==Soul?Iris:Sun);
            Mid(Name(I),X-55,246,110,14,Paper);
        }
    }
    void Plan()
    {
        if(S.Chronicle){RaidPlan();return;}
        using Cmd=ECmd;
        PanelBox(32,115,378,192,0x7d679d);Icon(Pixie,98,180,112);
        Label(TEXT("露露  ·  妖精管家"),170,153,225,18,Lake,0,true);
        Label(S.Day==1?TEXT("我先带你认认路。"):S.Day==2?TEXT("偶尔让他们出货吧。"):TEXT("旧攻略可没写新陷阱。"),171,197,221,15,Paper);
        Label(S.Day==1?TEXT("今晚阿洛进本，拿金袋把他引到上路。"):!S.Restored?TEXT("先修复下路，首修由前任领主付过账。"):S.Blueprint==1?TEXT("第一位拿宝撤离，明天多一位客人。"):
            S.Blueprint==2?TEXT("下路也有尖刺了。下次保留这座陷阱。"):TEXT("点设施，或者拖进下路的空房间。"),51,266,338,15,Sun);
        PanelBox(1182,115,386,90+S.Raiders()*76,0x866197);
        Label(TEXT("今夜挑战者"),1211,156,202,18,Iris,0,true);
        Mid(Num(S.Raiders())+TEXT(" 人"),1433,156,114,16,Muted);
        for(int i=0;i<S.Raiders();++i)
        {
            auto& O=S.Orders[i];double Y=221+76*i;
            Icon(VisitorFace+O.Role,1236,Y,66);
            Label(Guests[O.Role].Name,1285,Y-15,130,16,Paper,0,true);
            Label(O.Lied?TEXT("轻信上路"):S.Returner(O.Role)?TEXT("复活重刷"):O.Paid?TEXT("酒馆来客"):O.State==EVisit::Gone?TEXT("自行入城"):TEXT("预告"),1285,Y+14,139,14,Muted);
            Icon(O.Effect>=0?O.Effect:Guests[O.Role].Bait,1434,Y,43);
            Icon(O.Effect==Dizzy?int(Slime):O.Effect==Greed?int(Gold):O.Paid?O.Want:int(MapArt),1513,Y,45);
        }
        const auto At=Vault(0,Room(1).Y);
        bool Hover=AreaHit(Cmd::Lower,At.X-175,At.Y-116,350,232);
        if(S.Restored && (P.PlanCard>=0 || Hover))Ring(At.X,At.Y,134,1,Lake);
        PathPreview(S.RouteChoice());
        const auto Up=Vault(0,Room(0).Y);
        Tile(Up.X-99,Up.Y-132,198,42,Deep,Line,18);Icon(Spikes,Up.X-60,Up.Y-110,49);
        Mid(TEXT("尖刺  -5"),Up.X-33,Up.Y-112,118,16,Pink);
        if(S.Day==1)
        {
            Tile(At.X-106,At.Y+55,212,42,Deep,Line,13);
            Mid(TEXT("下路  ·  普通房"),At.X-102,At.Y+76,204,16,Muted);
            PanelBox(161,748,1278,124);
            Icon(Gold,236,810,87);Arrow(311,812,Sun);Icon(Spikes,380,808,76);
            const bool Open=S.ReadyToFight();
            Label(Open?TEXT("金袋准备好了，守住你的第一次挑战。"):
                S.BarDesk().Place==EPlace::Dusk?TEXT("回酒馆把面团放进发酵室，就能开战。"):TEXT("先接待完两位客人，打烊后勇者进本。"),
                462,795,582,20,Paper,0,true);
            Label(TEXT("上路扣 5 生命。首夜守住后，魔王宫开放诱捕器。"),463,836,572,15,Muted);
            Btn(Open?Cmd::Fight:Cmd::VisitBar,Open?TEXT("开始防守"):TEXT("返回酒馆"),1099,777,291,65,
                Open?Lake:Sun,true,true,Open?Fortress:TavernArt);
            return;
        }
        if(S.HasTrap)Btn(Cmd::Nursery,TEXT("魔王宫 · 培育"),48,331,282,61,Iris,false,true,Jar);
        if(!S.Restored)Btn(Cmd::Fix,TEXT("修复  ·  免费"),At.X-123,At.Y-27,246,58,Sun,true,true,Hammer);
        else
        {
            Tile(At.X-130,At.Y+54,260,43,Deep,Lake,17);
            Mid(P.PlanCard>=0?TEXT("松手建造"):S.Blueprint==1?TEXT("宝箱房  ·  1 次"):S.Blueprint==2?TEXT("尖刺房  ·  -5"):TEXT("空房间"),At.X-125,At.Y+75,250,16,Lake);
        }
        PanelBox(76,753,1448,122);
        Stat(Coin,S.Coins(),121,814,Sun);
        int A=S.CostOf(1),B=S.CostOf(2);
        Btn(Cmd::BuildChest,A?TEXT("宝箱   2 金"):TEXT("宝箱   赠送"),218,779,287,68,Sun,S.Blueprint==1,S.Restored && S.Coins()>=A,ChestArt);
        Btn(Cmd::BuildSpikes,B?TEXT("尖刺   2 金"):TEXT("保留尖刺"),521,779,277,68,Pink,S.Blueprint==2,S.Restored && S.Coins()>=B,Spikes);
        Btn(Cmd::ClearRoom,TEXT("留空"),816,779,179,68,Paper,false,S.Restored,MapArt);
        Mid(S.Blueprint>0?TEXT("开战扣 ")+Num(S.CostOf(S.Blueprint))+TEXT(" 金"):TEXT("开战后锁定"),1002,814,174,14,Muted);
        if(S.ReadyToFight())
        {
            bool Paid=S.Coins()>=S.CostOf(S.Blueprint);
            Btn(Cmd::Fight,Paid?TEXT("开始防守"):TEXT("金币不足"),1189,777,302,71,Lake,true,S.Restored&&Paid,Fortress);
        }
        else
            Btn(Cmd::VisitBar,S.BarDesk().Busy()?TEXT("查看制作"):S.BarDesk().Place==EPlace::Morning?TEXT("回去开店"):TEXT("回去接客"),
                1189,777,302,71,Sun,true,true,TavernArt);
    }
    void RaidNotes()
    {
        const auto& O=S.Orders[S.Index];
        if(S.Effect>=0 || (!S.Chronicle && S.Recalls()) || O.Lied)
        {
            bool ShowDrug=S.Effect>=0;
            bool Flash=S.Triggered;
            PanelBox(34,298,308,91,Flash?Lake:0x896781);
            Icon(ShowDrug?S.Effect:S.Recalls()?int(Revive):int(MapArt),84,344,69);
            Label(ShowDrug?FString(Name(S.Effect))+(Flash?TEXT("  ·  已触发"):TEXT("  ·  潜伏")):
                (O.Lied?TEXT("假攻略"):TEXT("复活再战")),134,324,192,16,Flash?Lake:Iris,0,true);
            const TCHAR* Tip=O.Lied?TEXT("他会优先走上路"):S.Remember[O.Role]?TEXT("记得上次走过下路"):TEXT("记得上次走过上路");
            if(ShowDrug)Tip=Flash?(S.Effect==Dizzy?TEXT("眩晕，跳过两次攻击"):TEXT("分心，跳过一次攻击")):
                (S.Leg>ELeg::Branch?TEXT("本次未触发"):S.Effect==Dizzy?TEXT("让他撞上史莱姆"):TEXT("用金币吸引他"));
            Label(Tip,134,362,193,14,Paper);
        }
        if(S.Leg==ELeg::Duel)
        {
            Btn(ECmd::Flash,S.FlashUsed?TEXT("已用魔盾"):S.Shield?TEXT("免伤  ×")+Num(S.Shield):FString(TEXT("挡下一击")),
                1276,552,252,60,Iris,true,!S.FlashUsed && !S.Shield,Guard);
            if(S.BlockAge<1.4f)Mid(TEXT("免伤！"),1160,316-24*S.BlockAge,218,22,Lake);
        }
        if(S.EffectAge<3.3f && S.Triggered)
        {
            const auto Foot=FStage::BridgePoint(S.Hero);
            auto V=Vault(Foot.X,Foot.Y,207);
            Icon(S.Effect==Dizzy?int(DizzyArt):int(Gold),V.X+(S.Chronicle?143:87),V.Y-13+6*Wave(),70);
        }
        if(S.ImpAge<2.1f)
        {
            auto V=Vault(0,Room(S.Path).Y,85);Icon(Coin,V.X+99,V.Y,42);
            Mid(TEXT("+2"),V.X+118,V.Y,54,18,Sun);
        }
    }
    void Castle()
    {
        auto& A=S.Opponent();
        const int Choice=P.Drag>=0?P.Drag:P.Selected;
        const bool Early=S.Leg==ELeg::Door;
        // The hit list is rebuilt below. Project the same two room rectangles now
        // so that the dotted preview reacts on hover, before a card is released.
        int R=-1;
        for(int J=0;J<2;++J)
        {
            const auto Offset=P.Cursor-Vault(0,Room(J).Y);
            if(FMath::Abs(Offset.X)<=169 && Offset.Y>=-113 && Offset.Y<=109) R=J;
        }
        const int Way=S.PreviewRoute(Choice,R);
        PanelBox(32,112,372,164,0x906a52);
        Disk(95,178,98,Wood,Gilt);Icon(VisitorFace+S.Orders[S.Index].Role,95,176,101);
        Label(A.Name,162,147,94,21,Paper,0,true);
        Mid(Num(S.Index+1)+TEXT(" / ")+Num(S.Raiders()),315,147,67,15,Muted);
        Bar(164,186,121,S.EnemyLife/double(S.EnemyMax),Pink,11);
        Mid(Num(S.EnemyLife)+TEXT(" / ")+Num(S.EnemyMax),292,190,95,16);
        Stat(Sword,S.EnemyAtk,184,239);Stat(Guard,S.EnemyDef,289,239);
        Disk(109,247,54,Plum,Gilt);Icon(A.Bait,109,247,47);Icon(Heart,82,249,29);
        PanelBox(1196,112,372,164,0x886599);
        if(S.Chronicle && S.Frightened)
        {
            Icon(Mist,1261,190,97);Label(TEXT("惊逃  ·  威胁 +1"),1330,168,215,17,Pink,0,true);
            Label(TEXT("下次挑战者更强"),1330,217,217,15,Paper);
        }
        else if(S.Escape)
        {
            Icon(ChestArt,1263,192,107);Label(TEXT("带宝撤离  ·  名望 +2"),1330,157,220,16,Sun,0,true);
            Label(TEXT("出货了！回去叫人。"),1331,202,217,15,Paper);
            Label(TEXT("明天多一位客人"),1331,240,213,15,Lake);
        }
        else if(S.Leg==ELeg::Down)Salvage();
        else
        {
            Icon(Demon,1264,176,116);Label(TEXT("王座"),1346,144,131,20,Iris,0,true);
            Stat(Sword,8,1361,189);Stat(Guard,2,1450,189);
            Label(Early?TEXT("预计损血"):TEXT("剩余损血"),1227,244,111,15,Muted);
            if(!Early)Stat(Heart,S.Forecast(Way),1383,244,Pink);
        }
        if(Early)
        {
            for(int J=0;J<2;++J)
            {
                const double X=1332+106*J;
                Tile(X,224,99,39,Way==J?Coast:Deep,Way==J?Lake:Line,12);
                if(S.Chronicle && J==1 && !S.Restored){Mid(TEXT("未开放"),X,244,99,14,Muted);continue;}
                Mid(J?TEXT("下"):TEXT("上"),X+3,244,31,15,Way==J?Lake:Muted);
                Icon(Heart,X+48,244,24);Mid(Num(S.Forecast(J)),X+64,244,32,15,Paper);
            }
        }
        PathPreview(Way);
        RoomTarget(0,Choice,Way);RoomTarget(1,Choice,Way);
        const auto Foot=FStage::BridgePoint(S.Hero);
        auto Pt=Vault(Foot.X,Foot.Y,199);Pt.Y-=34;
        if(S.Chronicle)
        {
            // Keep the name and hit numbers beside the actor as they pass a sign.
            if(S.Hero.Y<-98 && FMath::Abs(S.Hero.X)<190)
            {
                Pt.X=Vault(0,Room(0).Y).X-196;
                Pt.Y=FMath::Max(Pt.Y+45.,224.);
            }
            else if(S.Hero.X>=425)
            {
                Pt.Y+=37.;
            }
            else if(S.Hero.X>151 && (S.FireSlot==2 || S.ExpectedFire==2))
            {
                Pt.X=Vault(293,0).X-176;Pt.Y+=43;
            }
            else if(S.Hero.X<-407 && (S.Effect>=0 || S.Orders[S.Index].Lied))Pt.X=417;
        }
        if(S.Leg!=ELeg::Down)
        {
            Tile(Pt.X-61,Pt.Y-22,122,41,Deep,Line,14);
            Label(A.Name,Pt.X-47,Pt.Y-4,61,14,White);Mid(Num(S.EnemyLife),Pt.X+17,Pt.Y-4,39,14,Pink);
            Bar(Pt.X-46,Pt.Y+10,92,S.EnemyLife/double(S.EnemyMax),Pink);
            if(S.HeroHitAge<1.3f)
            {
                int Hit=S.Leg==ELeg::Duel?S.KingDamage():(S.HasSpikes(S.Path)?5:0)+(S.SlimeAge<1.3f?S.SlimeDamage():0)+(S.ImpAge<1.3f?5:0)+(S.Fog==5||S.Fog==9?3:0);
                if(S.Chronicle)Hit=S.ContactHit;
                if(S.Chronicle)Tile(Pt.X-39,Pt.Y-68-29*S.HeroHitAge,78,39,Deep,0x713541,16);
                Mid(TEXT("-")+Num(Hit),Pt.X-46,Pt.Y-48-29*S.HeroHitAge,92,22,Pink);
            }
        }
        if(S.KingHitAge<1.4)Mid(TEXT("-")+Num(S.HeroDamage()),1247,314-S.KingHitAge*20,94,25,Pink);
        if(Early)
        {
            auto J=Vault(-305,0,31);
            Tile(J.X-64,J.Y+51,128,39,Deep,Way?Blue:Lake,14);
            Mid(Way?TEXT("走下路"):TEXT("走上路"),J.X-60,J.Y+71,120,15,Way?Blue:Lake);
        }
        // This short action prompt stays outside the playfield. The hand and route
        // provide the same clues as the text when the visitor is still deciding.
        int Art=A.Bait,Target=Spikes;
        FString Verb=TEXT("拖进尖刺房");
        if(Choice>=0)
        {
            Art=Choice;Target=-1;
            if(!S.CanPlace(Choice,0)&&!S.CanPlace(Choice,1))Verb=TEXT("暂无可用房间");
            else if(R>=0 && !S.CanPlace(Choice,R))Verb=TEXT("换个房间");
            else if(Choice==Slime)Verb=TEXT("伏击  -")+Num(S.SlimeDamage());
            else if(Choice==Imp)Verb=TEXT("伏击  -5    偷 2 金");
            else if(Choice==Mist)Verb=TEXT("迷雾  -3 · 5 秒");
            else if(Choice==Gold)Verb=TEXT("花 1 金引路");
            else Verb=TEXT("亮框可放");
        }
        else if(S.NoticeTime>0 && S.Notice==TEXT("已取回尚未触发的卡牌。")){Art=Gold;Target=-1;Verb=TEXT("已收回");}
        else if(P.ReturnAge<1.8){Art=P.ReturnItem;Target=-1;Verb=TEXT("已收回，未消耗");}
        else if(Early && !Way){Art=Spikes;Target=-1;Verb=TEXT("已引向上路");}
        else if(Early && S.Placed[0]){Art=A.Bait;Target=-1;Verb=TEXT("点房间收回诱饵");}
        else if(Early && !S.Qty[A.Bait]){Art=VisitorFace+S.Orders[S.Index].Role;Target=-1;Verb=TEXT("留意勇者喜好");}
        else if(!Early)
        {
            Target=-1;
            if(S.Leg==ELeg::Branch && (S.CanPlace(Slime,S.Path)||S.CanPlace(Mist,S.Path)))
            {Art=S.CanPlace(Slime,S.Path)?Slime:Mist;Verb=TEXT("现在可以伏击");}
            else if(S.Leg==ELeg::Duel){Art=Sword;Verb=TEXT("王座交战中");}
            else if(S.Leg==ELeg::Down){Art=S.Drops(WornSword)?WornSword:S.Drops(WornCoat)?WornCoat:Herb;
                Verb=Art==Herb?TEXT("可调制药水"):TEXT("明早可修复出售");}
            else if(S.Leg==ELeg::Room && S.Fog>0){Art=Mist;Verb=TEXT("迷雾生效中");}
            else {Art=Diadem;Verb=TEXT("勇者正前往王座");}
        }
        if(S.Qty[Slime] && Early && !Way && S.CanPlace(Slime,0) && Choice<0)
        {Art=Slime;Target=Spikes;Verb=TEXT("可追加伏击");}
        if(Choice<0 && Early && S.Retreat(Way)){Art=ChestArt;Target=Medal;Verb=TEXT("等他拿宝撤离");}
        if(Choice<0 && Early && S.Effect==Dizzy && S.Qty[Slime] && S.CanPlace(Slime,Way)){Art=Slime;Target=DizzyArt;Verb=TEXT("伏击触发眩晕");}
        if(Choice<0 && Early && S.Effect==Greed && !(S.Placed[Way]&1)){Art=Gold;Target=Greed;Verb=TEXT("金袋触发贪婪");}
        if(S.Escape){Art=ChestArt;Target=Medal;Verb=TEXT("回村发攻略");}
        if(S.Chronicle)QuestFeedback(Choice,Early,Way,Art,Target,Verb);
        RaidNotes();
        int N=0;for(int i=0;i<Count;i++)if(Goods[i].Bit && (S.Qty[i]||i==Gold||(i==Slime&&S.HasTrap)))++N;
        if(N<=7)
        {
            const double X=FMath::Max(30.,800.-N*75.5-243);
            PanelBox(X,761,220,111,0x735b83);
            if(Target>=0){Icon(Art,X+48,799,51);Arrow(float(X+109),798);Icon(Target,X+167,799,51);}
            else Icon(Art,X+110,799,53);
            Mid(Verb,X+7,849,206,15,Paper);
        }
        else
        {
            Icon(Art,135,803,49);Mid(Verb,29,851,217,15,Paper);
        }
        Hand(Choice);
    }
