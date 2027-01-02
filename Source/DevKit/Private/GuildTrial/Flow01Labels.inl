    void Outline(V2 Center,V2 Half,uint32 Color,double Z=15.,double Weight=3.4)
    {
        TArray<V2> Loop;
        for(V2 Corner:{V2(-1,-1),V2(1,-1),V2(1,1),V2(-1,1),V2(-1,-1)})
            Loop.Add(P.Screen(Center+Corner*Half,Z));
        Path(Loop,Shadow,Weight+4,.54);
        Path(Loop,Color,Weight,.83+.17*Wave);
        for(int I=0;I<4;++I)
        {
            Box(Loop[I].X-4,Loop[I].Y-4,8,8,Color,1,2);
            Box(Loop[I].X-2,Loop[I].Y-2,4,4,Light,1,2);
        }
    }
    void Callout(V2 Where,const FString& String,double Width,uint32 Color=Ivory,double Size=15.,bool LightUp=false)
    {
        const double X=FMath::Clamp(Where.X-Width*.5,6.,1594.-Width),Y=FMath::Clamp(Where.Y-21.,132.,689.);
        if(LightUp)Halo(X,Y,Width,41,Color);
        Frame(X,Y,Width,41,Dark,Color,9);
        Text(String,X+6,Y+20,Width-12,Size,Color,1,true);
    }
    void Health(V2 Q,double Fraction,uint32 Color,double W)
    {
        Box(Q.X-W*.5-2,Q.Y-2,W+4,11,Shadow,.85,4);
        Box(Q.X-W*.5,Q.Y,W,7,0x47262b,1,2);
        Box(Q.X-W*.5,Q.Y,W*FMath::Clamp(Fraction,0.,1.),7,Color,1,2);
    }
    void Preview()
    {
        for(int I=1;I<S.Road.Num();++I)
        {
            const V2 L=Cell(S.Road[I-1]),R=Cell(S.Road[I]);
            const auto Start=P.Screen(L,15.),End=P.Screen(R,15.);
            const auto U=(End-Start).GetSafeNormal(),N=V2(U.Y,-U.X);
            for(int J=0;J<4;++J)
            {
                const double T=FMath::Fmod(P.RealTime*.35+J*.25,1.);
                const V2 Pt=P.Set.OldGallery?FMath::Lerp(Start,End,T):P.Screen(Vault::Walk(S.Road[I-1],S.Road[I],T,0.),21.);
                const V2 Dir=P.Set.OldGallery?U:(P.Screen(Vault::Walk(S.Road[I-1],S.Road[I],T+.01,0.),21.)-Pt).GetSafeNormal();
                const V2 Wing=P.Set.OldGallery?N:V2(Dir.Y,-Dir.X);
                if(T<.10 || T>.96)continue;
                const TArray<V2> Arrow={Pt-Dir*5-Wing*4,Pt+Dir*2,Pt-Dir*5+Wing*4};
                Path(Arrow,Shadow,6,.45);Path(Arrow,0xa3ffda,3.,.96);
            }
        }
    }
    void RoomInfo()
    {
        const int I=S.Focus;if(I<0 || I>=Count)return;
        if(S.Planning()){ConfigureRoom(I);return;}
        const auto R=S.Data.Rooms[I];
        const bool CanFix=(S.Beat==Step::Repair || S.Beat==Step::Sandbox) && R==ERoom::Broken;
        if(S.CanDress(I)){DefencePanel(I,false);return;}
        if(S.CanView(I) && !P.Set.OldGallery)
        {
            const double X=P.Screen(Cell(I),100).X>800?20:1334,Y=237;
            Sheet(X,Y,246,237);Hit(E::Block,X,Y,246,237);
            Text(P.Set.Dusk && !CanFix?P.Set.Interior(I).Name:Vault::Name(I,R),X+20,Y+32,140,18,SealInk(),0,true);
            Text(Court::Active()?FString::Printf(TEXT("%.0f×%.0fm"),Court::Site(I).Half.X/50.,Court::Site(I).Half.Y/50.):FString::Printf(TEXT("(%d, %d)"),I/Cols,I%Cols),X+152,Y+32,73,14,Umber,2,true);
            Line(X+18,Y+58,210);
            Text(CanFix?TEXT("废墟封路，修复可通行。"):I==Gate?TEXT("入侵队伍在此集结。"):TEXT("魔王在此迎战。"),X+10,Y+88,226,15,Ink);
            Btn(E::InspectCell,CanFix?TEXT("查看废墟"):TEXT("进入房间"),X+18,Y+116,210,44,!CanFix,true,I);
            if(CanFix)Btn(E::Repair,TEXT("修复房间"),X+18,Y+171,210,44,true);
            else Text(TEXT("右键收起"),X+25,Y+190,196,14,Umber);
            return;
        }
        const bool CanClear=S.Beat==Step::Recover && R.Fire();
        const V2 Center=P.Screen(Cell(I),148);
        if(CanFix || CanClear)
        {
            const double W=CanClear?354.:161.,X=FMath::Clamp(Center.X-W/2.,15.,1585.-W);
            const double Y=FMath::Clamp(Center.Y-55,134.,688.);
            Btn(CanFix?E::Repair:E::Recover,CanFix?S.Testing?TEXT("修复"):TEXT("修复  10G"):
                S.Testing?TEXT("收回"):TEXT("收回  20G"),X,Y,161,49,true);
            if(CanClear)Btn(E::Block,TEXT("升级（暂未开放）"),X+171,Y,183,49,false,false,-1,15);
            return;
        }
        const double X=Center.X>800?29.:1241.,Y=177.;
        Sheet(X,Y,331,190);Hit(E::Block,X,Y,331,190);
        const FString Title=P.Set.Dusk && S.Data.Open(I)?
            FString::Printf(TEXT("%s  ·  %s"),P.Set.Interior(I).Name,RoomName(R)):FString(RoomName(R));
        Text(Title,X+25,Y+35,231,18,Ink,0,true);
        Text(Court::Active()?FString::Printf(TEXT("%.0f×%.0fm"),Court::Site(I).Half.X/50.,Court::Site(I).Half.Y/50.):FString::Printf(TEXT("(%d, %d)"),I/Cols,I%Cols),X+250,Y+35,62,14,Umber);
        Line(X+23,Y+61,285);
        const TCHAR* Info=R==ERoom::Broken?TEXT("墙壁封死，勇者无法通行。"):
            R==ERoom::Entry?TEXT("讨伐队在这里集结和撤离。"):R==ERoom::Throne?TEXT("勇者抵达后会与魔王交战。"):
            R.Mixed()?TEXT("喷火陷阱先触发，大史莱姆再迎战。"):R.Fire()?TEXT("首次进入时受到 10 点火焰伤害。"):
            R.Slime()?TEXT("优先攻击金属护甲，伤害翻倍。"):R==ERoom::Treasure?TEXT("首名取宝的勇者会带宝撤退。"):TEXT("勇者可以从相邻的门口通过。");
        Text(Info,X+20,Y+86,291,15,Ink);
        Text(R.Slime()?FString::Printf(TEXT("生命 %g / 40     攻击 %d     每秒 1 次"),S.Monster[I],S.SlimePower()):
            R==ERoom::Throne?FString::Printf(TEXT("魔王生命 %d / 50     攻击 5"),S.Data.HP):
            Court::Active()?Court::Dimension(I):FString(P.Set.Dusk?TEXT("通行格     4 米 × 4 米"):P.Set.OldGallery || S.Chapter()?TEXT("房间大小     4 米 × 4 米"):TEXT("内室    8.25 米 × 4.25 米")),X+19,Y+119,293,14,Umber);
        Text(TEXT("右键收起"),X+32,Y+155,267,13,Umber);
    }
    void HeroStats(int Who,bool Pinned=false,const FRun::FScout* Scout=nullptr)
    {
        if(Who<0 || Who>Host)return;
        const bool IsC=Who==C,IsHero=Who<3;
        const FHero* Person=Scout?&Scout->H:IsHero?&S.Heroes[Who]:nullptr;
        const bool Anchor=Who==A && S.Data.Anchor && !S.Testing && !S.Live;
        const bool FromShop=IsHero && S.RaidActive() && S.RaidGuest[Who].Slot>=0;
        const double W=309,H=FromShop?355:Anchor || Scout?318:276;
        const V2 Target=Person?P.Screen(Person->At,110):P.Screen(Who==King?(Court::Active()?Vault::Altar():V2(663,-27)):S.Position);
        const double X=Target.X>800?22.:1269.;
        const double Y=Pinned?181.:FMath::Clamp(Target.Y-H*.29,Scout?176.:128.,727.-H);
        Sheet(X,Y,W,H);
        if(Pinned)Hit(E::Block,X,Y,W,H);
        const int Look=IsHero?P.Set.Figures[Who].Look:Who==King?(S.Data.Disguised?FGame::GelPortrait:P.Set.King.Look):P.Set.Player.Look;
        if(FromShop)Badge(InnB::VisitorFace+S.RaidGuest[Who].Role,X+20,Y+18,72,72);
        else if(!P.Set.StoryCast || !Portrait(Look,X+20,Y+18,72,72))
        {
            if(Who==A || Who==C)Pic(IsC?Wizard:Fighter,X+22,Y+22,64,64);
            else
            {
                Box(X+23,Y+23,62,62,Umber,1,14);
                Text(Who==B?TEXT("B"):Who==Host?TEXT("店"):TEXT("王"),X+24,Y+53,60,26,Sand);
            }
        }
        if(FromShop)
        {
            const auto& Visitor=S.Pub.Profile(S.RaidGuest[Who].Role);
            Text(Visitor.Name,X+101,Y+38,180,20,Ink,0,true);
            Text(FString::Printf(TEXT("%s  ·  %s"),Visitor.Job,Visitor.Habit),X+103,Y+68,182,14,Umber,0);
        }
        else
        {
            Text(S.TableGuest(Who)?(Who==A?TEXT("米娅"):TEXT("面包师")):HeroName(Who),X+101,Y+38,180,20,Ink,0,true);
            const FString Description=Scout?FString::Printf(TEXT("第 %d 队    %c%d"),Scout->Team+1,TCHAR('A'+Who),Scout->Team+1):
                S.TableGuest(Who)?TEXT("酒馆客人"):IsHero?FString::Printf(TEXT("勇者 %c"),TCHAR('A'+Who)):TEXT("你的分身");
            Text(Description,X+103,Y+68,169,14,Umber,0);
        }
        Line(X+20,Y+99,W-40);
        auto Row=[&](int Idx,const FString& Name,const FString& Value)
        {
            const double L=Y+123+Idx*35.;
            Text(Name,X+27,L,100,15,Umber,0);
            Text(Value,X+119,L,159,16,Ink,2,true);
        };
        Row(0,TEXT("生命值"),FString::Printf(TEXT("%d / %d"),Person?Person->HP:S.Data.HP,S.FullLife(Who)));
        Row(1,TEXT("理智值"),IsC?FString::FromInt(Person->Sanity):TEXT("—"));
        Row(2,TEXT("攻击力"),S.Chapter() && Person?FString::Printf(TEXT("%g"),Person->Power(Who)):FString::FromInt(S.Power(Who)));
        if(FromShop)
        {
            const auto& T=S.RaidGuest[Who];
            const auto& Order=S.Pub.Orders[T.Slot];
            const TCHAR* GoodsText=!Order.Paid?TEXT("没有购买"):T.Blade?(T.Spent?TEXT("薄刃已断"):TEXT("薄刃短剑")):
                T.Buckle?(T.Spent?TEXT("松扣已脱落"):TEXT("松扣皮甲")):
                Order.Special?TEXT("拉丝面包"):ItemName(Order.Want);
            Row(3,TEXT("今日购买"),GoodsText);
            Row(4,TEXT("防御修正"),FString::Printf(TEXT("%+d"),T.Armour));
            const FString Trait=S.Heroes[Who].Flee?(T.Loot?TEXT("带宝返乡"):TEXT("撤退中")):
                S.Heroes[Who].Blind>0?TEXT("无法命中"):T.Effect>=0?FString(ItemName(T.Effect)):
                S.Heroes[Who].Potion?(Court::Active()?FString::Printf(TEXT("火抗  %s"),Court::Site(T.Memory).Name):FString::Printf(TEXT("火抗 (%d, %d)"),T.Memory/Cols,T.Memory%Cols)):FString(TEXT("正常"));
            Row(5,TEXT("状态"),Trait);
            return;
        }
        FString Traits=S.TableGuest(Who)?TEXT("休息中"):Who==A?TEXT("贪财"):IsC?TEXT("胆小"):Who==B?TEXT("皮甲"):Who==King?TEXT("撒灰"):TEXT("卧底");
        if(Person && Person->Weak)Traits+=TEXT(" · 虚弱");
        if(Person && Person->Stiff)Traits+=TEXT(" · 僵硬");
        Row(3,TEXT("特性"),Traits);
        if(Scout)Row(4,TEXT("状态"),Person->Flee?FString(TEXT("撤退中")):Person->Blind>0.?
            FString::Printf(TEXT("致盲   %.1f 秒"),Person->Blind):Scout->Melee?TEXT("交战中"):TEXT("探索中"));
        if(Anchor)Text(Court::Active()?TEXT("记忆锚点   ·   横厅的喷火陷阱"):TEXT("锚点 - 喷火陷阱   (1, 1)"),X+17,Y+273,W-34,16,0x772f84,1,true);
    }
    void Speech(int I,const FString& Content,double W,bool Anchor=false,double Shift=0.)
    {
        const auto Pt=P.Screen(S.Heroes[I].At,I==C?265:232);
        const double X=FMath::Clamp(Pt.X+Shift-W*.5,13.,1587.-W);
        const double Y=FMath::Clamp(Pt.Y-(S.Beat==Step::Panic?107.:79.),134.,677.);
        const double Tip=FMath::Clamp(Pt.X,X+32.,X+W-32.);
        if(Anchor)Halo(X-2,Y-2,W+4,59,Lilac);
        Path({{Tip-8,Y+52},{Tip-1,Y+65},{Tip+7,Y+52}},Anchor?Lilac:Sand,6);
        Frame(X,Y,W,55,Anchor?0xf4e7ff:Sand,Anchor?0xbd72ff:Bronze,11,1);
        if(Anchor)
        {
            Hit(E::Anchor,X-3,Y-3,W+6,68,I);
            Text(TEXT("……我绝不会忘记那个会喷火的房间……"),X+10,Y+26,W-20,16,0x6a337e,1,true);
        }
        else Text(Content,X+10,Y+26,W-20,16,Ink,1,true);
    }
    void WireOverlay()
    {
        // Room labels are projections, the whole floor is the click target.
        // The connection preview follows both endpoints, even after Q / E.
        constexpr uint32 Join=0x80edc5,Erase=0xf39974;
        const int Start=S.WireFrom,Hovering=CellAt(P.Plane(P.Mouse));
        const bool HoverLink=Start>=0 && S.Data.Open(Hovering) && Court::MaskOf(Start,Hovering)!=0;
        for(int K=0;K<Court::Choices;++K)
        {
            const auto& Road=Court::Links()[K];
            const bool On=S.Data.Joined(Road.A,Road.B);
            const bool Pointed=HoverLink && Road.Other(Start)==Hovering;
            if(!On && !Pointed)continue;
            const uint32 Tone=Pointed?(On?Erase:Sun):Join;
            TArray<V2> Curve;
            for(int I=0;I<Road.N;++I)Curve.Add(P.Screen(Road.Nodes[I],41.));
            Path(Curve,Shadow,8.,.78); Path(Curve,Tone,Pointed?4.:2.5,Pointed?1.:.84);
            const auto At=P.Screen((Road.Nodes[Road.Out]+Road.Nodes[Road.In])*.5,41.);
            Path({At+V2(-7,0),At+V2(0,-7),At+V2(7,0),At+V2(0,7),At+V2(-7,0)},Tone,2.4,.94);
            Box(At.X-2,At.Y-2,4,4,Tone,1.,2);
        }
        if(Start>=0 && !HoverLink && Hovering!=Start && P.Mouse.X>3. && P.Mouse.Y>3.)
        {
            const V2 From=P.Screen(Court::Point(Start),44.),To=P.Mouse;
            const double Margin=(To-From).Size();
            for(double Offset=32;Offset<Margin-12.;Offset+=15.)
            {
                const V2 Mid=From+(To-From)*(Offset/Margin);
                Box(Mid.X-2.,Mid.Y-2.,4.,4.,Hovering>=0?Erase:Sun,.83,2.);
            }
        }
        for(int I=0;I<Court::Sites();++I)
        {
            if(!S.Data.Open(I))continue;
            const auto Pinned=P.Screen(Court::Core(I),41.);
            if(Pinned.X<54. || Pinned.X>1546. || Pinned.Y<77. || Pinned.Y>737.)continue;
            const bool Active=Start==I,Adjacent=Start>=0 && Court::MaskOf(Start,I)!=0;
            const bool Hot=Hovering==I;
            const bool Shut=Adjacent && S.Data.Joined(Start,I);
            const uint32 Tone=Active?Sun:Adjacent?(Shut?Erase:Join):Hot?Light:Start<0?Ivory:0x8999a8;
            if(Active || (Hot && (Start<0 || Adjacent)))
                Outline(Court::Core(I),Court::Site(I).Half-V2(76.,76.),Tone,27.,3.4);
            FString Line=Court::Site(I).Name;
            if(Adjacent)Line=(Shut?FString(TEXT("断开 ")):FString(TEXT("连接 ")))+Line;
            const double Half=Line.Len()*7.75+13.;
            Frame(Pinned.X-Half,Pinned.Y-16.,2.*Half,32.,Dark,Tone,6.);
            Text(Line,Pinned.X-Half,Pinned.Y,2.*Half,15.,Tone,1,true);
        }
    }
    void Architect()
    {
        if(!S.CanWire())return;
        const double Row=S.Formal()?190.:158.;
        Btn(E::InspectCell,S.Wiring?TEXT("完成连线  L"):TEXT("连接房间  L"),S.Formal()?142.:26.,Row,134.,S.Formal()?38.:42.,S.Wiring,true,Court::EditDoors,15.);
        if(!S.Wiring)return;
        Btn(E::InspectCell,TEXT("恢复直路"),26.,Row+49.,134.,40.,false,S.Data.Doors!=Court::Spine,Court::RestoreSpine,15.);
        const auto& R=S.Road;
        const auto Stats=R.Num()>1?FString::Printf(TEXT("入口 → 王座     %.1f 米"),Court::TravelTo(R,R.Num()-1)/100.):FString(TEXT("入口与王座尚未连通"));
        Frame(26.,Row+96.,183.,34.,Dark,R.Num()>1?Jade:Red,5.);
        Text(Stats,28.,Row+113.,179.,14.,R.Num()>1?Light:Red,1,true);
    }

    void CastleLabels()
    {
        if(S.Wiring && S.CanWire()){WireOverlay();return;}
        if(S.Chapter())
        {
            if(S.ShowPath && !S.Combat() && !S.Held())Preview();
            ChapterCastle();
        }
        else if(S.Beat==Step::Pack || S.Beat==Step::LayTrap || S.Beat==Step::Spark || S.Beat==Step::Warning ||
            S.Planning() || S.Beat==Step::Sandbox || S.Building || S.Beat==Step::ReadyAgain)Preview();
        const int Under=CellAt(P.Plane(P.Mouse));
        for(int I=0;I<Court::Sites();++I)
        {
            const bool Target=((S.Beat==Step::Repair || S.Beat==Step::LayTrap || S.Beat==Step::Recover || S.Beat==Step::PutSlime) && I==OldTrap) ||
                (S.Beat==Step::PutFire && I==NewTrap);
            const bool GoodDrop=P.Drag!=It::None && S.CanPlace(P.Drag,I);
            if(Target || GoodDrop || S.Focus==I || ((S.Beat==Step::Sandbox || S.Planning()) && Under==I))
                Outline(Court::Active()?Court::Core(I):Cell(I),Court::Active()?Court::Site(I).Half-V2(42.,42.):V2(183,183),GoodDrop?(Under==I?Light:Jade):Sun,22,Under==I?5.:3.2);
            if(S.Data.Rooms[I].Slime() && S.Monster[I]>0 && S.Combat())
            {
            auto Q=P.Screen(Court::Active()?Court::Nest(I):Cell(I)+(P.Set.OldGallery?V2(55,0):Vault::Ledger(Vault::Guard())),172);Health(Q,S.Monster[I]/40.,Jade,83);
            }
        }
        if(S.Beat==Step::Repair && S.Focus<0)
            Callout(P.Screen(Cell(OldTrap),135),TEXT("破损房间"),126,Sun,16,true);
        for(int I=0;I<3;++I)
        {
            const auto& H=S.Heroes[I];if(!H.Alive())continue;
            auto Q=P.Screen(H.At,I==C?270:239);
            if(S.Chapter() && S.Beat==Step::Inspect && I<2)
            {
                const auto Peer=P.Screen(S.Heroes[1-I].At,239.);
                const double Gap=FMath::Abs(Q.X-Peer.X);
                if(Gap<73.)Q.X+=(Q.X>Peer.X || (Q.X==Peer.X && I==0)?1.:-1.)*(73.-Gap)*.5;
            }
            if(S.Combat() || S.Held() || S.Beat==Step::Drink || S.Beat==Step::Inspect)
            {
                Health(Q,H.HP/double(S.FullLife(I)),H.Flee?Blue:Red,63);
                if(S.RaidActive() && S.RaidGuest[I].Role>=0)
                    Text(FString::Printf(TEXT("%s  %d"),S.Pub.Profile(S.RaidGuest[I].Role).Name,H.HP),Q.X-43,Q.Y-14,86,13,Light,1,true,1,true);
                else Text(FString::FromInt(H.HP),Q.X-26,Q.Y-13,52,13,Light,1,true,1,true);
            }
            if(H.Shield)Callout(P.Screen(H.At)+V2(0,31),TEXT("火抗 ×1"),95,Sun,13);
            if(H.Blind>0)Callout(P.Screen(H.At)+V2(0,29),TEXT("致盲"),76,Lilac,14);
        }
        if(S.Beat==Step::Drink)Speech(A,TEXT("我早有准备！"),172,false,95.);
        if(S.Beat==Step::March && S.Second && !S.Testing && !S.Live && S.Clash==OldTrap)
            Speech(A,TEXT("怎么会这样！"),168,false,80.);
        if(S.Beat==Step::Panic || (S.Beat==Step::Escape && S.Age<1.2))
            Speech(C,TEXT("天哪，我要赶紧离开这里"),282,false,92.);
        if(S.Beat==Step::Defeated && !S.Second && S.PickupTravel()==0.)
        {
            if(S.Chapter())Callout(P.Screen(S.Heroes[B].At,125),TEXT("10 金币  ·  魂魄 ×1  ·  虚弱药水 ×1"),346,Sun);
            else Callout(P.Screen(S.Heroes[B].At,125),TEXT("10 金币   ·   魂魄 ×1"),220,Sun);
            if(S.Age>.66)Callout(P.Screen(S.Heroes[A].At,127),TEXT("10 金币   ·   长剑 ×1"),219,Sun);
        }
        if(S.Beat==Step::Gather && S.PickupTravel()==0.)
        {
            Callout(P.Screen(S.Heroes[A].At,122),TEXT("15 金币    盔甲 ×1    橡木法杖 ×1"),345,Sun);
        }
        if(!S.Held() && !S.Modal() && S.Focus>=0)RoomInfo();
        if(S.Speed==0 && S.Timed() && !S.Held())
        {
            const int Unit=S.Invaders.IsEmpty()?INDEX_NONE:P.Hero(P.Mouse,true);
            if(Unit!=INDEX_NONE)HeroStats(S.Invaders[Unit].Kind,false,&S.Invaders[Unit]);
            else if(S.RaidActive() && S.Profile>=0)HeroStats(S.Profile,true);
            else
            {
                int Who=P.Hero(P.Mouse);
                if(Court::Active() && !S.Inn())
                {
                    if(Who==King)Who=-1;
                    if(Who<0 && P.HeroInCircle(P.Mouse,Vault::Altar(),94.,105.))Who=King;
                }
                if(Who>=0)HeroStats(Who);
            }
        }
    }
    void Order(int I,EItem Item)
    {
        const V2 At=P.Screen(S.Heroes[I].At,I==A?212.:248.);
        const double Separation=P.Screen(Tavern().Seats[C],248.).X-P.Screen(Tavern().Seats[A],212.).X;
        const double Slide=(I==A?-1.:1.)*(Separation>=0?1.:-1.)*
            FMath::Clamp(64.-.5*FMath::Abs(Separation),14.,64.);
        const double X=At.X-52+Slide,Y=At.Y-69;
        const bool Drag=P.Drag==Item || (Item==It::Bread && P.Drag==It::Stretch);
        if(Drag)Halo(X,Y,104,61,Jade);
        Frame(X,Y,104,60,Sand,Drag?Jade:Bronze,10,1);
        Pic(int(Item),X+5,Y+6,47,47);
        Text(Good(Item).Name,X+54,Y+29,44,15,Ink,1,true);
        if(P.Drag!=It::None)Hit(E::Go,X,Y,104,63,I);
        const double Tip=At.X+Slide*.39;
        Path({{Tip-6,Y+58},{At.X+Slide*.10,Y+67},{Tip+6,Y+58}},Sand,4);
    }
    void TavernLabels()
    {
        if(S.FullHouse() || S.OnStairs())return;
        if(Fusion() && !S.Chapter() && !S.Backstage && S.NeededStation()>=0){KeyDoor(true);return;}
        if(S.Building)
        {
            for(int I=0;I<3;++I)
            {
                const bool Drop=S.Fits(P.Drag,I);
                if(Drop || S.Data.Placed[I] || P.Drag==It::None)
                    Outline(Tavern().Tables[I],Radius(I),Drop?Jade:S.Focus==I?Sun:Tawny,S.Data.Placed[I]?95:9.,Drop?4.:2.);
            }
            if(S.Focus>=0)
            {
                const V2 Q=P.Screen(Tavern().Tables[S.Focus],166);
                Btn(E::Remove,FString(TEXT("收回"))+Good(Furniture(S.Focus)).Name,Q.X-76,Q.Y-27,152,50,true);
            }
            return;
        }
        if(S.Chapter() && S.Backstage){JourneyKitchen();return;}
        if(!S.Way.IsEmpty())
        {
            const V2 Pt=P.Screen(S.Way.Last(),10.);
            Path({{Pt.X-9,Pt.Y},{Pt.X,Pt.Y-6},{Pt.X+9,Pt.Y},{Pt.X,Pt.Y+6},{Pt.X-9,Pt.Y}},Sun,2.3);
        }
        for(int I=0;I<3;++I)
        {
            if((Fusion() && !S.Backstage) || !S.Available(I))continue;
            const bool Near=S.Near(I),Target=S.NeededStation()==I;
            if(!S.Chapter() && !Target && !Near && P.Station(P.Mouse)!=I)continue;
            const V2 Pos=P.WorkSurface(I);
            const double H=Fusion()?(I==0?198.:I==1?128.:110.):(I==0?138.:I==1?112.:127.);
            const V2 Q=P.Screen(Pos,H);
            const double W=I==2?165.:144.;
            const bool Full=Near || S.Endless;
            const bool SharedDesk=S.Chapter() && I==1 && S.Beat==Step::Free && !S.HasLetter();
            const double Y=FMath::Clamp(Q.Y-57.+(SharedDesk?79.:0.),134.,675.);
            const double X=Q.X-W*.5;
            if(Target || Near)
            {
                const V2 R=Fusion() && I<2?V2(179,78):V2(I==1?112:72,I==1?69:73);
                Outline(Pos,R,Near?Jade:Sun,11,3.2);
                Outline(Pos,R,Near?Jade:Sun,H,2.1);
                for(double Sign:{-1.,1.})Path({P.Screen(Pos+V2(R.X*Sign,R.Y),11),P.Screen(Pos+V2(R.X*Sign,R.Y),H)},Near?Jade:Sun,2.2);
            }
            if(Target)Halo(X,Y,W,41,Near?Jade:Sun);
            Frame(X,Y,W,41,Dark,Near?Jade:Sun,8);
            const TCHAR* Label=I==0?TEXT("酒桶"):I==1?TEXT("面包桌"):TEXT("水缸");
            if(Near)
            {
                Box(X+7,Y+6,30,29,Jade,1,6);
                Text(TEXT("F"),X+7,Y+20,30,15,Dark,1,true);
                Text(FString(TEXT("取"))+Good(Product(I)).Name,X+42,Y+20,W-51,15,Jade);
            }
            else Text(Full?Good(Product(I)).Name:Label,X+6,Y+20,W-12,16,Sun);
            Hit(E::Take,X,Y,W,41,I);
        }
        if(S.Chapter())
        {
            JourneyKitchen();
            if(S.Profile>=0 && !S.Modal())HeroStats(S.Profile,true);
            return;
        }
        if(S.Backstage)return;
        if(S.Beat>=Step::Ale && S.Beat<=Step::ServeA)Order(A,It::Ale);
        if(S.Beat>=Step::Ale && S.Beat<=Step::ServeC)Order(C,It::Bread);
        if(S.Beat==Step::ServeC && S.Age<3.)Speech(A,TEXT("这正是我最需要的"),218,false,-53);
        if(S.Beat==Step::Thank)Speech(C,TEXT("这是什么？比我以前吃过的还要好！"),396);
        if(S.Beat==Step::Memory)Speech(A,TEXT(""),431,true);
        if(S.Beat==Step::PotionLine)Speech(A,TEXT("我已经准备好了火抗药水……万无一失。"),421);
        if(S.Beat==Step::MageLine)Speech(C,TEXT("这次我也来帮你"),210);
        if(S.Beat==Step::Free)
        {
            const auto Q=P.Screen(Tavern().Trader,211);
            Btn(E::Trade,TEXT("游商  ·  出售"),Q.X+29,Q.Y+11,156,43,false,true,-1,15);
        }
        if(S.Profile>=0 && !S.Modal())HeroStats(S.Profile,true);
    }
    void LootTrails()
    {
        const double T=S.PickupTravel();
        if(T<=0.)return;
        auto Fly=[&](V2 Origin,V2 Target,It Item,uint32 Tint)
        {
            const V2 Start=P.Screen(Origin,39.);
            auto Arc=[&](double U)
            {return FMath::Lerp(Start,Target,U)-V2(0.,92.*FMath::Sin(PI*U));};
            for(int K=1;K<=6;++K)
            {
                const auto M=Arc(FMath::Max(0.,T-K*.022));
                Box(M.X-3,M.Y-3,10-K,10-K,Tint,(7-K)*.11,5);
            }
            const V2 Q=Arc(T);
            if(Item==It::None)
            {
                Box(Q.X-13,Q.Y-13,26,26,Tint,1.,14);
                Box(Q.X-9,Q.Y-9,18,18,Tint==Sun?Copper:0x6a3786,1.,10);
                Text(Tint==Sun?TEXT("G"):TEXT("魂"),Q.X-14,Q.Y,28,12,Light,1,true);
            }
            else
            {
                Frame(Q.X-24,Q.Y-24,48,48,Dark,Sun,7);
                ItemPicture(Item,Q.X-22,Q.Y-22,44.);
            }
        };
        const V2 FromA=S.Heroes[A].At,FromB=S.Heroes[B].At;
        const V2 Gold=S.Chapter()?V2(1290.,48.):V2(48.,S.Bag!=EBag::Shut?692.:777.);
        Fly(FromA+V2(32,0),Gold,It::None,Sun);
        if(!S.Second)Fly(FromB+V2(32,0),Gold,It::None,Sun);
        Fly((S.Second?FromA:FromB)-V2(25,0),Gold+V2(136,0),It::None,Lilac);
        Fly(FromA+V2(-10,38),{S.Second?169.:77.,838.},S.Second?It::Mail:It::Sword,Sun);
        if(S.Second)Fly(S.StaffPoint+V2(40,41),{261.,838.},It::Staff,Sun);
        else if(S.Chapter())Fly(FromB+V2(6.,25.),{169.,838.},It::WeakPotion,Jade);
    }
    void Labels()
    {
        if(S.Formal())return;
        if(S.Trading() && !S.Building)GuestLabels();else if(S.Inn())TavernLabels();else CastleLabels();
        // Several people can hit one target on the same tick. Lay out their
        // numbers in screen space so they remain readable in a paused frame.
        struct FReadout {V2 At;double Width;};
        TArray<FReadout,TInlineAllocator<12>> Marks;
        for(const auto& F:S.Floats)
        {
            const V2 Q=P.Screen(F.At,F.Height);
            V2 Spot(Q.X,Q.Y-17.-48*(1.-F.Remaining));
            const double Opacity=FMath::Min(1.,F.Remaining*6.);
            if(S.Chapter() && !S.Inn())
            {
                const double W=Measure->Measure(FStringView(F.Text),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),18)).X+14.;
                const bool Panic=S.Beat==Step::Panic || (S.Beat==Step::Escape && S.Age<1.2);
                if(Panic && F.Color==0xff9879)Spot.X-=87.;
                if(Panic && F.Color==0x74cfff)Spot.X+=10.;
                const double Direction=Panic || Spot.Y<210.?1.:-1.;
                for(int Pass=0;Pass<Marks.Num();++Pass)
                {
                    if(!Marks.ContainsByPredicate([&](const FReadout& Mark)
                        {return FMath::Abs(Spot.X-Mark.At.X)<(W+Mark.Width)*.5+3. && FMath::Abs(Spot.Y-Mark.At.Y)<30.;}))break;
                    Spot.Y+=31.*Direction;
                }
                Marks.Add({Spot,W});
                Box(Spot.X-W*.5,Spot.Y-14.,W,28.,Shadow,.64*Opacity,7.);
            }
            Text(F.Text,Spot.X-95,Spot.Y,190,S.Chapter() && !S.Inn()?18:23,F.Color,1,true,Opacity,true);
        }
        if(S.Seal() && (!S.Live || S.Testing) && !CastlePractice() && (!S.Chapter() || (!S.Backstage && !S.Testing && !S.OnStairs() && !S.Building && !S.Data.Summoned)))
        {
            const V2 Q=P.Screen(S.Inn()?Tavern().Portal:P.Set.PortalSite(),6.);
            const double X=FMath::Clamp(Q.X-76,14.,1434.),Y=FMath::Clamp(Q.Y+54.,125.,694.);
            Btn(E::Portal,S.Inn()?TEXT("返回城堡"):TEXT("前往酒馆"),X,Y,152,42,false,true,-1,15);
        }
    }
