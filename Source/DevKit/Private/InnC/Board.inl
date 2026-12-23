    void GuildEntry()
    {
        if(!S.Chronicle)return;
        if(!S.InBar() && !S.AtPalace())
        {
            const bool H=AreaHit(ECmd::Guild,435,19,91,64);
            PanelBox(435,19,91,64,H?Sun:Iris);Icon(MapArt,466,50,48);Mid(TEXT("G"),489,51,28,15,Paper);
            if(H)Hint(MapArt,TEXT("工会攻略板  G"),TEXT("查看日历、委托和勇者的实战留言。"));
        }
        else if(S.Panel==EPanel::None || S.Counter())
        {
            Btn(ECmd::Guild,TEXT("攻略板  G"),28,110,205,58,Sun,false,true,MapArt);
            Tile(29,180,203,46,Deep,S.Quiet()?Lake:Line,14);
            Icon(S.Quiet()?GardenArt:S.Crusade()?Guard:NightMoon,57,202,38);
            Mid(FString(S.Occasion(S.Day))+(S.Quiet()?TEXT(" · 免战"):TEXT(" · ")+Num(S.Raiders())+TEXT(" 人")),
                85,202,130,15,S.Quiet()?Lake:S.Crusade()?Pink:Paper);
        }
    }
    void PostCard(const FPlayPost& News,double X,double Y,double W)
    {
        const bool Good=News.Art==ChestArt || News.Art==Bread || News.Art==Parcel;
        const uint32 Tone=Good?Sun:News.Art==Mist?Pink:Iris;
        Tile(X,Y,W,103,Deep,Line,16);
        Disk(X+56,Y+50,78,Good?Wood:Grape,Tone);
        Icon(News.Author<0?int(Pixie):VisitorFace+News.Author,X+56,Y+51,82);
        Label(News.Author<0?TEXT("露露"):S.Profile(News.Author).Name,X+113,Y+30,89,17,Tone,0,true);
        Label(TEXT("第 ")+Num(News.Day)+TEXT(" 日"),X+113,Y+69,99,14,Muted);
        Box(X+210,Y+20,1,61,Line);
        Label(News.Title,X+235,Y+31,W-341,18,Paper,0,true);
        Label(News.Body,X+235,Y+71,W-320,15,Text);
        Icon(News.Art,X+W-48,Y+48,60);
    }
    void SupplyPreview(int Day)
    {
        FVisit Expected[4];
        const int CountToday=FRun::Roster(Day,Expected);
        Tile(1006,394,430,391,Deep,Line,19);
        Icon(Parcel,1056,445,62);
        Label(TEXT("第 ")+Num(Day)+TEXT(" 日  ·  常见订单"),1102,443,313,18,Sun,0,true);
        for(int I=0;I<CountToday;++I)
        {
            const auto& Visit=Expected[I];
            const double X=1222+(I-(CountToday-1)*.5)*128;
            Disk(X,515,71,Wood,Gilt);Icon(VisitorFace+Visit.Role,X,513,69);
            Icon(Visit.Want,X+32,534,47);
            Mid(Name(Visit.Want),X-64,578,128,15,Paper);
            if(AreaHit(ECmd::Backdrop,X-55,482,110,110))
                Hint(Visit.Want,FString(S.Profile(Visit.Role).Name)+TEXT("  ·  ")+Goods[Visit.Want].Name,Goods[Visit.Want].Desc);
        }
        Box(1032,608,376,1,Line);
        if(Day==1)Mid(TEXT("第二天开放工会委托"),1026,664,391,17,Muted);
        else
        {
            const int Good=FRun::Requested(Day);
            Icon(Good,1065,660,62);
            Label(TEXT("委托  ·  ")+FString(Name(Good))+TEXT(" × ")+Num(FRun::QuantityFor(Day)),1115,643,301,16,Lake,0,true);
            Label(TEXT("库存 ")+Num(S.Qty[Good])+TEXT("    按当前星级值 ")+Num(S.PayFor(Day))+TEXT(" 金"),1116,679,295,15,Muted);
        }
        Btn(ECmd(int(ECmd::Mon)+S.Weekday(S.Day)),TEXT("回到今天"),1030,713,382,51,Lake,false,true,DaySun);
    }
    void Gazette()
    {
        P.Buttons.Reset();HintTitle.Reset();
        Box(-800,-600,3200,2100,Deep,.72f);
        PanelBox(119,38,1362,822,0xa98958);
        Icon(MapArt,191,102,91);
        Label(TEXT("夜鸦冒险家工会   /   攻略板"),259,85,600,24,Paper,0,true);
        Label(TEXT("第 ")+Num((S.Day-1)/7+1)+TEXT(" 周     ·     点日期看队伍     ·     查阅时暂停"),260,128,620,15,Muted);
        Icon(Medal,964,95,54);Label(Num(S.Stars())+TEXT(" 星   名望 ")+Num(S.Fame),1005,95,240,17,Sun,0,true);
        Btn(ECmd::Continue,TEXT("返回   G"),1251,69,186,59,Paper);
        int Base=S.Day-S.Weekday(S.Day);
        for(int I=0;I<7;++I)
        {
            const int D=Base+I,N=S.InvasionSize(D);
            double X=158+184*I;
            const bool Selected=P.CalendarFocus==I,Today=D==S.Day;
            const bool H=AreaHit(ECmd(int(ECmd::Mon)+I),X,166,173,113);
            const uint32 Tone=!N?Lake:I==5?Pink:Iris;
            Tile(X,166,173,113,Selected?(!N?Coast:Grape):Deep,H?White:Selected?Tone:Line,16);
            Icon(!N?int(GardenArt):I==5?int(Guard):int(NightMoon),X+35,225,51);
            Label((Today?TEXT("今日  "):TEXT("第 "))+Num(D)+TEXT(" 日"),X+67,199,100,14,Today?Sun:Muted);
            Label(FString(S.Occasion(D))+(N?TEXT(" ")+Num(N)+TEXT("人"):TEXT(" 免战")),X+67,242,99,16,Tone,0,true);
            if(Today)Box(X+27,273,119,4,Sun,1,2);
        }
        Icon(Pixie,199,322,65);
        Label(S.PeriodHint(Base+P.CalendarFocus),245,319,795,18,Paper,0,true);
        const int Risk=S.RaidWon || S.Quiet()?S.Guild.Heat:S.HeatTonight;
        Label((S.RaidWon||S.Quiet()?FString(TEXT("下次来袭")):FString(TEXT("本次来袭")))+TEXT("    威胁 ")+Num(Risk)+TEXT("   攻击 +")+Num(Risk),1010,319,415,15,Risk?Pink:Muted,2);
        Box(160,366,1279,1,Line);
        Label(TEXT("冒险者留言"),168,408,294,20,Paper,0,true);
        Btn(ECmd::Previous,TEXT("更新"),682,384,139,46,Iris,false,P.PageOffset>0);
        Btn(ECmd::Later,TEXT("更早"),835,384,139,46,Iris,false,P.PageOffset+3<S.Guild.Posts.Num());
        if(S.Guild.Posts.IsEmpty())
        {
            Tile(163,453,808,324,Deep,Line,19);
            Icon(VisitorFace,559,538,127);
            Mid(TEXT("首杀悬赏已发布"),197,636,725,23,Sun);
            Mid(TEXT("雷克今晚进本。他会把亲眼见到的房间写进攻略。"),195,694,730,17,Paper);
        }
        for(int I=0;I<3 && S.Guild.Posts.IsValidIndex(P.PageOffset+I);++I)
            PostCard(S.Guild.Posts[P.PageOffset+I],163,450+115*I,811);
        if(Base+P.CalendarFocus!=S.Day)
        {
            SupplyPreview(Base+P.CalendarFocus);
            Mid(TEXT("备货参考  ·  有人带宝回村会增加一单，连续闭店会减少来客。点回今天即可交委托、置顶攻略。"),172,817,1256,15,Muted);
            return;
        }
        const int Good=S.ContractGood();
        Tile(1006,394,430,220,Deep,Line,19);
        Icon(Parcel,1055,441,63);
        Label(TEXT("委托  ·  名望 +1  ·  每星多 2 金"),1106,437,303,16,Sun,0,true);
        Icon(Good,1060,502,51);Label(FString(Name(Good))+TEXT("  × ")+Num(S.ContractNeed())+TEXT("     持有 ")+Num(S.Qty[Good]),1106,502,297,16,Paper);
        const FString OrderText=S.CommissionDone?TEXT("已交付"):S.Day==1?TEXT("第二日开放"):
            !S.InBar() || S.InvasionPaused()?TEXT("营业或备货时在酒馆交付"):S.Busy()||S.Panel!=EPanel::None?TEXT("先收起操作面板"):
            (S.CanContract()?TEXT("交货  +"):TEXT("缺货  ·  报酬 "))+Num(S.ContractPay())+TEXT(" 金");
        Btn(ECmd::Commission,OrderText,1030,541,382,54,Lake,S.CanContract(),S.CanContract(),Coin);
        Tile(1006,628,430,157,Deep,Line,17);
        Label(TEXT("置顶路线"),1031,660,210,16,Iris,0,true);
        Label(S.CanPin()?TEXT("再点一次撤回"):S.Day==1?TEXT("第二日开放"):S.Quiet()?TEXT("今天没有入侵"):TEXT("已开战"),1214,660,187,13,Muted,2);
        Btn(ECmd::PostUp,TEXT("上路捷径"),1027,693,182,56,Sun,S.Pin==0,S.CanPin());
        Btn(ECmd::PostDown,TEXT("下路有宝"),1225,693,186,56,Blue,S.Pin==1,S.CanPin());
        Mid(TEXT("置顶攻略影响选路。勇者仍会听从自己的喜好，金袋、面包和魔药都能改变主意。"),169,817,1263,15,Muted);
    }
    void RoundUp()
    {
        Box(-800,-600,3200,2100,Deep,.67f);
        const int N=S.Raiders();
        const double Top=210.-(N-1)*61;
        PanelBox(261,Top,1078,473+122*(N-1),Gilt);
        Icon(MapArt,357,Top+73,108);
        Label(TEXT("工会热帖    /    第 ")+Num(S.Day)+TEXT(" 夜"),443,Top+44,462,16,Sun,0,true);
        Label(S.Day==1?TEXT("刚复活的雷克，已经写好了明天的攻略。"):TEXT("刚才那一趟，勇者们怎么说？"),443,Top+91,811,23,Paper,0,true);
        for(int I=0;I<N && S.Guild.Posts.IsValidIndex(N-1-I);++I)
            PostCard(S.Guild.Posts[N-1-I],301,Top+155+122*I,1000);
        double Y=Top+122*N+181;
        Mid(TEXT("王座损血 ")+Num(S.RaidLoss)+TEXT("       击败 ")+Num(S.Slain)+TEXT(" 人       带宝撤离 ")+Num(S.Escaped)+
            TEXT(" 人       下次威胁 ")+Num(S.Guild.Heat),304,Y,993,17,Text);
        Btn(ECmd::Replan,TEXT("重排布防"),402,Y+47,263,67,Paper,false,true,Hammer);
        Btn(ECmd::Ledger,TEXT("清点掉落  ·  魔王军需处"),687,Y+47,501,67,Sun,true,true,Parcel);
    }
