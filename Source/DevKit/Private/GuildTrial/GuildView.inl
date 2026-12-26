// All HUD positions are in a letterboxed 1600 x 900 design space. The same
// viewport projection drives object tags, picking and the in-engine replay.
namespace GuildTrial
{
struct FPainter
{
    FPlay& P;
    FSession& S;
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int32 Z;
    const double U;
    const FVector2D Origin;
    TSharedRef<FSlateFontMeasure> Measure;
    FPainter(FPlay& In,const FGeometry& Geo,FSlateWindowElementList& List,int32 Layer)
        :P(In),S(In.Game()),G(Geo),Out(List),Z(Layer),
        U(FPlay::Scale(G.GetLocalSize())),Origin(FPlay::Offset(G.GetLocalSize())),
        Measure(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()) {}
    static constexpr uint32 Paper=0xffefd3, White=0xfffbf4, Text=0xe3dce6, Muted=0xbdb8c6, Fade=0x9994aa,
        Sun=0xffc379, Honey=0xf4a655, Lake=0x70e4cc, Blue=0x9bc8ff, Iris=0xc6b3ff, Pink=0xff8982,
        Bg=0x141522, Deep=0x10111a, Panel=0x20212f, Line=0x414052, Slate=0x2e2e40, Coast=0x193c40,
        Grape=0x393052, Toast=0x53382b;
    static FLinearColor C(uint32 Value,float Alpha=1.f)
    {
        FLinearColor V=FLinearColor::FromSRGBColor(FColor(Value>>16,(Value>>8)&255,Value&255));
        V.A=Alpha;return V;
    }
    FPaintGeometry Area(double X,double Y,double W,double H) const
    {
        return G.ToPaintGeometry(FVector2f(W*U,H*U),FSlateLayoutTransform(FVector2f(Origin.X+X*U,Origin.Y+Y*U)));
    }
    void Box(double X,double Y,double W,double H,uint32 Color,float Alpha=1.f,double Round=0.)
    {
        if (W<.1 || H<.1)return;
        const FSlateRoundedBoxBrush R(FLinearColor::White,float(Round*U));
        const FSlateBrush* Brush=Round>0?static_cast<const FSlateBrush*>(&R):FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(Out,++Z,Area(X,Y,W,H),Brush,ESlateDrawEffect::None,C(Color,Alpha));
    }
    void Tile(double X,double Y,double W,double H,uint32 Fill,uint32 Rim,double R=8,float Alpha=1.f)
    {
        Box(X,Y,W,H,Rim,Alpha,R);Box(X+1.3,Y+1.3,W-2.6,H-2.6,Fill,Alpha,R-1);
    }
    void Label(const FString& Str,double X,double MidY,double W,double Size=16,
               uint32 Color=Text,int Align=0,bool Bold=false)
    {
        if (Str.IsEmpty()) return;
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",FMath::Max(7,FMath::RoundToInt(Size*U)));
        FVector2D Extent=Measure->Measure(FStringView(Str),Font);
        if (Extent.X>W*U && W>0)
        {
            Font.Size=FMath::Max(6,FMath::FloorToInt(Font.Size*W*U/Extent.X));
            Extent=Measure->Measure(FStringView(Str),Font);
        }
        if (Align==1) X+=(W-Extent.X/U)*.5;
        if (Align==2) X+=W-Extent.X/U;
        FSlateDrawElement::MakeText(Out,++Z,Area(X,MidY-Extent.Y/(2*U),Extent.X/U+8,Extent.Y/U+4),Str,
            Font,ESlateDrawEffect::None,C(Color));
    }
    void Mid(const FString& Str,double X,double Y,double W,double Size=15,uint32 Color=Paper)
    {
        Label(Str,X,Y,W,Size,Color,1,true);
    }
    void Stroke(TArray<FVector2f> V,uint32 Color,float Thickness)
    {
        for (auto& A:V) A=FVector2f(Origin.X+A.X*U,Origin.Y+A.Y*U);
        FSlateDrawElement::MakeLines(Out,++Z,G.ToPaintGeometry(),MoveTemp(V),ESlateDrawEffect::None,
            C(Color),true,Thickness*U);
    }
    void Crown(float X,float Y,uint32 Color)
    {
        Stroke({{X-16,Y-8},{X-9,Y},{X,Y-12},{X+9,Y},{X+16,Y-8},{X+12,Y+8},{X-12,Y+8},{X-16,Y-8}},Color,2.8f);
        Stroke({{X-10,Y+13},{X+10,Y+13}},Color,2.6f);
    }
    void Bar(double X,double Y,double W,double Fraction,uint32 Color,double Height=5.)
    {
        Box(X,Y,W,Height,Deep,1,3);Box(X,Y,W*FMath::Clamp(Fraction,0.,1.),Height,Color,1,3);
    }
    bool AreaHit(ECmd Cmd,double X,double Y,double W,double H)
    {
        if (Cmd==ECmd::None)return false;
        auto& Spot=P.Buttons.Add_GetRef({Cmd,{X,Y},{X+W,Y+H}});
        return Spot.Contains(P.Cursor);
    }
    void Btn(ECmd Cmd,const FString& Title,double X,double Y,double W,double H,
        uint32 Accent=Paper,bool Selected=false,bool Enabled=true,double Size=15)
    {
        const bool Hover=Enabled && AreaHit(Cmd,X,Y,W,H);
        const uint32 StrokeColor=!Enabled?0x383847:Hover?White:Selected?Accent:Line;
        uint32 Fill=!Enabled?0x252633:Selected?Accent:Hover?0x494257:Slate;
        if (Selected && Hover) Fill=White;
        Tile(X,Y,W,H,Fill,StrokeColor,7);
        Mid(Title,X+9,Y+H/2.-1,W-18,Size,!Enabled?Fade:Selected?Deep:Accent);
    }
    void Header()
    {
        const uint32 Hue=S.Inn()?Sun:Iris;
        Tile(38,25,366,62,Bg,Line,16,.97f);
        Crown(74,54,Hue);
        Label(S.Inn()?TEXT("村庄酒馆"):TEXT("魔王城"),108,54,116,19,Paper,0,true);
        Box(228,41,1.4,30,Line);
        FString Chapter=S.Inn()?TEXT("卧底开张"):S.Stage==EStage::Rescue?TEXT("战后"):S.Stage==EStage::Plan?
            TEXT("重新布防"):S.Fighting()?(S.ReturnRaid?TEXT("故人重返"):TEXT("先遣队来袭")):TEXT("初次布防");
        Mid(Chapter,235,54,159,16,Hue);
        if (P.Overlay==ECmd::Pause)return;
        if (S.Inn() || S.Stage==EStage::Plan)
        {
            Tile(421,30,264,52,Bg,Line,12);
            Label(FString::Printf(TEXT("%d 金"),S.Gold),439,55,83,17,Sun,0,true);
            if (S.Inn()) Label(FString::Printf(TEXT("麦酒   %d 杯"),S.Beer),524,55,151,16,Paper,1,true);
            else Label(FString::Printf(TEXT("灵魂精华  %d"),S.Essence),524,55,151,16,Iris,1,true);
        }
        if (S.Fighting())
        {
            const TCHAR* PaceText=P.Pace==0?TEXT("慢放  0.5 ×"):P.Pace==1?TEXT("常速  1 ×"):TEXT("快进  2 ×");
            Btn(ECmd::Pace,PaceText,1090,30,142,52,P.Pace==1?Paper:Lake,P.Pace!=1);
        }
        Btn(ECmd::Journal,TEXT("回看   F1"),1246,30,135,52,Paper);
        Btn(ECmd::Pause,TEXT("暂停   空格"),1393,30,161,52,Paper);
    }
    void Face(int Role,double X,double Y,double D)
    {
        if(const FSlateBrush* Shot=P.Set.Faces.Get(P.Set.Figures[Role].Look))
            FSlateDrawElement::MakeBox(Out,++Z,Area(X,Y,D,D),Shot,ESlateDrawEffect::None,FLinearColor::White);
    }
    void Chip(FVector2D At,const FString& Str,double W,uint32 Hue,ECmd Cmd=ECmd::None,bool Hot=false,double H=40,int Role=INDEX_NONE)
    {
        const double X=At.X-W*.5,Y=At.Y-H*.5;
        const bool Hover=AreaHit(Cmd,X-4,Y-5,W+8,H+10);
        const uint32 Edge=Hover?White:Hue;
        Box(X+2,Y+4,W,H,Deep,.52f,11);
        Tile(X,Y,W,H,Hot?Edge:Bg,Edge,11);
        const double Inset=Role!=INDEX_NONE?H-6.:0.;
        if(Role!=INDEX_NONE)Face(Role,X+5,Y+4,H-8);
        Mid(Str,X+8+Inset,At.Y-1,W-16-Inset,15,Hot?Deep:Edge);
    }
    void PointDown(FVector2D Pos,uint32 Hue)
    {
        const float X=Pos.X,Y=Pos.Y+4.*FMath::Sin(S.Played*3.f);
        Stroke({{X-10,Y},{X,Y+8},{X+10,Y}},Deep,7);
        Stroke({{X-10,Y},{X,Y+8},{X+10,Y}},Hue,3.4f);
    }
    FVector2D Board(double X,double Y,double Height=3) const {return P.Project(P.Set.RoomPoint(X,Y,Height));}
    void Task(ECmd Cmd,FVector2D Pos,const FString& Title,double W,uint32 Color=Sun)
    {
        AreaHit(Cmd,Pos.X-102,Pos.Y-58,204,137);
        Chip(Pos+FVector2D(0,-129),Title,W,Color,Cmd,true,48);
        PointDown(Pos+FVector2D(0,-91),Color);
    }
    void Card(const FString& Title,const FString& L1,const FString& L2,uint32 Color=Sun,double Width=805)
    {
        Box(111,735,1378,145,0x080914,.6f,21);
        Tile(109,728,1382,146,0x191926,Line,20,.99f);
        Box(109,759,5,81,Color,1,3);
        Label(Title,145,761,Width,21,Color,0,true);
        Label(L1,145,805,Width,16.5,Paper);
        Label(L2,145,842,Width,15.5,Muted);
    }
    void MainButton(ECmd Cmd,const FString& Title,uint32 Color=Sun,bool Active=true)
    {
        Btn(Cmd,Title,1121,767,325,68,Color,true,Active,18);
    }
    void Invader(const FInvader& H)
    {
        if (!H.Visible())return;
        const auto W=FStage::Sample(H);
        const auto At=Board(W.P.X,W.P.Y);
        auto Anchor=Board(W.P.X,W.P.Y,224.);
        Anchor.Y=FMath::Max(177.,Anchor.Y-62.);
        if (H.Detour && W.P.Y>MainY+142) Anchor.X-=73;
        const uint32 Hue=H.Role==Knight?Sun:H.Role==Raider?Lake:Iris;
        const bool Double=S.Heroes[0].AtSeat() && S.Heroes[1].AtSeat();
        if (Double && H.Role!=Knight)Anchor={At.X-93,At.Y+85};
        else if (H.Role!=Knight && H.Leg==ELeg::Advance && S.Heroes[0].AtSeat())
            Anchor={At.X-93,At.Y+90};
        else if (H.AtSeat()) Anchor.X-=32;
        if (H.Leg==ELeg::Down && !(H.DiedAt==ELeg::Siege && H.Role!=Knight))Anchor.Y=FMath::Max(182.,At.Y-146);
        const bool Words=S.Played<H.SaidUntil;
        FString Trait;
        if (H.Role==Mage && (H.Leg==ELeg::Flee || H.Morale==0)) Trait=TEXT("逃跑");
        else if (H.AtSeat() && S.Blind>0) Trait=TEXT("致盲");
        else if (H.Role==Mage) Trait=FString::Printf(TEXT("畏毒 · 胆量 %d"),H.Morale);
        else if (H.Role==Raider) Trait=H.Detour?TEXT("追金币"):TEXT("贪财");
        else if (S.ReturnRaid && H.Leg<=ELeg::ToRoom) Trait=TEXT("记得火房");
        else if (S.Remembered && !S.ReturnRaid && H.Leg==ELeg::Room) Trait=TEXT("记住了");
        if (H.Leg==ELeg::Down)Trait=TEXT("倒下");
        const double Wd=Trait.IsEmpty()?182.:(H.Role==Mage?282.:246.);
        const double L=Anchor.X-Wd*.5;
        Tile(L,Anchor.Y-25,Wd,49,Bg,Hue,10);
        const FString Name=FString(Who(H.Role))+(Trait.IsEmpty()?TEXT(""):TEXT("  ·  "))+Trait;
        Face(H.Role,L+6,Anchor.Y-21,29.);
        Label(Name,L+39,Anchor.Y-6,Wd-112,13.5,Hue,0,true);
        Box(L+Wd-67,Anchor.Y-16,1,21,Line);
        Label(FString::Printf(TEXT("%d 血"),H.HP),L+Wd-62,Anchor.Y-6,52,14,White,2,true);
        Bar(L+11,Anchor.Y+11,Wd-22,double(H.HP)/H.MaxHP,Hue);
        if (Words)
        {
            const double Shift=Anchor.Y>At.Y?50.:-52.;
            Chip({Anchor.X,Anchor.Y+Shift},H.Words,244,Paper,ECmd::None,true,38);
        }
        if (H.Damage>0 && S.Played-H.Impact<2.3f)
        {
            const double FadeOut=(S.Played-H.Impact)/2.3;
            const double X=At.X-89;
            const double Y=At.Y-40-49*FadeOut;
            Tile(X-33,Y-17,66,34,0x601f31,0xff9d92,8);
            Mid(FString::Printf(TEXT("−%d"),H.Damage),X-29,Y-1,58,16,White);
        }
    }
    void Battlefield()
    {
        const auto Entrance=Board(DoorX,MainY), Room=Board(RoomX,MainY), Lair=Board(RoomX,SideY);
        const auto Seat=Board(ThroneX,MainY);
        const bool Prep=S.Stage<=EStage::Ready;
        if (S.Stage==EStage::Ruin)Task(ECmd::Fix,Room,TEXT("修复破损房间"),204);
        else if (S.Stage==EStage::Empty)Task(ECmd::Fire,Room,TEXT("放置火焰陷阱"),209);
        else if (S.Stage==EStage::Lit)Task(ECmd::Guard,Lair,TEXT("放下史莱姆守卫"),227,Lake);
        if (Prep || S.Stage==EStage::Plan)
        {
            if (S.CanOpen())
                Task(ECmd::Open,Entrance,TEXT("敲钟迎敌"),166);
            else Chip(Entrance+FVector2D(0,95),TEXT("城门"),89,Blue);
            Chip(Seat+FVector2D(0,104),TEXT("魔王的王座"),154,Iris);
            if (S.Stage==EStage::Plan)
            {
                if(S.Guests[Knight].Spoke)
                {
                    auto Ghost=Room+FVector2D(0,-150);
                    Chip(Ghost,TEXT("雷克的记忆   ·   火房"),240,Sun);
                    for(int i=0;i<4;i++)Box(Ghost.X-1,Ghost.Y+23+i*11,2,6,Sun,.7f);
                }
                if (S.CanChange())
                {
                    AreaHit(ECmd::Remodel,Room.X-111,Room.Y-65,222,141);
                    Chip(Room+FVector2D(0,92),S.Gas?TEXT("毒气房  ·  撤销改建"):TEXT("火房  ·  改为毒气房"),226,
                        S.Gas?Lake:Sun,ECmd::Remodel,!S.Gas);
                }
                else Chip(Room+FVector2D(0,94),TEXT("火焰房  −12"),149,Sun);
                if(S.Gas)Chip(Board(HallX,MainY)+FVector2D(0,94),TEXT("搬来的火房  −12"),187,Sun);
            }
            else if (S.Stage>=EStage::Lit)Chip(Room+FVector2D(0,94),TEXT("火焰房  −12"),150,Sun);
            if (S.Stage==EStage::Ready) Chip(Lair+FVector2D(0,80),TEXT("史莱姆守卫"),154,Lake);
        }
        if (S.Stage==EStage::Rescue)
        {
            Task(ECmd::Portal,Entrance,TEXT("穿过传送门"),191,Lake);
            Chip(Room+FVector2D(0,96),TEXT("雷克记住了这里"),203,Sun);
        }
        if (S.Fighting())
        {
            if (S.CanBait())
            {
                AreaHit(ECmd::Bait,Lair.X-112,Lair.Y-68,224,145);
                Chip(Lair+FVector2D(0,88),TEXT("把金袋扔到这里"),203,Lake,ECmd::Bait,true);
            }
            else if(!S.ReturnRaid && S.Heroes[1].Detour && S.Heroes[1].Leg==ELeg::Room)
                Chip(Lair+FVector2D(50,82),FString::Printf(TEXT("守卫   %d 血"),S.GuardHP),142,Lake);
            const bool OffPath=!S.ReturnRaid && S.Heroes[1].Detour && S.Heroes[1].Visible();
            if (!OffPath)Chip((S.Gas?Board(HallX,MainY):Room)+FVector2D(0,92),TEXT("火焰  −12"),129,Sun);
            if (S.Gas)Chip(Room+FVector2D(0,92),TEXT("毒气  −8"),124,Lake);
            const double X=Seat.X+100;
            Tile(X-110,Seat.Y+110,242,85,Bg,S.Played-S.KingHit<1.4f?Pink:Line,13);
            Label(FString::Printf(TEXT("魔王    %d / %d"),S.Life,S.MaxLife),X-92,Seat.Y+128,205,16,Paper,0,true);
            Bar(X-92,Seat.Y+146,204,double(S.Life)/S.MaxLife,Pink,7);
            Label(S.Shield?FString::Printf(TEXT("石像鬼还能挡 %d 击"),S.Shield):FString(TEXT("石像鬼已碎")),X-92,Seat.Y+174,205,14,Muted);
            for(const auto& H:S.Heroes)Invader(H);
        }
    }
    void CastleCard()
    {
        switch (S.Stage)
        {
        case EStage::Ruin:
            Card(TEXT("今天起，你是魔王了"),TEXT("溜号救了你一命。你回到城里，满地废墟，只剩一颗恶魔之心。"),
                TEXT("点亮起的破损房间，先把路修好。准备好之前，不会有人进城。"),Sun);
            MainButton(ECmd::Fix,TEXT("修复房间"));break;
        case EStage::Empty:
            Card(TEXT("这间空房正好挡在门口"),TEXT("勇者会从左边的城门走向右边的王座。空房拦不住他们。"),
                TEXT("放上火焰陷阱，经过这里的勇者就会损失 12 点生命。"));
            MainButton(ECmd::Fire,TEXT("放置火焰陷阱"));break;
        case EStage::Lit:
            Card(TEXT("中路有火了，下路留给守卫"),TEXT("点下面的空房放一只史莱姆。有人闯进去，它就会自己迎战。"),
                TEXT("等贪财的战士出现，还能用金袋把他引下去。"),Lake);
            MainButton(ECmd::Guard,TEXT("放下史莱姆守卫"),Lake);break;
        case EStage::Ready:
            Card(TEXT("沿着金色虚线看一遍"),TEXT("骑士会走中路。先看他怎么经过火房，不用指挥他走。"),
                TEXT("按空格暂停，指向人物和房间看说明。按 F1 可以回看记录。"));
            MainButton(ECmd::Open,TEXT("准备好了，敲钟"));break;
        case EStage::Rescue:
            Card(TEXT("牧师救走了骑士雷克"),TEXT("他记住了火房的位置。穿过传送门，到村里的酒馆听听他的打算。"),
                TEXT("捡到旧锁甲、铁剑和 2 份灵魂精华。精华可以用来改建房间。"),Lake);
            MainButton(ECmd::Portal,TEXT("前往村庄酒馆"),Lake);break;
        case EStage::Plan:
        {
            const bool A=S.Guests[Knight].Spoke;
            const FString Effect=!A?TEXT("回村听听雷克的打算。你离开时，店里的客人会一直等你。"):
                S.Gas?TEXT("原来的位置换成了毒气房，火房往右挪了一间。点毒气房可以撤销并退回花费。"):
                      TEXT("点火房，花 3 金和 1 份精华改成毒气房。原来的火房会往右挪一间。");
            Card(!A?TEXT("先摸清勇者的打算"):S.Gas?TEXT("雷克还以为这里会喷火"):TEXT("保留火房，还是利用他的记忆？"),Effect,
                !S.AllServed()?TEXT("还有客人没招待完。回到酒馆可以接着聊。"):
                S.Guests[Mage].Sold==EOffer::Tainted?TEXT("芙蕾喝了苦苔酒，再遇毒气就会逃。准备好再敲钟。"):
                TEXT("芙蕾喝的是普通酒。毒气会吓到她，但她还能继续前进。"),Iris,830);
            if (S.CanOpen())
            {
                Btn(ECmd::Portal,TEXT("回酒馆"),1022,770,156,64,Paper);
                Btn(ECmd::Open,TEXT("敲钟迎敌"),1193,770,250,64,Sun,true,true,18);
            }
            else MainButton(ECmd::Portal,TEXT("回酒馆"),Lake);
            break;
        }
        case EStage::Raid:
            if(S.CanBait())
            {
                Card(TEXT("阿洛只顾着找金币"),TEXT("点下路的守卫房，花 1 金让他绕路。不扔金袋，他会跟着雷克走。"),
                    TEXT("绿条消失前都能扔。按 1 慢放，可以多看一会儿。"),Lake);
                MainButton(ECmd::Bait,TEXT("扔金袋   Q"),Lake);
                Bar(1122,848,322,1.-S.Heroes[1].Progress(),Lake,6);
            }
            else if (S.Siege())
            {
                const FString Status=S.Blind>0?FString::Printf(TEXT("致盲还剩 %.0f 秒。勇者的攻击会落空，魔王继续还击。"),FMath::CeilToDouble(S.Blind)):
                    S.CanBlind()?TEXT("魔王会自动迎战。撒石灰能让王座前的勇者打空 10 秒。"):
                    TEXT("等石灰准备好就能再次使用。魔王仍会自己迎战。");
                Card(S.Blind>0?TEXT("王座前的勇者看不见了"):TEXT("守住王座"),Status,S.News,Iris);
                MainButton(ECmd::Blind,S.CanBlind()?FString(TEXT("撒石灰   Q")):
                    FString::Printf(TEXT("石灰还需 %d 秒"),FMath::CeilToInt(S.RechargeLeft)),Iris,S.CanBlind());
            }
            else
            {
                FString T=TEXT("骑士正在抄近路");
                FString Hint=TEXT("火房会自动触发。你可以按 1 慢放，按 2 恢复常速，按 3 加速。");
                if (S.ReturnRaid)
                {
                    T=S.Tricked?TEXT("糖水没能挡住火焰"):S.Resisted?TEXT("货真价实的火抗药"):S.Fooled?
                        TEXT("雷克上了旧情报的当"):TEXT("雷克带着你的药回来了");
                    Hint=TEXT("看看客人怎么用你卖的东西。每次反应都能按 F1 回看。");
                    if (S.Heroes[1].Leg==ELeg::Flee)T=TEXT("法师正在原路逃走");
                }
                else if (S.Lured){T=TEXT("金币把战士引去了下路");Hint=TEXT("史莱姆会自己拦人。骑士还在中路，到了王座前再出手。");}
                else if (S.Remembered){T=TEXT("雷克记住了火房的位置");Hint=TEXT("他把这次吃的亏记在心里。等他回到村里，听听他的打算。");}
                if (S.Heroes[0].HP==0)T=TEXT("骑士倒下了");
                Card(T,S.News,Hint,Paper,1288);
            }
            break;
        default:break;
        }
    }
    static ECmd SpeakTo(int32 Role)
    {
        return Role==Local?ECmd::Villager:Role==Knight?ECmd::Knight:ECmd::Wizard;
    }
    void Tavern()
    {
        if (!S.Busy() && P.Overlay!=ECmd::Pause)Btn(ECmd::Portal,TEXT("回魔王城"),1063,30,166,52,Iris);
        const auto TapAt=P.Project(P.Set.InnPoint(Tap,91));
        if (S.CanBrew())
        {
            AreaHit(ECmd::Barrel,TapAt.X-91,TapAt.Y-64,180,151);
            Chip(TapAt+FVector2D(0,-95),TEXT("酒桶   ·   接酒"),184,Sun,ECmd::Barrel,true,46);
            PointDown(TapAt+FVector2D(0,-56),Sun);
        }
        for(int i:{int(Local),int(Knight),int(Mage)})
        {
            const auto& Guest=S.Guests[i];
            if (!Guest.Ready(S.LocalTime))continue;
            const auto Feet=P.Project(P.Set.InnPoint(FStage::GuestPlace(i),3));
            const bool Chosen=S.Talking==i;
            const uint32 Hue=i==Local?Sun:i==Knight?Sun:Iris;
            const auto Cmd=S.Busy()?ECmd::None:SpeakTo(i);
            AreaHit(Cmd,Feet.X-61,Feet.Y-129,122,147);
            FString Tag=Who(i);
            if (i==Local) Tag+=TEXT("  ·  点单");
            else if (i==Knight) Tag+=Guest.Spoke?TEXT("  ·  记得火房"):TEXT("  ·  复活");
            else Tag+=Guest.Spoke?TEXT("  ·  畏毒"):TEXT("  ·  搭话");
            Chip(Feet+FVector2D(0,44),Tag,214,Hue,Cmd,Chosen || (S.Talking<0 && i==Local),40,i);
            if (!Chosen && S.Talking<0)PointDown(Feet+FVector2D(0,-154),Hue);
        }
        if (S.LocalTime-S.Paid<3.4f)
            Chip(P.Project(P.Set.InnPoint({FStage::GuestPlace(S.LastCustomer).X,4},200)),
                FString::Printf(TEXT("收下 %d 金"),S.PaidFor(S.LastCustomer)),148,Sun,ECmd::None,true);
        if (S.Busy())
        {
            const bool Brew=S.Job==EJob::Brew;
            const FString Title=!S.Route.IsEmpty()?(Brew?TEXT("去酒桶边"):TEXT("走向客人")):
                Brew?FString(TEXT("正在接酒")):FString(TEXT("正在交付"))+Goods(S.Cart);
            Card(Title,Brew?TEXT("接好两杯。一杯现在卖，另一杯留给下一位客人。"):
                TEXT("走到客人面前才交货收钱。"),TEXT("途中按 WASD 或取消可以停下，货和钱都不会少。"));
            MainButton(ECmd::Cancel,TEXT("取消操作"),Paper);
            if (S.Route.IsEmpty())Bar(147,859,680,S.Work/FPlay::Duration(S.Job),Sun,6);
        }
        else if (S.Talking==Local)
        {
            Card(TEXT("柯林     来杯麦酒，忙了一早上啦！"),
                !S.Beer?TEXT("还没有现成的酒。点左上方的酒桶，看板娘会自动走过去接酒。"):
                        TEXT("两杯麦酒已经接好。点交付，走到柜台后就能收钱。"),
                TEXT("一杯卖 3 金，够给魔王城改建一间房。"));
            if(S.Beer) MainButton(ECmd::Serve,TEXT("交付麦酒   +3 金"));
            else MainButton(ECmd::Barrel,TEXT("去酒桶接酒"));
        }
        else if (S.Talking>=0)
        {
            const bool IsKnight=S.Talking==Knight;
            const EOffer Good=IsKnight?EOffer::Elixir:EOffer::Beer, Bad=IsKnight?EOffer::Syrup:EOffer::Tainted;
            const auto Active=IsKnight?Sun:Iris;
            Card(IsKnight?TEXT("雷克     这回可别再把我烧焦了。"):TEXT("芙蕾     我最怕毒，连苦味都闻不得。"),
                IsKnight?TEXT("第二排第二间有火，我记得！给我一瓶火抗药，我还走近路。"):
                    TEXT("她的胆量只有 2 点。苦苔酒和毒气房各吓掉 1 点，归零就逃跑。"),
                IsKnight?TEXT("真药能免去 12 点火焰伤害。假药是糖水，喝了照样挨烧。"):
                    TEXT("普通麦酒不会影响她。苦苔酒会让她中毒，胆量减半。"),Active,709);
            Btn(IsKnight?ECmd::Potion:ECmd::Ale,Goods(Good),891,762,168,55,Paper,S.Cart==Good);
            Btn(IsKnight?ECmd::Fake:ECmd::Bitter,Goods(Bad),1071,762,168,55,Active,S.Cart==Bad);
            Btn(ECmd::Serve,S.Cart==EOffer::None?TEXT("先选货"):FString::Printf(TEXT("交付   +%d 金"),S.PaidFor(S.Talking)),
                1254,762,194,55,Lake,true,S.CanServe(),16);
            Label(TEXT("交付前可以改选，按 Esc 收起。"),892,842,554,14,Muted);
        }
        else if (S.AllServed())
        {
            Card(TEXT("客人出门了，回城布防"),FString::Printf(TEXT("雷克带着%s，还记得旧火房。芙蕾喝了%s。"),
                Goods(S.Guests[Knight].Sold),Goods(S.Guests[Mage].Sold)),
                TEXT("回城后可以改动房间。只有你敲响城门钟，他们才会出发。"),Lake);
            MainButton(ECmd::Portal,TEXT("回城布防"),Lake);
        }
        else if (!S.Guests[Local].Served)
        {
            Card(TEXT("借条围裙，先做一笔生意"),TEXT("传送门开在酒馆后厨。老板吓跑了，你系上围裙，成了工会看板娘。"),
                TEXT("等村民走到柜台，右键点他听听要什么。可以用 WASD 或点击地面移动，客人会等你。"),Sun,1290);
        }
        else Card(TEXT("听听客人怎么说"),S.News,
            TEXT("右键点客人，听过再选要卖的东西。你可以随时回城看一眼，客人不会离开。"),Sun,1290);
    }
    void Dim()
    {
        Box(-Origin.X/U,-Origin.Y/U,1600+2*Origin.X/U,900+2*Origin.Y/U,0x090810,.71f);
    }
    void Results()
    {
        P.Buttons.Reset();
        Dim();
        const bool Won=S.Stage==EStage::Win;
        Tile(281,149,1038,598,Bg,Line,28);
        Crown(341,211,Won?Sun:Pink);
        Label(Won?TEXT("王座守住了"):TEXT("恶魔之心熄灭了"),388,209,540,26,Won?Sun:Pink,0,true);
        Label(FString::Printf(TEXT("魔王生命   %d / %d"),S.Life,S.MaxLife),955,210,312,18,Paper,2,true);
        Box(330,259,938,1,Line);
        auto Story=[&](int Y,const TCHAR* Title,const FString& Why,uint32 Hue)
        {
            Label(Title,334,Y,178,18,Hue,0,true);
            Label(Why,524,Y,742,16.5,Paper);
        };
        if (S.ReturnRaid)
        {
            Story(311,TEXT("骑士的记忆"),S.Fooled?TEXT("他按旧记忆走了近路，在原来的火房中了毒。"):TEXT("火房没挪，雷克猜对了路线。"),Sun);
            Story(381,TEXT("酒馆的药水"),S.Tricked?TEXT("糖水没能防火。雷克多挨了 12 点火焰伤害。"):
                S.Resisted?TEXT("真火抗药挡住了火焰，雷克保住 12 点生命。"):TEXT("骑士还没来得及试药。"),Sun);
            Story(451,TEXT("法师的胆量"),S.Fled?TEXT("苦苔酒加上毒气吓跑了她。她回村报信，威胁 +10。"):
                S.Guests[Mage].Sold==EOffer::Beer?TEXT("喝了普通麦酒，她还有胆量往前走。"):TEXT("只喝苦苔酒还不够，芙蕾继续进攻。"),Iris);
        }
        else Story(348,TEXT("守城提示"),TEXT("把阿洛引向史莱姆，再在王座厅撒石灰拖住骑士。"),Sun);
        Box(330,497,938,1,Line);
        Label(FString::Printf(TEXT("击败 %d 人      灵魂精华剩 %d 份      撒石灰躲过 %d 击      威胁 %d"),S.Deaths,S.Essence,S.Misses,S.Threat),
            335,549,940,16,Lake,1,true);
        if (S.SavedCount>0)Btn(ECmd::Retry,TEXT("从酒馆换个卖法"),332,618,284,67,Sun,true,true,17);
        Btn(ECmd::Restart,TEXT("重新开始"),630,618,211,67);
        Btn(ECmd::Journal,TEXT("回看记录"),855,618,207,67);
        Btn(ECmd::Quit,TEXT("退出"),1075,618,193,67,Muted);
    }
    // During a pause the board stays legible. Point at an actual model to see
    // its rules here, without covering it or changing the player's selection.
    void Explain()
    {
        if (P.Overlay!=ECmd::Pause)return;
        auto Near=[&](FVector2D Foot,double W,double Up,double Down)
        {
            const auto D=P.Cursor-Foot;
            return FMath::Abs(D.X)<W && D.Y>=-Up && D.Y<=Down;
        };
        auto Info=[&](const FString& Title,const FString& Why)
        {
            Card(Title,Why,TEXT("已暂停。指向别的人或房间查看说明，按空格继续。"),Lake,1279);
        };
        if (S.Inn())
        {
            for(int i:{int(Local),int(Knight),int(Mage)})
            {
                if(!S.Guests[i].Ready(S.LocalTime) || !Near(P.Project(P.Set.InnPoint(FStage::GuestPlace(i))),93,151,62))continue;
                if (!S.Guests[i].Spoke)Info(Who(i),TEXT("右键和客人说话。你可以慢慢听，不用担心超时。"));
                else if(i==Knight)Info(Who(i),TEXT("他记得原来那间火房。有药就敢走近路，哪怕你把火房搬走了。"));
                else if(i==Mage)Info(Who(i),TEXT("芙蕾有 2 点胆量。苦苔酒和毒气各吓掉 1 点，归零就沿原路逃走。"));
                else Info(Who(i),TEXT("第一笔生意。他只要一杯麦酒，送到柜台后付 3 金。"));
                return;
            }
            if (Near(P.Project(P.Set.InnPoint(Tap,91)),105,112,101))
                Info(TEXT("麦酒桶"),TEXT("接好柯林的单后，点酒桶能一次接两杯。交付后才会扣掉一杯。"));
            else if(Near(P.Project(P.Set.InnPoint(S.Position)),70,135,38))
                Info(TEXT("看板娘"),TEXT("点地面移动，交付时自动走到客人面前。按 WASD 可以随时接管移动。"));
            return;
        }
        for(const auto& H:S.Heroes)
        {
            if (!H.Visible())continue;
            const auto W=FStage::Sample(H);
            if (!Near(Board(W.P.X,W.P.Y),70,194,28))continue;
            const auto Name=FString::Printf(TEXT("%s    生命 %d / %d"),Who(H.Role),H.HP,H.MaxHP);
            if(H.Leg==ELeg::Down)Info(Name,TEXT("倒下的勇者会留下 1 份灵魂精华和一件装备。"));
            else if(H.AtSeat() && S.Blind>0)Info(Name,TEXT("石灰进了眼睛，他的攻击会落空。魔王和石像鬼不会受到这次伤害。"));
            else if(H.Role==Knight)Info(Name,S.Remembered?TEXT("他记得第二排第二间原来有火。你改建房间不会改变他的记忆。"):
                TEXT("重甲骑士认准了近路。金袋对他没用。"));
            else if(H.Role==Raider)Info(Name,H.Detour?TEXT("阿洛去捡金袋，史莱姆会拦住他。"):TEXT("听见钱响就会改道。必须趁他还在门口扔出金袋。"));
            else Info(Name,TEXT("生命耗尽会倒下，胆量耗尽会逃走。成功逃跑会让城堡威胁增加 10 点。"));
            return;
        }
        if(Near(Board(ThroneX,MainY),170,206,203))
            Info(TEXT("王座和石像鬼"),TEXT("魔王自动攻击。石像鬼每次守城能挡两击，每挡一次反伤 1 点。魔王生命归零就输了。"));
        else if (Near(Board(RoomX,SideY),128,77,110))
            Info(TEXT("下路守卫房"),S.Stage>=EStage::Ready?TEXT("史莱姆只攻击走进这间房的勇者。把贪财的战士引过来，它会自动迎战。"):
                TEXT("这里是另一条通往王座的路，可以放一名守卫。"));
        else if (S.Gas && Near(Board(RoomX,MainY),121,142,95))
            Info(TEXT("毒气房"),TEXT("法师先失去 1 点胆量。胆量归零会立刻逃走，继续通过的人损失 8 点生命。"));
        else if(Near(Board(S.Gas?HallX:RoomX,MainY),134,153,95))
            Info(S.Stage<EStage::Lit?TEXT("第二排第二间"):TEXT("火焰陷阱"),S.Stage<EStage::Lit?
                TEXT("先修复，再放陷阱。勇者会经过这里。"):TEXT("经过火房会损失 12 点生命。只有真火抗药能挡住它。"));
        else if (Near(Board(DoorX,MainY),112,198,87))
            Info(TEXT("城门"),TEXT("点敲钟才会迎敌。亮起的虚线指明了勇者打算走的路线。"));
    }
    void OverlayUI()
    {
        P.Buttons.Reset();
        if (P.Overlay==ECmd::Pause)
        {
            Tile(490,23,1064,66,Bg,Line,13);
            Mid(TEXT("已暂停"),506,55,123,17,Sun);
            Chip({800,119},TEXT("指向人物或房间，查看作用"),364,Lake);
            Explain();
            Btn(ECmd::Resume,TEXT("继续   空格"),643,31,194,50,Sun,true);
            Btn(ECmd::Journal,TEXT("回看记录"),849,31,171,50);
            Btn(ECmd::Sound,P.Sound?TEXT("音效  开"):TEXT("音效  关"),1032,31,157,50);
            Btn(ECmd::Restart,TEXT("重新开始"),1201,31,168,50);
            Btn(ECmd::Quit,TEXT("退出"),1381,31,161,50,Muted);
            return;
        }
        Dim();
        if (P.Overlay==ECmd::Journal)
        {
            Tile(239,93,1122,714,Bg,Line,24);
            Crown(300,152,Sun);
            Label(TEXT("魔王手记"),346,149,250,25,Paper,0,true);
            Label(TEXT("回看时游戏暂停"),930,150,370,15,Muted,2);
            const int Count=S.Record.Num(), End=Count-P.BookPage*7;
            const int First=FMath::Max(0,End-7);
            for (int i=First;i<End;++i)
            {
                const double Y=232+(i-First)*63;
                Box(289,Y-32,1024,1,Line);
                Label(S.Record[i].Where,294,Y,144,15,Iris,0,true);
                Label(S.Record[i].Message,452,Y,850,16,Paper);
            }
            Label(S.Inn()?TEXT("右键接待客人，点地面或 WASD 移动。Esc 取消当前操作。"):
                TEXT("沿虚线看路线。攻城时按 1 慢放、2 常速、3 加速。按空格暂停。"),290,669,1005,15,Lake);
            Btn(ECmd::Previous,TEXT("更早"),287,713,147,56,Paper,false,First>0);
            Btn(ECmd::Later,TEXT("较新"),445,713,147,56,Paper,false,P.BookPage>0);
            Label(FString::Printf(TEXT("第 %d – %d 条    共 %d 条"),First+1,End,Count),610,740,406,15,Muted,1);
            Btn(ECmd::Resume,TEXT("返回   F1"),1040,713,267,56,Sun,true);
            return;
        }
        const bool Reset=P.Overlay==ECmd::Restart;
        Tile(418,300,764,290,Bg,Line,25);
        Mid(Reset?TEXT("回到破败的魔王城？"):TEXT("退出本次试玩？"),441,358,718,24);
        Mid(TEXT("这次试玩的进度不会保留。"),440,426,720,17,Muted);
        Btn(ECmd::Resume,TEXT("返回"),528,483,257,62,Lake,true);
        Btn(ECmd::Confirm,Reset?TEXT("重新开始"):TEXT("退出"),804,483,264,62,Pink);
    }
    int32 Draw()
    {
        P.Buttons.Reset();
        if (S.Over())Results();
        else
        {
            Header();
            if (S.Inn())Tavern();
            else {Battlefield();CastleCard();}
        }
        if (P.Overlay!=ECmd::None)OverlayUI();
        return Z;
    }
};
inline int32 FPlay::Paint(const FGeometry& Geo,FSlateWindowElementList& List,int32 Layer)
{
    return FPainter(*this,Geo,List,Layer).Draw();
}
}

