// All screen interaction uses the same projected 3D positions as the labels.
// One visual step at a time. World motion, the book and the pause overlay each
// have independent clocks; the two camera axes remain available in tutorials.
namespace GuildFlow01
{
struct FDraw
{
    FGame& P;
    FRun& S;
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int32 Layer;
    double Scale,Wave;
    V2 Origin;
    TSharedRef<FSlateFontMeasure> Measure;
    FDraw(FGame& Game,const FGeometry& Geo,FSlateWindowElementList& List,int32 Start)
        :P(Game),S(P.S),G(Geo),Out(List),Layer(Start),Scale(P.Scale(G.GetLocalSize())),Wave(.5+.5*FMath::Sin(P.RealTime*4.)),
         Origin(P.Offset(G.GetLocalSize())),Measure(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()){}
    using E=EAct;
    using Step=EBeat;
    using It=EItem;
    static constexpr uint32 Ivory=0xfff2d6, Light=0xfffbf0, Sand=0xf6e6c5, Tawny=0xd5b88c,
        Sun=0xffcd70, Pale=0xffebae, Copper=0xab7144, Bronze=0xa87f53, Dark=0x16131a, Chestnut=0x3e261e,
        Umber=0x66412d, Ink=0x31231d, Shadow=0x0b090c, Bark=0x2a211f, Fog=0x818080, Jade=0x79e3bd,
        Lilac=0xc79bff, Wine=0x792f30, Red=0xf9896d, Moss=0x28664e, Pink=0xff92ce, Blue=0x8ad5ff;
    static FLinearColor Tint(uint32 Color,double Alpha=1.)
    {
        auto V=FLinearColor::FromSRGBColor(FColor(Color>>16,(Color>>8)&255,Color&255));
        V.A=FMath::Clamp(Alpha,0.,1.);return V;
    }
    FPaintGeometry Rect(double X,double Y,double W,double H)const
    {
        return G.ToPaintGeometry(FVector2f(W*Scale,H*Scale),FSlateLayoutTransform(FVector2f(Origin.X+X*Scale,Origin.Y+Y*Scale)));
    }
    void Box(double X,double Y,double W,double H,uint32 Color,double Alpha=1.,double Radius=0.)
    {
        if(W<.1 || H<.1 || Alpha<=0.)return;
        const FSlateRoundedBoxBrush R(FLinearColor::White,float(Radius*Scale));
        const FSlateBrush* Brush=Radius>0?static_cast<const FSlateBrush*>(&R):FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(Out,++Layer,Rect(X,Y,W,H),Brush,ESlateDrawEffect::None,Tint(Color,Alpha));
    }
    void Veil(uint32 Color,double Opacity)
    {
        Box(-Origin.X/Scale-2,-Origin.Y/Scale-2,G.GetLocalSize().X/Scale+4,G.GetLocalSize().Y/Scale+4,Color,Opacity);
    }
    void Pic(int Index,double X,double Y,double W,double H,double Opacity=1.,uint32 Shade=0xffffff)
    {
        const auto& Art=P.Artbook.Icons[Index];
        if(!Art.GetResourceObject())return;
        FSlateDrawElement::MakeBox(Out,++Layer,Rect(X,Y,W,H),&Art,ESlateDrawEffect::None,Tint(Shade,Opacity));
    }
    void Text(const FString& Str,double X,double Y,double Width,double Pt=16,uint32 Color=Ivory,int Align=1,
              bool Bold=false,double Opacity=1.,bool Edge=false)
    {
        if(Str.IsEmpty())return;
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",FMath::Max(7,FMath::RoundToInt(Pt*Scale)));
        auto Size=Measure->Measure(FStringView(Str),Font);
        if(Size.X>Width*Scale && Width>0)
        {
            Font.Size=FMath::Max(6,FMath::FloorToInt(Font.Size*Width*Scale/Size.X));
            Size=Measure->Measure(FStringView(Str),Font);
        }
        if(Align==1)X+=(Width-Size.X/Scale)*.5;
        if(Align==2)X+=Width-Size.X/Scale;
        Y-=Size.Y/(2*Scale);
        auto Draw=[&](double DX,double DY,uint32 Paint)
        {
            FSlateDrawElement::MakeText(Out,++Layer,Rect(X+DX,Y+DY,Size.X/Scale+10,Size.Y/Scale+6),Str,
                Font,ESlateDrawEffect::None,Tint(Paint,Opacity));
        };
        if(Edge){Draw(-1.3,1.4,Shadow);Draw(1.3,1.7,Shadow);Draw(0,-1,Shadow);}
        Draw(0,0,Color);
    }
    void Path(TArray<V2> Points,uint32 Color,double Weight=2.,double Opacity=1.)
    {
        if(Points.Num()<2)return;
        TArray<FVector2f> Data;Data.Reserve(Points.Num());
        for(const auto& Q:Points)Data.Emplace(Origin+Q*Scale);
        FSlateDrawElement::MakeLines(Out,++Layer,G.ToPaintGeometry(),MoveTemp(Data),ESlateDrawEffect::None,
            Tint(Color,Opacity),true,Weight*Scale);
    }
    void Line(double X,double Y,double W,uint32 Color=Bronze)
    {
        Box(X,Y,W,1.2,Color,.72);
        Box(X+W/2.-2,Y-1.8,5,5,Color,.9,3);
    }
    void Frame(double X,double Y,double W,double H,uint32 Fill=Bark,uint32 Edge=Bronze,double Radius=8,double Opacity=.97)
    {
        Box(X-2,Y+3,W+4,H+2,Shadow,.52,Radius+2);
        Box(X,Y,W,H,Edge,Opacity,Radius);
        Box(X+1.5,Y+1.5,W-3,H-3,Fill,Opacity,Radius-1.5);
    }
    void Sheet(double X,double Y,double W,double H)
    {
        Box(X-6,Y-5,W+12,H+17,Shadow,.68,20);
        Frame(X,Y,W,H,Sand,Umber,15,1);
        Pic(Parchment,X+6,Y+6,W-12,H-12,.57);
        for(double U:{-1.,1.})for(double V:{-1.,1.})
        {
            const double L=X+(U==1?12:W-12),T=Y+(V==1?12:H-12);
            Path({{L,T+V*23},{L,T},{L+U*23,T}},Umber,1.4);
            Path({{L-U*3,T+V*11},{L+U*11,T+V*11},{L+U*11,T-V*3}},Umber,1.1);
        }
    }
    void Halo(double X,double Y,double W,double H,uint32 Color)
    {
        for(int I=4;I>0;--I)
            Box(X-I*2.,Y-I*2.,W+I*4.,H+I*4.,Color,(.10+.11*Wave)/I,9.+I);
    }
    bool Hit(E Act,double X,double Y,double W,double H,int Param=-1)
    {
        if(Act==E::Nothing)return false;
        auto& BoxHit=P.Hits.Add_GetRef({Act,Param,{X,Y},{X+W,Y+H}});
        return BoxHit.Inside(P.Mouse);
    }
    void Btn(E Act,const FString& Name,double X,double Y,double W,double H,bool Lead=false,
             bool Enabled=true,int Param=-1,double Size=17)
    {
        const bool Hot=Hit(Enabled?Act:E::Block,X,Y,W,H,Param) && Enabled;
        if(Lead && Enabled)Halo(X,Y,W,H,Sun);
        const uint32 Border=!Enabled?0x65564b:Hot?Light:Lead?Sun:Bronze;
        const uint32 Fill=!Enabled?0x2c2527:Lead?(Hot?0xffe4a0:0xf0b95b):Hot?0x65462d:Chestnut;
        Frame(X,Y,W,H,Fill,Border,8,1);
        Box(X+7,Y+3,W-14,1.25,Lead?Light:Bronze,.62);
        Box(X+7,Y+H-5,W-14,2,Shadow,.29);
        Text(Name,X+7,Y+H*.5-1,W-14,Size,!Enabled?0x968981:Lead?Ink:Ivory,1,true);
    }
    #include "GuildTrial/FusionUI.inl"
    #include "GuildTrial/FusionShopUI.inl"
    #include "GuildTrial/FusionBookUI.inl"
    void Title()
    {
        Veil(0x100e12,1);
        const bool Book=S.Beat==Step::Book;
        const double W=Book?1086:1030,H=Book?804:694,Y=Book?17:63,X=800-W*.5;
        Frame(X-6,Y-6,W+12,H+12,Chestnut,Bronze,8);
        Pic(Book?Front+S.Page:Map,X,Y,W,H);
        for(double D:{-1.,1.})
        {
            const double CX=800+D*(W/2.+118);
            Box(CX,122,1,218,Umber);
            Box(CX,511,1,218,Umber);
            Path({{CX,374},{CX+17,425},{CX,476},{CX-17,425},{CX,374}},Bronze,1.7);
            Path({{CX-22,425},{CX,409},{CX+22,425},{CX,441},{CX-22,425}},Copper,1.5);
        }
        if(!Book)
        {
            const bool ToCastle=S.Destination==Step::Return || S.Destination==Step::Castle;
            Text(ToCastle?TEXT("前往魔王城"):TEXT("前往人类村庄 · 酒馆"),460,793,680,22,Pale,1,true);
            Text(TEXT("每次战斗结束后魔王都会恢复10%的最大生命值"),350,846,900,17,Tawny);
            Box(515,872,570,3,Umber);Box(515,872,570.*FMath::Min(S.Age/2.8,1.),3,Sun);
            return;
        }
        Text(TEXT("序章"),X,862,75,18,Sun);
        for(int I=0;I<6;++I)
        {
            Box(X+94+I*41,860,33,4,Umber,1,2);
            if(I<=S.Page)Box(X+94+I*41,860,I==S.Page && S.Page<5 && !P.bAwaitPlayer?33*S.Age/3.:33.,4,Sun,1,2);
        }
        Text(FString::Printf(TEXT("%d  /  6"),S.Page+1),X+350,861,74,16,Tawny);
        if(P.bAwaitPlayer)
        {
            if(Fusion())
            {
                if(S.SavedDay>0)Choose(K::Continue,FString::Printf(TEXT("继续 · 第 %d 天清晨"),S.SavedDay),X+W-620,837,202,true);
                Choose(K::StartInn,TEXT("直接接手酒馆"),X+W-404,837,190);
            }
            Btn(E::Next,TEXT("开始序章"),X+W-198,837,198,49,true);
        }
        else
        {
            if(S.Page>0)Btn(E::Back,TEXT("上一页"),X+W-291,837,112,49);
            if(S.Page==5)
            {
                Btn(E::Replay,TEXT("重看序章"),X+W-437,837,128,49);
                Btn(E::Next,TEXT("继续"),X+W-158,837,158,49,true);
            }
            else
            {
                Text(TEXT("每 3 秒翻页   ·   点击画面可快进"),X+456,862,306,14,Tawny);
                Btn(E::Next,TEXT("下一页"),X+W-158,837,158,49);
            }
        }
    }
    FString Guide()const
    {
        if(S.Live && !S.Testing)return BusinessGuide();
        switch(S.Beat)
        {
        case Step::Repair:return S.Focus==OldTrap?TEXT("点击「修复 10G」打通通往王座的路。   右键取消选中"):TEXT("你需要花费金币来修复破损房间。点击金色边框内的废墟。");
        case Step::Spark:return TEXT("道路已连通，勇者将沿箭头前往王座厅。");
        case Step::Pack:return TEXT("点击下方亮起的物品栏，查看你的防御道具。");
        case Step::LayTrap:return TEXT("按住鼠标左键，把喷火陷阱拖到新修复的空房间，松开左键。");
        case Step::Warning:return TEXT("点击任意房间查看详情，准备好后点击「准备接敌」。");
        case Step::Arrive:return TEXT("两名勇者正在穿过大门。");
        case Step::Pause:return TEXT("点击右上角「暂停」，再把鼠标悬停在勇者身上查看信息。");
        case Step::Inspect:return S.Seen?TEXT("移开鼠标，收起勇者的属性。"):TEXT("时间已暂停。请把鼠标移到入口处任意一名勇者身上。");
        case Step::Play:return TEXT("点击「播放」按钮恢复时间流速。");
        case Step::Ready:return TEXT("勇者正在入口等候。点击「进入战斗」，他们会自动前进。");
        case Step::Ash:return TEXT("避免受到伤害，快使用你的技能致盲他！");
        case Step::Priest:return TEXT("圣光牧师施展了复活术，盔甲战士被救走了……");
        case Step::ToInn:return TEXT("点击王座厅里发光的粉色法阵，前往村庄酒馆。");
        case Step::Sit:return TEXT("盔甲战士又来了，这次还带着一位法师。");
        case Step::Ale:case Step::Bread:case Step::Baby:
        {
            const int I=S.NeededStation();
            const TCHAR* Object=I==0?TEXT("酒桶"):I==1?TEXT("后厨的桌子"):TEXT("水缸");
            if(Fusion() && !S.Near(I))return FString::Printf(TEXT("点亮起的%s走到跟前，按 F 取得%s。"),I==0?TEXT("酒桶"):I==1?TEXT("面包桌"):TEXT("水缸"),Good(Product(I)).Name);
            return S.Near(I)?FString::Printf(TEXT("按 F 取得%s。"),Good(Product(I)).Name)
                :FString::Printf(TEXT("左键点击地面，走到%s旁，按 F 取得%s。"),Object,Good(Product(I)).Name);
        }
        case Step::Mix:return TEXT("按住左键，把小史莱姆拖到面包上，试着把它们合在一起。");
        case Step::ServeA:return TEXT("把麦酒拖给吧台前的盔甲战士。");
        case Step::ServeC:return TEXT("把紫色边框的拉丝面包拖给法师。");
        case Step::Memory:return TEXT("战士记住了什么？点击他头上闪烁的紫色气泡。");
        case Step::ToCastle:return TEXT("准备好后点击后厨法阵，回到城堡迎接下一波讨伐。");
        case Step::Return:return TEXT("盔甲战士和法师来到了城门前。");
        case Step::Build:return TEXT("他记得上次的陷阱。点击「建造模式」，给他换个惊喜。");
        case Step::Recover:return S.Focus==OldTrap?TEXT("点击「收回 20G」，把喷火陷阱放回物品栏。"):TEXT("点击原来的喷火陷阱房，并将陷阱收回。");
        case Step::PutSlime:return TEXT("将大史莱姆拖到原先喷火陷阱的位置。");
        case Step::PutFire:return TEXT("将喷火陷阱拖到怪物房与王座厅之间的空房间。");
        case Step::CloseBuild:return TEXT("现在可以退出建造，准备开始新一轮战斗！");
        case Step::ReadyAgain:return TEXT("布防就绪。点击「进入战斗」。");
        case Step::Drink:return TEXT("火抗药水只能抵挡下个房间的一次火焰伤害。");
        case Step::Escape:return TEXT("法师正沿原路逃向城门。");
        case Step::Gather:return TEXT("收回战利品，与仓库里的长剑一同保管。");
        case Step::Rest:return TEXT("法阵重新亮起。稍作休整，可以回到酒馆了。");
        case Step::Free:return S.Building?TEXT("点击桌子或吧台收回，再把家具拖回亮起的固定位置。"):
            (S.Age<8.?TEXT("点击游商出售战利品，或在后厨继续备货。法阵随时可以使用。"):TEXT(""));
        case Step::Castle:return TEXT("点击沙盒模式自由布防，或使用王座厅的法阵返回酒馆。");
        case Step::Sandbox:return TEXT("点击房间修复或收回，拖放道具布防。退出沙盒将恢复原有布置。");
        case Step::March:
            if(S.Speed==0)return TEXT("已暂停。悬停查看勇者，点击播放继续。");
            if(S.Clash==OldTrap && S.Second && !S.Testing)return TEXT("史莱姆优先攻击金属护甲，对战士造成双倍伤害。");
            if(S.Clash==Dais && S.CanCast())return TEXT("勇者已抵达王座。使用撒灰，可以让他们的攻击落空。");
            if(!S.Second && !S.Testing && S.RoomIndex==OldTrap)return TEXT("每位勇者首次入房受到 10 点火焰伤害。");
            return TEXT("");
        default:return TEXT("");
        }
    }
    void Top()
    {
        const bool Town=S.Inn();
        const TCHAR* StepName=(S.Beat==Step::Gather || S.Beat==Step::Rest)?TEXT("战后休整"):
            S.Endless?S.Testing?TEXT("沙盒模式"):TEXT("测试流程结束"):Town?TEXT("酒馆初遇"):
            S.Second?TEXT("再度来袭"):S.Beat<Step::Arrive?TEXT("首次布防"):TEXT("初次遇袭");
        Frame(20,19,289,56,Dark,Bronze,9);
        Text(Town?TEXT("村庄酒馆"):TEXT("魔王城"),33,46,98,18,Pale,1,true);
        Box(141,32,1,30,Umber);
        Text(S.Live && !S.Testing?FString::Printf(TEXT("第 %d 天 · %s"),S.Pub.Day,S.Pub.Occasion(S.Pub.Day)):FString(StepName),151,46,148,16,S.Testing?Lilac:Ivory);
        Text(TEXT("WASD 移动   Q / E 旋转   滚轮缩放"),20,94,289,13,Tawny,1,false,1,true);
        if(P.Pan.SizeSquared()>2. || FMath::Abs(P.Yaw)>.1 || FMath::Abs(P.Zoom-1.)>.01)
            Btn(E::Home,TEXT("复位镜头   Home"),62,116,192,37,false,true,-1,14);
        const double W=S.Endless?339:S.HasChest?226:120;
        Frame(1518-W,19,W,55,Dark,Bronze,8);
        const double X=1532-W;
        Box(X+1,35,23,23,Sun,1,14);Box(X+5,39,15,15,Copper,1,12);
        Text(TEXT("G"),X,46,25,12,Light,1,true);
        Text(S.Testing?TEXT("无限"):FString::FromInt(S.Data.Gold),X+33,45,55,18,Sun,0,true);
        if(S.HasChest)
        {
            Box(X+89,33,1,27,Umber);
            Text(Fusion()?TEXT("精粹"):TEXT("魂魄"),X+101,45,54,15,Lilac);
            Text(FString::FromInt(S.Data.Souls),X+162,45,35,18,Lilac,0,true);
        }
        if(S.Endless)
        {
            Box(X+196,33,1,27,Umber);
            Text(TEXT("威胁"),X+206,45,53,15,Red);
            Text(FString::FromInt(S.Data.Threat),X+265,45,43,18,Red,0,true);
        }
        Btn(E::Menu,TEXT("菜单"),1526,19,58,55,false,true,-1,14);
        if(Fusion() && (S.Timed() || S.CanTime()))RateControls();
        else if(S.Timed())
        {
            const E Acts[]={E::Pause,E::Normal,E::Fast};
            const TCHAR* Labels[]={TEXT("暂停"),TEXT("播放"),TEXT("倍速 ×2")};
            for(int J=0;J<3;++J)
            {
                const bool Lead=(S.Beat==Step::Pause && J==0) || (S.Beat==Step::Play && J==1);
                Btn(Acts[J],Labels[J],1293+J*96,89,89,43,Lead,Lead || S.CanTime(),-1,15);
                if(S.Speed==J)Box(1310+J*96,136,55,3,Sun,1,1);
            }
        }
        const auto Tip=Guide();
        if(!Tip.IsEmpty())
        {
            const double Width=FMath::Clamp(Tip.Len()*22.+74.,366.,S.Endless?775.:856.);
            const double Left=S.Endless?739.-Width/2.:800.-Width/2.;
            Frame(Left,20,Width,55,0x271c1a,0xb88c5c,7);
            Text(Tip,Left+19,46,Width-38,17.5,S.Beat==Step::Ash?Sun:Ivory);
        }
        if(S.Beat==Step::Warning)
        {
            const double Fade=.52+.48*FMath::Cos(PI*S.Age/3.);
            Box(539,248,522,63,Shadow,Fade*.84,14);
            Text(TEXT("小股勇者即将抵达！"),542,278,516,29,Pale,1,true,Fade,true);
        }
    }
    #include "GuildTrial/Flow01Labels.inl"
    #include "GuildTrial/Flow01Bag.inl"
    void BattleEnd()
    {
        if(S.Live && S.Beat==Step::Results){DayResults();return;}
        if(S.Beat==Step::TestEnd)
        {
            Sheet(515,241,570,418);
            Text(S.Result.Won?TEXT("测试结束 · 成功守住王座"):TEXT("测试结束 · 王座失守"),541,310,518,23,Ink,1,true);
            Line(558,358,484);
            Text(FString::Printf(TEXT("击败 %d 人     逃脱 %d 人     致盲格挡 %d 次"),S.Result.Kills,S.Result.Escaped,S.Result.Blocks),540,405,520,17,Ink);
            Text(TEXT("已恢复本次开战前的布置。"),540,471,520,17,Umber);
            Text(TEXT("测试收益与威胁不计入正式记录。"),540,508,520,16,Umber);
            Btn(E::Done,TEXT("继续布置"),689,561,222,58,true);return;
        }
        const bool Again=S.Second;
        const double H=Again?523.:463.,Y=450-H*.5;
        Sheet(487,Y,626,H);
        Text(TEXT("你已成功击退所有讨伐勇者"),522,Y+63,556,25,Ink,1,true);
        Line(537,Y+110,526);
        int K=0;
        auto Row=[&](const TCHAR* Label,const FString& Value,uint32 Col=Ink)
        {
            const double TopY=Y+146.+46*K++;
            Text(Label,550,TopY,195,17,Umber,0);
            Text(Value,716,TopY,330,18,Col,2,true);
        };
        Row(TEXT("击败勇者数"),FString::FromInt(S.Result.Kills));
        if(Again)Row(TEXT("逃脱勇者数"),FString::FromInt(S.Result.Escaped));
        Row(TEXT("获得金币"),FString::FromInt(S.Result.Coin));
        Row(TEXT("灵魂"),FString::FromInt(S.Result.Souls));
        Row(TEXT("物资"),Again?TEXT("盔甲 ×1    橡木法杖 ×1"):TEXT("长剑 ×1"));
        if(Again)Row(TEXT("威胁值"),TEXT("+10"),Wine);
        else Text(TEXT("盔甲战士已被圣光牧师救走。"),536,Y+327,528,16,Umber);
        Btn(E::Done,TEXT("结束战斗"),686,Y+H-97,228,57,true);
    }
    void Overlay()
    {
        if(!S.Modal() && S.Beat!=Step::TestEnd)return;
        P.Hits.Reset();Hit(E::Block,-2000,-2000,6000,5000);
        if(S.Shop)
        {
            Veil(Shadow,.54);
            Sheet(436,142,728,585);
            Text(TEXT("游商收购"),478,204,644,25,Ink,1,true);
            Text(FString::Printf(TEXT("仓库战利品     ·     持有 %d 金币"),S.Data.Gold),477,249,646,16,Umber);
            Line(476,278,648);
            int I=0;
            for(It Item:{It::Sword,It::Mail,It::Staff})
            {
                const double Y=298.+101.*I++;
                Tile(Item,491,Y,77);
                Text(Good(Item).Name,595,Y+20,231,19,Ink,0,true);
                Text(FString::Printf(TEXT("库存 ×%d     收购价 %d 金币"),S.Data.Qty(Item),Good(Item).Price),595,Y+55,252,15,Umber,0);
                Btn(E::Sell,S.Have(Item)?TEXT("出售一件"):TEXT("已售出"),923,Y+10,174,56,false,S.Have(Item),int(Item));
            }
            Line(476,600,648);
            Btn(E::Close,TEXT("离开"),701,635,198,54);
            if(S.NoticeTime>0)Text(S.Notice,497,663,191,14,Moss);
        }
        else if(S.WantReset)
        {
            Veil(Shadow,.59);Sheet(506,287,588,326);
            Text(Fusion()?TEXT("回到序章选单？"):TEXT("从序章重新测试？"),539,354,522,24,Ink,1,true);
            Text(Fusion()?TEXT("当天进度会丢失，清晨存档保留。"):TEXT("本次试玩的进度、库存和布置会清空。"),536,422,528,17,Umber);
            Btn(E::Close,TEXT("取消"),579,500,197,57);
            Btn(E::Confirm,Fusion()?TEXT("返回选单"):TEXT("从头开始"),817,500,206,57,true);
        }
        else if(S.Menu)
        {
            Veil(Shadow,.63);Sheet(506,138,588,624);
            Text(TEXT("暂停"),556,198,488,27,Ink,1,true);
            Line(552,240,496);
            Text(TEXT("WASD 移动镜头      Q / E 旋转      滚轮缩放"),545,282,510,16,Ink);
            Text(S.Live?TEXT("右键接单    左键选择或拖放    Tab 切换场景"):TEXT("左键选择或拖放    右键取消    F 取物"),545,320,510,16,Ink);
            Text(Fusion()?TEXT("1 / 2 / 3 调速    空格暂停    R 撒灰    G 布告板"):TEXT("战斗中空格暂停 / 恢复    1 撒灰"),545,356,510,16,Ink);
            Btn(E::Resume,TEXT("继续游戏"),589,399,422,58,true);
            Btn(E::Home,TEXT("复位镜头"),589,477,200,54);
            Btn(E::Sound,P.Audio?TEXT("提示音  开"):TEXT("提示音  关"),811,477,200,54);
            Btn(E::Restart,Fusion()?TEXT("回到序章选单"):TEXT("重新测试"),589,553,422,54);
            Btn(E::Quit,TEXT("退出试玩"),589,628,422,54);
            Text(Fusion()?(S.SaveFailed?TEXT("今天存档失败。上一份清晨存档仍可继续。"):
                S.SavedDay>0?FString::Printf(TEXT("独立存档  ·  第 %d 天清晨    当天进度将在明早保存。"),S.SavedDay):
                FString(TEXT("进入营业第 2 天起，每天清晨自动存档。"))):FString(TEXT("本次试玩单独运行，不写入方舟存档。")),542,718,516,14,Umber);
        }
        else if(S.Beat==Step::Explain)
        {
            Veil(Shadow,.38);
            Sheet(450,257,700,386);HeroStats(A,true);
            Text(TEXT("他记住了这个房间"),471,322,658,25,0x6d317a,1,true);
            Line(496,363,608);
            Text(TEXT("锚点代表这位勇者记住了特定位置的喷火陷阱房。"),483,409,634,17,Ink);
            Text(TEXT("下次讨伐时，他会在进入 (1, 1) 前喝下火抗药水。"),483,454,634,17,Ink);
            Text(TEXT("当然，前提是那个陷阱还在原位。"),483,498,634,17,Wine);
            Btn(E::Next,TEXT("继续"),693,548,214,56,true);
        }
        else if(S.Beat==Step::Panic)
        {
            // Keep the mage and the blue floating number visible above the sheet.
            Sheet(427,502,746,363);
            Text(TEXT("理智归零，法师正在逃离"),450,550,700,22,Ink,1,true);
            Line(476,586,648);
            Text(TEXT("有理智值的生物遇到精神创伤时，理智会降低。"),468,625,664,16,Ink);
            Text(TEXT("灵异事件、鬼怪，或亲眼目睹同伴牺牲，都可能带来创伤。"),468,660,664,16,Ink);
            Text(TEXT("理智降到 0 时，他会随机丢下随身物品，立刻转身逃跑。"),468,695,664,16,Ink);
            Text(TEXT("一旦逃脱，下次讨伐他有可能召集一支更大的队伍。"),468,730,664,16,Wine);
            Btn(E::Next,TEXT("继续"),702,772,196,56,true);
        }
        else {Veil(Shadow,.48);BattleEnd();}
    }
    int Paint()
    {
        P.Hits.Reset();
        if(S.Beat==Step::Book || S.Beat==Step::Crossing)Title();
        else
        {
            Labels();Top();
            if(!S.Live || S.Testing || S.Planning() || S.Building)Ribbon();
            Actions();Message();LootTrails();
            if(S.Live && !S.Testing)TradePanel();
        }
        Overlay();
        return Layer;
    }
};
inline int32 FGame::Draw(const FGeometry& Geo,FSlateWindowElementList& List,int32 Start)
{return FDraw(*this,Geo,List,Start).Paint();}
}
