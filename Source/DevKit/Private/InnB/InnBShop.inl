    FVector2D OnFloor(double X,double Y,double Height)const
    {
        return P.Project(P.Set.InnPoint({X,Y},Height));
    }
    void Order(int Seat)
    {
        int I=S.SeatAt(Seat);if(I<0)return;
        const auto& O=S.Orders[I];const auto& A=S.Profile(O.Role);
        const auto Pt=OnFloor(0,141,177);
        // Clear the knight's crest while keeping the guest's feet clickable.
        const double X=Pt.X,Y=Pt.Y-88+FMath::Sin(S.Clock*2.4+Seat*2.8)*3.;
        bool Active=S.Panel==EPanel::Guest && S.Talking==I;
        bool H=!S.Busy() && AreaHit(Seat?ECmd::Right:ECmd::Left,X-99,Y-53,198,291);
        const bool Feed=Active && P.Drag>=0;
        const bool Correct=Feed && P.Drag==O.Want && S.Qty[O.Want]>0;
        const uint32 Rim=Feed && !Correct?Pink:Active?Lake:H?Sun:0xc48845;
        const double W=H||Active?147:119;
        Box(X-10,Y+49,20,18,Deep,.45f,9);
        Disk(X,Y+51,17,Cream,Rim);
        Tile(X-W*.5-3,Y-43,W+6,92,Wood,Deep,30);
        Tile(X-W*.5,Y-44,W,89,Cream,Rim,29);
        Icon(O.Want,X-10,Y,Active||H?77:69);
        Disk(X+W*.5-12,Y+28,36,Active?Coast:Wood,Active?Lake:Sun);
        Mid(TEXT("1"),X+W*.5-29,Y+28,34,16,White);
        if(H || Active)
        {
            Tile(X-88,Y-86,176,39,Deep,Rim,14);
            Label(Feed?(Correct?TEXT("交货"):TEXT("换货")):A.Name,X-72,Y-67,71,15,Feed?Rim:Paper,0,true);
            Icon(Coin,X+28,Y-67,29);Label(Num(S.SalePrice(O)),X+48,Y-67,34,15,Sun,0,true);
        }
        if(Feed)
        {
            Disk(X+W*.5-12,Y+28,36,Rim,White);
            if(Correct)TickMark(float(X+W*.5-12),float(Y+28));else Cross(float(X+W*.5-12),float(Y+28),Wood,6);
        }
        if(H && !Active)Hint(O.Want,Goods[O.Want].Name,FString(A.Name)+TEXT("  ·  ")+A.Habit+TEXT("     点击接单"));
    }
    void Station(ECmd C,int I,FVector2D Pos,bool Hot,const FString& What,int Badge=-1)
    {
        const double X=Pos.X,Y=Pos.Y-28;
        const bool H=AreaHit(C,X-96,Y-53,192,184);
        const uint32 Accent=Hot?Sun:Line;
        const double D=H?96.:Hot?82+Wave()*5.:68.;
        Disk(X,Y,D+6,Deep,Deep);
        Disk(X,Y,D,H?Cream:Hot?Wood:Bg,H?White:Accent);
        Icon(I,X,Y,D-6);
        if(Badge>=0){Disk(X+34,Y+24,37,Plum,Sun);Icon(Badge,X+34,Y+24,32);}
        if(H || Hot)
        {
            const double W=FMath::Max(91.,What.Len()*20.+31.);
            Tile(X-W*.5,Y-D*.5-38,W,34,H?Cream:Deep,Sun,13);
            Mid(What,X-W*.5+5,Y-D*.5-21,W-10,14,H?Wood:Sun);
        }
    }
    // One short objective, with a tiny illustrated before/after instead of a persistent paragraph.
    void Suggest(int I,const FString& What,int To=-1,ECmd Act=ECmd::None,const FString& Action=FString(),int Badge=-1)
    {
        const bool Button=Act!=ECmd::None;
        const double W=(To>=0?172.:93.)+FMath::Max(200.,What.Len()*23.+43.)+(Button?229:0);
        const double X=800-W*.5;
        PanelBox(X,782,W,95,0xa57e4a);
        Icon(I,X+49,829,66);
        if(To>=0){Arrow(float(X+99),829);Icon(To,X+150,829,58);}
        const double L=To>=0?192.:93.;
        Label(What,X+L,829,W-L-(Button?249:23),18,Paper,0,true);
        if(Button)Btn(Act,Action,X+W-233,798,215,60,Act==ECmd::Castle?Iris:Sun,true,true,Badge);
    }
    void Objective()
    {
        using Cmd=ECmd;
        if(S.Place==EPlace::Morning){Morning();return;}
        if(S.Chronicle && WeekGoal())return;
        if(S.Place==EPlace::Shop)
        {
            int I=S.WaitingForSale();
            if(S.Ripe && S.Day==2){Suggest(Pixie,TEXT("先取出昨晚的面包"),Bread,Cmd::Cabinet,TEXT("去取货"),Pantry);return;}
            if(I<0){Suggest(Pixie,S.Sales?TEXT("客人会自己去餐桌"):TEXT("等客人走到吧台"));return;}
            int WantedItem=S.Orders[I].Want;
            if((WantedItem==Sword||WantedItem==Coat)&&!S.Qty[WantedItem])
                Suggest(Pixie,TEXT("把昨晚的战利品修好出售"),WantedItem,Cmd::Forge,TEXT("铁匠台"),AnvilArt);
            else Suggest(Pixie,S.Day==1?TEXT("点气泡或右键点勇者"):S.Day==2?TEXT("在吧台接单，也能打听情报"):TEXT("先闲聊，再决定卖什么"),WantedItem,
                I>=0 && S.Orders[I].Seat?Cmd::Right:Cmd::Left,TEXT("接单"),Cloche);
        }
        else if(S.Place==EPlace::Dusk)
        {
            if(S.InvasionPaused())Suggest(Pixie,TEXT("入侵已暂停，战利品守住后入库"),-1,Cmd::VisitKeep,TEXT("继续守城"),Fortress);
            else if(S.RaidWon)Suggest(Pixie,TEXT("补完货，回魔王城结算和培育"),-1,Cmd::VisitKeep,TEXT("返回魔王城"),Fortress);
            else if(S.Other.Place==EPlace::Palace || S.Other.Place==EPlace::Books)Suggest(Pixie,TEXT("从魔王宫返回房间布防"),-1,Cmd::VisitKeep,TEXT("回魔王宫"),Fortress);
            else if(!S.Formula)Suggest(Pixie,S.FarmerAge>=3?TEXT("买一袋面粉，送配方"):TEXT("农户来送面粉了"),Flour);
            else if(S.Qty[Dough] && S.Day==1)Suggest(Pixie,TEXT("把面团放进发酵室"),Pantry,Cmd::Cabinet,TEXT("入柜"),Dough);
            else if(!S.CanEndShop())Suggest(Pixie,TEXT("面粉和井水能揉成面团"),Board,Cmd::Mill,TEXT("去揉面"),Dough);
            else Suggest(Pixie,S.Day==1?TEXT("面包明早取，先去守住王座！"):S.ClosedToday?TEXT("闭店也要守城，先备好物资"):
                S.Day==2?TEXT("去修房间，试着让一人带宝离开"):TEXT("物资备齐后，去布置房间"),-1,
                Cmd::Castle,S.Day==1?TEXT("打烊守城"):TEXT("前往魔王城"),Fortress);
        }
    }
    void Activity()
    {
        const TCHAR* Verbs[]={TEXT(""),TEXT(""),TEXT("送餐"),TEXT("揉面"),TEXT("送去发酵"),TEXT("取面包"),TEXT("诱捕"),TEXT("制作"),TEXT("培育"),TEXT("炼药")};
        const int Pics[]={-1,-1,S.Tray,Dough,Pantry,Bread,Slime,S.Recipe,Slime,S.Blend};
        const int T=int(S.Task);
        const auto Pt=S.Task==ETask::Brew?OnFloor(-520,237,210):
            S.Task==ETask::Load||S.Task==ETask::Collect?OnFloor(530,-232,243):
            S.Panel==EPanel::Forge?OnFloor(535,230,230):OnFloor(-530,-222,213);
        const double X=FMath::Clamp(Pt.X,62.,1538.),Y=FMath::Clamp(Pt.Y-44.,142.,701.);
        const bool Walk=!S.Route.IsEmpty();
        const double Amount=Walk?.3:FMath::Clamp(double(S.Work/FRun::Duration(S.Task)),0.,1.);
        Disk(X,Y,88,Deep,Gilt);
        if(Walk)
        {
            for(int i=0;i<3;i++)Disk(X-13+i*13,Y+25,6,Wave()+.35>i*.4?Sun:Line,Line);
        }
        else Ring(X,Y,41,Amount,Lake,6.f);
        Icon(Pics[T],X,Y-(Walk?5:0),54);
        PanelBox(572,790,456,79);
        Icon(Hostess,618,829,64);
        Label(Verbs[T],669,828,102,18,Paper,0,true);
        if(!Walk)Bar(778,825,101,Amount,Lake,9);
        else for(int J=0;J<3;J++)Arrow(783.f+34*J,828,Wave()+.4>J*.4?Sun:Line);
        Btn(ECmd::Cancel,TEXT("取消"),902,805,110,47,Muted);
    }
    void Rewards()
    {
        if(P.LastDone==ETask::Serve && P.LastPrice && S.PaidAge<1.9f && S.PaidTable>=0)
        {
            const auto Start=OnFloor(-108,150,186);
            for(int j=0;j<P.LastPrice && j<5;++j)
            {
                const double T=(S.PaidAge-.086*j)/.75;if(T<0||T>=1)continue;
                const double F=T*T*(3-2*T);
                const double X=FMath::Lerp(Start.X,StockX(0)-20,F)+(j-1)*24*FMath::Sin(T*PI);
                const double Y=FMath::Lerp(Start.Y,50.,F)-80*FMath::Sin(T*PI);
                Icon(Coin,X,Y,42.-9*T);
            }
            const double Y=Start.Y+16-S.PaidAge*23;
            Tile(Start.X-54,Y-22,108,44,Wood,Sun,18);
            Icon(Coin,Start.X-28,Y,37);Mid(TEXT("+")+Num(P.LastPrice),Start.X-7,Y,50,19,Sun);
        }
        else if(P.DoneAge<1.8f && P.LastProduct>=0 && S.Panel==EPanel::None && !S.Busy())
        {
            double D=FMath::Min(1.,P.DoneAge*6.);
            const auto V=OnFloor(-177,217,163);
            double X=V.X+(S.Position.X>410?-126:S.Position.X< -410?125:0),Y=FMath::Clamp(V.Y-36-53*D,144.,653.);
            Disk(X,Y,82,Deep,Lake); Icon(P.LastProduct,X,Y,69);
            Tile(X+11,Y+18,54,32,Coast,Lake,13);
            Mid(P.LastDone==ETask::Load?TEXT("入柜"):P.LastDone==ETask::Collect?TEXT("+4"):P.LastProduct==Ale?TEXT("+2"):TEXT("+1"),X+13,Y+34,50,14,Lake);
        }
    }
    void Floor()
    {
        if(!S.Busy() && S.Panel==EPanel::Lab){Alchemy();return;}
        if(!S.Busy() && S.Panel==EPanel::Garden){Farm();return;}
        if(!S.Busy() && S.Panel==EPanel::Shut){ClosedNotice();return;}
        if(S.Place==EPlace::Shop)
        {
            Order(0);Order(1);
            if(S.Panel==EPanel::None)for(int i=0;i<S.Num;++i)
            {
                auto& OrderNow=S.Orders[i];
                if(OrderNow.State!=EVisit::Eating)continue;
                auto At=OnFloor(TableX(OrderNow.Seat),-113,210);
                Tile(At.X-124,At.Y-36,248,43,Deep,Line,17);
                Mid(OrderNow.Special?(OrderNow.Want==Bread?TEXT("拉丝了！再来一份！"):TEXT("这把装备……好眼熟。")):
                    OrderNow.Lied?TEXT("走上路，攻略收好了！"):OrderNow.Effect>=0?TEXT("今天味道有点特别…"):
                    S.Chronicle && S.Day==2 && OrderNow.Role==0?TEXT("这把剑怎么像我昨天那把？"):
                    S.Day==1?TEXT("这个本，首杀还在吗？"):OrderNow.Role==1?TEXT("爆率不错，喊人来刷！"):TEXT("今晚再开一把！"),At.X-120,At.Y-16,240,14,Paper);
            }
        }
        if(!S.Busy())
        {
            if(S.Place==EPlace::Dusk && S.FarmerAge>=3)
                Station(ECmd::Farmer,FarmerFace,OnFloor(0,-122,243),!S.Formula,TEXT("农户"),S.Formula?-1:int(Flour));
            Station(ECmd::Mill,Board,OnFloor(-530,-232,162),S.Formula && S.Qty[Flour] && !S.Qty[Dough]&&!S.Baking&&!S.Ripe,TEXT("工作台"));
            if(S.Formula)
                Station(ECmd::Cabinet,Pantry,OnFloor(530,-234,195),S.Ripe||S.Qty[Dough],S.Ripe?TEXT("可取货"):S.Baking?TEXT("发酵中"):TEXT("发酵室"),
                    S.Ripe?int(Bread):S.Baking?int(NightMoon):-1);
            if(S.Day>=2)
            {
                Station(ECmd::Garden,GardenArt,OnFloor(-530,-4,132),S.RipeBed(0)||S.RipeBed(1),
                    S.RipeBed(0)||S.RipeBed(1)?TEXT("可收成"):TEXT("花圃"));
                if(S.Day>=3)Station(ECmd::Lab,Cauldron,OnFloor(-520,231,177),S.Day==3 && !S.Qty[Dizzy] && !S.Qty[Greed],TEXT("炼金锅"));
                if(S.Place!=EPlace::Dusk)Btn(ECmd::Farmer,TEXT("补货"),1356,115,190,57,Sun,false,true,FarmerFace);
                bool Pending=false;
                for(const auto& O:S.Orders)if(O.State==EVisit::Counter && (O.Want==Sword||O.Want==Coat) && !S.Qty[O.Want])Pending=true;
                Station(ECmd::Forge,AnvilArt,OnFloor(535,248,173),Pending,TEXT("铁匠台"),S.Qty[WornSword]?int(WornSword):S.Qty[WornCoat]?int(WornCoat):-1);
            }
        }
        Rewards();
        if(S.Busy())Activity();
        else if(S.Panel!=EPanel::None)Panel();
        else Objective();
    }
    void Slot(int I,double X,double Y,bool Chosen=false,bool Wrong=false)
    {
        const bool Has=I==Water || S.Qty[I]>0;
        const bool H=AreaHit(Pick(I),X-46,Y-49,92,101);
        const uint32 Tint=Wrong?Pink:Chosen?Lake:H?Sun:Line;
        if(H||Chosen)Y-=5;
        if(Wrong && S.NoticeTime>4.5)X+=FMath::Sin(S.NoticeTime*56)*4;
        Tile(X-44,Y-44,88,88,Wrong?Wood:Chosen?Coast:H?Grape:Deep,Tint,18);
        Icon(I,X,Y-2,H?76:68,Has?1.f:.36f);
        Tile(X+12,Y+18,39,29,Deep,Tint,11);
        if(I==Water)Mid(TEXT("免费"),X+13,Y+32,37,12,Lake);
        else Mid(Num(S.Qty[I]),X+13,Y+32,37,15,Has?Paper:Pink);
        if(Chosen)
        {
            Disk(X-31,Y-32,32,Tint,White);
            if(Wrong)Cross(float(X-31),float(Y-32),Wood,6.f);else TickMark(float(X-31),float(Y-32));
        }
        if(H && !Chosen)ItemHint(I);
    }
    void RumorStrip()
    {
        auto& O=S.Orders[S.Talking];
        const bool Can=S.CanDose();
        int W=S.Day==1?494:S.Day==2||!Can?735:1170;
        double L=800-W*.5;
        PanelBox(L,553,W,85,0x866a99);
        Btn(ECmd::Talk,O.Exposed?TEXT("要原味"):O.Talked?TEXT("再聊聊"):TEXT("闲聊"),L+18,568,166,55,Iris,false,!O.Exposed,ChatArt);
        if(S.Day==1)Mid(TEXT("客人拿到货就会自己入座"),L+189,595,W-202,15,Muted);
        if(S.Day>=2)
        {
            if(S.Day>=3)
                Btn(ECmd::Lie,O.Lied?TEXT("已指上路"):TEXT("骗去上路"),L+198,568,195,55,Sun,false,O.Talked&&!O.Lied && !O.Exposed && S.Talking<S.Raiders(),MapArt);
            else Mid(TEXT("听听今晚的打算"),L+184,595,229,15,Muted);
            Icon(Reveal,L+445,595,43);
            const bool Wary=S.Careful(O.Role);
            Mid((Wary?TEXT("警觉 "):TEXT("验货 "))+Num(S.Detect(O.Role)),L+470,594,121,15,Wary?Pink:Paper);
            if(Wary && P.Cursor.X>=L+418 && P.Cursor.X<L+591 && P.Cursor.Y>=558 && P.Cursor.Y<=632)
                Hint(Reveal,TEXT("老客开始仔细验货"),TEXT("吃过亏会提高验货值。正常卖一次原味商品即可恢复。"));
            if(!Can)Mid(O.Exposed?TEXT("已识破"):S.Day==2?TEXT("打听情报"):TEXT("装备"),L+580,594,145,14,O.Exposed?Pink:Muted);
            else for(int j=0;j<2;++j)
            {
                int I=j?Greed:Dizzy;bool Stock=S.Qty[I]>0,Selected=S.Magic==I;
                FString T=Selected?TEXT("撤下 · 隐蔽 ")+Num(S.Cover(I)):Stock?
                    FString(Name(I))+TEXT("  ")+Num(S.Cover(I)):TEXT("调制")+FString(Name(I));
                double X=L+604+276*j;
                Btn(j?ECmd::SpikeGold:ECmd::SpikeDaze,T,X,568,261,55,Stock&&S.Cover(I)<S.Detect(O.Role)?Pink:Iris,Selected,true,I);
                if(P.Cursor.X>X && P.Cursor.X<X+261 && P.Cursor.Y>568 && P.Cursor.Y<623)
                    Hint(I,Stock?TEXT("混入商品  ·  隐蔽度 ")+Num(S.Cover(I)):TEXT("打开炼金锅"),Goods[I].Desc);
            }
        }
        if(O.Exposed)
        {
            PanelBox(488,114,624,107,Pink);
            Icon(Reveal,544,167,79);
            Label(TEXT("验货失败 · 药剂已消耗"),607,147,456,16,Pink,0,true);
            Label(TEXT("“味道不对！换一份原味的，我照付钱。”"),608,185,464,16,Paper);
        }
        else if(O.Talked)
        {
            PanelBox(488,114,624,107,0x99754a);
            Icon(VisitorFace+O.Role,544,167,88);
            Label(O.Lied?TEXT("已标记上路"):S.Returner(O.Role)?TEXT("复活玩家  ·  旧攻略"):S.Profile(O.Role).Name,607,147,456,15,Sun,0,true);
            Label(S.Gossip(S.Talking),608,185,477,16,Paper);
        }
    }
    void Exchange()
    {
        RumorStrip();
        const auto& O=S.Orders[S.Talking];const auto& A=S.Profile(O.Role);
        if(S.Chronicle)SpecialOffer(O);
        const auto& Gd=Goods[O.Want];
        const bool OK=S.CanServe(),Wrong=S.Tray>=0 && !OK;
        const bool Need=!S.Qty[O.Want];
        Disk(209,736,104,Wood,Gilt);Icon(VisitorFace+O.Role,209,735,106);
        Label(A.Name,279,706,92,23,Paper,0,true);Label(A.Job,365,707,131,15,Muted);
        Icon(A.Bait,299,757,38);Label(A.Habit,329,757,120,16,Sun,0,true);
        Stat(Heart,A.Hp,185,828);Stat(Sword,A.Atk,278,828);Stat(Guard,A.Def,362,828);
        Box(451,688,1,159,Line);
        Icon(O.Want,498,703,48);
        Label(O.Special?(O.Want==Bread?TEXT("拉丝面包"):O.Want==Sword?TEXT("薄刃短剑"):TEXT("松扣皮甲")):Gd.Name,537,702,161,18,Sun,0,true);
        const int N=S.Day==1?2:5;
        if(S.Day>1)
        {
            bool Raider=S.Talking<S.Raiders();
            Mid(Raider?TEXT("今晚进本"):TEXT("只来买货"),703,703,128,15,Raider?Iris:Muted);
            if(!S.Tutorial())Btn(ECmd::Reject,TEXT("婉拒"),837,680,110,42,Pink);
        }
        for(int i=0;i<N;i++)Slot(i,516+i*95,793,i==S.Tray,i==S.Tray && Wrong);
        if(N==2)Label(OK?TEXT("可以交货了"):Wrong?TEXT("和订单不符"):TEXT("也可直接拖给客人"),696,793,212,15,Wrong?Pink:Muted);
        Arrow(942,795,OK?Lake:Sun);
        const bool H=AreaHit(ECmd::TrayTarget,971,682,172,171);
        const bool Drag=P.Drag>=0;
        const uint32 Tint=(Drag?P.Drag!=O.Want:Wrong)?Pink:Drag||OK?Lake:Line;
        Tile(976,692,158,151,H?Grape:Deep,Tint,23);
        if(S.Tray>=0)Icon(S.Tray,1055,748,88);
        else Icon(Cloche,1055,748,87,Drag?.42f:.75f);
        if(S.Magic>=0){Disk(1105,780,57,Grape,Iris);Icon(S.Magic,1105,779,49);}
        Mid(Wrong?TEXT("换一件"):OK?TEXT("已备好"):TEXT("托盘"),984,816,142,15,Wrong?Pink:OK?Lake:Muted);
        Icon(Coin,1203,715,41);Label(TEXT("+")+Num(S.SalePrice(O)),1231,715,71,23,Sun,0,true);
        if(S.Magic>=0)Mid(S.Cover(S.Magic)>=S.Detect(O.Role)?TEXT("能瞒过"):TEXT("会识破"),1304,717,103,14,S.Cover(S.Magic)>=S.Detect(O.Role)?Lake:Pink);
        else if(O.Special)Mid(O.Want==Bread?TEXT("名望 +1"):TEXT("一次耐久"),1303,717,107,14,Lake);
        else if(O.Want==Bread||O.Want==Ale)Mid(TEXT("无加成"),1311,717,87,14,Muted);
        else{Icon(O.Want==Potion?int(Heart):O.Want==Coat?int(Guard):int(Sword),1331,714,34);
            Label(O.Want==Potion?TEXT("+3"):TEXT("+1"),1357,715,52,17,Pink,0,true);}
        if(Need)
        {
            const bool GetBread=O.Want==Bread && S.Ripe;
            const bool Buy=O.Want==Bread && !S.Ripe;
            const bool Gear=O.Want==Sword || O.Want==Coat;
            const bool Old=Gear && S.Qty[O.Want==Sword?WornSword:WornCoat]>0;
            const int MissingCost=Gear?(S.Qty[Iron]?0:3)+(S.Qty[Hide]?0:2):
                GetBread || (O.Want==Ale && S.Qty[Malt]) || (O.Want==Potion && S.Qty[Herb])?0:2;
            if(!Old && S.Day>=2 && S.Coins()<MissingCost)
            {
                Btn(ECmd::Garden,TEXT("去花圃筹钱"),1164,763,246,71,Lake,true,true,GardenArt);
                return;
            }
            Btn(GetBread?ECmd::Cabinet:Buy?ECmd::Farmer:Gear?ECmd::Forge:ECmd::Mill,
                GetBread?TEXT("去取货"):Buy?TEXT("去补货"):Gear?TEXT("去铁匠台"):TEXT("去制作"),1164,763,246,71,Sun,true,true,
                GetBread?Pantry:Buy?FarmerFace:Gear?AnvilArt:Board);
        }
        else Btn(ECmd::Deliver,S.Magic>=0?(S.Cover(S.Magic)<S.Detect(O.Role)?TEXT("仍要掺入？"):TEXT("掺入并交付")):TEXT("柜台交付"),1164,763,246,71,Sun,true,OK,Cloche);
    }
    void Market()
    {
        Icon(FarmerFace,221,763,137);
        Label(TEXT("村庄农户"),309,722,218,21,Sun,0,true);
        Label(!S.Formula?TEXT("买面粉，送配方"):S.Day==1?TEXT("一袋面粉做四份"):TEXT("点商品补货"),308,775,240,16,Paper);
        Stat(Coin,S.Coins(),326,823,Sun);
        const int Types[]={Flour,Malt,Herb,Iron,Hide,Bread,Ale};
        const ECmd Buy[]={ECmd::BuyFlour,ECmd::BuyMalt,ECmd::BuyHerb,ECmd::BuyIron,ECmd::BuyHide,ECmd::BuyBread,ECmd::BuyAle};
        const int N=S.Day==1&&!S.RaidWon?(S.Formula?2:1):7;
        for(int j=0;j<N;j++)
        {
            int I=Types[j],Price=I==Iron?3:2;
            const double X=N>2?504+j*129.:585+j*163.;
            const double W=N>2?120.:146.;
            const bool Afford=S.Coins()>=Price;
            bool Hover=AreaHit(Afford?Buy[j]:ECmd::None,X,687,W,167);
            double Y=Hover?682:687;
            Tile(X,Y,W,167,Hover?Grape:Deep,Hover?Sun:Line,18);
            Icon(I,X+W*.5,Y+46,76,Afford?1.f:.45f);
            Mid(FString(Name(I))+(I==Ale?TEXT(" ×2"):TEXT("")),X+5,Y+99,W-10,15,Paper);
            Tile(X+8,Y+117,W-16,42,Afford?Sun:Slate,Afford?Cream:Line,11);
            Icon(Coin,X+W*.5-16,Y+138,32);Label(Num(Price),X+W*.5+8,Y+137,38,17,Afford?Deep:Pink,0,true);
            if(Hover)Hint(I,Goods[I].Name,TEXT("持有 ")+Num(S.Qty[I])+TEXT("   ")+Goods[I].Desc);
        }
        if(N==1)
        {
            Mid(TEXT("+"),792,764,50,23,Sun);Icon(RecipeNote,915,753,108);Arrow(1016,761);
            Icon(Bread,1110,753,115);Mid(TEXT("黑面包配方"),1006,827,207,15,Cream);
        }
    }
    void Cabinet()
    {
        Icon(Pantry,230,760,143);Label(TEXT("发酵室"),328,722,210,21,Sun,0,true);
        Label(S.Ripe?TEXT("发酵完成"):S.Baking?TEXT("明早取货"):S.CanLoad()?TEXT("放入面团过夜"):TEXT("先去工作台揉面"),328,777,225,16,S.Ripe?Lake:Paper);
        Icon(Dough,600,758,112,S.Ripe?.42f:1.f);Arrow(710,760);
        Icon(S.Ripe?DaySun:NightMoon,797,758,87);Arrow(875,760);
        Icon(Bread,973,758,113);Mid(TEXT("× 4"),1018,796,72,20,Sun);
        Btn(S.Ripe?ECmd::Collect:ECmd::Load,S.Ripe?TEXT("取出面包"):S.Baking?TEXT("发酵中"):TEXT("放入面团"),
            1151,737,245,67,S.Ripe?Lake:Sun,true,S.CanLoad()||S.Ripe);
    }
    void RecipeTab(int Index,int I,double X)
    {
        const double L=X+Index*91;
        const bool Hover=AreaHit(Pick(I),L,746,83,92);
        const bool Selected=S.Recipe==I;
        Tile(L,750,80,79,Selected?Wood:Deep,Hover||Selected?Sun:Line,16);
        Icon(I,L+40,787,Hover?70:61);
        if(Hover)ItemHint(I);
    }
    void Workshop()
    {
        const bool Trap=S.Panel==EPanel::Trap,Metal=S.Panel==EPanel::Forge;
        const int Product=Trap?int(Slime):S.Recipe;
        const int First=Trap?Bread:Metal?Iron:S.Ingredient();
        const int Second=Trap?Ale:Metal?Hide:Water;
        const bool Ready=S.CanMake(),Fixed=S.Restoring();
        Icon(Trap?Jar:Metal?AnvilArt:Board,195,704,62);
        Label(Trap?TEXT("史莱姆诱捕器"):Metal?TEXT("铁匠台"):TEXT("工作台"),244,701,241,21,Trap?Lake:Sun,0,true);
        if(Metal)
        {
            RecipeTab(0,Sword,169);RecipeTab(1,Coat,169);
            Mid(TEXT("选成品"),344,790,106,15,Muted);
        }
        else if(!Trap)
        {
            int N=0;
            if(S.Formula)RecipeTab(N++,Dough,162);
            RecipeTab(N++,Ale,162);
            if(S.Day>1)RecipeTab(N,Potion,162);
            if(N==1)Label(TEXT("酿两杯麦酒"),265,788,175,17,Muted);
        }
        else
        {
            Label(TEXT("各放一份诱饵"),167,767,310,17,Paper);
            Label(TEXT("伏击伤害  ")+Num(S.SlimeDamage()),167,815,281,16,Lake);
        }
        Box(459,688,1,159,Line);
        if(Metal)
        {
            Slot(S.Worn(),531,750,Fixed);Mid(Name(S.Worn()),472,831,118,14,Sun);
            Mid(TEXT("或"),589,751,54,16,Muted);
        }
        const double A=Metal?703:576,B=Metal?839:767;
        Slot(First,A,750,S.Slots&(1<<First));Mid(Name(First),A-62,831,124,15,Paper);
        Mid(TEXT("+"),(A+B)*.5-20,746,40,21,Sun);
        Slot(Second,B,750,S.Slots&(1<<Second));Mid(Name(Second),B-62,831,124,15,Paper);
        Arrow(920,748,Ready?Lake:Muted);
        bool H=AreaHit(ECmd::TrayTarget,950,678,165,173);
        Tile(957,690,155,153,H?Grape:Deep,Ready||P.Drag>=0?Lake:Line,19);
        Icon(Product,1035,746,Ready?98:87,Ready?1.f:.57f);
        Mid(Product==Ale?FString(TEXT("麦芽酒 ×2")):FString(Name(Product)),963,818,143,16,Ready?Lake:Paper);
        const bool Missing=(!S.Qty[First] || (Second!=Water && !S.Qty[Second])) && !(Metal&&S.Qty[S.Worn()]);
        const bool Previous=Product==Dough && (S.Ripe||S.Baking||S.Qty[Dough]);
        const TCHAR* Action=Trap?TEXT("投饵诱捕"):Product==Dough?TEXT("揉成面团"):Product==Ale?TEXT("酿制麦酒"):
            Product==Potion?TEXT("调制药水"):Fixed?(Product==Sword?TEXT("打磨短剑"):TEXT("修补皮甲")):TEXT("锻造新装");
        if(!Trap && !Previous && Missing && (S.Day>1 || S.Formula))
        {
            Mid(TEXT("材料不足"),1144,714,257,16,Pink);
            Btn(ECmd::Farmer,TEXT("去补货"),1144,760,256,68,Sun,true,true,FarmerFace);
        }
        else
        {
            const TCHAR* HintLine=Previous?TEXT("上一批尚未取出"):Missing?(Trap?TEXT("明天补足酒食"):TEXT("打烊后可补货")):
                Ready?TEXT("材料齐了"):Metal?TEXT("选旧件或两种原料"):TEXT("点选两种材料");
            Mid(HintLine,1143,714,261,16,Ready?Lake:Muted);
            Btn(Trap?ECmd::Catch:ECmd::Mix,Action,1144,760,256,68,Trap?Lake:Sun,true,Ready,Fixed?int(GrindArt):-1);
        }
    }
    void Stock()
    {
        Label(TEXT("仓库"),149,695,98,21,Sun,0,true);
        Label(TEXT("悬停查看用途"),247,695,374,15,Muted);
        if(S.Day>=2)Btn(ECmd::StockNext,S.BookPage?TEXT("常用物资"):TEXT("花圃与炼金"),1094,667,292,51,Iris,false,true,S.BookPage?int(Pantry):int(Cauldron));
        if(S.BookPage)
        {
            int K=0;
            for(int I:{Wheat,Bloom,Goo,Nail,Dizzy,Greed,Imp})
            {
                double X=246+K++*183;
                Tile(X-74,732,147,111,Deep,Line,16);Icon(I,X-19,769,66,S.Qty[I]?1.f:.5f);
                Mid(Num(S.Qty[I]),X+17,769,54,16,Lake);Mid(Name(I),X-70,820,140,16,Paper);
                if(FMath::Abs(P.Cursor.X-X)<72 && P.Cursor.Y>732 && P.Cursor.Y<845)ItemHint(I);
            }
            return;
        }
        int j=0;
        for(int I:{int(Bread),int(Ale),int(Flour),int(Malt),int(Herb),int(Dough),int(Potion),int(WornSword),int(WornCoat),
            int(Iron),int(Hide),int(Sword),int(Coat),int(Slime),int(Mist)})
        {
            const double X=181+j++*88.;
            const bool Over=FMath::Abs(P.Cursor.X-X)<42 && P.Cursor.Y>728 && P.Cursor.Y<855;
            Tile(X-39,731,78,92,Deep,Over?Sun:Line,14);Icon(I,X,768,64,S.Qty[I]?1.f:.38f);
            Mid(Num(S.Qty[I]),X-36,806,72,14,S.Qty[I]?Lake:Muted);
            Mid(Name(I),X-42,846,84,13,Paper);
            if(Over)ItemHint(I);
        }
    }
    void Panel()
    {
        AreaHit(ECmd::None,111,652,1378,224);PanelBox(111,652,1378,224);CloseBtn();
        switch(S.Panel)
        {
        case EPanel::Guest:Exchange();break;
        case EPanel::Stock:Stock();break;
        case EPanel::Market:Market();break;
        case EPanel::Cabinet:Cabinet();break;
        default:Workshop();break;
        }
    }
