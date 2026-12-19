#include "Harbor/YogHarborSubsystem.h"

#include "Character/YogBuildPlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace HarborTiming
{
    const FLinearColor Ink(.012f,.029f,.041f,.98f);
    const FLinearColor Steel(.095f,.19f,.24f);
    const FLinearColor Bright(.9f,.97f,.97f);
    const FLinearColor Aqua(.22f,.88f,.8f);
    const FLinearColor Gold(1.f,.64f,.21f);
    const FLinearColor Flame(1.f,.22f,.06f);
    FSlateFontInfo Font(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Regular",Size); }

    // Both gauges use the exact same normalized coordinates as the score.
    class SWorkGauge final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SWorkGauge) : _Repair(false),_Kitchen(false),_Window(.18f) {}
            SLATE_ARGUMENT(bool,Repair)
            SLATE_ARGUMENT(bool,Kitchen)
            SLATE_ARGUMENT(float,Window)
            SLATE_ATTRIBUTE(float,Progress)
            SLATE_ATTRIBUTE(float,Aim)
            SLATE_ATTRIBUTE(bool,Reverse)
        SLATE_END_ARGS()

        void Construct(const FArguments& Args)
        {
            bRepair=Args._Repair;
            bKitchen=Args._Kitchen;
            Radius=Args._Window;
            Pointer=Args._Progress;
            Target=Args._Aim;
            Backwards=Args._Reverse;
            ForceVolatile(true);
        }

    private:
        bool bRepair=false,bKitchen=false;
        float Radius=0;
        TAttribute<float> Pointer,Target;
        TAttribute<bool> Backwards;
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(320,bRepair ? 146 : 106); }

        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const float W=Geo.GetLocalSize().X;
            const float T=Pointer.Get(), Goal=Target.Get();
            const float Low=FMath::Max(0.f,Goal-Radius),High=FMath::Min(1.f,Goal+Radius);
            const auto& Color=T>=Low && T<=High ? Aqua : Gold;
            auto Draw=[&](TArray<FVector2f> Path,FLinearColor Tint,float Thickness)
            {
                FSlateDrawElement::MakeLines(Out,Layer++,Geo.ToPaintGeometry(),MoveTemp(Path),
                    ESlateDrawEffect::None,Tint,true,Thickness);
            };
            if (bRepair)
            {
                const FVector2f Hub(W*.5f,75.f);
                const float Sign=Backwards.Get() ? -1.f : 1.f;
                auto Polar=[&](float U,float R)
                {
                    const float A=(U-.5f)*Sign*UE_PI*1.5f;
                    return Hub+FVector2f(FMath::Sin(A),-FMath::Cos(A))*R;
                };
                auto Arc=[&](float From,float To,FLinearColor Tint)
                {
                    TArray<FVector2f> Path;
                    for (int32 I=0; I<=48; ++I) Path.Add(Polar(FMath::Lerp(From,To,I/48.f),57));
                    Draw(MoveTemp(Path),Tint,14);
                };
                Arc(0,1,Steel);
                Arc(Low,High,Aqua);
                for (int32 I=0; I<=12; ++I)
                    Draw({Polar(I/12.f,46),Polar(I/12.f,41)},Bright,1);
                Draw({Polar(Goal,46),Polar(Goal,69)},Bright,3);
                Draw({Hub,Polar(T,64)},Gold,5);
                TArray<FVector2f> Bolt;
                for (int32 I=0; I<=6; ++I) Bolt.Add(Polar(T+I/4.5f,18));
                Draw(MoveTemp(Bolt),Color,4);
                Draw({Polar(T,11),Polar(T,-11)},Bright,4);
            }
            else
            {
                auto X=[W](float U){ return 14+(W-28)*U; };
                if (bKitchen)
                {
                    // Pan, handle and rising flames track the temperature strip.
                    const float M=W*.5f;
                    Draw({{M-60,12},{M-40,32},{M+40,32},{M+60,12},{M+112,6}},Bright,5);
                    Draw({{M-42,20},{M+42,20}},Color,7);
                    for (int32 I=-4; I<=4; ++I)
                    {
                        const float P=M+I*11.f;
                        const float H=T*(19+4*FMath::Sin(33*T+I));
                        Draw({{P,61},{P-2,61-H*.6f},{P+1,61-H}},T>.78f ? Flame : Gold,5);
                    }
                }
                Draw({{X(0),82},{X(1),82}},Steel,16);
                Draw({{X(0),82},{X(T),82}},bKitchen ? Flame : Gold,8);
                Draw({{X(Low),82},{X(High),82}},Aqua,16);
                Draw({{X(Goal),69},{X(Goal),96}},Bright,2);
                Draw({{X(T)-6,66},{X(T),74},{X(T)+6,66}},Color,4);
                Draw({{X(T),74},{X(T),98}},Gold,4);
            }
            return Layer;
        }
    };
}

float UYogHarborSubsystem::TimingTarget() const
{
    if (IsCraft()) return CraftStage==3 ? .37f : CraftStage==4 ? .66f : CraftStage==5 ? .58f : .47f;
    if (WorkKind==TEXT("filter")) return Hits%2 ? .67f : .38f;
    if (WorkKind==TEXT("bench")) return Hits%2 ? .34f : .62f;
    constexpr float Heat[]={.44f,.63f,.51f};
    constexpr float Bolts[]={.57f,.41f,.68f};
    if (WorkKind==TEXT("repair")) return Bolts[Hits%3];
    if (WorkKind==TEXT("kitchen")) return Heat[Hits%3];
    return .5f;
}

void UYogHarborSubsystem::BeginTiming()
{
    using namespace HarborTiming;
    bTiming=true;
    Hits=Points=0;
    LastStrike=-1;
    Phase=0;
    const auto Weak=TWeakObjectPtr<UYogHarborSubsystem>(this);
    const bool bRepair=WorkKind==TEXT("repair"), bFood=WorkKind==TEXT("kitchen");
    PC->SetBlockGameInput(true);
    TimingBody->SetVisibility(EVisibility::Visible);
    TimingBody->SetWidthOverride(IsCraft() ? 562.f : 440.f);
    if (IsCraft()) { BeginCraft(); return; }
    TimingBody->SetContent(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(Ink).Padding(22)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Font(Font(18)).ColorAndOpacity(bFood ? Gold : Aqua)
                .Text(FText::FromString(bFood ? TEXT("控火煎鱼") : bRepair ? TEXT("校准螺栓") : WorkKind==TEXT("filter") ? TEXT("净水 · 调节阀压") : WorkKind==TEXT("bench") ? TEXT("拆解 · 对准落锤") : TEXT("对准刻线")))
            ]
            + SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SButton).IsFocusable(false).ContentPadding(FMargin(8,5))
                .Text(FText::FromString(TEXT("转普通生产  Esc")))
                .OnClicked_Lambda([Weak,Token=ActiveGameToken]{
                    if (Weak.IsValid() && Weak->ActiveGameToken==Token) Weak->Strike(true);
                    return FReply::Handled();
                })
            ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0,8)
        [
            SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Bright).AutoWrapText(true)
            .Text(FText::FromString(WorkTitle+TEXT("    ·    世界暂停")))
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Aqua).AutoWrapText(true)
            .Text(FText::FromString(bRepair ? TEXT("转针每轮换向。进入青色弧段后，瞄准白线锁紧。") :
                bFood ? TEXT("火温逐渐升高。在青色区的白线处翻面，避免烧焦。") : TEXT("进入青色区后，瞄准白线按下空格。")))
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0,6)
        [
            SNew(SWorkGauge).Repair(bRepair).Kitchen(bFood).Window((100-PassScore)/200.f)
            .Progress_Lambda([Weak]{ return Weak.IsValid() ? Weak->Phase : 0.f; })
            .Aim_Lambda([Weak]{ return Weak.IsValid() ? Weak->TimingTarget() : .5f; })
            .Reverse_Lambda([Weak]{ return Weak.IsValid() && Weak->Hits%2==1; })
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SBox).HeightOverride(5)[SAssignNew(TimingBar,SProgressBar).FillColorAndOpacity(bFood ? Gold : Aqua)]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0,10)
        [
            SAssignNew(TimingLabel,STextBlock).Font(Font(12)).AutoWrapText(true).ColorAndOpacity(Bright)
        ]
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SButton).IsFocusable(false).ContentPadding(10).HAlign(HAlign_Center)
            .Text(FText::FromString(bFood ? TEXT("翻面    [空格]") : bRepair ? TEXT("锁紧    [空格]") : TEXT("确认    [空格]")))
            .OnClicked_Lambda([Weak,Token=ActiveGameToken]{
                if (Weak.IsValid() && Weak->ActiveGameToken==Token) Weak->Strike(false);
                return FReply::Handled();
            })
        ]
    ]);
    Timing(0);
}

void UYogHarborSubsystem::Timing(float DeltaTime)
{
    if (IsCraft()) { TickCraft(DeltaTime); return; }
    Phase=FMath::Min(1.f,Phase+DeltaTime/RoundSeconds);
    if (Phase>=1.f) { Strike(false); return; }
    TimingBar->SetPercent(1.f-Phase);
    const FString Feedback=LastStrike<0 ? TEXT("超时计零分") :
        FString::Printf(TEXT("上次 %d 分 · %s"),LastStrike,LastStrike>=PassScore ? TEXT("命中") : TEXT("偏离"));
    const TCHAR* Action=WorkKind==TEXT("repair") ? (Hits%2 ? TEXT("逆时针") : TEXT("顺时针")) :
        WorkKind==TEXT("kitchen") ? TEXT("控火") : TEXT("对准");
    TimingLabel->SetText(FText::FromString(FString::Printf(
        TEXT("%s  %d / %d    均分 %d    及格 %d\n剩余 %.1f 秒    %s"),
        Action,Hits+1,Rounds,Hits ? Points/Hits : 0,PassScore,(1.f-Phase)*RoundSeconds,*Feedback)));
}

void UYogHarborSubsystem::Strike(bool bCancel)
{
    if (!bTiming) return;
    if (!bCancel)
    {
        LastStrike=Phase>=1.f ? 0 : FMath::Max(0,FMath::RoundToInt(100.f-200.f*FMath::Abs(Phase-TimingTarget())));
        Points+=LastStrike;
        ++Hits;
        Phase=0;
        if (Hits<Rounds) { Timing(0); return; }
    }
    bTiming=false;
    bCraftHeld=false;
    CraftSurface.Reset();
    TimingBody->SetVisibility(EVisibility::Collapsed);
    PC->SetBlockGameInput(false);
    const int32 Score=Points/Rounds;
    UE_LOG(LogTemp,Display,TEXT("[Harbor] Work=%s title=%s hits=%d score=%d cancel=%d"),
        *WorkKind,*WorkTitle,Hits,bCancel ? 0 : Score,bCancel ? 1 : 0);
    Request(TEXT("score"),FString::Printf(TEXT("%s:%d:%s"),
        bCancel ? TEXT("cancel") : Score>=PassScore ? TEXT("win") : TEXT("fail"),
        bCancel ? 0 : Score,*ActiveGameToken));
}
