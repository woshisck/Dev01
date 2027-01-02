// Reuse the night planner's ink and actions. The two return buttons send
    // the actual item id even when both sockets are occupied.
    void DefencePanel(int I,bool Campaign)
    {
        const auto Room=S.Data.Rooms[I];
        const double X=P.Screen(Cell(I),100).X>800?20:1334,Y=Campaign?251:217;
        const double H=Campaign?362.:305.;
        Sheet(X,Y,246,H);Hit(E::Block,X,Y,246,H);
        Text(Court::Active()?Court::Site(I).Name:RoomName(Room),X+20,Y+33,130,17,Ink,0,true);
        Text(Court::Active()?FString::Printf(TEXT("%.0f×%.0fm"),Court::Site(I).Half.X/50.,Court::Site(I).Half.Y/50.):FString::Printf(TEXT("(%d, %d)"),I/Cols,I%Cols),X+157,Y+33,68,14,Umber,2,true);
        Line(X+18,Y+58,210);
        auto Row=[&](It Item,bool Equipped,double T)
        {
            Text(Equipped?Good(Item).Name:Item==It::Fire?TEXT("陷阱位空闲"):TEXT("怪物位空闲"),X+20,T+21,111,15,Equipped?Ink:Umber,0,true);
            if(Equipped)Btn(E::Recover,TEXT("收回"),X+142,T,84,42,false,true,int(Item),14);
            else Text(S.Have(Item)?TEXT("可拖入"):TEXT("暂无库存"),X+134,T+21,98,14,Umber);
        };
        Row(It::Fire,Room.Fire(),Y+71);
        Row(It::Slime,Room.Slime(),Y+122);
        Text(Room.Mixed()?TEXT("先喷火，再由史莱姆迎战。"):TEXT("陷阱和怪物可同时布置。"),X+12,Y+189,222,14,Ink);
        const bool Known=Campaign && S.Pub.Guild.KnownFire[0]==I;
        Text(Known?TEXT("骑士记得这里曾有火。"):S.Road.Contains(I)?TEXT("在当前行进路线上"):TEXT("当前路线未经过这里"),X+15,Y+216,216,14,Known?Wine:SealInk(),1,true);
        Btn(E::InspectCell,TEXT("进入房间"),X+18,Y+240,210,45,true,true,I,16);
        if(Campaign)Choose(EDeal::Pin,S.Lure==I?TEXT("收回金袋  +1"):!S.Rich()?TEXT("没有贪财的勇者"):TEXT("投放金袋   −1"),
            X+18,Y+294,210,S.Rich(),S.MayLure(I) && (S.Lure>=0 || S.Data.Gold>0),46);
    }

    // Twelve direct destinations. The small floorplan also shows which of the
    // adjacent rooms have become connected after an in-place repair.
    // World-proportional navigation. Draw the actual polyline under each room,
    // including the west bend and the joint approach at the throne door.
    void CourtIndex(int Selected)
    {
        constexpr uint32 Brass=0xe3c28d,IceEdge=0x87c1d0;
        const double ScaleMap=Court::Linear()?.028:.0247;
        auto MapPoint=[&](V2 Pos){return V2(1462.,117.)+Pos*ScaleMap;};
        Box(1340,17,241,223,0x4f606a,.87,7);
        Box(1341,18,239,221,0x0a1424,.96,7);
        for(const auto& Edge:Court::Links())
        {
            const bool On=S.Data.Open(Edge.A) && S.Data.Open(Edge.B) && !S.Data.Shuttered(Edge.A,Edge.B);
            if(Court::Linear() && !On)continue;
            TArray<V2> Way;
            for(int J=0;J<Edge.N;++J)Way.Add(MapPoint(Edge.Nodes[J]));
            Path(Way,On?IceEdge:0x3c4a56,On?3.:2.,.92);
        }
        int Pointed=Selected;
        for(int I=0;I<Count;++I)
        {
            if(!Court::Listed(I))continue;
            const V2 Mid=MapPoint(Court::Core(I)),Half=Court::Site(I).Half*ScaleMap;
            const V2 L=Mid-Half,R=Half*2.;
            const bool On=S.Data.Open(I),Hot=Hit(E::InspectCell,L.X,L.Y,R.X,R.Y,I);
            if(Hot)Pointed=I;
            const uint32 Stroke=I==Selected || Hot?Brass:On?IceEdge:0x505564;
            Box(L.X+1,L.Y+1,R.X-2,R.Y-2,Stroke,1.,3);
            Box(L.X+2.5,L.Y+2.5,R.X-5,R.Y-5,I==Selected?0x745638:On?0x254359:0x161f30,1.,2);
            if(I==Gate || I==Dais)
                Text(I==Gate?TEXT("入"):TEXT("王"),L.X,Mid.Y-1,R.X,12,0xffe5b3,1,true);
            else if(On)
            {
                const auto& Chamber=S.Data.Rooms[I];
                if(Chamber.Slime())Box(Mid.X-(Chamber.Mixed()?7.:3.),Mid.Y-3,6,6,0x84edd4,1.,2);
                if(Chamber.Fire())Box(Mid.X+(Chamber.Mixed()?1.:-3.),Mid.Y-3,6,6,0xff9857,1.,2);
            }
        }
        Text(FString::Printf(TEXT("%s   ·   %s"),Court::Site(Pointed).Name,*Court::Dimension(Pointed)),
             1347.,215.,227.,14,Pointed==Selected?IceEdge:Brass,1,true);
    }
    void VaultIndex(int Selected)
    {
        if(P.Set.OldGallery || S.Combat() || !S.CanView(Selected))return;
        if(Court::Active()){CourtIndex(Selected);return;}
        constexpr double X=1412,Y=34,DX=38,DY=27;
        constexpr uint32 GoldLeaf=0xe0c190,IceEdge=0x82bacd,ColdInk=0x101b2c;
        Box(X-12,Y-12,174,128,0x42536a,.79,7);
        Box(X-11,Y-11,172,126,0x0a1424,.97,7);
        int Pointed=-1;
        for(int I=0;I<Count;++I)
        {
            const double U=X+(I%Cols)*DX,V=Y+(I/Cols)*DY;
            const bool Hot=Hit(E::InspectCell,U-1,V-1,DX-1,DY-1,I);
            if(Hot)Pointed=I;
            const auto& R=S.Data.Rooms[I];
            const bool Shattered=!S.Data.Open(I);
            if(!Shattered)
            {
                if(I%Cols<Cols-1 && S.Data.Open(I+1))Box(U+32,V+9,9,3,IceEdge);
                if(I/Cols<Rows-1 && S.Data.Open(I+Cols))Box(U+15,V+19,3,10,IceEdge);
            }
            uint32 Rim=Hot?0xfff8e3:I==Selected?GoldLeaf:Shattered?0x3b4455:0x6991a7;
            Box(U,V,33,22,Rim,1,2);
            Box(U+1,V+1,31,20,I==Selected?GoldLeaf:Hot?0x335067:Shattered?0x182031:ColdInk,1,2);
            uint32 Tone=I==Selected?ColdInk:Shattered?0x8191a3:GoldLeaf;
            if(I==Gate || I==Dais)Text(I==Gate?TEXT("入"):TEXT("王"),U+1,V+10,31,11,Tone,1,true);
            else if(Shattered)Path({{U+12,V+17},{U+20,V+5}},Tone,1.5);
            else if(R.Fire() || R.Slime())
            {
                if(R.Slime())Box(U+(R.Mixed()?8.:13.),V+8,7,7,I==Selected?0x00605c:0x77dace,1,2);
                if(R.Fire())Box(U+(R.Mixed()?19.:13.),V+8,7,7,I==Selected?0x8b2810:0xff9245,1,2);
            }
        }
        const int View=Pointed<0?Selected:Pointed;
        Text(FString::Printf(TEXT("%02d   %s"),View+1,(P.Set.Dusk && S.Data.Open(View)?P.Set.Interior(View).Name:Vault::Name(View,S.Data.Rooms[View]))),
            X-3,Y+97,154,13,Pointed>=0?GoldLeaf:IceEdge,1,true);
    }
    bool CastlePractice()const
    {
        static const bool Practice=FParse::Param(FCommandLine::Get(),TEXT("FrostgatePractice"));
        return Practice && S.Beat==Step::Sandbox && !P.Set.OldGallery;
    }
    void FortDesk()
    {
        int OpenCount=0;
        for(int I=0;I<Count;++I)OpenCount+=S.Data.Open(I);
        const double Edge=Origin.X/Scale;
        Wash(-Edge,688,1600+2*Edge,212+Origin.Y/Scale,0x08111f,0x08111f,0,0,.97);
        Box(23,719,1554,1,0x7e8fa3,.57);
        const int Room=S.Focus>=0?S.Focus:CellAt(P.Plane(P.Mouse));
        const bool Pointing=Room>=0 && Room<Count;
        Text(Pointing?(P.Set.Dusk && S.Data.Open(Room)?P.Set.Interior(Room).Name:Vault::Name(Room,S.Data.Rooms[Room])):TEXT("魔王城  ·  霜门"),469,758,242,23,0xf1d29c,0,true);
        Text(FString::Printf(TEXT("通路  %d 间    /    废墟  %d 间"),OpenCount,Count-OpenCount),700,757,242,15,0x93c1d2,0,true);
        const TCHAR* Hint=Pointing && !S.Data.Open(Room)?TEXT("修复废墟后，通往相邻房间的门将自动打开。"):
            Pointing && Room==Gate?TEXT("勇者从这里出发，跟随地上的箭头前往王座。"):
            Pointing && Room==Dais?TEXT("王座厅是终点。勇者抵达后，魔王会亲自迎战。"):
            TEXT("双击查看房间，拖入陷阱和怪物即可混合布防。");
        Text(Hint,469,791,668,15,0xc8d7e8,0);
        Btn(E::Portal,TEXT("前往酒馆"),1261,754,141,52,false,true,-1,15);
        Text(TEXT("沙盒  ·  金币无限"),1409,780,164,14,Tawny,1,true);
    }

    // A compact in-world room view. Gameplay actions still go through FRun.
    void ChamberHUD()
    {
        const int I=S.RoomView;
        const auto R=S.Data.Rooms[I];
        constexpr uint32 SlateBlue=0x0b1522,EdgeBlue=0x526576,HazeBlue=0xa3bed2,Frost=0xe8f2fa;
        constexpr uint32 FireTint=0xffb273,Glass=0x8ce4d8,OldGold=0xdabd89;
        const double Wide=Origin.X/Scale,Tall=Origin.Y/Scale;
        Wash(-Wide,720,1600+2*Wide,180+Tall,SlateBlue,SlateBlue,0,0,.9);
        auto Key=[&](E Cmd,int Param,const FString& Label,double X,double Y,double W,double H,uint32 Border,bool Able=true,bool Strong=false)
        {
            const bool Over=Hit(Able?Cmd:E::Block,X,Y,W,H,Param) && Able;
            Box(X,Y,W,H,Able?Over?Frost:Border:EdgeBlue,Able?1.:.55,5);
            Box(X+1,Y+1,W-2,H-2,Strong?Over?Frost:Border:Over?0x293d4c:SlateBlue,1.,4);
            Text(Label,X+7,Y+H*.5-1,W-14,16,Strong?SlateBlue:Able?Over?Frost:Border:EdgeBlue,1,true);
        };
        VaultIndex(I);
        const double Y=776;
        const int Prev=S.Neighbour(-1),NextRoom=S.Neighbour(1);
        Notelet(22,Y,440,95);
        Text((P.Set.Dusk && S.Data.Open(I)?P.Set.Interior(I).Name:Vault::Name(I,R)),40,Y+25,93,17,SealInk(),0,true);
        Text(Court::Active()?FString::Printf(TEXT("%s   %s  ·  %s"),*Court::Dimension(I),RoomName(R),
            S.Road.Contains(I)?TEXT("入侵路线"):TEXT("支路")):FString::Printf(TEXT("(%d, %d)   %s  ·  %s"),I/Cols,I%Cols,RoomName(R),
            S.Road.Contains(I)?TEXT("入侵路线"):TEXT("支路")),135,Y+25,305,14,Ink,2,true);
        Key(E::InspectCell,-1,TEXT("返回总览"),38,Y+46,147,37,HazeBlue);
        if(S.Testing && S.Combat())
        {
            Key(S.Speed?E::Pause:E::Normal,-1,S.Speed?TEXT("暂停"):TEXT("继续"),196,Y+46,118,37,HazeBlue);
            Key(S.Speed==2?E::Normal:E::Fast,-1,S.Speed==2?TEXT("恢复常速"):TEXT("加速 2×"),325,Y+46,119,37,HazeBlue);
            auto Vital=[&](double X,const TCHAR* Name,int Health,int Maximum,uint32 Color,const FString& State)
            {
                constexpr double W=213;
                Box(X,Y,W,95,EdgeBlue,.57,6);
                Box(X+1,Y+1,W-2,93,SlateBlue,.95,5);
                Text(Name,X+16,Y+34,98,16,Health?Frost:HazeBlue,0,true);
                Text(State,X+112,Y+34,W-128,15,Health?Color:HazeBlue,2,true);
                Box(X+16,Y+63,W-32,6,EdgeBlue,.67,2);
                if(Health>0)Box(X+16,Y+63,(W-32)*FMath::Min(double(Health)/Maximum,1.),6,Color,1.,2);
            };
            if(R.Slime())Vital(476,TEXT("大史莱姆"),S.Monster[I],40,Glass,FString::Printf(TEXT("%g / 40"),S.Monster[I]));
            const bool Burst=S.Jets[I]>.001;
            const TCHAR* Status=S.TrialHold>0.?S.CountAlive(true)>0?TEXT("突破房间"):TEXT("成功拦截"):
                Burst?TEXT("喷火陷阱触发"):S.Clash==I?TEXT("史莱姆迎战"):
                S.Heroes[C].Flee?TEXT("法师撤退"):S.RoomIndex>S.Road.Find(I)?TEXT("通过房间"):TEXT("勇者行进中");
            Text(TEXT("本房试战"),699,Y+27,182,14,HazeBlue,1,true);
            Text(S.Speed?Status:TEXT("已暂停"),699,Y+61,182,19,Burst?FireTint:Frost,1,true);
            for(int J=0;J<3;++J)
            {
                const auto& H=S.Heroes[J];
                const FString Info=H.HP==0?TEXT("倒下"):H.Flee?TEXT("撤退"):FString::Printf(TEXT("%d / %d"),H.HP,Life(J));
                Vital(896+J*228,HeroName(J),H.HP,Life(J),H.Hurt>0.?FireTint:OldGold,Info);
            }
            return;
        }
        Key(E::InspectCell,Prev,TEXT("上一间"),196,Y+46,118,37,HazeBlue,Prev>=0);
        Key(E::InspectCell,NextRoom,TEXT("下一间"),325,Y+46,119,37,HazeBlue,NextRoom>=0);
        if(!S.CanDress(I))
        {
            const bool Broken=R==ERoom::Broken,Cache=R==ERoom::Treasure;
            int Openings=0;
            for(int J:Court::Exits(I))
                Openings+=S.Data.Open(J) && !S.Data.Shuttered(I,J);
            const TCHAR* Hint=Broken?TEXT("废墟封路，修复后可放置机关和怪物。"):
                I==Gate?TEXT("讨伐队在门下集结，沿连通的房间前往王座。"):
                I==Dais?TEXT("魔王驻守于此。进入王座厅的勇者会向魔王发起挑战。"):
                TEXT("第一名进入的勇者取走宝箱后立即撤离。");
            const TCHAR* Title=Broken?TEXT("坍塌的拱廊"):Cache?TEXT("宝箱房"):I==Gate?TEXT("城堡入口"):TEXT("魔王所在");
            Box(476,Y,880,95,EdgeBlue,.68,7);
            Box(477,Y+1,878,93,SlateBlue,.96,6);
            Text(Title,501,Y+26,217,19,Broken?FireTint:OldGold,0,true);
            Text(Hint,501,Y+64,713,16,HazeBlue,0);
            Text(FString::Printf(TEXT("%s %d 间"),Broken?TEXT("修复后可连通"):TEXT("已连通"),Openings),
                1088,Y+27,239,15,Glass,2,true);
            if(Broken)Key(E::Repair,-1,S.Testing?TEXT("修复房间"):TEXT("修复  10 金币"),1371,Y,195,95,OldGold,S.Testing || S.Data.Gold>=RepairCost,true);
            else if(Cache)Key(E::Recover,int(It::Coffer),TEXT("收回宝箱"),1371,Y,195,95,OldGold,S.Planning(),true);
            else Key(E::InspectCell,-1,TEXT("完成查看"),1371,Y,195,95,OldGold,true,true);
            return;
        }
        auto Slot=[&](It Item,bool Active,double X,uint32 TintColor)
        {
            const bool FireSlot=Item==It::Fire;
            Box(X,Y,434,95,EdgeBlue,.68,7);
            Box(X+1,Y+1,432,93,SlateBlue,.96,6);
            Box(X+1,Y+20,3,55,Active?TintColor:EdgeBlue,1,1);
            Text(FireSlot?TEXT("陷阱"):TEXT("怪物"),X+21,Y+28,57,14,TintColor,0,true);
            Text(Active?Good(Item).Name:TEXT("空闲"),X+76,Y+27,161,18,Frost,0,true);
            Text(FString::Printf(TEXT("库存 %d"),S.Data.Qty(Item)),X+205,Y+28,86,14,HazeBlue,2);
            const FString Detail=FireSlot?FString(TEXT("每位勇者首次入房受到 10 点伤害")):
                FString::Printf(TEXT("生命 40    每秒攻击 %d    重甲双倍"),S.SlimePower());
            Text(Detail,X+21,Y+63,273,14,HazeBlue,0);
            const bool Can=S.CanPlace(Item,I);
            Key(Active?E::Recover:E::FitSlot,int(Item),Active?TEXT("收回"):Can?TEXT("放置"):TEXT("无库存"),
                X+311,Y+24,103,47,TintColor,Active || Can,!Active && Can);
        };
        Slot(It::Fire,R.Fire(),476,FireTint);Slot(It::Slime,R.Slime(),923,Glass);
        Key(S.Testing?E::Test:E::InspectCell,-1,S.Testing?(S.Chapter()?TEXT("开始测试战斗"):TEXT("本房试战")):TEXT("完成布防"),1371,Y,195,95,OldGold,true,true);
        if(S.NoticeTime>0)Text(S.Notice,330,Y-28,940,17,Frost,1,true,1,true);
    }
