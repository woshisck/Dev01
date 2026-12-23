    void Folio(int Art,const FString& Title,const FString& Note)
    {
        HintTitle.Reset();P.Buttons.Reset();
        Box(-1000,92,3600,2000,Deep,.68f);
        Destinations();SpeedControl();Tools();
        PanelBox(162,120,1276,638,0x997855);
        Icon(Art,229,178,93);Label(Title,301,167,510,23,Sun,0,true);
        Label(Note,302,203,963,15,Muted);
        Box(207,235,1186,1,Line);
        bool H=AreaHit(ECmd::Cancel,1349,136,74,80);
        Disk(1386,174,44,H?Wood:Slate,H?Sun:Line);Cross(1386,174);
    }
    void Farm()
    {
        Folio(GardenArt,TEXT("后院花圃"),TEXT("两块地，种子由农户提供。作物会自己长，来不及收就留到明早。"));
        using Cmd=ECmd;
        for(int j=0;j<2;++j)
        {
            double X=213.+357*j;
            int I=S.Crop[j];
            bool Ready=S.RipeBed(j);
            double Grow=I<0?0.:S.Growth[j]/FRun::GrowTime(I);
            Tile(X,264,334,223,Deep,Ready?Lake:Line,18);
            Mid(I<0?TEXT("空地"):FString(Name(I))+TEXT("  ×2"),X+9,293,316,18,I<0?Muted:Paper);
            Icon(GardenArt,X+165,392,173);
            if(I>=0)
            {
                Icon(I,X+161,363-13*Grow,52+51*Grow);Bar(X+35,446,264,Grow,Lake,7);
                Mid(Ready?TEXT("可以收成"):Num(FMath::CeilToInt(FRun::GrowTime(I)-S.Growth[j]))+TEXT(" 秒"),X+30,469,274,14,Ready?Lake:Muted);
            }
            else Mid(TEXT("选择下方的种子"),X+19,464,296,14,Muted);
        }
        Btn(Cmd::SowGrain,TEXT("种小麦   14 秒"),213,508,334,62,Sun,false,S.CanSow(),Wheat);
        Btn(Cmd::SowFlower,TEXT("种月光花   20 秒"),570,508,334,62,Iris,false,S.CanSow(),Bloom);
        bool Ready=S.RipeBed(0)||S.RipeBed(1);
        Btn(Cmd::Gather,TEXT("收取成熟作物"),213,601,691,76,Lake,Ready,Ready,Parcel);
        Box(929,273,1,410,Line);
        Icon(Wheat,994,316,77);Label(TEXT("小麦  ×")+Num(S.Qty[Wheat]),1055,310,299,20,Sun,0,true);
        Label(TEXT("可磨粉或制麦芽"),1056,345,206,14,Muted);
        Btn(Cmd::SellGrain,TEXT("卖 1 金"),1240,284,148,57,Sun,false,S.CanSellCrop(Wheat),Coin);
        Btn(Cmd::MillGrain,TEXT("磨面粉    ×")+Num(S.Qty[Flour]),959,388,426,62,Sun,false,S.Qty[Wheat]>0,Flour);
        Btn(Cmd::MaltGrain,TEXT("制麦芽    ×")+Num(S.Qty[Malt]),959,465,426,62,Sun,false,S.Qty[Wheat]>0,Malt);
        Icon(Bloom,993,594,70);Label(TEXT("月光花  ×")+Num(S.Qty[Bloom]),1057,586,313,19,Iris,0,true);
        Label(S.Day<3?TEXT("留到第三天，和魔物材料一起炼药"):TEXT("搭配黏液或小恶魔指甲"),1057,625,317,15,Muted);
        Btn(Cmd::SellFlower,TEXT("卖 1 金"),1240,553,148,55,Sun,false,S.CanSellCrop(Bloom),Coin);
        if(S.Day>=3)Btn(Cmd::Lab,TEXT("去炼药"),958,657,426,55,Iris,false,true,Cauldron);
        else Mid(TEXT("小麦做口粮，月光花炼魔药。"),956,686,426,15,Muted);
    }
    void Dial(ECmd Cmd,int Art,const TCHAR* NameText,double Value,double Goal,int Y)
    {
        bool H=AreaHit(Cmd,428,Y-24,360,58);
        Icon(Art,468,Y-49,48);Label(NameText,506,Y-47,210,17,Paper,0,true);
        double X=444+Value*328;
        bool Ok=FMath::Abs(Value-Goal)<.115;
        Mid(Ok?TEXT("恰好"):Value<.1?TEXT("拖动"):Value>Goal?TEXT("偏多"):TEXT("偏少"),680,Y-47,95,14,Ok?Lake:Sun);
        Tile(439,Y-10,338,20,Deep,H?Paper:Line,10);
        Box(444,Y-5,328*Value,10,0x96659e,1,5);
        Box(444+328*(Goal-.115),Y-8,328*.23,16,Lake,.82f,6);
        Disk(X,Y,32,Ok?Coast:Wood,H?White:Ok?Lake:Sun);
        Disk(X,Y,14,Ok?Lake:Sun,White);
    }
    void Alchemy()
    {
        using Cmd=ECmd;
        Folio(Cauldron,TEXT("月下炼金锅"),TEXT("拖动研磨、搅拌圆钮，或直接拖星光进靶心。首次精制就能记住配方。"));
        const bool Golden=S.Blend==Greed,HQ=S.FineBrew(),Ready=S.Ingredients(),Known=(S.RecipeBook&S.RecipeBit())!=0;
        for(int j=0;j<2;++j)
        {
            int I=j?Greed:Dizzy;
            int Y=266+164*j;
            bool Active=I==S.Blend;
            bool Hot=AreaHit(Pick(I),200,Y,199,149);
            Tile(200,Y,199,149,Active?Grape:Deep,Active?Iris:Hot?Paper:Line,20);
            Icon(I,297,Y+56,93);
            Mid(FString(Name(I))+TEXT("  ×")+Num(S.Qty[I]),203,Y+125,191,17,Active?Paper:Muted);
            if(Active)TickMark(373,Y+22,Lake);
        }
        Box(415,267,1,315,Line);
        const int Mat=S.Catalyst();
        for(int j=0;j<2;++j)
        {
            int I=j?Mat:Bloom,X=478+j*188;
            bool Have=S.Qty[I]>0;
            Icon(I,X,304,76,Have?1.f:.4f);
            Label(TEXT("×")+Num(S.Qty[I]),X+43,305,63,18,Have?Lake:Pink);
            Mid(Name(I),X-44,353,114,13,Muted);
        }
        Mid(TEXT("+"),567,305,50,20,Sun);
        Dial(Cmd::Grind,Pestle,TEXT("研磨"),S.Powder,S.GrindGoal(),445);
        Dial(Cmd::Stir,Cauldron,TEXT("搅拌"),S.Swirl,S.StirGoal(),565);
        // The glowing endpoint is the same two-dimensional quality test as the knobs.
        bool Focus=AreaHit(Cmd::Retort,825,282,298,295);
        Tile(811,263,326,326,Deep,Focus?Lake:0x85688c,25);
        for(int j=0;j<6;++j)
        {
            Box(839+j*54,291,1,270,Grape);Box(839,291+j*54,270,1,Grape);
        }
        const double X=839+270*S.Powder,Y=561-270*S.Swirl;
        const double Tx=839+270*S.GrindGoal(),Ty=561-270*S.StirGoal();
        Tile(Tx-31,Ty-31,62,62,Coast,Lake,15,.91f);
        Icon(S.Blend,Tx,Ty,58);
        Stroke({{839,561},{float(X),561},{float(X),float(Y)}},Golden?Sun:Iris,3);
        Ring(X,Y,13+3*Wave(),1,HQ?Lake:Sun,3);Disk(X,Y,12,Paper,White);
        Mid(HQ?TEXT("隐蔽 95  ·  精制"):TEXT("隐蔽 55  ·  粗制"),825,284,296,16,HQ?Lake:Sun);
        Icon(S.Blend,1260,333,127);
        Mid(Golden?TEXT("见金眼开"):TEXT("晕头转向"),1144,424,242,20,Golden?Sun:Iris);
        Icon(Golden?int(Gold):int(Slime),1198,484,61);
        Arrow(1263,484,Lake);Icon(Golden?Reveal:DizzyArt,1323,484,66);
        Mid(Golden?TEXT("遇金袋必追，少攻一次"):TEXT("遇史莱姆少攻两次"),1143,552,247,15,Paper);
        Box(208,608,1180,1,Line);
        Btn(Cmd::Garden,TEXT("花圃"),206,631,186,61,Sun,false,true,GardenArt);
        Btn(Cmd::SellBatch,S.OrderSold?TEXT("已交军需"):TEXT("交军需  +8 金"),411,631,257,61,Sun,false,!S.OrderSold && S.Qty[S.Blend]>0,Parcel);
        if(!S.OrderSold && P.Cursor.X>=411 && P.Cursor.X<=668 && P.Cursor.Y>=631 && P.Cursor.Y<=692)
            Hint(Parcel,TEXT("大大魔王的军需单"),TEXT("每天收一瓶当前魔药，优先交粗制品。"));
        Btn(Cmd::Repeat,Known?TEXT("按配方复做"):TEXT("精制后记方"),687,631,273,61,Iris,false,Known&&Ready,RecipeNote);
        bool Start=Ready && S.Powder>=.10 && S.Swirl>=.10;
        Btn(Cmd::Distill,TEXT("装瓶  ·  ")+FString(Name(S.Blend)),980,631,404,61,Lake,Start,Start,S.Blend);
        const TCHAR* Why=S.OrderSold&&S.NoticeTime>0?TEXT("魔王军已收货。明天再接一单。"):!S.Qty[Bloom]?TEXT("缺月光花，花圃种植后收取。"):
            !S.Qty[Mat]?(Golden?TEXT("夜间在魔王宫喂小恶魔一杯麦酒，获得指甲。"):TEXT("夜间在魔王宫点采集黏液。")):
            !Start?TEXT("把研磨和搅拌都调至一成以上。绿色区间可精制。"):
            HQ?TEXT("精制可以骗过药师。可在柜台混入酒、面包或红药水。"):TEXT("粗制药气味重，识货的客人会察觉。");
        Mid(Why,216,726,1168,15,HQ&&Ready?Lake:Muted);
    }
    void Morning()
    {
        if(S.Chronicle){WeekMorning();return;}
        using Cmd=ECmd;
        PanelBox(432,112,736,139,0x7861a0);
        Icon(Pixie,510,180,122);
        const TCHAR* News=S.ShutDays>=2?(S.NewGuest?TEXT("宝箱引来一人，连休又少了一人。"):TEXT("连休太久，工会少派了一位客人。")):
            S.NewGuest?TEXT("昨夜的宝箱攻略火了，今天多一单！"):
            S.Day==2?TEXT("昨天掉的剑和甲，今天都有人收。"):TEXT("复活的阿洛带着旧攻略来了！");
        Label(News,596,154,531,19,Sun,0,true);
        Label(S.Day==2?TEXT("先取面包，再去花圃种一株月光花。"):S.StarterPack?TEXT("露露补了缺的样品，点左下角炼金锅试药。"):
            TEXT("左下角能炼药。开门后，点客人闲聊或掺药。"),596,199,537,16,Paper);
        PanelBox(200,761,1200,111);
        Icon(Medal,264,815,67);
        Label(Num(S.Num)+TEXT(" 位客人   /   今晚 ")+Num(S.Raiders())+TEXT(" 人挑战"),319,796,477,19,Paper,0,true);
        if(S.Tutorial())
        {
            Label(TEXT("名望到 10 升一星。开门前能备货、布防。"),319,839,509,15,Muted);
            Btn(Cmd::VisitKeep,TEXT("去魔王城"),791,786,244,61,Iris,false,true,Fortress);
        }
        else
        {
            Label(S.ShutDays?TEXT("继续休息少一位客人，复业可恢复。"):TEXT("闭店扣名望，仍有勇者来挑战。"),319,839,462,15,Muted);
            Btn(Cmd::Closed,TEXT("闭店生产"),790,786,262,61,Iris,false,true,SignClosed);
        }
        Btn(Cmd::MorningOpen,TEXT("开门营业"),1070,785,292,64,Sun,true,true,SignOpen);
    }
    void ClosedNotice()
    {
        P.Buttons.Reset();HintTitle.Reset();
        Sheet(SignClosed,TEXT("工会告示"),TEXT("今天整天不接客？"),Iris);
        Mid(S.Quiet()?FString(TEXT("可以种植、制作和采购。今天休战，直接去魔王宫。")):
            TEXT("可以种植、制作和采购。打烊后仍有 ")+Num(S.Raiders())+TEXT(" 位勇者来挑战。"),405,357,790,18,Paper);
        ScenePair(Medal,TEXT("名望  -")+Num(S.FameRisk()),SignClosed,
            S.ShutDays?TEXT("下次少一位客人"):TEXT("连休两天少客"));
        Btn(ECmd::Cancel,TEXT("再想想"),424,627,343,65,Sun);
        Btn(ECmd::TakeBreak,TEXT("确认闭店"),836,627,345,65,Iris,true,true,SignClosed);
    }
