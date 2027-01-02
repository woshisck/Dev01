    void Audience()
    {
        // A dialogue strip below the throne keeps both actual actors in shot.
        static const TCHAR* const Lines[][3]={
            {TEXT("所以你这个小家伙就是新一任魔王吗？我不管你是怎么上位的，"),
             TEXT("我在乎的只有能够定期进贡给我足够灵魂的手下罢了。"),nullptr},
            {TEXT("作为魔王，城里这么冷清可不好。"),TEXT("这个就当作我送给你的入职礼好了。"),nullptr},
            {TEXT("获得魔物守卫【大史莱姆】"),TEXT("已经放入城堡物品栏。它会优先攻击金属护甲，造成双倍伤害。"),nullptr},
            {TEXT("进贡给我更多勇者的灵魂，向我证明你值得我赐予你更强的手下相助。"),nullptr,nullptr},
            {TEXT("有足够灵魂的时候再叫我，记得我叫大大魔王。"),nullptr,nullptr},
            {TEXT("使用水晶球可以寻求大大魔王的回应，用灵魂换取强力的魔物守卫。"),
             TEXT("但是要记得，让大大魔王白跑一趟可是会有很恐怖的后果的。"),
             TEXT("水晶球会在两次讨伐战之后充能完成。")}
        };
        const int I=FMath::Clamp(S.AudienceStep,0,5);
        const bool Rule=I==5,Gift=I==2;
        const double X=300,Y=Gift?489.:618.;
        Sheet(X,Y,1000,222);
        if(Rule)Badge(InnB::Mirror,X+38,Y+42,129,129);
        else Portrait(Gift?FGame::GelPortrait:FGame::RavenStage::Overlord,X+31,Y+41,137,137);
        Text(Rule?TEXT("水晶球"):Gift?TEXT("入职礼"):TEXT("大大魔王"),X+197,Y+42,339,21,SealInk(),0,true);
        Line(X+197,Y+67,758);
        for(int K=0;K<3;++K)if(Lines[I][K])
            Text(Lines[I][K],X+197,Y+94+K*31,744,17,K==2?Moss:Ink,0,K==2 || (Gift && !K));
        Btn(E::AudienceNext,Rule?TEXT("知道了"):TEXT("继续"),X+788,Y+158,173,43,true,I!=0 || S.Age>=.7,-1,15);
    }
    void RecipeNotebook()
    {
        Veil(Shadow,.66);
        static const TCHAR* const Names[]={TEXT("人类饮食"),TEXT("魔物饮食"),TEXT("加料的东西"),TEXT("药剂秘方")};
        static constexpr uint32 Swatches[]={0x874c35,0x684371,0x2d6358,0x325676};
        const double X=280.,Y=108.;
        Frame(X-17,Y-16,1074,717,Chestnut,0xb38245,17);
        for(int I=0;I<4;++I)
        {
            const double Top=Y+72+I*93.;
            const bool Active=S.Section==I,Hot=Hit(E::RecipeTab,X-146,Top,153,72,I);
            Frame(X-146,Top,158,72,Swatches[I],Active || Hot?Sun:Copper,9);
            if(Active)Gem(X-130,Top+36,6,Sun);
            Text(Names[I],X-125,Top+35,117,16,Active?Pale:Ivory,1,true);
        }
        Sheet(X,Y,517,682);Sheet(X+522,Y,517,682);
        for(int K=0;K<7;++K)
        {
            const double Top=Y+71+K*88.;
            for(double At:{X+497,X+543})Box(At-6,Top-6,12,13,Chestnut,1,6.);
            Box(X+493,Top-3,54,8,Copper,1,4);Box(X+493,Top-2,54,3,Pale,1,2);
        }
        Badge(InnB::RecipeNote,X+38,Y+25,62,62);
        Text(TEXT("配方笔记"),X+113,Y+53,251,26,Ink,0,true);
        Text(Names[S.Section],X+301,Y+57,166,16,Swatches[S.Section],2,true);
        Line(X+38,Y+99,428);
        int N=0;
        for(const auto& F:Kitchen::Formulas)if(S.Knows(F.Output) && int(F.Section)==S.Section)
        {
            const double Top=Y+117.+N++*51.;
            const bool Active=S.RecipeFocus==F.Output;
            const bool Hot=Hit(E::RecipeRow,X+42,Top,419,49,int(F.Output));
            if(Active || Hot)Box(X+42,Top,419,48,Swatches[S.Section],Active?.21:.1,6);
            ItemPicture(F.Output,X+52,Top+2,43);
            Text(Good(F.Output).Name,X+112,Top+23,310,17,Active?Swatches[S.Section]:Ink,0,true);
            if(Active)Gem(X+434,Top+24,5,Swatches[S.Section]);
        }
        if(!N)Text(TEXT("还没有记下配方"),X+50,Y+329,410,16,Umber);
        Text(FString::Printf(TEXT("已记录   %d"),N),X+45,Y+644,415,14,Umber,2);
        if(const auto* F=Kitchen::Formula(S.RecipeFocus))
        {
            const double Mid=X+780.;
            ItemPicture(F->Output,Mid-78,Y+51,156);
            Text(Good(F->Output).Name,Mid-209,Y+234,418,25,Swatches[S.Section],1,true);
            Line(Mid-199,Y+274,398);
            Text(F->Method==Kitchen::EMethod::Pot?TEXT("在魔药坩埚中炼制"):TEXT("在仓库中拖动合成"),Mid-216,Y+305,432,16,Ink,1,true);
            for(int I=0;I<2;++I)
            {
                const auto Itm=I?F->Right:F->Left;
                const double L=Mid+(I?104.:-104.);
                Tile(Itm,L-42,Y+340,84,false,0);
                Text(FString(Good(Itm).Name)+TEXT(" ×1"),L-96,Y+453,192,15,Ink,1,true);
            }
            Text(TEXT("+"),Mid-30,Y+379,60,31,Umber);
            TArray<FString> Copy;FString(Good(F->Output).Description).ParseIntoArrayLines(Copy);
            for(int I=0;I<Copy.Num();++I)Text(Copy[I],Mid-216,Y+513+I*29.,432,15,Umber);
        }
        Btn(E::DismissPage,TEXT("合上笔记"),X+827,Y+587,169,55);
    }
    void ShowLetter()
    {
        Veil(Shadow,.62);Sheet(443,155,714,578);
        Badge(InnB::RecipeNote,737,181,126,126);
        Text(TEXT("来自大大魔王的信"),484,328,632,24,SealInk(),1,true);
        Line(507,367,586);
        Text(TEXT("我派人把你前任留下的坩埚搬过来了，"),519,421,576,21,Ink,0);
        Text(TEXT("能做什么你就自己研究吧，我看好你哟"),519,476,576,21,Ink,0);
        Text(TEXT("——大大魔王留"),522,557,547,20,Umber,2,true);
        Btn(E::DismissPage,TEXT("收起"),690,625,220,57,true);
    }
    void Cauldron()
    {
        Veil(0x070f12,.75);
        for(int I=0;I<8;++I)Box(468+I*20.,30+I*16.,664-I*40.,630-I*32.,I%2?0x773fae:0x30966d,.06,226.);
        // The large painted cauldron and drifting vapour use the installed
        // Night Raven atlas. No second scene or web-based controls.
        Badge(InnB::Cauldron,499,22,602,602);
        for(int I=0;I<14;++I)
        {
            const double T=FMath::Fmod(I*.087+P.RealTime*.31,1.);
            const double L=800.+139.*FMath::Sin(1.7*I+T)+28.*T*FMath::Cos(I+T*6.);
            const double Radius=5.+T*8.;
            Box(L-Radius,209.-T*162.,2*Radius,2*Radius,I%3?Jade:Lilac,(1.-T)*.68,Radius);
        }
        Frame(383,286,834,306,0x1d2627,0xbe8c55,17);
        Frame(396,299,808,280,0x131e22,0x664321,12);
        Frame(608,250,384,68,Chestnut,Sun,16);
        Text(TEXT("魔 药 坩 埚"),617,284,366,24,Pale,1,true);
        Btn(E::DismissPage,TEXT("收起"),1094,310,96,39,false,true,-1,14);
        for(int I=0;I<3;++I)
        {
            const auto& M=S.Measures[I];
            const double X=439.+I*145.;
            const bool Hot=Hit(E::PotSlot,X,370,123,123,I);
            Frame(X,370,123,123,Dark,Hot?Sun:Bronze,11);
            if(M.Total)
            {
                Tile(M.Type,X+9,379,105,Hot,M.Total);
                Text(Good(M.Type).Name,X-7,519,137,14,Ivory,1,true);
            }
            else Text(TEXT("+"),X+8,429,107,38,Hot?Pale:Bronze);
        }
        Path({{865,431},{962,431}},Sun,4.);
        Path({{937,412},{962,431},{937,450}},Sun,5.);
        Frame(987,366,131,131,Chestnut,Sun,14);
        if(S.LastBrew!=It::None)
        {
            Tile(S.LastBrew,1000,379,105,true,0);
            Text(Good(S.LastBrew).Name,974,519,158,15,Jade,1,true);
        }
        else Badge(InnB::Jar,1001,381,102,102,.34);
        Btn(E::Distill,TEXT("炼 药"),676,556,248,66,true);
        Text(S.NoticeTime>0?S.Notice:FString(TEXT("拖入最多 3 种原料，每种不超过 5 份。点击原料取回。")),382,662,836,17,
            S.NoticeTime>0?Sun:Ivory,1,true,1.,true);
        Ribbon();
        const FHit Hot=P.At(P.Mouse);
        if(P.Drag!=It::None)Tile(P.Drag,P.Mouse.X-31,P.Mouse.Y-41,65,true);
        else if(Hot.Act==E::Item)Detail(It(Hot.Param));
        else if(Hot.Act==E::PotSlot && S.Measures[Hot.Param].Total)Detail(S.Measures[Hot.Param].Type);
    }
    void DealerBook()
    {
        Veil(Shadow,.59);Sheet(281,134,1038,635);
        Portrait(P.Set.Dealer.Look,339,169,77,77);
        Text(S.ClosingShop || S.Reserve()?TEXT("收摊补给  ·  杂物商人"):TEXT("杂物商人"),438,201,510,26,Ink,0,true);
        Badge(InnB::Coin,1031,181,43,43);
        Text(FString::Printf(TEXT("%d 金币"),S.Data.Gold),1085,203,169,20,SealInk(),0,true);
        Line(334,257,932);
        Text(TEXT("出售仓库战利品"),336,301,425,18,SealInk(),0,true);
        Text(TEXT("购买后厨原料"),850,301,415,18,SealInk(),0,true);
        Box(801,286,1,352,Bronze,.69);
        int J=0;
        for(It Item:{It::Sword,It::Mail,It::Staff,It::Gelatin,It::Apple,It::Wheat})
        {
            const bool Buy=J>=3;
            const double X=Buy?845:333,Y=341+(J++%3)*105.;
            Tile(Item,X,Y,73,false,0);Hit(E::Block,X,Y,73,73,int(Item));
            Text(Good(Item).Name,X+89,Y+20,178,18,Ink,0,true);
            Text(FString::Printf(TEXT("持有 %d    ·    %d 金币"),S.Data.Qty(Item),Good(Item).Price),X+89,Y+54,178,14,Umber,0);
            Btn(Buy?E::Buy:E::Sell,Buy?TEXT("购买"):TEXT("出售"),X+279,Y+10,127,51,false,
                Buy?S.CanBuyIngredient(Item):S.Have(Item),int(Item));
        }

        Line(334,648,932);
        Btn(E::Close,S.ClosingShop?TEXT("返回魔王城"):TEXT("离开"),1051,676,202,55);
        if(S.NoticeTime>0)Text(S.Notice,337,701,682,16,Moss,0,true);
        else Text(S.Reserve()?FString::Printf(TEXT("采购直接入仓库。已为下一轮布防预留 %d 金币。"),S.Reserve()):
            FString(TEXT("采购直接入仓库。每份小麦能烤一份面包或酿一杯麦酒。")),337,701,682,16,Umber,0);
        const auto Hot=P.At(P.Mouse);
        if(Hot.Act==E::Block && Hot.Param>=0 && Hot.Param<Stock)Detail(It(Hot.Param));
    }
    bool ChapterOverlay()
    {
        if(S.Formal()){SeasonOverlay();return true;}
        if(S.Shop){DealerBook();return true;}
        if(S.Beat==Step::Audience){Audience();return true;}
        if(Court::Active() && S.Beat==Step::Explain)
        {
            Veil(Shadow,.38);Sheet(450,257,700,386);HeroStats(A,true);
            Text(TEXT("他记住了横厅的喷火陷阱"),471,322,658,25,0x6d317a,1,true);
            Line(496,363,608);
            Text(TEXT("这名勇者会记住自己踩过陷阱的房间。"),483,409,634,17,Ink);
            Text(TEXT("下次从折廊进入横厅前，他会先喝下火抗药水。"),483,454,634,17,Ink);
            Text(TEXT("如果把喷火陷阱挪到内厅呢？"),483,498,634,17,Wine);
            Btn(E::Next,TEXT("继续"),693,548,214,56,true);
            return true;
        }
        switch(S.Sheet)
        {
        case PageKind::Notes:RecipeNotebook();break;
        case PageKind::Letter:ShowLetter();break;
        case PageKind::Cauldron:Cauldron();break;
        case PageKind::Discovery:
            Veil(Shadow,.62);Sheet(529,233,542,434);
            Text(TEXT("获得新配方"),566,292,468,24,SealInk(),1,true);
            ItemPicture(S.Discovery,734,329,132);
            Text(Good(S.Discovery).Name,559,501,482,24,Ink,1,true);
            Text(TEXT("已记入配方笔记"),565,543,470,16,Umber);
            Btn(E::DismissPage,TEXT("知道了"),698,584,204,53,true);
            break;
        case PageKind::Offering:
            Veil(Shadow,.58);Sheet(429,174,742,552);
            Portrait(FGame::RavenStage::Overlord,480,208,89,89);
            Text(TEXT("大大魔王"),594,247,302,23,SealInk(),0,true);
            Text(FString::Printf(TEXT("持有  %d  灵魂"),S.Data.Souls),899,249,215,17,Ink,2,true);
            Line(486,323,626);
            Text(TEXT("暂无可交换的守卫"),496,422,607,16,Umber);
            Text(TEXT("空手送客会被变成小史莱姆，直到下一次讨伐结束。"),465,554,670,15,Wine);
            Btn(E::Block,TEXT("进贡"),486,610,272,59,false,false);
            Btn(E::SendAway,TEXT("恭送大大魔王"),784,610,324,59,true);
            break;
        case PageKind::CrystalHelp:
            Veil(Shadow,.48);Sheet(474,287,652,326);
            Text(TEXT("水晶球尚未充能"),495,349,610,24,SealInk(),1,true);
            Text(TEXT("水晶球会在两次讨伐战之后充能完成。"),490,419,620,18,Ink);
            Text(FString::Printf(TEXT("还需完成 %d 次讨伐战"),S.Data.CrystalRaids),517,459,566,16,Umber);
            Btn(E::DismissPage,TEXT("知道了"),691,513,218,54,true);
            break;
        case PageKind::Soon:
            Veil(Shadow,.48);Sheet(533,316,534,268);
            Text(TEXT("回到前厅，点击「开始正式流程」"),570,400,460,19,Ink,1,true);
            Btn(E::DismissPage,TEXT("继续试玩"),684,471,232,57,true);
            break;
        default:return false;
        }
        return true;
    }
