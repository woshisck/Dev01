// All HUD positions are in a letterboxed 1600 x 900 design space. The same
// viewport projection drives object tags, picking and the in-engine replay.
namespace InnB
{
struct FPainter
{
    FPlay& P;
    FRun& S;
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int32 Z;
    const double U;
    const FVector2D Origin;
    TSharedRef<FSlateFontMeasure> Measure;
    FPainter(FPlay& In,const FGeometry& Geo,FSlateWindowElementList& List,int32 Layer)
        :P(In),S(In.S),G(Geo),Out(List),Z(Layer),
        U(FPlay::Scale(G.GetLocalSize())),Origin(FPlay::Offset(G.GetLocalSize())),
        Measure(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()) {}
    static constexpr uint32 Paper=0xffefd3, White=0xfffbf4, Text=0xe3dce6, Muted=0xbdb8c6, Fade=0x9994aa,
        Sun=0xffc266, Honey=0xf4a655, Lake=0x70e4cc, Blue=0x9bc8ff, Iris=0xc6b3ff, Pink=0xff8982,
        Bg=0x211c2a, Deep=0x10111a, Line=0x544659, Slate=0x363041, Coast=0x193c40,
        Grape=0x393052, Toast=0x53382b;
    static FLinearColor C(uint32 Value,float Alpha=1.f)
    {
        FLinearColor V=FLinearColor::FromSRGBColor(FColor(Value>>16,(Value>>8)&255,Value&255));
        V.A=Alpha;return V;
    }
    FPaintGeometry Area(double X,double Y,double W,double H) const
    {
        return G.ToPaintGeometry(FVector2f(W*U,H*U),FSlateLayoutTransform(FVector2f(Origin.X+X*U,Origin.Y+Y*U)));
    }
    void Box(double X,double Y,double W,double H,uint32 Color,float Alpha=1.f,double Round=0.)
    {
        if (W<.1 || H<.1)return;
        const FSlateRoundedBoxBrush R(FLinearColor::White,float(Round*U));
        const FSlateBrush* Brush=Round>0?static_cast<const FSlateBrush*>(&R):FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(Out,++Z,Area(X,Y,W,H),Brush,ESlateDrawEffect::None,C(Color,Alpha));
    }
    void Tile(double X,double Y,double W,double H,uint32 Fill,uint32 Rim,double R=8,float Alpha=1.f)
    {
        Box(X,Y,W,H,Rim,Alpha,R);Box(X+1.3,Y+1.3,W-2.6,H-2.6,Fill,Alpha,R-1);
    }
    void Label(const FString& Str,double X,double MidY,double W,double Size=16,
               uint32 Color=Text,int Align=0,bool Bold=false)
    {
        if (Str.IsEmpty()) return;
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",FMath::Max(7,FMath::RoundToInt(Size*U)));
        FVector2D Extent=Measure->Measure(FStringView(Str),Font);
        if (Extent.X>W*U && W>0)
        {
            Font.Size=FMath::Max(6,FMath::FloorToInt(Font.Size*W*U/Extent.X));
            Extent=Measure->Measure(FStringView(Str),Font);
        }
        if (Align==1) X+=(W-Extent.X/U)*.5;
        if (Align==2) X+=W-Extent.X/U;
        FSlateDrawElement::MakeText(Out,++Z,Area(X,MidY-Extent.Y/(2*U),Extent.X/U+8,Extent.Y/U+4),Str,
            Font,ESlateDrawEffect::None,C(Color));
    }
    void Mid(const FString& Str,double X,double Y,double W,double Size=15,uint32 Color=Paper)
    {
        Label(Str,X,Y,W,Size,Color,1,true);
    }
    void Stroke(TArray<FVector2f> V,uint32 Color,float Thickness)
    {
        for (auto& A:V) A=FVector2f(Origin.X+A.X*U,Origin.Y+A.Y*U);
        FSlateDrawElement::MakeLines(Out,++Z,G.ToPaintGeometry(),MoveTemp(V),ESlateDrawEffect::None,
            C(Color),true,Thickness*U);
    }
    void Bar(double X,double Y,double W,double Fraction,uint32 Color,double Height=5.)
    {
        Box(X,Y,W,Height,Deep,1,3);Box(X,Y,W*FMath::Clamp(Fraction,0.,1.),Height,Color,1,3);
    }
    bool AreaHit(ECmd Cmd,double X,double Y,double W,double H)
    {
        if (Cmd==ECmd::None)return false;
        auto& Spot=P.Buttons.Add_GetRef({Cmd,{X,Y},{X+W,Y+H}});
        return Spot.Contains(P.Cursor);
    }
    static constexpr uint32 Gilt=0xb48651, Plum=0x322338, Wood=0x522e25, Cream=0xffedc6;
    static FString Num(int N){return FString::FromInt(N);}
    static const TCHAR* Name(int I)
    {
        static constexpr const TCHAR* Items[]={
            TEXT("黑面包"),TEXT("麦芽酒"),TEXT("红药水"),TEXT("短剑"),TEXT("皮甲"),
            TEXT("面粉"),TEXT("井水"),TEXT("铁锭"),TEXT("面团"),TEXT("金袋"),TEXT("史莱姆"),TEXT("迷雾"),
            TEXT("残损短剑"),TEXT("破旧皮甲"),TEXT("草药"),TEXT("麦芽"),TEXT("皮革"),
            TEXT("黏液"),TEXT("恶魔指甲"),TEXT("月光花"),TEXT("小麦"),TEXT("贪婪剂"),TEXT("眩晕剂"),TEXT("小恶魔")
        };
        static constexpr const TCHAR* Badges[]={
            TEXT("金币"),TEXT("魔王精粹"),TEXT("生命"),TEXT("防御"),TEXT("尖刺"),TEXT("王座"),TEXT("农户"),TEXT("发酵室"),
            TEXT("看板娘"),TEXT("白天"),TEXT("夜晚"),TEXT("配方"),TEXT("诱捕器"),TEXT("阿洛"),TEXT("米娅"),TEXT("希露"),
            TEXT("莱恩"),TEXT("魔王"),TEXT("酒馆"),TEXT("魔王城"),TEXT("托盘"),TEXT("工作台"),
            TEXT("露露"),TEXT("花圃"),TEXT("炼金锅"),TEXT("宝箱"),TEXT("修复"),TEXT("破损地块"),TEXT("魔镜"),
            TEXT("名望"),TEXT("开门"),TEXT("闭店"),TEXT("闲聊"),TEXT("复活"),TEXT("包裹"),TEXT("研磨"),TEXT("攻略"),
            TEXT("验货"),TEXT("眩晕"),TEXT("时间")
        };
        static_assert(UE_ARRAY_COUNT(Items)==Count && UE_ARRAY_COUNT(Badges)==BadgeCount-Coin);
        if(I>=0 && I<Count)return Items[I];
        if(I==AnvilArt)return TEXT("铁匠台");
        if(I==GrindArt)return TEXT("磨刀");
        if(I==BigSlime)return TEXT("史莱姆");
        return I>=Coin && I<BadgeCount?Badges[I-Coin]:TEXT("");
    }
    double Wave() const{return .5+.5*FMath::Sin(S.Clock*3.8);}
    void Icon(int I,double X,double Y,double D=42,float Alpha=1.f)
    {
        if(I<0 || Alpha<=0)return;
        const bool Merchant=S.Place==EPlace::Letter || S.Place==EPlace::Books || S.AtPalace();
        const auto* Brush=I==Imp?P.Set.Faces.Get(RavenCast::FPortraits::RosePortrait):
            P.Set.Portrait(I==Slime?int(BigSlime):I,S.Chronicle,Merchant);
        if(!Brush)Brush=P.Atlas.Get(I==Slime && S.SlimeLevel>1?int(BigSlime):I);
        if(!Brush){Mid(Name(I),X-D*.6,Y,D*1.2,13,Cream);return;}
        const FVector2f Ext(Brush->GetImageSize());
        const double K=D/FMath::Max(Ext.X,Ext.Y);
        FSlateDrawElement::MakeBox(Out,++Z,Area(X-K*Ext.X*.5,Y-K*Ext.Y*.5,K*Ext.X,K*Ext.Y),
            Brush,ESlateDrawEffect::None,FLinearColor(1.f,1.f,1.f,Alpha));
    }
    void Disk(double X,double Y,double D,uint32 Fill,uint32 Rim)
    {
        Tile(X-D*.5,Y-D*.5,D,D,Fill,Rim,D*.5);
    }
    void PanelBox(double X,double Y,double W,double H,uint32 Edge=Gilt)
    {
        Box(X-3,Y+5,W+6,H+4,0x090812,.48f,23);
        Tile(X,Y,W,H,Bg,Edge,21);
        Box(X+18,Y+2,W-36,2,Edge,.24f,1);
    }
    void Arrow(float X,float Y,uint32 Hue=Sun)
    {
        Stroke({{X-16,Y},{X+13,Y}},Hue,3.3f);
        Stroke({{X+4,Y-9},{X+14,Y},{X+4,Y+9}},Hue,3.3f);
    }
    void Cross(float X,float Y,uint32 Hue=Paper,float K=8.f)
    {
        Stroke({{X-K,Y-K},{X+K,Y+K}},Hue,3.1f);
        Stroke({{X-K,Y+K},{X+K,Y-K}},Hue,3.1f);
    }
    void TickMark(float X,float Y,uint32 Hue=Deep)
    {
        Stroke({{X-8,Y},{X-2,Y+6},{X+9,Y-6}},Hue,3.8f);
    }
    void Ring(double X,double Y,double R,double Ratio,uint32 Tint,float Width=4.f)
    {
        TArray<FVector2f> Points;
        const int Parts=FMath::Clamp(FMath::CeilToInt(Ratio*44),1,44);
        for(int i=0;i<=Parts;i++)
        {
            double Angle=2*PI*Ratio*i/Parts-PI/2;
            Points.Emplace(float(X+R*FMath::Cos(Angle)),float(Y+R*FMath::Sin(Angle)));
        }
        Stroke(MoveTemp(Points),Tint,Width);
    }
    FString HintTitle,HintBody;
    int HintIcon=-1;
    void Hint(int Art,const FString& Title,const FString& Body=FString())
    {
        if(P.Drag>=0)return;
        HintTitle=Title;HintBody=Body;HintIcon=Art;
    }
    void ItemHint(int I)
    {
        if(I==Slime)Hint(I,Name(I),TEXT("伏击伤害  ")+Num(S.SlimeDamage()));
        else Hint(I,Goods[I].Name,Goods[I].Desc);
    }
    void Tooltip()
    {
        if(HintTitle.IsEmpty() || !P.CanHint || P.HoverAge<.24f)return;
        const bool Full=!HintBody.IsEmpty();
        const double H=Full?83:51,W=Full?367:222;
        double X=FMath::Clamp(P.Cursor.X+16.,12.,1588.-W);
        double Y=P.Cursor.Y>450?P.Cursor.Y-H-26:P.Cursor.Y+33;
        Y=FMath::Clamp(Y,12.,888.-H);
        PanelBox(X,Y,W,H,0x97734d);
        if(HintIcon>=0)Icon(HintIcon,X+33,Y+H*.5,Full?49:36);
        double Margin=HintIcon<0?18:67;
        Label(HintTitle,X+Margin,Y+25,W-Margin-15,16,Sun,0,true);
        if(Full)Label(HintBody,X+Margin,Y+56,W-Margin-13,15,Paper);
    }
    void Btn(ECmd Cmd,const FString& Title,double X,double Y,double W,double H,
        uint32 Accent=Paper,bool Active=false,bool Enabled=true,int Art=-1)
    {
        bool Over=Enabled && AreaHit(Cmd,X,Y,W,H);
        Y+=Over?(P.RippleAge<.12?2:-3):0;
        const uint32 Ink=!Enabled?Fade:Active?Deep:Accent;
        Box(X,Y+4,W,H,Active&&Enabled?0x724328:0x120e18,1,13);
        Tile(X,Y,W,H,!Enabled?0x2d2936:Active?(Over?Cream:Accent):Over?Grape:Slate,
            !Enabled?Line:Over?White:Active?Cream:Line,13);
        if(Art>=0)Icon(Art,X+33,Y+H*.5,FMath::Min(H-4.,52.),Enabled?1.f:.48f);
        Mid(Title,X+(Art>=0?58:9),Y+H*.5-1,W-(Art>=0?72:18),Active?18:16,Ink);
    }
    void Stat(int I,int Value,double X,double Y,uint32 Tint=Paper)
    {
        Icon(I,X,Y,30);
        Label(Num(Value),X+20,Y,56,17,Tint,0,true);
        if(P.Overlay==ECmd::None && FMath::Abs(P.Cursor.X-X-19)<35 && FMath::Abs(P.Cursor.Y-Y)<18)
            Hint(I,I==Sword?TEXT("攻击"):Name(I));
    }
    void CloseBtn()
    {
        const bool Over=AreaHit(ECmd::Cancel,1423,662,56,55);
        Disk(1451,689,41,Over?Wood:Slate,Over?Sun:Line);Cross(1451,689);
        if(Over)Hint(-1,TEXT("收起   Esc"));
    }
    void Tools()
    {
        for(int I=0;I<3;I++)
        {
            float X=1371.f+77.f*I,Y=51.f;
            ECmd Cmd=I==0?ECmd::Sound:I==1?ECmd::Help:ECmd::Pause;
            bool H=AreaHit(Cmd,X-32,Y-31,64,62);
            Disk(X,Y,57,H?Grape:Bg,H?Sun:Line);
            if(I==0)
            {
                Stroke({{X-14,Y-5},{X-8,Y-5},{X,Y-12},{X,Y+12},{X-8,Y+5},{X-14,Y+5},{X-14,Y-5}},P.Sound?Sun:Muted,2.7f);
                if(P.Sound)for(float D:{0.f,6.f})
                    Stroke({{X+5+D,Y-6-D*.5f},{X+8+D,Y},{X+5+D,Y+6+D*.5f}},Sun,2.7f);
                else Cross(X+10,Y,Pink,4.f);
            }
            if(I==1){Icon(RecipeNote,X-2,Y-2,38);Tile(X+2,Y+6,33,22,Deep,Gilt,5);Mid(TEXT("F1"),X+2,Y+17,33,12,Sun);}
            if(I==2)for(float D:{-10.f,4.f})Box(X+D,Y-11,6,22,Sun,1,2);
            if(H)Hint(-1,I==0?(P.Sound?TEXT("关闭铃声   M"):TEXT("打开铃声   M")):I==1?TEXT("操作手册   F1"):TEXT("暂停   空格"));
        }
    }
    int StockCells()const{return S.HasTrap?5:S.Formula?4:3;}
    double StockX(int N)const{return 675.+(N-(StockCells()-1)*.5)*100.;}
    void SpeedControl()
    {
        const bool Aiming=S.Night() && P.Drag>=0;
        PanelBox(1093,20,230,61,Aiming?Lake:0x6d566e);
        for(int j=0;j<5;++j)
        {
            int X=1100+j*43;
            bool H=AreaHit(ECmd(int(ECmd::SelectOne)+j),X,26,43,48);
            bool Chosen=j+1==P.Speed;
            if(H||Chosen)Tile(X+1,29,41,43,Chosen?(Aiming?Lake:Sun):Grape,H?Cream:Line,12);
            Mid(Num(j+1)+TEXT("×"),X+1,50,41,14,Chosen?Deep:H?Sun:Muted);
            if(H)Hint(TimerArt,TEXT("时间速度   ")+Num(j+1)+TEXT("×"),TEXT("数字键 1–5 切速，空格暂停。"));
        }
        if(Aiming){Tile(1129,86,161,34,Coast,Lake,12);Mid(TEXT("拖动中 · 慢放"),1131,103,157,14,Lake);}
    }
    void Destinations()
    {
        if(!S.CanVisit())return;
        PanelBox(22,19,286,63,S.InBar()?Gilt:0x9377be);
        for(int I=0;I<2;++I)
        {
            const bool Current=I?!S.InBar():S.InBar();
            const double X=26+I*105;
            const uint32 Tone=I?Iris:Sun;
            const auto C=I?ECmd::VisitKeep:ECmd::VisitBar;
            const bool Hover=AreaHit(C,X,21,104,59);
            if(Current || Hover)Tile(X,24,104,53,Current?(I?Grape:Wood):Slate,Hover?Paper:Tone,12);
            Icon(I?Fortress:TavernArt,X+24,49,49,Current||Hover?1.f:.84f);
            Mid(I?TEXT("魔王城"):TEXT("酒馆"),X+42,49,61,15,Current?Tone:Paper);
            if(!Current)
            {
                if(S.Other.Busy())Bar(X+11,68,82,FMath::Clamp(double(S.Other.Work/FRun::Duration(S.Other.Task)),0.,1.),Lake,5);
                else if(I?S.InvasionPaused():S.WaitingForSale()>=0)Disk(X+94,28,12,Lake,Paper);
            }
            if(Hover)Hint(I?Fortress:TavernArt,I?TEXT("魔王城   Tab"):TEXT("夜鸦酒馆   Tab"),
                S.Night()||S.InvasionPaused()?TEXT("回酒馆时暂停入侵，返回后继续。"):TEXT("切换地点会保留操作，制作和作物继续计时。"));
        }
        Box(238,33,1,35,Line);
        Icon(S.Daylight()?DaySun:NightMoon,256,49,29);
        Mid(Num(S.Day)+TEXT("日"),270,50,36,13,Paper);
    }
    void Head()
    {
        bool Shop=S.InBar() || S.AtPalace();
        Destinations();
        GuildEntry();
        PanelBox(317,20,107,61,0x7a6042);Icon(Medal,346,50,42);Mid(Num(S.Fame),366,47,51,17,Sun);
        Bar(331,70,79,S.Chronicle?double(S.Fame)/S.NextStar():double(S.StarProgress())/FRun::StarGoal,Sun,4);
        if(P.Cursor.Y<82 && P.Cursor.X>317 && P.Cursor.X<424)
            Hint(Medal,S.Chronicle?Num(S.Stars())+TEXT(" 星工会　名望 ")+Num(S.Fame)+TEXT(" / ")+Num(S.NextStar()):
                S.Fame>=FRun::StarGoal?TEXT("一星冒险家工会"):TEXT("工会名望  ")+Num(S.Fame)+TEXT(" / 10"),TEXT("正常成交 +1，带宝撤离 +2。闭店会扣名望。"));
        if(Shop)
        {
            if(!S.Busy())
            {
                bool A=S.Qty[WornSword]>0,B=S.Qty[WornCoat]>0;
                Btn(ECmd::Stock,TEXT("仓库"),941,24,141,50,Sun,S.Panel==EPanel::Stock,true,A?int(WornSword):B?int(WornCoat):int(Pantry));
                if(A&&B)Icon(WornCoat,992,55,30);
            }
            int N=0;
            PanelBox(675-50*StockCells(),20,100*StockCells(),61,0x765837);
            for(int I:{int(Gold),int(Bread),int(Ale),int(Flour),int(Slime)})
            {
                if(N>=StockCells())break;
                double X=StockX(N++);
                bool Hover=FMath::Abs(P.Cursor.X-X)<50 && FMath::Abs(P.Cursor.Y-50)<30;
                bool Gain=I==Gold?P.LastDone==ETask::Serve:I==P.LastProduct;
                double Bounce=Gain && P.DoneAge<1.45f?FMath::Max(0.,1.-FMath::Abs(P.DoneAge-(I==Gold?.91:.26))*4.):0.;
                bool Essence=S.AtPalace() && I==Flour;
                int Amount=Essence?S.Essence:S.Qty[I];
                Icon(Essence?int(Soul):I==Gold?int(Coin):I,X-18,50,(Hover?48:41)+Bounce*14);
                Label(Num(Amount),X+8,50,40,17,I==Gold?Sun:Essence?Iris:Amount?White:Pink,0,true);
                if(N<StockCells())Box(X+49,33,1,34,Line);
                if(Hover)
                {
                    if(Essence)Hint(Soul,TEXT("魔王精粹"),TEXT("在魔王货摊换物资。"));
                    else if(I==Gold)Hint(Coin,TEXT("金币"),TEXT("向农户进货，或用作守城诱饵。"));
                    else ItemHint(I);
                }
            }
        }
        else
        {
            PanelBox(535,20,460,61,0x795b91);
            Icon(Heart,570,50,41);Bar(602,46,137,S.Life/double(S.MaxLife),Pink,10);
            Label(Num(S.Life)+TEXT(" / ")+Num(S.MaxLife),753,50,91,17,White);
            Box(843,32,1,37,Line);Stat(Soul,S.Essence,881,50,Iris);
        }
        SpeedControl();Tools();
    }
    #include "InnB/InnBDayUI.inl"
    #include "InnB/InnBShop.inl"
    #include "InnB/InnBKeep.inl"
    #include "InnB/InnBJournal.inl"
    #include "InnC/Board.inl"
    #include "InnC/Counter.inl"
    #include "InnC/Defense.inl"

    void Feedback()
    {
        if(P.ReturnAge<.33f && P.ReturnItem>=0)
        {
            for(const auto& T:P.Buttons)if(T.Cmd==Pick(P.ReturnItem))
            {
                double A=P.ReturnAge/.33;
                auto Landing=FMath::Lerp(P.ReturnAt,(T.Min+T.Max)*.5,A*A);
                Icon(P.ReturnItem,Landing.X,Landing.Y-64*FMath::Sin(PI*A),71,float(1.-A*.6));break;
            }
        }
        if(P.PlanCard>=0)
        {
            Disk(P.Cursor.X,P.Cursor.Y-41,94,Deep,Lake);
            if(P.PlanCard==3)FireMark(P.Cursor.X,P.Cursor.Y-41,76);
            else Icon(P.PlanCard==4?int(Slime):P.PlanCard==1?int(ChestArt):int(Spikes),P.Cursor.X,P.Cursor.Y-41,82);
        }
        if(P.Drag>=0)
        {
            const double X=P.Cursor.X,Y=P.Cursor.Y-36;
            Box(X-41,Y-35,82,83,Deep,.40f,41);
            Disk(X,Y,80,Deep,Lake);Icon(P.Drag,X,Y,72);
        }
        else if(P.RippleAge<.18f && P.RippleAge>.01f)
            Ring(P.RippleAt.X,P.RippleAt.Y,8+P.RippleAge*95,1,Sun,1.9f);
    }
    void Draw()
    {
        P.Buttons.Reset();
        if(S.Night() || S.Planning() || S.AtPalace() || (S.InBar() && S.Place!=EPlace::Letter))
        {
            Head();
            if(S.Planning())Plan();else if(S.Night())Castle();else if(S.AtPalace())Palace();else Floor();
        }
        else{Tools();Pages();if(S.Place==EPlace::Books)Destinations();}
        if((S.Panel==EPanel::Garden || S.Panel==EPanel::Lab) && S.NoticeTime>0 && !S.Busy())
        {
            Tile(532,783,536,48,Coast,Lake,18);Mid(S.Notice,543,807,514,17,Paper);
        }
        else if((S.InBar() || S.AtPalace()) && S.NoticeTime>0 && !S.Busy() && (S.Panel!=EPanel::None || S.NoticeTime<=1.6f))
        {
            if(S.Panel!=EPanel::None || S.Notice==TEXT("已放回原位"))
            {
                // At the counter the lower strip contains conversation and dosing controls.
                const double Y=S.Counter()?235:584;
                Tile(530,Y,540,49,Coast,Lake,17);
                Mid(S.Notice,544,Y+25,512,16,Paper);
            }
        }
        if(P.Overlay==ECmd::Guild)Gazette();
        else if(P.Overlay!=ECmd::None){HintTitle.Reset();Menu();}
        else Feedback();
        Tooltip();
    }
};
inline int32 FPlay::Paint(const FGeometry& Geo,FSlateWindowElementList& List,int32 Layer)
{
    FPainter Canvas(*this,Geo,List,Layer);Canvas.Draw();return Canvas.Z;
}
}
