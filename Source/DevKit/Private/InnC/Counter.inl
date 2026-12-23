    void WeekMorning()
    {
        PanelBox(419,112,762,145,S.Quiet()?Lake:0x916dab);
        Icon(Pixie,492,180,118);
        FString News=S.Day==2?TEXT("雷克复活了，来买他昨晚爆的剑！"):
            S.Day==3?TEXT("炼金锅开了，今晚来了一整队。"):S.PeriodHint(S.Day);
        if(S.Quiet())News=TEXT("今晚免战，王座休整 +5。") + FString(S.Weekday(S.Day)==3?TEXT("后天是讨伐日！"):TEXT("工会集市收两份面包。"));
        if(S.Crusade())News=TEXT("骑士团来了！队员生命 +4、攻击 +1。");
        Label(News,576,154,567,19,Sun,0,true);
        const TCHAR* Tip=S.NewGuest?TEXT("开箱攻略火了，今天又多一位客人。"):
            S.Day==2?TEXT("取面包，点雷克的「闲聊」，听听他记住了什么。"):
            S.Day==3?TEXT("月光花配黏液或指甲。炼完药，记得在柜台掺进去。"):
            S.Quiet()?TEXT("点左上攻略板交委托，也可以安心养魔物。"):
            S.HeatTonight?TEXT("有人报了信。今晚的勇者会更强。"):TEXT("按 G 看攻略和委托，按 Tab 回城改房间。");
        Label(Tip,576,201,565,16,Paper);
        PanelBox(200,761,1200,111);
        Icon(S.Quiet()?GardenArt:Medal,266,813,72);
        Label(Num(S.Num)+TEXT(" 位客人   /   ")+(S.Quiet()?FString(TEXT("休整日，不用防守")):TEXT("今晚 ")+Num(S.Raiders())+TEXT(" 人挑战")),322,795,450,19,Paper,0,true);
        Label(S.Tutorial()?TEXT("开门前也能制作，接完当天所有订单再打烊。"):
            S.Quiet()?TEXT("只做生产也能交委托。闭店会扣名望。"):TEXT("闭店扣名望，今晚仍有人进本。"),322,838,433,15,Muted);
        if(S.Tutorial())Btn(ECmd::VisitKeep,TEXT("去布防"),790,786,260,61,Iris,false,true,Fortress);
        else Btn(ECmd::Closed,TEXT("闭店生产"),790,786,260,61,Iris,false,true,SignClosed);
        Btn(ECmd::MorningOpen,TEXT("开门营业"),1070,785,292,64,Sun,true,true,SignOpen);
    }
    bool WeekGoal()
    {
        if(S.Place==EPlace::Dusk && S.CanEndShop())
        {
            Suggest(Pixie,S.Quiet()?TEXT("今天免战，可以继续制作或去培育"):
                S.Day==1?TEXT("面团已入柜。先修一间喷火房"):
                S.Day==2?TEXT("他记住了上路。今晚要不要换个位置？"):
                S.Crusade()?TEXT("骑士团到了！检查补给再开战"):TEXT("打烊了，去看看勇者准备走哪边"),-1,ECmd::Castle,
                S.Quiet()?TEXT("去魔王宫"):TEXT("前往布防"),Fortress);
            return true;
        }
        if(S.Place!=EPlace::Shop)return false;
        const int I=S.WaitingForSale();
        if(I<0 || (S.Ripe && S.Day==2))return false;
        const auto& O=S.Orders[I];auto Action=O.Seat?ECmd::Right:ECmd::Left;
        if(S.Day==2 && I==0 && !O.Talked)
        {Suggest(VisitorFace,TEXT("还是那位骑士，听听他的攻略"),ChatArt,Action,TEXT("接单"),Cloche);return true;}
        if(O.Want==Bread && S.Day>1 && S.Qty[Goo] && S.Qty[Bread])
        {Suggest(Goo,TEXT("柜台试试拉丝面包，能多收 4 金"),Bread,Action,TEXT("接单"),Cloche);return true;}
        if(O.Want==Potion && !S.Qty[Potion])
        {
            Suggest(Pixie,S.Qty[Herb]?TEXT("草药加井水，可以做红药水"):TEXT("先向农户买一份草药"),Potion,
                S.Qty[Herb]?ECmd::Mill:ECmd::Farmer,S.Qty[Herb]?TEXT("工作台"):TEXT("找农户"),S.Qty[Herb]?Board:FarmerFace);
            return true;
        }
        return false;
    }
    void SpecialOffer(const FVisit& O)
    {
        if(O.Talked && !O.Exposed && S.FireIntel(O.Role)>=0 && S.Talking<S.Raiders())
        {
            Tile(1166,201,368,68,Grape,Iris,17);Icon(MapArt,1209,233,57);
            Label(FString(S.ReadTip(O.Role)?TEXT("抄攻略  ·  "):TEXT("已标记  ·  "))+S.RoomTitle(S.FireIntel(O.Role))+TEXT("喷火房"),1250,233,267,15,Iris,0,true);
        }
        if(!S.CanSeason(O))return;
        const bool Chef=O.Want==Bread;
        AreaHit(ECmd::Backdrop,61,300,377,207);
        PanelBox(61,300,377,207,Chef?Lake:Gilt);
        Icon(Chef?int(Goo):int(AnvilArt),116,353,80);
        Label(Chef?TEXT("拉丝面包"):O.Want==Sword?TEXT("薄刃打磨"):TEXT("松扣皮甲"),180,338,216,19,Paper,0,true);
        Label(Chef?TEXT("黏液 × 1     加价 4 金"):TEXT("加价 3 金    耐久 1"),181,376,235,15,Sun,0,true);
        Label(Chef?TEXT("出乎意料地好吃，名望再加 1。"):O.Want==Sword?TEXT("首击攻击 +2，挥过一次变成 -2。"):TEXT("防御 +2，挨一下就散架，变成 -1。"),86,412,333,15,Text);
        Btn(ECmd::Special,O.Special?TEXT("还原商品"):Chef && !S.Qty[Goo]?TEXT("缺黏液 · 魔王宫采集"):Chef?TEXT("加料试试"):TEXT("特殊加工"),87,441,325,49,
            Chef?Lake:Sun,!O.Special,O.Special || !Chef || S.Qty[Goo]>0,Chef?int(Bread):O.Want);
    }
    bool Chapter()
    {
        if(S.Place==EPlace::Letter)
        {
            Box(-800,-600,3200,2100,Deep,.57f);
            PanelBox(315,92,970,710,Gilt);
            Tile(338,115,924,660,Deep,0x644553,18);
            Icon(Demon,471,235,189);
            Label(TEXT("FLOW  C      /      魔王军 · 新任副本领主任命书"),607,179,605,16,Sun,0,true);
            Label(TEXT("开店摸鱼，怎么就当上魔王了？"),605,241,608,26,Paper,0,true);
            Label(TEXT("“派你卧底，你倒开起了酒馆！前任刚被首杀，你顶上。”"),606,294,614,16,Text);
            Label(TEXT("大大魔王亲笔  ·  守住首夜领诱捕器，以后拿精粹换军需。"),606,333,614,15,Iris);
            Box(398,361,801,1,Line);
            const int Art[]={TavernArt,MapArt,Fortress};
            const TCHAR* Caption[]={TEXT("开酒馆赚金币"),TEXT("听勇者聊攻略"),TEXT("趁夜改造副本")};
            for(int J=0;J<3;++J)
            {
                const int X=542+258*J;
                Disk(X,466,147,J==0?Wood:Grape,J==0?Gilt:0x8870af);
                Icon(Art[J],X,462,132);
                Mid(Caption[J],X-108,569,216,18,J==0?Sun:Iris);
                if(J<2)Arrow(float(X+129),462,Sun);
            }
            Mid(TEXT("守住王座，攒 10 点名望升一星。勇者会复活，还会把经历写上攻略板。"),377,627,847,16,Paper);
            if(P.DayStart.IsSet())
            {
                Btn(ECmd::NewWeek,TEXT("重新开局"),449,673,249,70,Paper,false,true,Hostess);
                Btn(ECmd::ResumeDay,TEXT("继续  ·  第 ")+Num(P.DayStart->Day)+TEXT(" 天清晨"),718,673,432,70,Sun,true,true,DaySun);
            }
            else Btn(ECmd::Begin,TEXT("和露露一起开门"),539,673,522,70,Sun,true,true,Pixie);
            return true;
        }
        if(S.Place==EPlace::Rumor){RoundUp();return true;}
        if(S.Place==EPlace::Report)
        {
            Sheet(Pixie,S.Day==3?TEXT("露露的经营手记  /  三日见习"):TEXT("露露的经营手记  /  第 ")+Num(S.Day/7)+TEXT(" 周"),
                S.Stars()?TEXT("夜鸦冒险家工会  ·  ")+Num(S.Stars())+TEXT(" 星"):FString(TEXT("大人，我们离一星还差一点！")),Lake);
            Metric(408,Medal,TEXT("工会名望"),S.Fame,Sun);
            Metric(567,Coin,TEXT("手头金币"),S.Coins(),Sun);
            Metric(726,MapArt,TEXT("骗掉火抗"),S.Guild.Misled,Iris);
            Metric(885,ChestArt,TEXT("带宝回村"),S.Guild.RichReturns,Lake);
            Metric(1044,Bread,TEXT("拉丝面包"),S.Guild.Tastes,Paper);
            Mid(S.Stars()?TEXT("工会每升一星，每单委托多收 2 金。当前加价 +")+Num(S.Stars()*2):TEXT("攒到 10 名望就能升星，每单委托多收 2 金。"),412,490,773,16,Sun);
            Mid(S.Day==3?TEXT("第四天免战。第五天侦察兵踩点，第六天骑士团来讨伐。"):TEXT("下一周，勇者会带着这周的攻略继续刷本。"),412,533,773,18);
            Mid(TEXT("累计守住 ")+Num(S.Guild.Wins)+TEXT(" 次入侵    ·    完成 ")+Num(S.Guild.Contracts)+TEXT(" 次委托    ·    王座还剩 ")+Num(S.Life)+TEXT(" 点生命"),418,577,767,16,Muted);
            Proceed(ECmd::TurnPage,TEXT("继续营业  ·  第 ")+Num(S.Day+1)+TEXT(" 天"),DaySun);
            return true;
        }
        return false;
    }
