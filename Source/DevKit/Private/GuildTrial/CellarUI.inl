    // The key above the counter and the landing are two ends of one passage.
    // Hide location-specific labels while travelling, or viewing the whole inn.
    void KeyDoor(bool First=false)
    {
        if(!S.MayPass() || S.Fitting || S.Panel() || P.Overview)return;
        const auto Q=P.Screen(S.Backstage?InnerDoor:StaffDoor,S.Backstage?57.:98.);
        if(Q.X<92 || Q.X>1508 || Q.Y<83 || Q.Y>806)return;
        const double X=Q.X-74.;
        double Y=FMath::Clamp(Q.Y+(S.Backstage?27.:-9.),134.,646.);
        if(!Stamp(X,Y,148,38))return;
        if(First)Halo(X,Y,148,38,Accent());
        const bool Danger=S.Witness>=0;
        const bool Hot=Hit(Danger?E::Latch:E::Passage,X,Y,148,38);
        Box(X,Y+3,148,38,Shadow,.51,7);
        Paper(X,Y,148,38,1.,Hot?0xffe3a4:0xffffff);
        Gem(X+17,Y+19,7,SealInk());Gem(X+17,Y+19,3,Sun);
        const TCHAR* Caption=Danger?TEXT("立即关门  L"):S.Backstage?TEXT("回前厅   B"):TEXT("后门工坊   B");
        Text(Caption,X+24,Y+19,117,14,S.Witness>=0?0xb02f1b:SealInk(),1,true);
    }
    void HallTools()
    {
        const auto& V=S.Pub;
        const bool Busy=S.Workshop();
        if(!S.Backstage)
        {
            Tool(E::Guild,int(K::Stock),InnB::Pantry,TEXT("仓库"),340,816,106,56,false,!Busy);
            Tool(E::Guild,int(K::Board),InnB::Board,TEXT("工会"),454,816,106,56,false,!Busy);
            Tool(E::Build,-1,InnB::Hammer,TEXT("客席"),568,816,105,56,false,!Busy && !S.CrewBusy());
            Btn(E::Passage,TEXT("后门工坊  B"),681,816,139,56,false,S.MayPass(),-1,15);
        }
        else
        {
            Tool(E::Passage,-1,InnB::TavernArt,TEXT("前厅  B"),340,816,124,56,false,S.MayPass());
            Tool(E::Fitout,S.FitBay,InnB::Hammer,TEXT("布置工坊"),472,816,136,56,false,!Busy && !S.CrewBusy());
            Tool(E::Guild,int(K::Stock),InnB::Pantry,TEXT("仓库"),616,816,100,56,false,!Busy);
            Btn(E::Latch,S.DoorOpen?TEXT("关门  L"):TEXT("开门  L"),724,816,96,56,S.Witness>=0,!S.OnStairs(),-1,14);
        }
        const bool Ready=S.Seller()>=0 && !Busy;
        Plate(828,816,154,56);
        if(Ready && Hit(E::Guild,828,816,154,56,int(K::Order)))Halo(828,816,154,56,Accent());
        Text(Ready?TEXT("接单  8"):TEXT("成交"),832,843,81,15,Ready?Pale:Ivory);
        Text(FString::Printf(TEXT("%d / %d"),V.Sales,V.Num),912,843,64,16,Accent(),1,true);
        if(!S.Backstage)
        {
            const bool Rest=V.Quiet() && S.DoneForDay();
            const TCHAR* TitleText=Rest?TEXT("打烊休整"):S.DoneForDay()?TEXT("前往魔王城"):TEXT("布防   Tab");
            Btn(E::Guild,TitleText,990,816,142,56,S.DoneForDay(),S.CanTransfer(),int(Rest?K::FinishDay:K::OpenCastle),15);
            if(V.Day>=4 && !V.AllDone() && !Busy && !S.Panel() && !S.CrewBusy())Choose(K::CloseDay,TEXT("停止接单"),1096,755,151,false,true,41,14);
        }
        else Btn(E::Guild,TEXT("游商补货"),990,816,142,56,false,!Busy,int(K::Dealer),15);
        Btn(E::Overview,P.Overview?TEXT("近景 H"):TEXT("总览 H"),1140,816,106,56,P.Overview,!Busy,-1,14);
    }
    void WorkshopInventory()
    {
        const double X=17,Y=195,W=261,L=X+24;
        Sheet(X,Y,W,475);
        Hit(E::Block,X,Y,W,475);
        Text(TEXT("工坊储藏间"),L,Y+43,155,20,SealInk(),0,true);
        Badge(InnB::Pantry,X+185,Y+17,50,50);
        Line(L,Y+77,W-48);
        int Row=0;
        for(int I=0;I<8;++I)
        {
            if(!S.Data.StoredKit(I))continue;
            const double Top=Y+91+Row*41.;
            const bool Picked=I==S.SelectedKit;
            const bool Hot=Hit(E::WorkshopStock,L-4,Top,221,39,I);
            if(Picked || Hot)Paper(L-4,Top,221,39,.92,Picked?0xffde98:0xffeece);
            Badge(I>=4?InnB::Hammer:IconFor(Bays[I]),L,Top+2,34,34);
            Text(Atelier::Label(I),L+43,Top+19,124,16,Picked?SealInk():Ink,0,true);
            Text(TEXT("× 1"),L+166,Top+19,44,14,Umber,1,true);
            ++Row;
        }
        if(!Row)
        {
            ShopSeal(InnB::Hammer,X+84,Y+124,94);
            Text(TEXT("物品都已放好"),L,Y+252,W-48,17,Ink,1,true);
            Text(TEXT("选中一间工坊，"),L,Y+297,W-48,15,Umber);
            Text(TEXT("用右边的「收回」来换房。"),L,Y+326,W-48,15,Umber);
        }
        Line(L,Y+423,W-48);
        Text(Row?TEXT("拖到房内，或选好后点放置"):TEXT("先收回，再放置"),L-4,Y+444,W-40,13,SealInk());
    }
    void WorkshopPanel()
    {
        const int Bay=S.FitBay;
        const auto& Site=S.Data.Shops.Sites[Bay];
        const int Trade=Site.Trade();
        const bool Built=Trade>=0;
        const double X=1244,Y=152,W=341,L=X+26,U=W-52;
        Sheet(X,Y,W,551);
        Hit(E::Block,X,Y,W,551);
        ShopSeal(Built?IconFor(Bays[Trade]):InnB::Hammer,L,Y+20,63);
        Text(FString(Atelier::Location(Bay))+TEXT("  /  ")+(S.FitDetail?TEXT("房间近景"):TEXT("工坊总览")),L+77,Y+35,200,13,Umber,0);
        Text(Site.Open?Atelier::Title(Trade):TEXT("已封存"),L+75,Y+69,205,23,SealInk(),0,true);
        Line(L,Y+102,U);
        if(Site.Open)
        {
            for(int K=0;K<2;++K)
            {
                const int Held=Site.Slot(K==1);
                const int Id=Held>=0?Held+4*K:Built?Trade+4*K:
                    (Atelier::Piece(S.SelectedKit) && S.SelectedKit/4==K?S.SelectedKit:-1);
                const double H=Y+117+K*91;
                Text(K?TEXT("配套设备"):TEXT("基础工位"),L,H+10,135,13,Umber,0);
                const bool CanPlace=S.PreviewKit(Id,Bay);
                const bool CanReturn=Held>=0 && S.CanRemove(Id);
                const TCHAR* Name=Id>=0?Atelier::Label(Id):TEXT("空位");
                Text(Name,L,H+45,156,18,Held>=0?Ink:Umber,0,true);
                if(Held>=0)Btn(E::WorkshopTake,CanReturn?TEXT("收回"):TEXT("烘焙中"),L+166,H+12,120,46,false,CanReturn,Id,15);
                else if(Built && K && !S.Data.OwnsKit(Id))
                    Text(Trade==3 && S.Pub.Day<3?TEXT("第 3 天开放"):TEXT("待建造"),L+163,H+39,123,14,SealInk());
                else Btn(E::WorkshopPut,TEXT("放置"),L+166,H+12,120,46,CanPlace,CanPlace,Id,15);
                Line(L,H+78,U);
            }
        }
        if(!Site.Open)
        {
            Text(TEXT("工位和设备留在储藏间。"),L,Y+174,U,16,Ink);
            Text(TEXT("材料已备好，随时可以重新开放。"),L,Y+210,U,15,Umber);
            Btn(E::WorkshopShell,TEXT("建造房间"),L,Y+263,U,53,true,true,1,17);
        }
        else if(!Built)
        {
            Text(TEXT("放入任一件，即可确定用途。"),L,Y+330,U,16,Ink);
            Text(TEXT("工位和设备的放置顺序不限。"),L,Y+365,U,14,Umber);
            Btn(E::WorkshopShell,TEXT("封存空房"),L,Y+415,U,51,false,true,0,16);
        }
        else
        {
            Text(Improvement(Trade),L-2,Y+320,U+4,16,SealInk(),1,true);
            if(S.MayCommission())
            {
                Btn(E::Commission,TEXT("关门施工     15 秒"),L,Y+351,U,51,true,true,0,16);
                Btn(E::Commission,TEXT("开门运料       9 秒"),L,Y+409,U,47,false,true,1,15);
                Text(TEXT("客人看见帮工 5 秒，威胁 +1。"),L,Y+484,U,14,SealInk());
                Text(TEXT("按 L 可以及时关门。"),L,Y+510,U,13,Umber);
            }
            else
            {
                const bool Ready=S.Data.Installed(Trade);
                Text(Ready?TEXT("两件齐备，制作时自动生效"):Site.Bench<0?TEXT("放回基础工位后即可使用"):
                    S.Data.StoredKit(Trade+4)?TEXT("设备已收回，放回后恢复加成"):TEXT("营业第 3 天开放建造"),L,Y+368,U,14,Wine);
                if(Ready || S.Data.StoredKit(Trade+4))
                {
                    Text(TEXT("换房时先把两件都收回，"),L,Y+435,U,14,Ink);
                    Text(TEXT("再拖到同一个空房。"),L,Y+464,U,14,Ink);
                }
                if(!S.CanRemove(0) && Trade==0 && Site.Bench==0)
                    Text(TEXT("取出面包才能收回烘焙台。"),L,Y+503,U,13,Wine);
            }
        }
    }
    // Small brackets mark the room edge, leaving the worktop and its
    // contents unobscured. The low front partition has its own height.
    void BayCorners(int I,uint32 Tint)
    {
        constexpr double Half=389.;
        const V2 Centre=Atelier::Centre(I);
        for(double X:{-1.,1.})
        {
            const V2 Back=P.Screen(Centre+V2(X*Half,-276.),(I&1)?228.:421.);
            const V2 Front=P.Screen(Centre+V2(X*Half,279.),10.);
            const V2 Along=(Back-Front).GetSafeNormal();
            auto Tip=[&](V2 Corner,V2 Direction)
            {
                const TArray<V2> Arm={Corner-V2(X*29.,0.),Corner,Corner+Direction*23.};
                Path(Arm,Shadow,5.6,.57);
                Path(Arm,Tint,2.35,.87+.13*Wave);
                Box(Corner.X-3.,Corner.Y-3.,6.,6.,Tint,1.,2.);
                Box(Corner.X-1.5,Corner.Y-1.5,3.,3.,Light,1.,1.);
            };
            Tip(Back,-Along);Tip(Front,Along);
        }
    }
    void WorkshopHUD()
    {
        const int Bay=S.FitBay;
        const int Target=P.BayUnder(P.Mouse);
        const bool Dragging=P.DragKit>=0;
        const TCHAR* Issue=Dragging && Target>=0?S.KitIssue(P.DragKit,Target):nullptr;
        if(!S.FitDetail || Dragging)
        {
            if(!Dragging)BayCorners(Bay,Sun);
            if(Target>=0 && (Target!=Bay || Dragging))
                BayCorners(Target,Dragging?(Issue?0xee7849:Jade):Pale);
        }
        const int Trade=S.WorkTrade();
        if(S.FitDetail && Trade>=0 && S.Data.Shops.Find(Trade+4)<0 && !Dragging)
            Outline(S.Data.Shops.World(Trade,Atelier::Mount(Trade)),{94,75},Sun,9.,1.8);
        WorkshopInventory();WorkshopPanel();
        constexpr int Order[]={0,2,1,3};
        for(int J=0;J<4;++J)
        {
            const int I=Order[J];
            const auto& R=S.Data.Shops.Sites[I];
            const FString Caption=FString(Atelier::Location(I))+TEXT(" · ")+(R.Open?Atelier::Title(R.Trade()):TEXT("封存"));
            Btn(E::Fitout,Caption,250+J*175,814,166,56,Bay==I,true,I,15);
        }
        Btn(E::WorkshopZoom,S.FitDetail?TEXT("返回总览"):TEXT("进入近景"),953,814,156,56,false,true,-1,15);
        Btn(E::Fitout,TEXT("完成布置"),1119,814,147,56,true,true,-1,16);
        Btn(E::Lesson,TEXT("教程"),1277,814,79,56,false,true,99,15);
        FString Tip;
        if(Dragging)
        {
            const TCHAR* Item=Atelier::Label(P.DragKit);
            if(Target<0)Tip=FString::Printf(TEXT("将%s拖进房间。右键取消。"),Item);
            else if(Issue)Tip=FString::Printf(TEXT("%s · %s　%s"),Item,Atelier::Location(Target),Issue);
            else Tip=FString::Printf(TEXT("松开鼠标，将%s放入%s方的房间。"),Item,Atelier::Location(Target));
        }
        else if(S.NoticeTime>0)Tip=S.Notice;
        else if(Atelier::Piece(S.SelectedKit) && S.Data.StoredKit(S.SelectedKit))
            Tip=FString::Printf(TEXT("已选中%s。拖进房间，或在右侧点「放置」。"),Atelier::Label(S.SelectedKit));
#if WITH_EDITOR
        else if(P.BakeryCanStudy && S.FitDetail && S.Data.Shops.Find(0)==S.FitBay && S.Data.Installed(0))
            Tip=TEXT("F6 查看道具，左右键切换，Esc 返回。滚轮缩放房间。");
#endif
        else Tip=S.FitDetail?TEXT("左右键切房，滚轮缩放，Home 复位，右键返回总览。"):
            TEXT("双击查看房间。拖动左侧物品布置，右键退出。");
        Notelet(501,726,598,57);
        Gem(529,754,8,SealInk());
        Text(Tip,548,754,532,15,Issue?Wine:Ink,1,true);
        if(Dragging)
        {
            const V2 T(FMath::Min(1448.,P.Mouse.X+16.),FMath::Min(843.,P.Mouse.Y+9.));
            Paper(T.X,T.Y,143,48,.97);
            Badge(P.DragKit>=4?InnB::Hammer:IconFor(Bays[P.DragKit]),T.X+7,T.Y+4,39,39);
            Text(Atelier::Label(P.DragKit),T.X+45,T.Y+24,95,15,Ink,1,true);
        }
    }
    void CellarNotes()
    {
        if(!S.Trading() || S.Building)return;
        if(!S.CrewBusy())return;
        const bool Spy=S.Witness>=0;
        const double X=LeftDesk()?1262.:21.,Y=490.,W=316.;
        Notelet(X,Y,W,202);
        Hit(E::Block,X,Y,W,202);
        Badge(InnB::Hammer,X+15,Y+10,48,48);
        Text(FString::Printf(TEXT("魔工 · %s"),DeviceName(S.CrewJob)),X+69,Y+34,158,16,SealInk(),0,true);
        Text(FString::Printf(TEXT("%.1f 秒"),S.SecondsLeft()),X+213,Y+34,80,14,Umber,2);
        Gauge(X+25,Y+65,W-50,S.Built,0x368970);
        Text(Spy?FString::Printf(TEXT("%s正在看后门！"),S.Watcher()):
             S.DoorOpen?TEXT("后门开着，暂时无人留意。"):TEXT("后门已关，工匠在暗处施工。"),X+13,Y+100,W-26,14,Spy?0xb22e20:Ink,1,true);
        if(Spy)Gauge(X+25,Y+118,W-50,S.Exposure,0xcb4023);
        Btn(E::Latch,S.DoorOpen?TEXT("立即关门    L"):TEXT("开门加速    L"),X+25,Y+137,W-50,45,Spy,true,-1,15);
    }
