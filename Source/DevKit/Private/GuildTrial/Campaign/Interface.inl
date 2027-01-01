    using Call=Charter::ECall;
    using Leaf=Charter::EPage;
    using Ledge=Charter::EShelf;
    int Signal(Call What,int Arg=0)const{return Charter::Command(What,Arg);}
    bool AreaKey(Call What,int Arg,double X,double Y,double W,double H)
    {return Hit(E::Guild,X,Y,W,H,Signal(What,Arg));}
    void Choice(Call What,int Arg,const FString& Label,double X,double Y,double W,double H=44,
                bool Primary=false,bool Enabled=true,double Pt=15)
    {Btn(E::Guild,Label,X,Y,W,H,Primary,Enabled,Signal(What,Arg),Pt);}
    void CopyLines(FString Body,double X,double Y,double W,int Columns,double Pt=16,uint32 InkColor=Ink,int Align=0)
    {
        while(!Body.IsEmpty())
        {
            int N=FMath::Min(Columns,Body.Len());
            if(N<Body.Len() && FString(TEXT("。，、；！？）】")).Contains(Body.Mid(N,1)))++N;
            Text(Body.Left(N),X,Y,W,Pt,InkColor,Align);
            Body=Body.Mid(N);Y+=Pt*1.94;
        }
    }
    void LeafTitle(const FString& Heading,double X,double Y,double W,double H,const FString& Sub=FString(),bool Close=true)
    {
        Veil(Shadow,.51);Sheet(X,Y,W,H);
        Text(Heading,X+65,Y+51,W-130,24,SealInk(),1,true);
        if(Close)Choice(Call::Dismiss,0,TEXT("返回"),X+W-121,Y+29,90,42);
        if(Sub.Len())Text(Sub,X+48,Y+92,W-96,15,Umber);
        Line(X+40,Y+(Sub.Len()?119:84),W-80);
    }
    void DayGlyph(It Id,double X,double Y,double L)
    {
        if(Id==It::None)return;
        if(Id<=It::Wheat){ItemPicture(Id,X,Y,L);return;}
        using namespace InnB;
        int Image=Parcel;
        switch(Id)
        {
        case It::Gargoyle:Image=Guard;break;
        case It::Knight:Image=MercFace;break;
        case It::Nest:case It::Wing:Image=Pixie;break;
        case It::Cage:Image=Fortress;break;
        case It::Goblins:Image=RangerFace;break;
        case It::Bomb:Image=Jar;break;
        case It::Chain:Image=Mirror;break;
        case It::Axe:case It::Log:Image=Spikes;break;
        case It::Rocks:Image=Rubble;break;
        case It::Holy:Image=Revive;break;
        case It::Acid:Image=21;break;
        case It::Smoke:Image=22;break;
        case It::Stars:Image=InnB::Cauldron;break;
        case It::Spirits:case It::BurnAle:Image=InnB::Ale;break;
        case It::Pick:case It::Edge:Image=Hammer;break;
        case It::Ingot:case It::Iron:Image=AnvilArt;break;
        case It::Crystal:Image=Soul;break;
        default:break;
        }
        if(Charter::Gear(Id))
        {
            const auto Base=Charter::Sound(Id);
            Pic(int(Base==It::Wand?It::Staff:(Base==It::Bow || Base==It::Blade || Base==It::Pike)?It::Sword:It::Mail),X,Y,L,L);
        }
        else Badge(Image,X,Y,L,L);
        if(Charter::Broken(Id) || Charter::Contraband(Id))
        {
            const bool Cracked=Charter::Broken(Id);
            Box(X+L*.69,Y-1,L*.36,L*.36,Cracked?Wine:0x522c65,1.,4);
            Text(Cracked?TEXT("损"):TEXT("禁"),X+L*.69,Y+L*.14,L*.36,L*.21,Ivory,1,true);
        }
    }
    void ClerkCard(It Id,double X,double Y,double W,double H)
    {
        Plate(X,Y,W,H);
        DayGlyph(Id,X+16,Y+17,52);
        Text(Charter::Name(Id),X+82,Y+29,W-97,18,Sun,0,true);
        Text(Charter::Marks(Id),X+82,Y+57,W-97,13,Accent(),0);
        CopyLines(Charter::Copy(Id),X+18,Y+94,W-36,FMath::FloorToInt((W-36)/19.),14,Ivory);
    }
    void BoxNote(double Center=800.,double Y=675.)
    {
        if(S.NoticeTime<=0.)return;
        const double W=FMath::Clamp(S.Notice.Len()*21.+65.,251.,696.);
        Plate(Center-W*.5,Y,W,48,true,16);
        Text(S.Notice,Center-W*.5+13,Y+23,W-26,15,Sun);
    }
    void PageNav(int Size,int Total,double X,double Y)
    {
        const int Current=S.Year.Leaf;
        const int Pages=FMath::Max(1,FMath::DivideAndRoundUp(Total,Size));
        if(Pages<=1)return;
        Choice(Call::ShopPage,-1,TEXT("上一页"),X,Y,88,40,false,Current>0,14);
        Text(FString::Printf(TEXT("%d / %d"),Current+1,Pages),X+89,Y+19,92,14,Umber);
        Choice(Call::ShopPage,1,TEXT("下一页"),X+183,Y,88,40,false,Current+1<Pages,14);
    }
    #include "GuildTrial/Campaign/DayHUD.inl"
    #include "GuildTrial/Campaign/BattleHUD.inl"
    #include "GuildTrial/Campaign/Registers.inl"
    #include "GuildTrial/Campaign/WorkUI.inl"
    #include "GuildTrial/Campaign/Encounters.inl"
    #include "GuildTrial/Campaign/Chronicle.inl"
    void SeasonHUD()
    {
        if(S.Inn())
        {
            if(S.Building)TavernLabels();
            else if(S.Backstage)CellarMarks();
            else HallMarks();
        }
        else WarMarks();
        DayHeader();DayRibbon();DayControls();
        if(!S.Modal())
        {
            BoxNote();
            if(P.Drag!=It::None)DayGlyph(P.Drag,P.Mouse.X-35,P.Mouse.Y-44,70);
            else if(S.Year.Selected!=It::None && S.Have(S.Year.Selected))
                ClerkCard(S.Year.Selected,36,524,414,176);
        }
    }
    void SeasonOverlay()
    {
        switch(S.Year.Page)
        {
        case Leaf::News:DailyNews();break;
        case Leaf::Board:EventBoard();break;
        case Leaf::Shop:TradeBook();break;
        case Leaf::Service:OrderList();break;
        case Leaf::Recipes:Cookbook();break;
        case Leaf::Kitchen:MakePage();break;
        case Leaf::Forge:SmithPage();break;
        case Leaf::Search:PatrolPage();break;
        case Leaf::Caravan:CartPage();break;
        case Leaf::Night:NightReport();break;
        case Leaf::Direction:case Leaf::Clear:PostPage();break;
        case Leaf::Muster:MusterPage();break;
        case Leaf::Win:case Leaf::Defeat:BattleReport();break;
        case Leaf::Unit:UnitPage();break;
        case Leaf::Log:WarLog();break;
        case Leaf::Guide:SeasonGuide();break;
        case Leaf::Pause:DayMenu();break;
        case Leaf::Letter:
            LeafTitle(TEXT("大大魔王的信"),449,244,702,412);
            CopyLines(TEXT("你会调制虚弱药水了吧？小史莱姆和吉利丁片各一份，坩埚里放一天。想给冒险者的麦酒加点东西，记得到炼金桌上动手。"),519,385,559,23,17);
            Choice(Call::Dismiss,0,TEXT("收好"),703,552,194,54,true);break;
        default:break;
        }
        if(S.NoticeTime>0.)BoxNote(800.,838.);
    }
