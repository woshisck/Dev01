    void Sheet(int Art,const FString& Tag,const FString& Title,uint32 Hue=Sun)
    {
        Box(-800,-600,3200,2100,Deep,.60f);
        PanelBox(365,156,870,588,Hue);
        Icon(Art,463,218,151);
        Label(Tag,560,211,571,16,Hue,0,true);
        Label(Title,558,253,630,25,Paper,0,true);
        if(S.Place!=EPlace::Books)Box(408,312,782,1,Line);
    }
    void ScenePair(int I,const FString& Title,int J,const FString& Second)
    {
        Tile(425,451,338,142,Deep,Line,21);
        Tile(837,451,338,142,Deep,Line,21);
        Icon(I,499,520,122);
        Icon(J,911,520,122);
        Mid(Title,563,522,178,18,Sun);Mid(Second,975,522,178,18,Iris);
        Arrow(800,523);
    }
    void Proceed(ECmd C,const FString& Title,int Art,uint32 Hue=Sun,bool Enable=true)
    {
        Btn(C,Title,542,635,516,65,Hue,true,Enable,Art);
    }
    void Metric(double X,int Art,const FString& Caption,int Value,uint32 Hue=Paper)
    {
        Tile(X,337,149,112,Deep,Line,17);
        Icon(Art,X+40,378,54);Mid(Num(Value),X+72,378,71,21,Hue);
        Mid(Caption,X+3,424,143,14,Muted);
    }
    void Palace()
    {
        const bool Training=S.Task==ETask::Train;
        if(S.Busy())
        {
            double X=Training?461.:1140.;
            const double Progress=FMath::Clamp(double(S.Work/FRun::Duration(S.Task)),0.,1.);
            Disk(X,198,110,Bg,Line);
            Ring(X,198,52,Progress,Lake,6.f);Icon(Training?BigSlime:Slime,X,198,78);
            PanelBox(524,773,552,92,0x9980bc);
            Icon(Training?Bread:Jar,579,818,65);
            Label(Training?TEXT("培育中"):TEXT("诱捕中"),633,818,152,17,Iris,0,true);
            Bar(759,816,137,Progress,Lake,8);Btn(ECmd::Cancel,TEXT("取消"),917,790,137,55);
            return;
        }
        const bool Done=P.DoneAge<2.f && (P.LastDone==ETask::Train || P.LastDone==ETask::Catch);
        const bool TrainHover=AreaHit(ECmd::Train,290,235,345,388);
        const bool TrapHover=AreaHit(ECmd::Hatch,965,235,338,388);
        const bool Can=S.CanTrain();
        const bool Need=!S.Qty[Bread]||!S.Qty[Ale];
        const bool Maxed=S.SlimeLevel>=3;
        const bool Has=S.Qty[Slime]>0;
        const int D=S.SlimeDamage();
        PanelBox(277,112,379,100,TrainHover?Sun:0x866ba4);
        Icon(Slime,338,160,75);
        Label(TEXT("培育窝   Lv.")+Num(S.SlimeLevel),393,141,243,18,Lake,0,true);
        Label(TEXT("伏击  ")+Num(D)+(Maxed?TEXT("   已满级"):FString(TEXT("   →   "))+Num(D+2)),394,181,231,16,Paper);
        PanelBox(950,112,376,100,TrapHover?Sun:0x866ba4);
        Icon(Jar,1013,162,79);Label(TEXT("普通诱捕器"),1066,142,238,18,Iris,0,true);
        Icon(Bread,1081,181,40);Mid(TEXT("+"),1108,179,25,18);Icon(Ale,1158,180,37);
        Arrow(1204,180,Lake);Icon(Slime,1256,177,43);
        if(TrainHover && Can)Ring(463,420,121,1,Lake,3.f);
        if(TrapHover)Ring(1140,396,135,1,Iris,3.f);
        if(Done)
        {
            const double X=P.LastDone==ETask::Train?461.:1140.;
            const double Y=310-FMath::Min(P.DoneAge,1.f)*32.;
            Disk(X,Y,105,Coast,Lake);Icon(Slime,X,Y,85);
            Tile(X+17,Y+15,96,38,Coast,Lake,15);
            Mid(P.LastDone==ETask::Train?TEXT("Lv.")+Num(S.SlimeLevel):FString(TEXT("+1")),X+19,Y+34,91,17,Lake);
        }
        Btn(ECmd::Train,Maxed?TEXT("已满级"):!Has?TEXT("等待史莱姆"):!S.Qty[Bread]?TEXT("缺少面包"):TEXT("喂养 ×1"),320,557,286,58,Lake,Can,Can,Bread);
        Btn(ECmd::Hatch,Need?TEXT("查看配方"):TEXT("投放诱饵"),1004,557,275,58,Sun,!Need,true,Jar);
        if(S.Panel!=EPanel::None){Panel();return;}
        if(S.HasColony())
            Btn(ECmd::CollectGoo,S.EarnedGoo?TEXT("已采集  ·  ")+Num(S.Qty[Goo]):TEXT("收黏液  ×")+Num(S.SlimeLevel),
                326,626,273,50,Lake,false,!S.EarnedGoo,Goo);
        if(S.Day>=2)
            Btn(ECmd::AdoptImp,S.CalledImp?TEXT("小恶魔已加入"):S.Qty[Ale]?TEXT("招募  ·  1 杯酒"):TEXT("招募缺麦酒"),
                996,626,289,50,Iris,false,!S.CalledImp && S.Qty[Ale],Imp);
        if(S.ActionAge<2.5f && S.Made>=0)
        {
            Tile(552,272,496,75,Deep,Lake,17);Icon(S.Made,598,310,58);
            Mid(S.Notice,638,310,391,15,Lake);
        }
        PanelBox(199,689,1202,162,0x8c75aa);
        Btn(ECmd::ShopMore,TEXT("魔王货摊"),229,738,237,64,Iris,false,true,Demon);
        Icon(Slime,543,767,94);
        Label(TEXT("史莱姆卡  × ")+Num(S.Qty[Slime]),617,744,330,21,Lake,0,true);
        const TCHAR* Note=Need && !Has?TEXT("切去酒馆备好面包和麦酒"):!Has?TEXT("点右侧诱捕器，捕捉第一只魔物"):
            Can?TEXT("可喂一份面包，永久提升伏击伤害"):TEXT("明晚守城时，拖进房间伏击");
        if(S.Day>1 && !Has)Note=S.CalledImp?TEXT("母巢还在，明早会补回一张卡。"):
            S.Qty[Ale]?TEXT("明早补卡。喂小恶魔酒可得指甲。"):TEXT("明早补卡。下次留杯酒招募小恶魔。");
        else if(S.Day>=2 && !S.CalledImp)Note=TEXT("招募小恶魔，获得指甲和偷金卡。");
        else if(Has && !S.EarnedGoo)Note=TEXT("采集黏液，日后能炼眩晕剂。");
        else if(S.Day==1 && S.GotCard)Note=TEXT("派完也不用担心，次日会补一张。");
        Label(Note,617,792,441,16,Paper);
        if(!S.RaidWon)Btn(ECmd::Rooms,TEXT("回到布防"),1085,734,282,71,Lake,true,true,Fortress);
        else Btn(ECmd::Sleep,S.Other.Busy()?TEXT("酒馆制作中"):S.Day==3?TEXT("三日回顾"):S.Chronicle && S.Day%7==0?TEXT("一周回顾"):TEXT("结束一天"),1085,734,282,71,Lake,true,
            !S.Other.Busy() && (S.Day>1||S.GotCard),NightMoon);
    }
    void Pages()
    {
        if(S.Chronicle && Chapter())return;
        if(S.Place==EPlace::Letter)
        {
            Sheet(Demon,TEXT("大大魔王   /   魔王军任命书"),TEXT("酒馆卧底，从今天起你是副本 BOSS。"));
            Mid(TEXT("“昨晚领主被首杀了。附近只剩你一只小恶魔，顶上！”"),393,353,814,18,Paper);
            Mid(TEXT("“你开店套情报，守城收精粹。我拿精粹养大军，给你供货。”"),393,401,814,17,Sun);
            ScenePair(TavernArt,TEXT("白天开店"),Fortress,TEXT("打烊守城"));
            Proceed(ECmd::Begin,TEXT("和妖精管家露露一起开门"),Pixie);
        }
        else if(S.Place==EPlace::Rumor)
        {
            Sheet(Pixie,TEXT("露露  ·  妖精管家   /   第一夜"),TEXT("阿洛在村口复活，正在工会发帖。"),Iris);
            Mid(TEXT("“新手村发现初级副本！新 BOSS 首杀还在，装备全爆了。”"),403,355,794,18);
            Mid(TEXT("“大人，明天人会更多。拿精粹找上司换点防身的吧！”"),403,400,794,17,Sun);
            ScenePair(Cloche,TEXT("明日  3 位客人"),Sword,TEXT("夜里  2 人攻城"));
            Proceed(ECmd::Ledger,TEXT("清点收获"),RecipeNote,Iris);
        }
        else if(S.Place==EPlace::Books)
        {
            if(!S.RaidWon || S.Quiet())
            {
                Sheet(Demon,TEXT("大大魔王    /    军需处"),TEXT("魔王货摊"),Iris);
                Mid(TEXT("用上次守城留下的精粹补给，今晚也别让他们拿了首杀。"),412,311,776,17,Paper);
                Metric(482,Soul,TEXT("魔王精粹"),S.Essence,Iris);
                Metric(726,Heart,TEXT("王座生命"),S.Life,Pink);
                Metric(970,Mist,TEXT("迷雾库存"),S.Qty[Mist],Lake);
                Mid(TEXT("每件 1 精粹"),439,487,721,15,Muted);
                Btn(ECmd::Mend,TEXT("恢复 14"),461,514,318,66,Iris,false,S.Essence>0 && S.Life<S.MaxLife,Heart);
                Btn(ECmd::BuyMist,TEXT("迷雾"),819,514,318,66,Iris,false,S.Essence>0,Mist);
                Proceed(ECmd::Home,TEXT("回到魔王宫"),Fortress,Lake);
                return;
            }
            Sheet(Diadem,TEXT("夜账    /    第 ")+Num(S.Day)+TEXT(" 日"),TEXT("守城战利品"),Lake);
            Metric(408,WornSword,TEXT("残损短剑"),S.Loot(WornSword),Sun);
            Metric(567,WornCoat,TEXT("破旧皮甲"),S.Loot(WornCoat),Sun);
            if(S.Loot(Herb)>0)Metric(726,Herb,TEXT("草药"),S.Loot(Herb),Lake);
            else Metric(726,Heart,TEXT("损失"),S.RaidLoss,Pink);
            Metric(885,Soul,TEXT("魔王精粹"),S.Slain,Iris);
            Metric(1044,Coin,TEXT("酒馆收款"),S.Revenue,Sun);
            Icon(Demon,466,543,118);
            Label(TEXT("大大魔王"),541,506,222,17,Iris,0,true);
            Stat(Soul,S.Essence,562,552,Iris);Stat(Coin,S.Coins(),678,552,Sun);
            Label(TEXT("成交 ")+Num(S.Sales)+TEXT(" 单   支出 ")+Num(S.Costs+S.RaidSpending)+TEXT(" 金"),540,596,244,14,Muted);
            if(!S.HasTrap)
            {
                Label(TEXT("首夜守住了！军需处发装备。"),834,484,322,15,Muted,1);
                Btn(ECmd::BuyTrap,TEXT("领取入职礼"),820,513,351,73,Lake,true,true,Jar);
            }
            else
            {
                Mid(TEXT("每次 1 精粹"),788,484,402,15,Muted);
                Btn(ECmd::Mend,TEXT("恢复 14"),784,513,196,69,Iris,false,S.Essence>0 && S.Life<S.MaxLife,Heart);
                Btn(ECmd::BuyMist,TEXT("迷雾"),994,513,190,69,Iris,false,S.Essence>0,Mist);
            }
            Proceed(ECmd::Home,TEXT("前往魔王宫培育"),Fortress,Lake,S.HasTrap||S.Day>1);
            Mid(S.Escaped?TEXT("有人带宝回村！名望 +2，明天多一位客人。"):
                S.Day==1?TEXT("捡到的剑和甲明天能修。先领诱捕器，再用精粹换补给。"):
                TEXT("大大魔王收精粹养军队。想补生命还是多带一团迷雾？"),411,306,778,15,Sun);
        }
        else if(S.Place==EPlace::Report)
        {
            Sheet(Pixie,TEXT("露露的经营手记   /   第三夜"),S.Fame>=FRun::StarGoal?TEXT("老板，咱们村的工会升到一星了！"):TEXT("三天见习结束，冲刺一星工会！"),Lake);
            Metric(408,Medal,TEXT("名望 / ")+Num(FRun::StarGoal),S.Fame,Sun);
            Metric(567,Coin,TEXT("金币"),S.Coins(),Sun);
            Metric(726,Heart,TEXT("王座生命"),S.Life,Pink);
            Metric(885,Soul,TEXT("剩余精粹"),S.Essence,Iris);
            Metric(1044,RecipeNote,TEXT("魔药配方"),int(bool(S.RecipeBook&1))+int(bool(S.RecipeBook&2)),Lake);
            Mid(TEXT("“这副本的 BOSS 总知道我想走哪条路。老板，你怎么看？”"),418,509,769,18,Paper);
            Mid(TEXT("—— 阿洛  ·  已关注夜鸦工会"),418,561,769,15,Muted);
            Proceed(ECmd::TurnPage,TEXT("继续经营  ·  第四天"),DaySun);
        }
        else if(S.Place==EPlace::Fallen)
        {
            Sheet(Demon,TEXT("守城失利"),TEXT("王座被攻陷了。"),Pink);
            Mid(S.Chronicle?TEXT("试着给他一条宝箱路，或在决斗前多放一只魔物。"):TEXT("把勇者喜欢的诱饵放到上路，再放一只史莱姆伏击。"),398,355,804,18);
            Mid(TEXT("重试会恢复开战前的物资，保留白天的经营成果。"),398,401,804,17,Muted);
            ScenePair(S.Opponent().Bait,TEXT("引向上路"),Slime,TEXT("伏击勇者"));
            if(S.Chronicle)
            {
                Btn(ECmd::RewindDay,TEXT("回到清晨"),416,635,234,65,Paper,false,true,DaySun);
                Btn(ECmd::Replan,TEXT("重排布防"),673,635,250,65,Sun,true,true,Hammer);
                Btn(ECmd::Retry,TEXT("原阵再战"),945,635,235,65,Pink,false,true,Diadem);
            }
            else Proceed(ECmd::Retry,TEXT("重试今晚"),Diadem,Pink);
        }
    }
    void Lesson(int LineNo,int Art,int Result,const FString& Str)
    {
        const double Y=357+65*LineNo;
        Icon(Art,451,Y,54);Arrow(503,float(Y));Icon(Result,555,Y,54);
        Label(Str,616,Y,553,16,Paper);
    }
    void Menu()
    {
        P.Buttons.Reset();
        if(P.Overlay==ECmd::Help)
        {
            Sheet(RecipeNote,TEXT("看板娘手册    /    已暂停"),S.Night()?TEXT("在勇者到达前布置房间"):S.Planning()?TEXT("准备房间和伏击"):S.AtPalace()?TEXT("魔王宫的补给与培育"):TEXT("经营夜鸦酒馆"));
            if(S.AtPalace())
            {
                Lesson(0,Demon,Jar,TEXT("首夜领取诱捕器。每颗精粹可换迷雾或恢复 14 生命。"));
                Lesson(1,Bread,Ale,TEXT("放一份面包和一杯麦酒，诱捕一只史莱姆。"));
                Lesson(2,Slime,BigSlime,TEXT("点左边的培育窝，喂面包提升所有史莱姆的伤害。"));
                Lesson(3,WornSword,AnvilArt,TEXT("旧装备可修整再卖。黏液和指甲留到第三天炼药。"));
            }
            else if(S.Chronicle && (S.Planning() || S.Night()))
            {
                Lesson(0,MapArt,Potion,TEXT("勇者会在记得的火房喝药，药效只保这一间。"));
                Lesson(1,Hammer,Fortress,TEXT("挪喷火器花 2 金。放前厅能烧到两条路上的人。"));
                Lesson(2,ChestArt,Medal,TEXT("开箱撤退加名望。药师遇雾报信，下次来袭更强。"));
                Lesson(3,Dizzy,Slime,TEXT("黏液调眩晕剂，喂给客人。夜里让史莱姆伏击他。"));
                Mid(TEXT("G 查攻略。Tab 切换。1 至 5 调速。决斗时点魔盾挡一击。"),408,595,784,15,Muted);
            }
            else if(S.Planning())
            {
                Lesson(0,Rubble,Hammer,TEXT("首次修复下路免费。上路保留固定尖刺。"));
                Lesson(1,ChestArt,Medal,TEXT("下路宝箱可让一人撤离。明天多一单，名望 +2。"));
                Lesson(2,Spikes,Heart,TEXT("改成尖刺房可扣 5 生命，次日可保留。"));
                Lesson(3,MapArt,Revive,TEXT("复活的勇者会避开上次倒下的路线。"));
            }
            else if(S.Night())
            {
                Lesson(0,Gold,Spikes,TEXT("花 1 金引贪财的勇者上路，尖刺扣 5 生命。"));
                Lesson(1,Bread,RangerFace,TEXT("贪吃的追面包，好酒的追麦芽酒。岔路前可改道。"));
                Lesson(2,Jar,Slime,TEXT("每间房各放一份诱饵、一只魔物和一团迷雾。"));
                Lesson(3,Slime,Mist,TEXT("史莱姆随等级扣 7 / 9 / 11 生命。迷雾扣 3，拖住 5 秒。"));
                Mid(TEXT("按 Tab 回酒馆时入侵暂停。1 至 5 调速，空格暂停。"),408,595,784,15,Muted);
            }
            else if(S.Day>=3)
            {
                Lesson(0,GardenArt,Bloom,TEXT("花圃收月光花。小麦能磨粉或制成麦芽。"));
                Lesson(1,Goo,Dizzy,TEXT("搭配黏液炼眩晕剂，遇史莱姆触发，少攻两次。"));
                Lesson(2,Nail,Greed,TEXT("搭配指甲炼贪婪剂，遇金币必追，少攻一次。"));
                Lesson(3,Cauldron,Cloche,TEXT("把两枚旋钮拖入绿色区。交易时选药剂，再交货。"));
                Mid(TEXT("隐蔽度低于验货值会被识破。按 Tab 可往返酒馆与魔王城。"),408,595,784,15,Muted);
            }
            else
            {
                Lesson(0,VisitorFace,Cloche,TEXT("点订单，选货交付。也可把商品直接拖给柜台客人。"));
                Lesson(1,FarmerFace,Board,TEXT("农户卖面粉，送配方。到工作台加井水揉面。"));
                Lesson(2,Pantry,Bread,TEXT("面团放进发酵室，明早收 4 份。普通酒食不加属性。"));
                Lesson(3,WornSword,AnvilArt,TEXT("铁匠台可修战利品，也能用铁锭和皮革打造新装。"));
                Mid(TEXT("客人会等你。按 Tab 往返魔王城，Esc 取消，空格暂停。"),408,595,784,15,Muted);
            }
            Proceed(ECmd::Continue,TEXT("合上手册"),RecipeNote);
        }
        else if(P.Overlay==ECmd::RewindDay || P.Overlay==ECmd::Replan)
        {
            const bool Layout=P.Overlay==ECmd::Replan;
            Sheet(Layout?Hammer:DaySun,TEXT("第 ")+Num(S.Day)+TEXT(" 日  /  重新尝试"),Layout?TEXT("回到今晚开战前？"):TEXT("从今天清晨再来一次？"));
            Mid(Layout?TEXT("保留开战前的经营和库存。可以换房间，再打这一晚。"):
                TEXT("保留昨天和更早的进度。今天的交易、制作和战果都会撤回。"),406,399,788,17,Paper);
            Mid(Layout?TEXT("撤回开战后的收支、战果和留言，改建费按新布置结算。"):
                TEXT("同一批勇者会再来。试试换一种卖法。"),411,457,778,16,Muted);
            Btn(ECmd::Continue,TEXT("取消"),434,568,350,68,Paper);
            Btn(ECmd::Confirm,Layout?TEXT("确认重排布防"):TEXT("确认回到清晨"),806,568,359,68,Sun,true);
        }
        else if(P.Overlay==ECmd::Restart || P.Overlay==ECmd::NewWeek)
        {
            Sheet(Hostess,TEXT("重新开始"),TEXT("回到收到征召令的那天？"),Pink);
            Mid(S.Chronicle?TEXT("将用新的第一天替换本地 Flow C 清晨存档。"):TEXT("本次试玩的金币、库存和进度都会清空。"),409,401,782,18);
            Btn(ECmd::Continue,TEXT("返回"),434,568,350,68,Sun,true);
            Btn(ECmd::Confirm,TEXT("确定从头开始"),806,568,359,68,Pink,false);
        }
        else
        {
            Sheet(S.Night()?NightMoon:Hostess,TEXT("第 ")+Num(S.Day)+TEXT(" 日"),TEXT("休息片刻"));
            if(S.Chronicle && P.DayStart.IsSet() && S.Place!=EPlace::Letter)
            {
                Mid(P.OnDisk?TEXT("已自动保存到今天清晨。中途退出，回来可从清晨继续。"):TEXT("本地存档写入失败。本次游戏仍能回到清晨。"),405,352,790,17,P.OnDisk?Muted:Pink);
                Btn(ECmd::RewindDay,TEXT("回到今天清晨"),434,391,350,64,Sun,false,true,DaySun);
                if(P.BeforePlan.IsSet())Btn(ECmd::Replan,TEXT("重排今晚布防"),806,391,359,64,Lake,false,true,Hammer);
                else Mid(TEXT("开战后还可以重排布防"),806,424,359,15,Muted);
            }
            else Mid(TEXT("时间已暂停。客人和勇者都会等你。"),410,388,780,18);
            Btn(ECmd::Help,TEXT("操作手册   F1"),434,483,350,64,Paper,false,true,RecipeNote);
            Btn(ECmd::Restart,TEXT("从头开始"),806,483,359,64,Pink);
            Proceed(ECmd::Continue,TEXT("继续游戏"),S.Night()?Fortress:TavernArt);
        }
    }
