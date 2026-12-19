#include "Harbor/YogHarborSubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace HarborCraft
{
    using V=FVector2f;
    constexpr uint32 Mint=0x61e7be, Amber=0xffbc59, White=0xfff4d6, Dark=0x10212c, Rust=0xd4693a;
    FColor Color(uint32 RGB) { return FColor(RGB>>16,(RGB>>8)&255,RGB&255); }
    FLinearColor Tint(uint32 RGB) { return FLinearColor::FromSRGBColor(Color(RGB)); }

    // All the moving parts, hit paths and score bands share a 520 x 260 work surface.
    struct FCanvas
    {
        const FGeometry& Geo;
        TArray<FSlateVertex> Vertices;
        TArray<SlateIndex> Indices;
        explicit FCanvas(const FGeometry& G):Geo(G) { Vertices.Reserve(4608); Indices.Reserve(10000); }
        void Add(V P,uint32 RGB)
        {
            P.X*=Geo.GetLocalSize().X/520.f;
            P.Y*=Geo.GetLocalSize().Y/260.f;
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Geo.GetAccumulatedRenderTransform(),
                P,V(.5f,.5f),Color(RGB)));
        }
        void Fan(int32 First)
        {
            for (int32 I=First+2;I<Vertices.Num();++I)
            {
                Indices.Add(First); Indices.Add(I-1); Indices.Add(I);
            }
        }
        void Shape(uint32 RGB,std::initializer_list<V> P)
        {
            const int32 First=Vertices.Num();
            for (V Point:P) Add(Point,RGB);
            Fan(First);
        }
        void Bar(V A,V B,float W,uint32 RGB)
        {
            const V D=(B-A).GetSafeNormal()*W*.5f, N(-D.Y,D.X);
            Shape(RGB,{A+N,B+N,B-N,A-N});
        }
        void Oval(float X,float Y,float Rx,float Ry,uint32 RGB,int32 Steps=40)
        {
            const int32 First=Vertices.Num();
            for (int32 I=0;I<Steps;++I)
            {
                const float A=2.f*UE_PI*I/Steps;
                Add({X+Rx*FMath::Cos(A),Y+Ry*FMath::Sin(A)},RGB);
            }
            Fan(First);
        }
        void Arrow(V P,V D)
        {
            const V U=D.GetSafeNormal(), N(-U.Y,U.X);
            Bar(P,P+D,5,White);
            Shape(White,{P+D+U*11,P+D-U*4+N*10,P+D-U*4-N*10});
        }
        void Gauge(float T,float Goal,float Range)
        {
            Bar({40,232},{480,232},13,0x334e56);
            Bar({40,232},{40+440*T,232},7,T>.85f?Rust:Amber);
            const float X=40+440*Goal,P=40+440*T;
            Bar({X-Range*440,232},{X+Range*440,232},13,Mint);
            Bar({X,220},{X,244},2,White);
            Shape(Amber,{{P-8,208},{P+8,208},{P,220}});
            Bar({P,221},{P,244},4,Amber);
        }
        void Fish(int32 Stage,float T,float Aim,float Fill)
        {
            for (int32 I=0;I<9;++I)
            {
                float Y=I*23.f+12;
                Bar({0,Y},{520,Y},22,I%2 ? 0x896046 : 0x936a4d);
                for (int32 J=0;J<3;++J)
                {
                    float X=(I*123+J*95)%404;
                    Bar({X,Y+J*5-7},{X+72,Y+J*5-6},1,0x785039);
                }
            }
            Oval(262,119,201,56,0x654433);
            Shape(0x3d636a,{{345,111},{475,52},{452,110},{475,169}});
            Shape(0x567d80,{{350,110},{475,169},{429,149}});
            Shape(0x365865,{{166,78},{255,26},{322,86}});
            Shape(0x466871,{{213,156},{325,194},{292,145}});
            Oval(232,106,185,60,0x2c4b56);
            Oval(229,115,184,54,0x769da0);
            Oval(220,128,166,42,0xbfd2cd);
            Oval(196,141,124,28,0xe6d9bc);
            for(int32 I=0;I<16;++I)
            {
                for(int32 J=0;J<5;++J)
                {
                    const float X=141+I*15.f+(J%2)*7,Y=66+J*14+FMath::Square((X-227)*.029f);
                    if (Stage==0 && I>=FMath::FloorToInt(Fill*16))
                    {
                        Oval(X,Y,7,6,0xd8e4d6,10); Oval(X-2,Y-2,7,6,J<2?0x4c747b:0x98b9b8,10);
                    }
                }
            }
            Oval(108,111,41,48,0x557984);
            Oval(98,111,44,48,0x7a9d9f);
            Oval(92,99,13,13,White); Oval(92,99,10,10,Dark); Oval(95,95,3,3,White);
            Bar({45,122},{78,127},3,Dark);
            Shape(0x527882,{{151,113},{229,129},{186,147}});
            if (Stage>=1) Bar({157,146},{157+182*(Stage==1 ? Fill : 1.f),146},5,0x9b4839);
            if (Stage==2) Oval(253-146*Fill,147,53,12,0xc47755);
            if (Stage<3)
            {
                bool Left=Stage==2 || (Stage==0 && (int32(Fill*3.f)%2==1));
                Arrow({Left ? 352.f : 160.f,23},{Left ? -180.f:180.f,0});
                const float X=120+248*(Stage==2?1-Fill:Stage==0 ? 1-FMath::Abs(FMath::Fmod(Fill*3.f,2.f)-1):Fill);
                Bar({X,124},{X+29,62},17,White);
                Bar({X+28,64},{X+48,20},15,Dark);
                Bar({51,230},{469,230},9,0x334e56); Bar({51,230},{51+418*Fill,230},9,Mint);
                return;
            }
            for (float X : {40+440*.37f,40+440*.66f})
                for (float Y=44;Y<182;Y+=14) Bar({X,Y},{X,Y+9},4,FMath::Abs(X-40-Aim*440)<1 ? Mint : White);
            const float K=40+440*T;
            Shape(0xc2d4d8,{{K,63},{K+30,63},{K+30,136},{K,164}});
            Bar({K,63},{K,164},4,White); Bar({K+18,10},{K+18,63},14,Dark);
            Gauge(T,Aim,.09f);
        }
        void Pan(int32 Stage,float T,float Aim)
        {
            Bar({228,108},{484,69},24,0x7d644b); Bar({356,88},{480,69},15,0x382d28);
            Oval(234,109,159,100,0x748b8d,72);
            Oval(234,108,153,95,0x36454a,72);
            Oval(234,108,136,81,0x151d23,72);
            Oval(229,108,118,70,0x4a3925);
            for (int I=0;I<38;++I)
            {
                const float Angle=I*2.4f;
                Oval(228+110*FMath::Cos(Angle),108+61*FMath::Sin(Angle),3,1+2*FMath::Abs(FMath::Sin(I+T*22)),Amber,8);
            }
            for (int I=0;I<3;++I)
            {
                const float X=139.f+I*63, Y=I==1?54.f:65.f;
                auto Meat=[&](float D,uint32 RGB){ Shape(RGB,{{X,Y+D+7},{X+38,Y+D},{X+61,Y+D+83},{X+46,Y+D+96},{X+14,Y+D+90}}); };
                Meat(7,0x82391f);
                Meat(0,T>.82f?0x643322:T>Aim-.09f?0xf3a548:T>.27f?0xfcc383:0xe69680);
                for (int J=1;J<5;++J)
                {
                    float A=X+4*J,B=Y+15*J;
                    Bar({A,B+9},{A+38,B-2},4,T>.37f?0xad5522:0xffddaa);
                }
            }
            const float Y=Stage==5?179-56*T:108+56*T;
            Bar({345,Y+12},{459,Y+60},14,0x87543b);
            Shape(0xb8c8ca,{{306,Y-28},{370,Y-7},{360,Y+26},{294,Y+6}});
            for(int J=0;J<3;++J) Bar({308,Y-17+8*J},{348,Y-4+8*J},4,0x344953);
            Arrow({52,Stage==5 ? 148.f:61.f},{0,Stage==5 ? -75.f:75.f});
            Gauge(T,Aim,.09f);
        }
        void Reel(int32 Stage,float T,float Time,float Fill)
        {
            for(int I=0;I<12;++I)
            {
                float Y=10+I*18.f;
                Bar({0,Y},{520,Y},18,I%2?0x165265:0x184b5e);
                for(int J=0;J<6;++J)
                {
                    float X=FMath::Fmod(I*42+J*83+Time*17,518.f);
                    Bar({X,Y},{X+21,Y},2,0x41788a);
                }
            }
            const float X=Stage==10 ? 148.f : 372-204*Fill;
            const float Y=Stage==12 ? 117+5*FMath::Sin(Time*40) : 92+4*FMath::Sin(Time*4);
            Bar({9,214},{118,27+T*28},8,0xdec08c); Bar({118,27+T*28},{X,Y},2,White);
            Oval(X,Y+7,31,6,0x83cee1); Oval(X,Y+7,27,4,0x184b5e);
            Oval(X,Y-2,8,18,White); Oval(X,Y-11,8,10,0xff6941);
            if (Stage==12)
            {
                Bar({X,Y-82},{X,Y-51},8,Amber); Oval(X,Y-40,5,5,Amber);
                Oval(X+24,Y+34,40,16,0x102e40);
                Shape(0x102e40,{{X+52,Y+34},{X+81,Y+15},{X+81,Y+53}});
                Gauge(T,.52f,.29f);
            }
        }
        void Gear(int32 Stage,float T,float Fill)
        {
            for (int I=0;I<16;++I)
            {
                float A=I*UE_PI/8;
                V N(FMath::Sin(A),FMath::Cos(A)),O(246,108);
                Bar(O+N*72,O+N*102,21,I<Fill*16?0xc6dadb:0xad6747);
            }
            Oval(246,108,89,89,0x6a4335);
            for (int I=0;I<90;++I)
            {
                float A=I*UE_PI/45;
                V N(FMath::Sin(A),FMath::Cos(A)),O(246,108);
                Bar(O+N*31,O+N*86,7,I<Fill*90 ? (Stage==20?0x73cab7:0xbcd6db) : (Stage==20?0xa56444:0x428980));
            }
            Oval(246,108,34,34,0x415863); Oval(246,108,27,27,Dark);
            float Angle=Fill*2*UE_PI;
            V Brush(246+62*FMath::Sin(Angle),108+62*FMath::Cos(Angle));
            Bar(Brush,Brush+V(99,-56),21,0x956444); Oval(Brush.X,Brush.Y,24,24,White);
            Oval(Brush.X,Brush.Y,15,15,0x546f79);
            if(Stage==21)
            {
                Bar({34,233},{486,233},10,0x334e56); Bar({34,233},{34+452*T,233},10,T>.72f?Rust:Amber);
                Bar({359,220},{359,244},3,Rust);
            }
        }
    };

    struct FState { int32 Stage; float Position, Goal, Time, Fill; };
    class SSurface final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SSurface) {}
            SLATE_ARGUMENT(TFunction<FState()>,Read)
            SLATE_ARGUMENT(TFunction<void(int32,float,float)>,Input)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Read=Args._Read; Input=Args._Input; ForceVolatile(true); }
    private:
        TFunction<FState()> Read;
        TFunction<void(int32,float,float)> Input;
        V Last=V::ZeroVector;
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(520,260); }
        virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
        {
            if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
            Last=V(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
            Input(2,Last.X,Last.Y);
            return FReply::Handled().CaptureMouse(SharedThis(this));
        }
        virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
        {
            if (!HasMouseCapture()) return FReply::Unhandled();
            V At(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
            Input(3,At.X-Last.X,At.Y-Last.Y);
            Last=At;
            return FReply::Handled();
        }
        virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
        {
            if (E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
            Input(0,0,0);
            return FReply::Handled().ReleaseMouseCapture();
        }
        virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override { Input(0,0,0); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
            int32 Layer,const FWidgetStyle&,bool) const override
        {
            const auto State=Read();
            FCanvas Art(G);
            if (State.Stage>=20) Art.Gear(State.Stage,State.Position,State.Fill);
            else if (State.Stage>=10) Art.Reel(State.Stage,State.Position,State.Time,State.Fill);
            else if (State.Stage>=5) Art.Pan(State.Stage,State.Position,State.Goal);
            else Art.Fish(State.Stage,State.Position,State.Goal,State.Fill);
            auto Resource=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
            FSlateDrawElement::MakeCustomVerts(Out,Layer,Resource,Art.Vertices,Art.Indices,nullptr,0,0);
            return Layer;
        }
    };
}

bool UYogHarborSubsystem::IsCraft() const
{
    return GamePath==TEXT("prepFish") || GamePath==TEXT("panFish") || GamePath==TEXT("fryFish")
        || GamePath==TEXT("rodFish") || GamePath==TEXT("gearPolish");
}

void UYogHarborSubsystem::BeginCraft()
{
    using namespace HarborCraft;
    CraftStage=GamePath==TEXT("rodFish") ? 10 : GamePath==TEXT("gearPolish") ? 20 : GamePath==TEXT("fryFish") ? 5 : 0;
    CraftFill=CraftClock=CraftStroke=0;
    bCraftHeld=bReverseSweep=false;
    const auto Weak=TWeakObjectPtr<UYogHarborSubsystem>(this);
    const auto Token=ActiveGameToken;
    auto Input=[Weak,Token](int32 Mode,float X,float Y)
    {
        if (Weak.IsValid() && Weak->bTiming && Weak->ActiveGameToken==Token) Weak->CraftInput(Mode,X,Y);
    };
    const bool bRod=CraftStage==10;
    const auto Font=[](int32 Size){return FCoreStyle::GetDefaultFontStyle("Regular",Size);};
    CraftSurface=SNew(SSurface).Input(Input).Read([Weak]() -> FState
    {
        if(!Weak.IsValid()) return {};
        return {Weak->CraftStage,Weak->Phase,Weak->TimingTarget(),Weak->CraftClock,Weak->CraftFill};
    });
    TimingBody->SetContent(SNew(SBorder).Padding(21).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Tint(Dark))
    [
        SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Font(Font(15)).ColorAndOpacity(Tint(Amber)).Text(FText::FromString(WorkTitle))
            ]
            +SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SButton).IsFocusable(false).ContentPadding(FMargin(9,5))
                .Text(FText::FromString(bRod ? TEXT("收竿  Esc") : TEXT("普通制作  Esc")))
                .OnClicked_Lambda([Weak,Token]{
                    if(Weak.IsValid() && Weak->ActiveGameToken==Token) Weak->Strike(true);
                    return FReply::Handled();
                })
            ]
        ]
        +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[CraftSurface.ToSharedRef()]
        +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(5)[SAssignNew(TimingBar,SProgressBar).FillColorAndOpacity(Tint(Mint))]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,12)
        [
            SAssignNew(TimingLabel,STextBlock).Font(Font(14)).AutoWrapText(true).ColorAndOpacity(Tint(White))
        ]
        +SVerticalBox::Slot().AutoHeight()
        [
            SNew(SButton).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(9)
            .Text_Lambda([Weak]{
                const int32 N=Weak.IsValid()?Weak->CraftStage:0;
                static const TCHAR* Actions[]={TEXT("刮鳞  →  ←  →"),TEXT("划开  →"),TEXT("拉出  ←"),
                    TEXT("落刀"),TEXT("落刀"),TEXT("翻面  ↑"),TEXT("起锅  ↓")};
                const TCHAR* Verb=N<7 ? Actions[N] : N==10 ? TEXT("抛竿") : N==11 ? TEXT("等待咬钩") :
                    N==12 ? TEXT("按住收线  ·  松开降力") : N==20 ? TEXT("涂抹抛光剂") : TEXT("按住打磨  ·  松开散热");
                return FText::FromString(FString(Verb)+TEXT("       [空格]"));
            })
            .OnPressed_Lambda([Input]{Input(1,0,0);})
            .OnReleased_Lambda([Input]{Input(0,0,0);})
        ]
    ]);
    TickCraft(0);
}

void UYogHarborSubsystem::CompleteCraft(int32 Score)
{
    // Reuse the same one-shot score token and cancellation path as workshop lessons.
    Rounds=GamePath==TEXT("panFish") ? 4 : GamePath==TEXT("prepFish") || GamePath==TEXT("fryFish") ? 2 : 1;
    Points=FMath::Clamp(Score,0,100)*Rounds;
    Hits=Rounds-1;
    Phase=1;
    Strike(false);
}

void UYogHarborSubsystem::CraftInput(int32 Mode,float X,float Y)
{
    if(!bTiming || !IsCraft()) return;
    if(Mode==0) { bCraftHeld=false; CraftStroke=0; return; }
    const bool Drag=Mode==3, Press=Mode==1 || Mode==2;
    if(CraftStage==10 && Press)
    {
        CraftStage=11;
        CraftClock=-FMath::FRandRange(1.2f,3.1f);
    }
    else if((CraftStage==12 || CraftStage==21) && Press) bCraftHeld=true;
    else if(CraftStage==20)
    {
        if (Press || Drag)
        {
            CraftFill+=Drag ? FVector2f(X,Y).Size()/450.f : .252f;
            if(CraftFill>=1) { CraftStage=21; CraftFill=0; bCraftHeld=false; }
        }
    }
    else if(CraftStage<3)
    {
        const bool Left=CraftStage==2 || (CraftStage==0 && Hits==1);
        const float D=Left ? -X : X;
        if(Drag) CraftStroke=FMath::Max(0.f,CraftStroke+D/145.f);
        if(Mode==1 || Mode==(Left?4:5)) CraftStroke=1;
        if(CraftStroke>=1)
        {
            CraftStroke=0;
            if(CraftStage!=0 || ++Hits==3) { ++CraftStage; Hits=0; }
        }
        CraftFill=CraftStage==0 ? (Hits+CraftStroke)/3.f : CraftStroke;
    }
    else if(CraftStage<=6)
    {
        const bool Fry=CraftStage>=5;
        if(Fry && Drag) CraftStroke=FMath::Max(0.f,CraftStroke+(CraftStage==5 ? -Y:Y));
        if(Fry ? !(CraftStroke>44 || Mode==1 || Mode==(CraftStage==5?6:7)) : !Press) return;
        LastStrike=FMath::Max(0,FMath::RoundToInt(100-500*FMath::Abs(Phase-TimingTarget())));
        Points+=LastStrike;
        if(Fry && LastStrike<PassScore) bReverseSweep=true; // a scorched side forfeits the oil
        ++Hits;
        ++CraftStage;
        CraftStroke=Phase=0;
        if(CraftStage==5 || CraftStage==4) bReverseSweep=false;
        if(CraftStage==7 || (CraftStage==5 && GamePath==TEXT("prepFish")))
        {
            int32 Score=Points/FMath::Max(1,Hits);
            if(CraftStage==7 && bReverseSweep) Score=FMath::Min(Score,PassScore-1);
            CompleteCraft(Score);
            return;
        }
    }
    TickCraft(0);
}

void UYogHarborSubsystem::TickCraft(float Delta)
{
    CraftClock+=Delta;
    const TCHAR* Title=TEXT("");
    const TCHAR* Help=TEXT("");
    if(CraftStage<3)
    {
        Title=CraftStage==0 ? TEXT("杀鱼  ·  刮鳞") : CraftStage==1 ? TEXT("杀鱼  ·  剖腹") : TEXT("杀鱼  ·  取出内脏和鱼肚");
        Help=CraftStage==0 ? TEXT("按住左键沿箭头来回刮三次，也可按  →  ←  →") :
            CraftStage==1 ? TEXT("从左向右划开鱼腹，或按 →") : TEXT("向左拉出内脏，或按 ←");
    }
    else if(CraftStage<=4)
    {
        Phase+=Delta/RoundSeconds*(bReverseSweep?-1:1);
        if(Phase>=1 || Phase<0) { Phase=FMath::Clamp(Phase,0.f,1.f); bReverseSweep=!bReverseSweep; }
        Title=CraftStage==3 ? TEXT("杀鱼  ·  分切第一刀") : TEXT("杀鱼  ·  分切第二刀");
        Help=TEXT("刀刃对准青色虚线时，点击砧板或按空格");
    }
    else if(CraftStage<=6)
    {
        Phase=FMath::Min(1.f,Phase+Delta/RoundSeconds);
        if(Phase>=1) { CraftInput(1); return; }
        Title=CraftStage==5 ? TEXT("煎鱼  ·  正面") : TEXT("煎鱼  ·  反面");
        Help=CraftStage==5 ? TEXT("火候进入青色区时向上推铲翻面，或按空格") : TEXT("火候进入青色区时向下拉铲起锅，或按空格");
    }
    else if(CraftStage<20)
    {
        if(CraftStage==11 && CraftClock>=0) { CraftStage=12; Phase=.24f; }
        Title=CraftStage==10 ? TEXT("钓鱼  ·  抛竿") : CraftStage==11 ? TEXT("钓鱼  ·  等待咬钩") : TEXT("钓鱼  ·  咬钩了！");
        Help=CraftStage==10 ? TEXT("点击海面或按空格抛竿") : CraftStage==11 ? TEXT("看到浮漂抖动和叹号，再按住左键收线") :
            TEXT("按住收线，松开降力。保持在青色区，拉满会断线");
        if(CraftStage==12)
        {
            Phase=FMath::Max(0.f,Phase+Delta*(bCraftHeld?.41f:-.48f));
            if(Phase>=1) { CompleteCraft(0); return; }
            if(bCraftHeld) CraftFill+=Delta*(Phase>=.23f && Phase<=.81f ? .38f:.13f);
            if(CraftFill>=1) { CompleteCraft(100); return; }
        }
    }
    else
    {
        Title=CraftStage==20 ? TEXT("齿轮  ·  涂抹抛光剂") : TEXT("齿轮  ·  电刷抛光");
        Help=CraftStage==20 ? TEXT("拖动刷子覆盖齿面，或点按四次") : TEXT("按住左键打磨，松开散热。过热需要重新打磨");
        if(CraftStage==21)
        {
            Phase=FMath::Max(0.f,Phase+Delta*(bCraftHeld?.45f:-.68f));
            if(bCraftHeld) CraftFill+=Delta*.30f;
            if(Phase>=1) { Phase=CraftFill=0; bCraftHeld=false; LastStrike=0; }
            if(CraftFill>=1) { CompleteCraft(100); return; }
            if(Phase>.72f) Title=TEXT("高温警报  ·  快松开");
            else if(LastStrike==0 && !bCraftHeld && CraftFill==0) Title=TEXT("过热  ·  重新打磨");
        }
    }
    const FString Feedback=LastStrike<0 || CraftStage>=10 ? TEXT("") : FString::Printf(TEXT("     上次 %d 分"),LastStrike);
    TimingLabel->SetText(FText::FromString(FString::Printf(TEXT("%s%s\n%s"),Title,*Feedback,Help)));
    const float Steps=GamePath==TEXT("panFish") ? 4.f : 2.f;
    TimingBar->SetPercent(CraftStage<3 || CraftStage>=10 ? CraftFill : Hits/Steps);
}
