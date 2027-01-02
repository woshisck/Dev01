    void BattleBanner()
    {
        const auto& W=S.Year.War;
        Plate(539,22,522,84);
        Text(FString::Printf(TEXT("第 %d 回合    ·    第 %d / %d 波    ·    勇者 %d 人"),
            W.Rounds,W.Waves,Charter::Formation(W.Event).Num(),W.Living(true)),555,46,490,17,Sun,1,true);
        const auto Plan=Charter::Formation(W.Event);
        const FString Later=W.Waves<Plan.Num()?FString::Printf(TEXT("下一波第 %d 回合入场，清场则提前"),Plan[W.Waves].Start):
            FString(TEXT("最后一波   ·   点击房间查看交战双方"));
        Text(Later,554,79,492,14,Accent());
    }
    void BattleKeys()
    {
        const auto& Y=S.Year;
        const auto& War=Y.War;
        for(int J=0;J<3;++J)
        {
            const double X=815.+J*158;
            const bool Ready=Y.CanUse(J) && !War.Cooling[J] && (J!=2 || War.Spent<2);
            Choice(Call::Order,J,J==0?TEXT("扬尘   R"):Charter::Skills[J],X,799,148,49,Y.Aim==J,Ready);
            const auto Desc=!Y.CanUse(J)?FString(J==1?TEXT("首胜后解锁"):TEXT("里程碑后解锁")):
                War.Cooling[J]?FString::Printf(TEXT("冷却 %d 回合"),War.Cooling[J]):
                J==2?FString::Printf(TEXT("剩余 %d 次"),2-War.Spent):FString(J?TEXT("单体 10 伤害"):TEXT("致盲 4 回合"));
            Text(Desc,X,865,148,13,Ready?Ivory:Tawny,1,false,1.,true);
        }
        Choice(Call::Log,0,TEXT("战报"),1290,746,106,44);
        Choice(Call::Auto,0,War.Auto?TEXT("停止连战"):TEXT("连续推进"),1407,746,164,44,War.Auto);
        Choice(Call::Next,0,S.Speed?TEXT("下一回合"):TEXT("已暂停"),1290,801,281,67,true,S.Speed && War.Anim<=.01,18);
        if(Y.Aim>=0)
        {
            Text(Y.Aim==0?TEXT("点击要扬尘的房间"):Y.Aim==1?TEXT("点击房间，再指定一名勇者"):TEXT("点选已使用加盖的房间"),810,768,310,15,Sun,1,true,1.,true);
            Choice(Call::CancelAim,0,TEXT("取消施法"),1135,747,138,41);
        }
        else Text(TEXT("拖动援军或消耗品到房间    ·    点击房间查看状态"),814,767,450,14,Light,1,true,1.,true);
    }
    void WarMarks()
    {
        if(S.Wiring && S.CanWire()){WireOverlay();return;}
        const auto& Y=S.Year;
        const auto& War=Y.War;
        const auto Dragged=P.Drag;
        if(S.ShowPath)Preview();
        for(int J=0;J<Court::Sites();++J)
        {
            const auto At=Court::Active()?Court::Core(J):Cell(J),Anchor=P.Screen(At,39.);
            const bool Eligible=Dragged!=It::None && Y.CanDrop(S.Data,Dragged,J);
            if(Eligible || J==Y.Area || (Y.Aim>=0 && S.Data.Open(J) && (Y.Aim!=2 || Y.Rooms[J].Used)))
                Outline(At,Court::Active()?Court::Site(J).Half-V2(42.,42.):Vault::Ledger({404.,238.}),Eligible?Jade:Sun,18.,Eligible?4.:2.3);
            if(Anchor.X<20 || Anchor.X>1580 || Anchor.Y<71 || Anchor.Y>776)continue;
            const auto& Site=Y.Rooms[J];
            if(!Y.InBattle())
            {
                const bool Base=Site.Base!=It::None;
                if(!Base && (J==Gate || J==Dais || !S.Data.Open(J)))continue;
                const double W=Court::Active()?(Site.Extra==It::None?104.:141.):(Site.Extra==It::None?129.:194.);
                const FString Title=FString(Site.RoomTitle())+(Site.Extra!=It::None?FString(TEXT("  +  "))+Charter::Name(Site.Extra):FString());
                const double U=Anchor.X-W*.5,V=Anchor.Y+(Court::Active()?21.:33.);
                Plate(U,V,W,32,Eligible);
                Text(Title,U+7,V+15,W-14,13,Base?Pale:Ivory);
                // The nameplate sits on the walkable floor. Let both
                // clicks and short drags reach the actual room underneath;
                // a cached HUD hit from the frame before a drag would
                // otherwise absorb the release on the beast court's aisle.
                if(!Court::Active() && Dragged==It::None)AreaKey(Call::Room,J,U,V,W,32);
                continue;
            }
            const auto& Zone=War.Zones[J];
            FString Effects;
            if(Zone.Sand)Effects+=FString::Printf(TEXT("尘%d "),Zone.Sand);
            if(Zone.Seal)Effects+=FString::Printf(TEXT("封%d "),Zone.Seal);
            if(Zone.Smoke)Effects+=TEXT("静默 ");
            if(Zone.Acid)Effects+=TEXT("破甲 ");
            if(!Effects.IsEmpty())
            {
                Outline(At,Court::Active()?Court::Site(J).Half-V2(54.,54.):Vault::Ledger({401.,235.}),Zone.Seal?Red:Lilac,15.,2.);
                Text(Effects,Anchor.X-109.,Anchor.Y+49.,218,14,Pale,1,true,1.,true);
            }
            if(Site.Extra!=It::None && Dragged==It::None)
            {
                const auto Which=Site.Extra==It::Log?FString::Printf(TEXT("悬木 · %s"),Charter::Compass[Site.Direction]):FString(TEXT("落石"));
                // A north-row button must clear the wave banner and HP bars.
                const bool UnderHeader=Anchor.Y<201. && (Anchor.X<398. || Anchor.X>1150. || (Anchor.X>457. && Anchor.X<1143.));
                const double ControlY=UnderHeader?Anchor.Y+71.:Anchor.Y-91.;
                Choice(Call::Trigger,J,Site.Used?TEXT("已用 · ")+Which:Which,FMath::Clamp(Anchor.X-74.,10.,1442.),ControlY,148,37,
                    !Site.Used && War.Living(true,J)>0,!Site.Used && War.Living(true,J)>0,13);
            }
        }
        if(Y.InBattle())
        {
            for(int J=0;J<Court::Sites();++J)
            {
                const int Allies=War.Living(false,J),Hostiles=War.Living(true,J);
                if(!Hostiles && !Allies)continue;
                const auto Mark=P.Screen(Cell(J),11.);
                const auto HP=[&](bool Enemy)
                {
                    int Remaining=0,Max=0;
                    for(const auto& U:War.Units)if(U.CellId==J && U.Alive() && U.Human()==Enemy)
                    {Remaining+=U.HP;Max+=U.Info().MaxHP;}
                    return double(Remaining)/FMath::Max(1,Max);
                };
                for(bool Enemy:{false,true})
                {
                    const int N=Enemy?Hostiles:Allies;
                    if(!N)continue;
                    V2 At=Mark;
                    if(Court::Active() && Enemy)
                    {
                        V2 Place=V2::ZeroVector;
                        for(const auto& U:War.Units)if(U.CellId==J && U.Alive() && U.Human())
                            Place+=U.TravelPoint(U.Aisle);
                        At=P.Screen(Place/double(N),11.);
                    }
                    const auto Q=At+V2(Enemy?-102.:102.,-49.);
                    Health(Q,HP(Enemy),Enemy?Red:Jade,82.);
                    Text(FString::Printf(TEXT("%s ×%d"),Enemy?TEXT("勇者"):J==Dais?TEXT("王座"):TEXT("守方"),N),
                         Q.X-46,Q.Y-17,92,13,Ivory,1,true,1.,true);
                }
            }
            for(const auto& Cue:War.Cues)
            {
                if(Cue.Wait>0.)continue;
                const V2 Q=P.Screen(Cell(Cue.CellId),0.);
                Text(Cue.Caption,Q.X-111,Q.Y+22.,222,15,Cue.Tint,1,true,FMath::Min(Cue.Left*4.,1.),true);
            }
            return;
        }
        if(Y.Area>=0 && Dragged==It::None && S.Data.Rooms[Y.Area].Shell!=ERoom::Throne)PostCard(Y.Area);
    }
    void PostCard(int J)
    {
        const auto& Y=S.Year;
        const auto& Post=Y.Rooms[J];
        const bool Open=S.Data.Open(J);
        const double X=P.Screen(Cell(J)).X>=800?166.:1043.,V=241.;
        Plate(X,V,391,284);Hit(E::Block,X,V,391,284);
        const TCHAR* Title=J==Gate?TEXT("地宫入口"):!Open?TEXT("废墟"):Post.RoomTitle();
        Text(Court::Active()?FString::Printf(TEXT("%s   ·   %s"),Court::Site(J).Name,Title):FString::Printf(TEXT("第 %02d 室   ·   %s"),J+1,Title),X+22,V+33,271,18,Sun,0,true);
        Choice(Call::CancelAim,0,TEXT("收起"),X+293,V+17,79,38,false,true,13);
        const FString Body=J==Gate?FString(TEXT("波次从这里入场。向王座推进时，默认每间驻留四回合。")):
            !Open?FString(TEXT("修复后可接通相邻房间。打开捷径也会改变勇者的进攻路线。")):
            Post.Base==It::None?FString(TEXT("拖入一件基础道具。魔物、陷阱、巢穴、牢笼只能选择一种。")):Charter::Copy(Post.Base);
        if(Court::Active())Text(Court::Dimension(J),X+23,V+62,342,14,Sun,0);
        CopyLines(Body,X+23,V+91,345,17,14,Ivory);
        if(J==Gate)return;
        if(!Open)
        {
            Choice(Call::Fix,J,TEXT("修复   ·   10 金币"),X+31,V+198,329,58,true,S.Data.Gold>=RepairCost);
            return;
        }
        if(Post.Base==It::None)return;
        const auto Label=Post.Extra==It::None?FString(TEXT("可加盖一次")):
            FString::Printf(TEXT("加盖   %s    %s"),Charter::Name(Post.Extra),Post.Extra==It::Log?Charter::Compass[Post.Direction]:TEXT("每日一次"));
        Text(Label,X+23,V+168,344,15,Accent(),0);
        Choice(Call::Collect,J,Post.Prisoners?TEXT("有俘虏，不能收回"):Post.Fee()?FString::Printf(TEXT("收回   ·   %d %s"),
            Post.Fee(),Post.Souls()?TEXT("灵魂"):TEXT("金币")):FString(TEXT("免费收回")),X+31,V+202,329,54,false,Post.Refundable(S.Data));
    }
