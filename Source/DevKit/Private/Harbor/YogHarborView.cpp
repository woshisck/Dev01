#include "Harbor/YogHarborSubsystem.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Character/YogBuildPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Styling/CoreStyle.h"
#include "UnLua.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Time/YogGameClockSubsystem.h"
#include "Building/YogBuildPlacementComponent.h"
#include "InputKeyEventArgs.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Rendering/DrawElements.h"
#include "Input/DragAndDrop.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Misc/Paths.h"

namespace HarborView
{
    const FLinearColor Ink(.003f,.010f,.017f,.99f);
    const FLinearColor Bright(.89f,.95f,.95f);
    const FLinearColor Aqua(.14f,.82f,.65f);
    const FLinearColor Gold(1.f,.71f,.34f);
    const FLinearColor Alarm(1.f,.32f,.18f);
    constexpr float GuideCardWidth=380.f;
    constexpr float GuidePinWidth=196.f;
    constexpr float GuidePinHeight=36.f;
    const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
    FSlateFontInfo Font(int Size) { return FCoreStyle::GetDefaultFontStyle("Regular",Size); }
    const FSlateBrush* PanelBrush()
    {
        static const FSlateRoundedBoxBrush Border(FLinearColor::White,12.f,FLinearColor(.035f,.113f,.151f),1.f);
        return &Border;
    }
    TSharedRef<SWidget> InteractKey(bool bOnLight)
    {
        return SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(11,4))
            .BorderBackgroundColor(bOnLight ? Ink : Gold)
            [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",17)).ColorAndOpacity(bOnLight ? Aqua : Ink)
                .Text(FText::FromString(TEXT("E")))];
    }
    const FButtonStyle* Style(bool bPrimary,bool bSelected=false)
    {
        auto Make=[](FLinearColor Normal,FLinearColor Hover)
        {
            FButtonStyle S;
            S.SetNormal(FSlateRoundedBoxBrush(Normal,7.f))
             .SetHovered(FSlateRoundedBoxBrush(Hover,7.f))
             .SetPressed(FSlateRoundedBoxBrush(FLinearColor(.03f,.28f,.27f),7.f))
             .SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
            return S;
        };
        static const auto Card=Make(FLinearColor(.012f,.045f,.064f),FLinearColor(.032f,.105f,.137f));
        static const auto Pick=Make(FLinearColor(.02f,.127f,.134f),FLinearColor(.03f,.18f,.183f));
        static const auto Primary=Make(Aqua,FLinearColor(.32f,.98f,.81f));
        return bPrimary ? &Primary : bSelected ? &Pick : &Card;
    }
    class FHarborDrag final : public FDragDropOperation
    {
    public:
        DRAG_DROP_OPERATOR_TYPE(FHarborDrag,FDragDropOperation)
        FString Source, Description;
        static TSharedRef<FHarborDrag> Begin(const FString& Id,const FString& Label)
        {
            auto Op=MakeShared<FHarborDrag>();
            Op->Source=Id;
            Op->Description=Label;
            Op->Construct();
            return Op;
        }
        virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
        {
            return SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(Ink).Padding(12)
               [SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Aqua).Text(FText::FromString(Description))];
        }
    };
    class SHarborDrop final : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SHarborDrop) {}
            SLATE_DEFAULT_SLOT(FArguments,Content)
            SLATE_ARGUMENT(TFunction<void(const FString&)>,Receive)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args)
        {
            Receive=Args._Receive;
            ChildSlot[Args._Content.Widget];
        }
        virtual void OnDragEnter(const FGeometry&,const FDragDropEvent& Event) override
        {
            if (Event.GetOperationAs<FHarborDrag>()) SetColorAndOpacity(FLinearColor(.65f,1.f,.84f));
        }
        virtual void OnDragLeave(const FDragDropEvent&) override { SetColorAndOpacity(FLinearColor::White); }
        virtual FReply OnDrop(const FGeometry&,const FDragDropEvent& Event) override
        {
            SetColorAndOpacity(FLinearColor::White);
            if (const auto Op=Event.GetOperationAs<FHarborDrag>())
            {
                Receive(Op->Source);
                return FReply::Handled();
            }
            return FReply::Unhandled();
        }
    private:
        TFunction<void(const FString&)> Receive;
    };
    FString Field(lua_State* L,int Index)
    {
        lua_rawgeti(L,-1,Index);
        const char* Str = lua_tostring(L,-1);
        FString Result = Str ? UTF8_TO_TCHAR(Str) : TEXT("");
        lua_pop(L,1);
        return Result;
    }

    // Draw the marks directly so that confirmation does not depend on symbol-font fallback.
    class SOfferMark final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SOfferMark) : _Accept(false) {}
            SLATE_ARGUMENT(bool,Accept)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { bAccept=Args._Accept; }
    private:
        bool bAccept=false;
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(22,22); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            auto Stroke=[&](TArray<FVector2f> Points)
            {
                FSlateDrawElement::MakeLines(Out,Layer,Geo.ToPaintGeometry(),MoveTemp(Points),
                    ESlateDrawEffect::None,bAccept ? Ink : Alarm,true,2.6f);
            };
            if (bAccept) Stroke({{2,11},{8,17},{20,4}});
            else
            {
                Stroke({{4,4},{18,18}});
                Stroke({{4,18},{18,4}});
            }
            return Layer;
        }
    };

    // Non-trade objects take real hand slots but have no commodity texture.
    class SStoryItemMark final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SStoryItemMark) {}
            SLATE_ARGUMENT(FName,ItemId)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { ItemId=Args._ItemId; }
    private:
        FName ItemId;
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(28,28); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const float Unit=static_cast<float>(Geo.GetLocalSize().X)/28.f;
            auto Stroke=[&](FLinearColor Tint,TArray<FVector2f> Points,float Width=2.f)
            {
                for (FVector2f& Point : Points) Point*=Unit;
                FSlateDrawElement::MakeLines(Out,Layer,Geo.ToPaintGeometry(),MoveTemp(Points),
                    ESlateDrawEffect::None,Tint,true,Unit*Width);
            };
            if (ItemId==TEXT("LunchBox"))
            {
                Stroke(Gold,{{10,8},{10,5},{18,5},{18,8}});
                Stroke(Aqua,{{4,12},{5,22},{23,22},{24,12},{4,12}});
                Stroke(Bright,{{3,12},{3,9},{25,9},{25,12}});
                Stroke(Gold,{{12,12},{12,16},{16,16},{16,12}});
            }
            else if (ItemId==TEXT("ToolKey"))
            {
                Stroke(Gold,{{4,24},{15,13}},3.f);
                Stroke(Gold,{{6,22},{9,25}},3.f);
                Stroke(Gold,{{10,18},{12,20}},3.f);
                Stroke(Gold,{{14,7},{18,3},{22,3},{25,6},{25,10},{21,14},{17,14},{14,11},{14,7}},2.6f);
                Stroke(Bright,{{19,6},{21,6},{22,7}},1.4f);
            }
            else
            {
                Stroke(Gold,{{4,24},{24,24}},2.6f);
                Stroke(Aqua,{{7,23},{7,12},{10,9},{18,9},{21,12},{21,23}});
                Stroke(Bright,{{11,9},{11,4},{17,4},{17,9}});
                Stroke(Aqua,{{21,13},{25,13},{25,18},{21,18}});
                Stroke(Gold,{{10,15},{13,12},{16,12},{18,15},{18,18},{15,21},{12,21},{10,18},{10,15}});
                Stroke(Bright,{{13,18},{16,15}},1.6f);
            }
            return Layer;
        }
    };

    class SGoalArrow final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SGoalArrow) {}
        SLATE_END_ARGS()
        void Construct(const FArguments&) {}
    private:
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(32,20); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,
            FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            // A filled wedge rendered without depending on the locale's symbol font.
            for (int32 I=0;I<9;++I)
            {
                const float D=1.65f*I;
                FSlateDrawElement::MakeLines(Out,Layer,Geo.ToPaintGeometry(),
                    TArray<FVector2f>{{2+D,2+D},{30-D,2+D}},ESlateDrawEffect::None,Gold,false,2.2f);
            }
            return Layer;
        }
    };
}

TSharedRef<SWidget> UYogHarborSubsystem::GoodsIcon(const FString& Id,int32 Size)
{
    if (Id==TEXT("LunchBox") || Id==TEXT("ToolKey") || Id==TEXT("Pump"))
        return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[SNew(HarborView::SStoryItemMark).ItemId(FName(*Id))];
    if (Id.IsEmpty() || !FPaths::ValidatePath(Id) || Id.Contains(TEXT("/")) || Id.Contains(TEXT("\\"))) return SNullWidget::NullWidget;
    if (!GoodsIcons.Contains(Id))
    {
        const FName IconPath(*(FPaths::ProjectContentDir()/TEXT("Script/Harbor/Icons")/(Id+TEXT(".png"))));
        const auto Pixels=FSlateApplication::Get().GetRenderer()->GenerateDynamicImageResource(IconPath);
        if (Pixels.X>0) GoodsIcons.Add(Id,MakeShared<FSlateDynamicImageBrush>(IconPath,FVector2f(48.f,48.f)));
        else
        {
            GoodsIcons.Add(Id,nullptr);
            UE_LOG(LogTemp,Warning,TEXT("Harbor missing goods icon %s"),*Id);
        }
    }
    return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[SNew(SImage).Image(GoodsIcons[Id].Get())];
}

void UYogHarborSubsystem::AnswerOpeningOffer(bool bAccept,const FString& OfferId)
{
    if (!bOpeningHud || !bActive || OfferId.IsEmpty() || OfferId!=OpeningOfferId ||
        !OpenPage.IsEmpty() || !GamePath.IsEmpty() || Game || bTiming || !PC.IsValid() ||
        PC->IsGameplayInputBlocked() || PC->BuildPlacement->IsPlacing()) return;
    RefreshFocus();
    Request(bAccept ? TEXT("offerYes") : TEXT("offerNo"),OfferId);
}

void UYogHarborSubsystem::UpdateOpeningHud(lua_State* L)
{
    using namespace HarborView;
    if (!HungerBadge) return; // This view is only installed in TideLane.
    auto Flag=[L](const char* Key)
    {
        lua_getfield(L,-1,Key);
        const bool bResult=lua_toboolean(L,-1)!=0;
        lua_pop(L,1);
        return bResult;
    };
    auto Read=[L](const char* Key)
    {
        lua_getfield(L,-1,Key);
        const char* Value=lua_tostring(L,-1);
        const FString Result=Value ? UTF8_TO_TCHAR(Value) : TEXT("");
        lua_pop(L,1);
        return Result;
    };
    const bool bStory=Flag("opening") && bActive;
    if (!bStory && !bOpeningHud) return;
    FString NextAction=bStory ? Read("actionTarget") : FString();
    if (NextAction.IsEmpty() && bStory) NextAction=GuideTarget;
    if (NextAction!=ActionTarget)
    {
        FocusLock.Reset();
        ActionTarget=MoveTemp(NextAction);
    }
    if (bOpeningHud!=bStory)
    {
        bOpeningHud=bStory;
        GuidePin->SetHeightOverride(bStory ? 60.f : GuidePinHeight);
        GuidePin->SetWidthOverride(bStory ? 142.f : GuidePinWidth);
        GuidePinLabel->SetFont(Font(bStory ? 15 : 12));
        Notice->SetVisibility(bStory ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
        for (int32 I=0;I<Feed.Num()-1;++I)
            Feed[I]->SetVisibility(bStory ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
    }
    const bool bFree=bStory && Read("page").IsEmpty() && GamePath.IsEmpty();
    const FString Pinned=bFree ? Read("pinnedTask") : FString();
    PinnedTask->SetText(FText::FromString(Pinned));
    PinnedTask->SetVisibility(Pinned.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
    HungerBadge->SetVisibility(bFree && Flag("hungry") ? EVisibility::Visible : EVisibility::Collapsed);
    ThirstBadge->SetVisibility(bFree && Flag("thirsty") ? EVisibility::Visible : EVisibility::Collapsed);
    AlarmBadge->SetVisibility(bFree && Flag("alarm") ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    const FString Bubble=bFree ? Read("bubble") : FString();
    const FString Id=Bubble.IsEmpty() ? FString() : Read("offerId");
    if (Id!=OpeningOfferId)
    {
        // Bind an immutable business id. A release after expiry must never approve the next visitor.
        OpeningOfferId=Id;
        if (Id.IsEmpty())
        {
            OpeningOffer->SetVisibility(EVisibility::Collapsed);
            OpeningOffer->SetContent(SNullWidget::NullWidget);
            OfferLabel.Reset();
            FeedBox->SetPadding(FMargin(0));
            return;
        }
        const auto Answer=[Weak=TWeakObjectPtr<UYogHarborSubsystem>(this),Id](bool bAccept)
        {
            return SNew(SButton).ButtonStyle(Style(bAccept)).ContentPadding(FMargin(11,8))
                .HAlign(HAlign_Center).VAlign(VAlign_Center).IsFocusable(false)
                .ToolTipText(FText::FromString(bAccept ? TEXT("回应本单  [Y]") : TEXT("拒绝本单  [N]")))
                .OnClicked_Lambda([Weak,Id,bAccept]()
                {
                    if (Weak.IsValid()) Weak->AnswerOpeningOffer(bAccept,Id);
                    return FReply::Handled();
                })
                [SNew(SOfferMark).Accept(bAccept)];
        };
        OpeningOffer->SetContent(SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(Ink).Padding(7)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(10,0,14,0)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
                [SAssignNew(OfferLabel,STextBlock).Font(Font(15)).ColorAndOpacity(Bright)]
            ]
            + SHorizontalBox::Slot().AutoWidth()[Answer(true)]
            + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)[Answer(false)]
        ]);
        FeedBox->SetPadding(FMargin(0,0,0,63));
    }
    if (OfferLabel) OfferLabel->SetText(FText::FromString(Bubble));
}

void UYogHarborSubsystem::RefreshStatus()
{
    const FString Speed=Clock->HasPauseSource(TEXT("Manual")) ? TEXT("    已暂停 [空格]") :
        bOpeningHud ? (Clock->GetTimeScale()==1 ? FString() : FString::Printf(TEXT("    ×%d"),Clock->GetTimeScale())) :
        FString::Printf(TEXT("    ×%d [1–5]"),Clock->GetTimeScale());
    Status->SetText(FText::FromString(HudSummary+(bActive ? Speed : FString())));
    if (!bOpeningHud && !GuideTitle.IsEmpty())
    {
        GuideStageLabel->SetText(FText::FromString(GuideStage));
        GuideTitleLabel->SetText(FText::FromString(GuideTitle));
        GuideHintLabel->SetText(FText::FromString(GuideHint));
    }
}

void UYogHarborSubsystem::RefreshGuide()
{
    using namespace HarborView;
    const bool bFree=bActive && OpenPage.IsEmpty() && GamePath.IsEmpty() &&
        !Game && !bTiming && PC.IsValid() && PC->GetPawn() && !PC->IsGameplayInputBlocked() &&
        !PC->BuildPlacement->IsPlacing();
    const bool bVisible=bFree && !GuideTitle.IsEmpty();
    OpeningOffer->SetVisibility(bFree && !OpeningOfferId.IsEmpty() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
    GuideCard->SetVisibility(bVisible && !bOpeningHud ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
    // Keep the local interaction available after tutorial directions have faded.
    const FYogHarborPlace* Local=nullptr;
    if (bOpeningHud && bFree && !bVisible && !bBusy && !bSeated && !Selected.IsEmpty())
    {
        Local=Places.FindByPredicate([this](const FYogHarborPlace& P){ return P.Id==Selected; });
        if (!Local)
            for (const auto& Pair : Citizens)
                if (Pair.Value.Id==Selected) { Local=&Pair.Value; break; }
    }
    ActionBanner->SetVisibility((bVisible || Local) && bOpeningHud ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
    if ((bVisible || Local) && bOpeningHud)
    {
        const bool bHere=Local || (!ActionTarget.IsEmpty() && ActionTarget==Selected && !GuideHint.IsEmpty());
        const FString& Caption=Local ? Local->Name : bHere ? GuideHint : GuideTitle;
        ActionKey->SetVisibility(bHere ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
        if (ActionLabel->GetText().ToString()!=Caption)
            ActionLabel->SetText(FText::FromString(Caption));
    }

    // Use the live workshop layout and NPC positions. This marker never changes interaction focus.
    const FYogHarborPlace* Goal=nullptr;
    if ((bVisible || (bOpeningHud && bFree)) && !bShowingDetail && !GuideTarget.IsEmpty())
    {
        Goal=Places.FindByPredicate([this](const FYogHarborPlace& P){ return P.Id==GuideTarget; });
        if (!Goal)
            for (const auto& Pair : Citizens)
                if (Pair.Value.Id==GuideTarget) { Goal=&Pair.Value; break; }
    }
    const float Height=!bOpeningHud ? 210.f : GuideTarget==TEXT("stall") ? 314.f :
        GuideTarget==TEXT("kitchen") ? 167.f : GuideTarget==TEXT("table") ? 135.f :
        GuideTarget==TEXT("bed") ? 114.f : GuideTarget==TEXT("repair") ? 240.f : 248.f;
    FVector2D Anchor;
    if (!Goal || !Goal->Actor.IsValid() || Goal->Actor->IsHidden() ||
        !PC->ProjectWorldLocationToScreen(Goal->Center+FVector(0,0,Height),Anchor,true))
    {
        GuidePin->SetVisibility(EVisibility::Collapsed);
        return;
    }
    const float Scale=FMath::Max(.1f,UWidgetLayoutLibrary::GetViewportScale(PC.Get()));
    Anchor/=Scale;
    const FVector2D View=UWidgetLayoutLibrary::GetViewportSize(PC.Get())/Scale;
    if (bOpeningHud)
    {
        const float Left=FMath::Clamp(float(Anchor.X)-71.f,14.f,FMath::Max(14.f,float(View.X)-156.f));
        const float TopLimit=Left<270 ? 145.f : FMath::Abs(Left+71.f-float(View.X)*.5f)<300 ? 91.f : 15.f;
        const float Up=FMath::Clamp(float(Anchor.Y)-65.f,TopLimit,FMath::Max(TopLimit,float(View.Y)-228.f));
        FString Name=Goal->Name;
        int32 Split;
        if (Name.FindChar(TEXT('·'),Split)) Name=Name.Left(Split).TrimEnd();
        if (GuidePinLabel->GetText().ToString()!=Name) GuidePinLabel->SetText(FText::FromString(Name));
        GuidePin->SetRenderTransform(TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(Left,Up))));
        GuidePin->SetVisibility(EVisibility::HitTestInvisible);
        return;
    }
    // Leave room for the status strip, target selector and bottom interaction prompt.
    const float MinY=92.f, MaxY=FMath::Max(MinY,float(View.Y)-140.f);
    const bool bChoices=InteractionList && InteractionList->GetVisibility().IsVisible();
    const float RightMargin=bChoices && FMath::Abs(Anchor.Y-View.Y*.5)<250. ? 262.f : 18.f;
    const float MaxX=FMath::Max(18.f,float(View.X)-GuidePinWidth-RightMargin);
    const float X=FMath::Clamp(float(Anchor.X)-GuidePinWidth*.5f,18.f,MaxX);
    const float CardBottom=86.f+GuideCard->GetDesiredSize().Y;
    const float Top=FMath::Min(MaxY,X<GuideCardWidth+38.f ? FMath::Max(MinY,CardBottom+12.f) : MinY);
    const float Y=FMath::Clamp(float(Anchor.Y)-GuidePinHeight-21.f,Top,MaxY);
    const TCHAR* Arrow=Anchor.X<X ? TEXT("←") : Anchor.X>X+GuidePinWidth ? TEXT("→") :
        Anchor.Y<Y ? TEXT("↑") : TEXT("↓");
    const float Meters=FVector::Dist2D(PC->GetPawn()->GetActorLocation(),Goal->Center)*.01;
    const FString Cue=Selected==GuideTarget ? TEXT("[E]") :
        Focus.Contains(TEXT("|")+GuideTarget+TEXT("|")) ? TEXT("滚轮选择") :
        FString::Printf(TEXT("%.1f m"),Meters);
    const FString Line=FString::Printf(TEXT("%s  %s   %s"),Arrow,*Goal->Name,*Cue);
    if (GuidePinLabel->GetText().ToString()!=Line) GuidePinLabel->SetText(FText::FromString(Line));
    GuidePin->SetRenderTransform(TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(X,Y))));
    GuidePin->SetVisibility(EVisibility::HitTestInvisible);
}

void UYogHarborSubsystem::MakeHud()
{
    using namespace HarborView;
    const auto Messages=SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible);
    Feed.Reset();
    FeedUntil.Init(0,3);
    for (int32 I=0;I<3;++I)
    {
        auto Line=SNew(STextBlock).Font(Font(13)).WrapTextAt(420).ColorAndOpacity(Bright)
            .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(FLinearColor::Black);
        Feed.Add(Line);
        Messages->AddSlot().AutoHeight().Padding(0,2)[Line];
    }
    const auto Needs=SNew(SHorizontalBox).Visibility(EVisibility::SelfHitTestInvisible);
    auto Badge=[&](TSharedPtr<SBox>& Slot,const TCHAR* Icon,const TCHAR* Label,FLinearColor Color)
    {
        Needs->AddSlot().AutoWidth().Padding(3,0)
        [
            SAssignNew(Slot,SBox).Visibility(EVisibility::Collapsed)
            [
                SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").ContentPadding(FMargin(10,6))
                    .ButtonColorAndOpacity(Ink).ToolTipText(FText::FromString(TEXT("打开背包 · 查看随身饮食")))
                    .OnClicked_Lambda([this](){Request(TEXT("open"),TEXT("inventory"));return FReply::Handled();})
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [GoodsIcon(Icon,26)]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,0)
                    [SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Color).Text(FText::FromString(Label))]
                ]
            ]
        ];
    };
    if (GetWorld()->GetMapName().EndsWith(TEXT("TideLane")))
    {
        Badge(HungerBadge,TEXT("Food"),TEXT("饥饿"),Gold);
        Badge(ThirstBadge,TEXT("CleanWater"),TEXT("口渴"),FLinearColor(.26f,.78f,1.f));
        Badge(AlarmBadge,TEXT(""),TEXT("！ 辐射兽警报"),Alarm);
    }
    SAssignNew(Root, SOverlay)
    .Visibility(EVisibility::SelfHitTestInvisible)
    + SOverlay::Slot()
    [
        SAssignNew(Markers,SBox).Visibility(EVisibility::HitTestInvisible)
    ]
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
    [
        SAssignNew(GuidePin,SBox).WidthOverride(GuidePinWidth).HeightOverride(GuidePinHeight)
        .Visibility(EVisibility::Collapsed)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().FillHeight(1)
            [
                SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(Gold).Padding(0)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                [SAssignNew(GuidePinLabel,STextBlock).Font(Font(12)).ColorAndOpacity(Ink)]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [SNew(SGoalArrow).Visibility_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this)]()
                {return Weak.IsValid() && Weak->bOpeningHud ? EVisibility::HitTestInvisible : EVisibility::Collapsed;})]
        ]
    ]
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(26,86,0,0)
    [
        SAssignNew(GuideCard,SBox).WidthOverride(GuideCardWidth).Visibility(EVisibility::Collapsed)
        [
            SNew(SButton).IsFocusable(false).ButtonStyle(Style(false)).ContentPadding(FMargin(17,13))
            .ToolTipText(FText::FromString(TEXT("查看教程与当前目标    T")))
            .OnClicked_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this)]()
            {
                if (Weak.IsValid() && Weak->bActive && Weak->OpenPage.IsEmpty() && !Weak->Game && !Weak->bTiming)
                    Weak->Request(TEXT("open"),TEXT("guide"));
                return FReply::Handled();
            })
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                    [SAssignNew(GuideStageLabel,STextBlock).Font(Font(12)).ColorAndOpacity(Aqua).AutoWrapText(true)]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Gold).Text(FText::FromString(TEXT("[T]  教程")))]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,5)
                [SAssignNew(GuideTitleLabel,STextBlock).Font(Font(16)).ColorAndOpacity(Bright).AutoWrapText(true)]
                + SVerticalBox::Slot().AutoHeight()
                [SAssignNew(GuideHintLabel,STextBlock).Font(Font(13)).ColorAndOpacity(FLinearColor(.58f,.79f,.83f)).AutoWrapText(true)]
            ]
        ]
    ]
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(23,23,0,0)[Needs]
    + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,89,26,0)
    [
        SAssignNew(PinnedTask,STextBlock).Font(Font(15)).ColorAndOpacity(Gold)
            .ShadowOffset(FVector2D(1,2)).ShadowColorAndOpacity(FLinearColor::Black)
            .Justification(ETextJustify::Right).WrapTextAt(294.f).Visibility(EVisibility::Collapsed)
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(24,0,24,144)
    [
        SAssignNew(ActionBanner,SBox).Visibility(EVisibility::Collapsed).MaxDesiredWidth(760)
        [
            SNew(SButton).IsFocusable(false).ButtonStyle(Style(false)).ContentPadding(FMargin(0))
            .ToolTipText(FText::FromString(TEXT("当前行动   /   T 查看行程")))
            .OnClicked_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this)]()
            {
                if (Weak.IsValid() && Weak->bActive && Weak->OpenPage.IsEmpty() && !Weak->Game && !Weak->bTiming)
                {
                    if (Weak->ActionKey->GetVisibility().IsVisible()) Weak->Interact();
                    else Weak->Request(TEXT("open"),TEXT("guide"));
                }
                return FReply::Handled();
            })
            [
                SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(Ink).Padding(FMargin(24,12))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SAssignNew(ActionKey,SBox).Padding(0,0,14,0)[InteractKey(false)]]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [
                        SNew(SBox).MinDesiredHeight(38).VAlign(VAlign_Center)
                        [SAssignNew(ActionLabel,STextBlock).Font(Font(21)).ColorAndOpacity(Gold).WrapTextAt(644)
                            .Justification(ETextJustify::Center)]
                    ]
                ]
            ]
        ]
    ]
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(26,0,0,28)
    [
        SAssignNew(FeedBox,SBox).Visibility(EVisibility::HitTestInvisible)[Messages]
    ]
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(26,0,0,28)
    [
        SAssignNew(OpeningOffer,SBox).WidthOverride(406).HeightOverride(52).Visibility(EVisibility::Collapsed)
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,14)
    [
        SAssignNew(StatusButton,SButton).IsFocusable(false).ContentPadding(FMargin(18,8))
        .ButtonColorAndOpacity(FLinearColor(.12f,.27f,.32f))
        .ToolTipText(FText::FromString(TEXT("查看钱包和每周收支")))
        .OnClicked_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this)]()
        {
            if (Weak.IsValid() && Weak->bActive && Weak->OpenPage.IsEmpty() && !Weak->Game && !Weak->bTiming)
                Weak->Request(TEXT("open"),TEXT("wallet"));
            return FReply::Handled();
        })
        [
            SAssignNew(Status,STextBlock).Font(Font(13)).ColorAndOpacity(Aqua)
        ]
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,51)
    [
        SAssignNew(ConditionLabel,STextBlock).Font(Font(13)).ColorAndOpacity(Gold)
        .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(FLinearColor::Black)
        .Visibility(EVisibility::HitTestInvisible)
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20,24)
    [
        SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,4)
        [
            SAssignNew(Notice,STextBlock).Font(Font(12)).ColorAndOpacity(Bright)
            .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(FLinearColor::Black)
        ]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
        [
            SAssignNew(Prompt,STextBlock).Font(Font(16)).ColorAndOpacity(Gold)
            .ShadowOffset(FVector2D(1,2)).ShadowColorAndOpacity(FLinearColor::Black)
        ]
    ]
    + SOverlay::Slot()
    [
        SAssignNew(BroadcastBackdrop,SImage).Image(White()).ColorAndOpacity(FLinearColor::Black)
        .Visibility(EVisibility::Collapsed)
    ]
    + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(18,73,22,66)
    [
        SAssignNew(Body,SBox).Visibility(EVisibility::Collapsed)
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
    [
        SAssignNew(TimingBody,SBox).WidthOverride(440).Visibility(EVisibility::Collapsed)
    ];
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(Root.ToSharedRef(),40);
}

void UYogHarborSubsystem::UpdateFeed(const FString& Line,bool bReset)
{
    if (bReset)
    {
        LastNotice.Empty();
        for (auto& Label : Feed) Label->SetText(FText::GetEmpty());
    }
    if (Line.IsEmpty() || Line==LastNotice || Feed.Num()!=3) return;
    LastNotice=Line;
    for (int32 I=0;I<2;++I)
    {
        Feed[I]->SetText(Feed[I+1]->GetText());
        FeedUntil[I]=FeedUntil[I+1];
    }
    Feed[2]->SetText(FText::FromString(Line));
    FeedUntil[2]=FPlatformTime::Seconds()+6.;
}

void UYogHarborSubsystem::Panel(lua_State* L,const FString& Page,const FString& Title,bool bWide)
{
    using namespace HarborView;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    Buttons.Reset();
    ReplayEdits.Reset();
    PanelText.Reset();
#endif
    for (auto& Pair : Columns)
        Offsets.Add(OpenPage+TEXT("/")+Pair.Key,Pair.Value->GetScrollOffset());
    Columns.Reset();
    List.Reset();
    const bool bBroadcast=Page==TEXT("broadcast");
    BroadcastBackdrop->SetVisibility(bBroadcast ? EVisibility::Visible : EVisibility::Collapsed);
    StatusButton->SetVisibility(HungerBadge && (Page==TEXT("menu") || !bActive) ? EVisibility::Collapsed : EVisibility::Visible);
    if (Page.IsEmpty())
    {
        Body->SetVisibility(EVisibility::Collapsed);
        Body->SetContent(SNullWidget::NullWidget);
        OpenPage.Reset();
        PC->SetBlockGameInput(false);
        return;
    }
    if (OpenPage.IsEmpty())
    {
        PC->CloseAnyBuildingPort();
        PC->SetBlockGameInput(true);
    }
    OpenPage=Page;
    const auto Weak=TWeakObjectPtr<UYogHarborSubsystem>(this);
    const bool bLayout=Page==TEXT("layout");
    bLayoutKeys=false;
    const bool bMenu=Page==TEXT("menu");
    const bool bHome=Page==TEXT("home");
    const bool bShop=Page==TEXT("shop");
    const bool bBag=Page==TEXT("inventory");
    const bool bMulti=bShop || bBag || Page==TEXT("wallet") || Page==TEXT("staff");
    lua_getfield(L,-1,"wrist");
    const bool bSide=bLayout || (!bMulti && !bWide && lua_toboolean(L,-1)!=0);
    lua_pop(L,1);
    const bool bWallet=Page==TEXT("wallet");
    const bool bOpeningPage=(bBroadcast || Page.StartsWith(TEXT("open")) || Page==TEXT("decision")) && bOpeningHud;
    const bool bStory=(bOpeningPage || bMenu || Page==TEXT("origin") || Page==TEXT("guide") || Page==TEXT("book") ||
        Page==TEXT("thanks") || Page==TEXT("passTime") || Page==TEXT("business")) && GetWorld()->GetMapName().EndsWith(TEXT("TideLane"));
    const bool bShort=bStory || bMenu || bWallet || Page==TEXT("ending") || Page==TEXT("pause") || Page==TEXT("settings") ||
        Page==TEXT("decision") || Page==TEXT("person") || Page==TEXT("bed") || Page==TEXT("goals") || Page==TEXT("route");
    EHorizontalAlignment Side=bSide ? HAlign_Right : HAlign_Center;
    if (bOpeningPage && !bBroadcast && !bWide && Page!=TEXT("decision") &&
        Page!=TEXT("openMap") && Page!=TEXT("openGuide") && Page!=TEXT("openBook"))
    {
        // Give the panel the side opposite the active prop. A narrow viewport
        // still gets the full-width centred version, with the same controls.
        const FVector2D View=UWidgetLayoutLibrary::GetViewportSize(PC.Get());
        const float Scale=FMath::Max(.1f,UWidgetLayoutLibrary::GetViewportScale(PC.Get()));
        FVector2D Screen;
        const auto* Place=Places.FindByPredicate([this](const FYogHarborPlace& P){return P.Id==Selected;});
        if (View.X/Scale>=1260.)
        {
            const bool bObjectLeft=Place && PC->ProjectWorldLocationToScreen(Place->Center,Screen,true) && Screen.X<View.X*.5;
            Side=bObjectLeft ? HAlign_Right : HAlign_Left;
        }
    }
    Body->SetHAlign(Side);
    Body->SetVAlign(bShort ? VAlign_Center : VAlign_Fill);
    Body->SetVisibility(EVisibility::Visible);
    const auto Toolbar=SNew(SHorizontalBox);
    const auto Deck=SNew(SHorizontalBox);
    const auto Footer=SNew(SVerticalBox);
    const auto Feedback=SNew(SVerticalBox);
    const FString Heading=bMenu || bStory || bLayout ? Title : bHome ? TEXT("手环   /   今日概览") : TEXT("第七码头   /   ")+Title;
    if (bLayout && bOpeningHud)
    {
        const float Dpi=FMath::Max(.1f,UWidgetLayoutLibrary::GetViewportScale(PC.Get()));
        LayoutWidth=FMath::Clamp(float(UWidgetLayoutLibrary::GetViewportSize(PC.Get()).X/Dpi)*.31f,332.f,394.f);
    }
    const float Width=bLayout && bOpeningHud ? LayoutWidth : bOpeningPage && !bWide ? (bBroadcast ? 790.f : 552.f) :
        bWallet ? (bWide ? 1400.f : 1090.f) : bMulti ? (bWide ? 1580.f : 1430.f) : bWide ? 850.f :
        bSide ? 570.f : bStory ? 760.f : bMenu ? 620.f : 655.f;
    Body->SetContent(SNew(SBox).WidthOverride(Width).MaxDesiredHeight(bWallet && !bWide ? 720.f : 1800.f)
    [
        SNew(SBorder).BorderImage(bBroadcast ? White() : PanelBrush()).BorderBackgroundColor(bBroadcast ? FLinearColor::Black : Ink)
            .Padding(bMenu ? 31.f : bOpeningPage ? 18.f : bStory ? 26.f : 18.f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(5,0,3,10)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [SNew(STextBlock).Font(Font(bMenu ? 32 : bBroadcast ? 14 : bOpeningPage ? 20 : bStory ? 25 : 21))
                    .ColorAndOpacity(bBroadcast ? Gold : Bright).AutoWrapText(true)
                    .Justification(bBroadcast ? ETextJustify::Center : ETextJustify::Left)
                    .Text(FText::FromString(Heading))]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Toolbar]
            ]
            + SVerticalBox::Slot().AutoHeight()[Feedback]
            + SVerticalBox::Slot().FillHeight(1)[Deck]
        ]
    ]);
    if (bBroadcast)
    {
        const auto Signal=SNew(SHorizontalBox);
        for (int32 Height : {3,7,13,8,21,34,19,8,17,28,12,8,13,5,3})
            Signal->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(2,0)
                [SNew(SBox).WidthOverride(3).HeightOverride(Height)[SNew(SImage).Image(White()).ColorAndOpacity(Gold)]];
        Feedback->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,14)[Signal];
    }
    else if (bStory)
    {
        Feedback->AddSlot().AutoHeight().Padding(5,3,5,7)
        [
            SNew(SBox).HeightOverride(2.f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [SNew(SBox).WidthOverride(60.f)[SNew(SImage).Image(White()).ColorAndOpacity(Gold)]]
                + SHorizontalBox::Slot().FillWidth(1)
                [SNew(SImage).Image(White()).ColorAndOpacity(FLinearColor(.035f,.113f,.151f))]
            ]
        ];
    }
    auto AddColumn=[&](FString Id,FString Name,float Weight)
    {
        const auto Scroll=SNew(SScrollBox).ScrollBarThickness(FVector2D(5,5));
        Columns.Add(Id,Scroll);
        if (!List || Id==TEXT("middle")) List=Scroll;
        const auto Box=SNew(SVerticalBox);
        if (bMulti)
            Box->AddSlot().AutoHeight().Padding(6,3,3,12)
            [SNew(STextBlock).Font(Font(17)).ColorAndOpacity(Id==TEXT("middle") ? Aqua : Bright)
                .Text(FText::FromString(Name))];
        Box->AddSlot().FillHeight(1)[Scroll];
        if (Id==TEXT("middle")) Box->AddSlot().AutoHeight().Padding(4,8,4,0)[Footer];
        TSharedRef<SWidget> Contents=Box;
        if (bShop && Id==TEXT("middle"))
        {
            Contents=SNew(SHarborDrop).Receive([Weak](const FString& Drag)
            {
                if (Weak.IsValid() && Weak->OpenPage==TEXT("shop") && Drag.StartsWith(TEXT("do")))
                {
                    Weak->RefreshFocus();
                    Weak->Request(Drag);
                }
            })[SNew(SBorder).Padding(0).BorderImage(White()).BorderBackgroundColor(FLinearColor(.006f,.021f,.032f))[Box]];
        }
        if (bMulti)
            Deck->AddSlot().FillWidth(Weight).Padding(5,0)
            [SNew(SBorder).BorderImage(PanelBrush()).Padding(12)
                .BorderBackgroundColor(FLinearColor(.006f,.021f,.032f))[Contents]];
        else Deck->AddSlot().FillWidth(1)[Contents];
    };
    lua_getfield(L,-1,"rows");
    const int32 Num=static_cast<int32>(lua_rawlen(L,-1));
    TMap<FString,FString> Headings;
    for (int32 I=1; I<=Num; ++I)
    {
        lua_rawgeti(L,-1,I);
        if (Field(L,3)==TEXT("section")) Headings.Add(Field(L,4),Field(L,1));
        lua_pop(L,1);
    }
    if (bMulti)
    {
        AddColumn(TEXT("left"),Headings.FindRef(TEXT("left")),1.f);
        if (bShop || bBag) AddColumn(TEXT("middle"),Headings.FindRef(TEXT("middle")),1.07f);
        AddColumn(TEXT("right"),Headings.FindRef(TEXT("right")),bBag ? .92f : 1.f);
    }
    else AddColumn(TEXT("main"),TEXT(""),1.f);
    auto Scroll=List;
    TSharedPtr<SHorizontalBox> Group;
    TSharedPtr<SUniformGridPanel> Grid;
    int32 GridIndex=0;
    FString LastKind;
    bool bFooter=false,bBeforeSection=bMulti;
    auto Add=[&](TSharedRef<SWidget> Widget)
    {
        if (bFooter) Footer->AddSlot().AutoHeight().Padding(2,4)[Widget];
        else if (bBeforeSection) Feedback->AddSlot().AutoHeight().Padding(5,2,5,8)[Widget];
        else Scroll->AddSlot().Padding(3,bOpeningPage ? 3 : 4)[Widget];
    };
    for (int32 I=1;I<=Num;++I)
    {
        lua_rawgeti(L,-1,I);
        FString Label=Field(L,1);
        const FString Action=Field(L,2),Kind=Field(L,3),Value=Field(L,4);
        const FString Source=Field(L,5),Secondary=Field(L,6),Tip=Field(L,7);
        const bool bLayoutRow=bLayout && Kind==TEXT("layout");
        if (bLayoutRow) bLayoutKeys=true;
        const bool bPicked=(bLayoutRow || Kind==TEXT("tile")) && Field(L,8)==TEXT("selected");
        const bool bStored=bLayoutRow && Field(L,9)==TEXT("stowed");
        const bool bContinuation=Kind==TEXT("tile") && Field(L,9)==TEXT("continuation");
        lua_pop(L,1);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        PanelText+=Label+TEXT("\n");
#endif
        if (Kind==TEXT("section"))
        {
            bBeforeSection=false;
            bFooter=Value==TEXT("footer");
            if (Columns.Contains(Value)) Scroll=Columns[Value];
            Group.Reset();
            Grid.Reset();
            continue;
        }
        const bool bHead=Kind==TEXT("head"),bEdit=Kind==TEXT("edit");
        const bool bTile=Kind==TEXT("tile"),bProduct=Kind==TEXT("product");
        const bool bNav=Kind==TEXT("nav") || Label==TEXT("‹  返回") || Label==TEXT("关闭    H");
        const bool bCompact=!Action.IsEmpty() && !bEdit && (Label.StartsWith(TEXT("数量 ")) ||
            Label.StartsWith(TEXT("单价 ")) || Label.EndsWith(TEXT("移一格")));
        const bool bShortcut=Kind==TEXT("shortcut"), bApp=Kind==TEXT("app");
        const bool bSpeech=bStory && Kind==TEXT("speech") && Action.IsEmpty();
        const bool bChoice=bStory && Kind==TEXT("choice") && !Action.IsEmpty();
        const bool bMilestone=bOpeningPage && Kind==TEXT("milestone");
        const bool bMain=bOpeningHud && Kind==TEXT("primary") && !Action.IsEmpty();
        const bool bPrimary=bMain || (!bOpeningPage && !Action.IsEmpty() && !bEdit && !bChoice && (Label.StartsWith(TEXT("确认")) ||
            Label.StartsWith(TEXT("开始新局")) || Label.StartsWith(TEXT("继续 ·")) ||
            Label.StartsWith(TEXT("接受报价")) || Label.StartsWith(TEXT("全部领取"))));
        if (!bCompact) Group.Reset();
        if (LastKind!=Kind || (!bTile && !bShortcut && !bApp && !bMilestone)) Grid.Reset();
        LastKind=Kind;
        if (Kind==TEXT("stepper"))
        {
            auto Step=[&](const FString& Key,const TCHAR* Symbol)
            {
                auto StepButton=SNew(SButton).ButtonStyle(Style(false,true)).IsFocusable(false)
                    .IsEnabled(!Key.IsEmpty()).ContentPadding(FMargin(0))
                    .HAlign(HAlign_Center).VAlign(VAlign_Center)
                    .OnClicked_Lambda([Weak,Key]()
                    {
                        if (Weak.IsValid() && !Key.IsEmpty())
                        {
                            Weak->RefreshFocus();
                            Weak->Request(Key);
                        }
                        return FReply::Handled();
                    })
                    [SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Aqua).Text(FText::FromString(Symbol))];
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
                if (!Key.IsEmpty()) Buttons.Emplace(Label+TEXT(" ")+Symbol,StepButton);
#endif
                return SNew(SBox).WidthOverride(56).HeightOverride(46)[StepButton];
            };
            Add(SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(6,0,10,0)
                [SNew(STextBlock).Font(Font(15)).ColorAndOpacity(Bright).AutoWrapText(true).Text(FText::FromString(Label))]
                + SHorizontalBox::Slot().AutoWidth()[Step(Action,TEXT("−"))]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [SNew(SBox).MinDesiredWidth(126).Padding(6,0).HAlign(HAlign_Center)
                    [SNew(STextBlock).Font(Font(17)).ColorAndOpacity(Gold).Text(FText::FromString(Value))]]
                + SHorizontalBox::Slot().AutoWidth()[Step(Secondary,TEXT("＋"))]);
            continue;
        }
        if (Kind==TEXT("recipe"))
        {
            FString Input,Output;
            if (Label.Split(TEXT("→"),&Input,&Output))
            {
                auto Ingredient=[&](const TCHAR* Id,const FString& Name,FLinearColor Color)
                {
                    return SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[GoodsIcon(Id,62)]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0).HAlign(HAlign_Center)
                        [SNew(STextBlock).Font(Font(16)).ColorAndOpacity(Color).Text(FText::FromString(Name.TrimStartAndEnd()))];
                };
                Add(SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(FLinearColor(.009f,.042f,.055f)).Padding(13)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1)[Ingredient(TEXT("Minnow"),Input,Bright)]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SNew(STextBlock).Font(Font(26)).ColorAndOpacity(Gold).Text(FText::FromString(TEXT("→")))]
                    + SHorizontalBox::Slot().FillWidth(1)[Ingredient(TEXT("Food"),Output,Aqua)]
                ]);
                continue;
            }
        }
        if (bMilestone)
        {
            if (!Grid)
            {
                GridIndex=0;
                Add(SAssignNew(Grid,SUniformGridPanel).SlotPadding(FMargin(3)));
            }
            const bool bDone=Value==TEXT("done");
            TSharedRef<SWidget> Mark=SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Gold)
                .Text(FText::FromString(FString::Printf(TEXT("%02d"),GridIndex+1)));
            if (bDone) Mark=SNew(SOfferMark).Accept(true);
            Grid->AddSlot(GridIndex%3,GridIndex/3)
            [
                SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(10,9))
                .BorderBackgroundColor(bDone ? Aqua : FLinearColor(.012f,.045f,.064f))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SNew(SBox).WidthOverride(22).HeightOverride(22).VAlign(VAlign_Center)[Mark]]
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(7,0,0,0)
                    [SNew(STextBlock).Font(Font(13)).ColorAndOpacity(bDone ? Ink : Bright).Text(FText::FromString(Label))]
                ]
            ];
            ++GridIndex;
            continue;
        }
        FString DisplayLabel=Label;
        if (bShortcut || bApp || bMain) DisplayLabel.RemoveFromEnd(TEXT("    ›"));
        const bool bAlert=(bLayout && Label.Contains(TEXT("不可放置"))) || Kind==TEXT("deadline") || Label.Contains(TEXT("将失去所有权"));
        if (bLayout && bHead) DisplayLabel.ReplaceInline(TEXT("    "),TEXT("  "));
        const int32 TextSize=bLayout && bCompact ? 12 : bLayout && bHead ? 14 : bMain ? 17 : bOpeningPage ? (bBroadcast ? 17 : bHead ? 15 : 14) :
            bTile ? 13 : bHead || bShortcut || bPrimary ? 17 : bSpeech || bChoice ? 16 :
            bShop || bWallet || bHome || (bStory && !bNav) ? 15 : 13;
        const auto Text=SNew(STextBlock).Font(Font(TextSize)).AutoWrapText(!bLayout || (!bMain && !bCompact))
            .Justification(bBroadcast || bTile || bShortcut || (bStory && bPrimary) ? ETextJustify::Center : ETextJustify::Left)
            .ColorAndOpacity(bMain ? Ink : bAlert ? FLinearColor(1.f,.58f,.19f) : bBroadcast ? Bright : bSpeech ? Gold : bHead ? Aqua : bPrimary ? Ink :
                bShortcut || bNav ? Aqua : bStory && Action.IsEmpty() ? FLinearColor(.61f,.78f,.83f) : Bright)
            .Text(FText::FromString(DisplayLabel));
        if (bBroadcast && Action.IsEmpty())
        {
            Add(SNew(SBox).Padding(0,8,0,21)[Text]);
            continue;
        }
        if (bSpeech)
        {
            Add(SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(15,12)).BorderBackgroundColor(FLinearColor(.021f,.050f,.064f))
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,1,13,1)
                [SNew(SBox).WidthOverride(3)[SNew(SImage).Image(White()).ColorAndOpacity(Gold)]]
                + SHorizontalBox::Slot().FillWidth(1)[Text]
            ]);
            continue;
        }
        if (bEdit)
        {
            TSharedPtr<SEditableTextBox> Entry;
            Add(SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(.45f).VAlign(VAlign_Center)[Text]
                + SHorizontalBox::Slot().FillWidth(.55f)
                [
                    SAssignNew(Entry,SEditableTextBox).Text(FText::FromString(Value)).SelectAllTextWhenFocused(true)
                    .HintText(FText::FromString(TEXT("输入后按回车")))
                    .OnTextCommitted_Lambda([Weak,Action](const FText& In,ETextCommit::Type Type)
                    {
                        if (Weak.IsValid() && Type==ETextCommit::OnEnter) Weak->Request(Action,In.ToString().Left(128));
                    })
                ]);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
            ReplayEdits.Add(Label,Entry);
#endif
            if (bOpeningPage) Entry->SetFont(Font(14));
            continue;
        }
        if (Kind==TEXT("metric") || Kind==TEXT("amount"))
        {
            const bool bBig=Kind==TEXT("amount");
            const FString Key=Label.LeftChop(Value.Len()).TrimEnd();
            Add(SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(bBig ? FLinearColor(.009f,.065f,.077f) : Ink).Padding(FMargin(13,10))
              [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [SNew(STextBlock).Font(Font(16)).AutoWrapText(true).ColorAndOpacity(FLinearColor(.48f,.66f,.72f)).Text(FText::FromString(Key))]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [SNew(STextBlock).Font(Font(bBig ? 21 : 17)).ColorAndOpacity(bBig ? Aqua : Bright).Text(FText::FromString(Value))]]);
            continue;
        }
        if (!bTile && Action.IsEmpty())
        {
            Add(SNew(SBox).Padding(5,bHead ? 7.f : 3.f)[Text]);
            if (Kind==TEXT("meter"))
                Add(SNew(SBox).HeightOverride(9)[SNew(SProgressBar).Percent(FCString::Atof(*Value)).FillColorAndOpacity(Aqua)]);
            continue;
        }
        TSharedRef<SWidget> Content=Text;
        if (bMain)
        {
            auto MainAction=SNew(SHorizontalBox);
            MainAction->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)[InteractKey(true)];
            if (!Value.IsEmpty())
                MainAction->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)[GoodsIcon(Value,36)];
            if (bLayout) MainAction->AddSlot().AutoWidth().VAlign(VAlign_Center)[Text];
            else MainAction->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Text];
            Content=MainAction;
        }
        if (!bBroadcast && (bChoice || (bStory && Kind==TEXT("batch"))))
        {
            const auto Choice=SNew(SHorizontalBox);
            if (!Value.IsEmpty())
                Choice->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)[GoodsIcon(Value,32)];
            FString Role,Details;
            if (Page==TEXT("openCook") && Label.StartsWith(TEXT("亲自下厨")))
            {
                Text->SetColorAndOpacity(Gold);
                Text->SetFont(Font(17));
            }
            if ((Page==TEXT("origin") || Page==TEXT("business")) && Label.Split(TEXT("    "),&Role,&Details))
            {
                Choice->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
                [SNew(SBox).MinDesiredWidth(Page==TEXT("business") ? 126.f : 90.f)
                    [SNew(STextBlock).Font(Font(16)).ColorAndOpacity(Gold).Text(FText::FromString(Role))]];
                Text->SetText(FText::FromString(Details));
            }
            Choice->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Text];
            Choice->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)
            [SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Aqua).Text(FText::FromString(TEXT("›")))];
            Content=Choice;
        }
        if (bProduct)
        {
            FString Line,Price,Details;
            Label.Split(TEXT("    "),&Line,&Price);
            FString Remaining;
            Price.Split(TEXT("    "),&Details,&Remaining);
            Content=SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth().Padding(2,0,12,0).VAlign(VAlign_Center)[GoodsIcon(Value,62)]
              + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
              [
                  SNew(SVerticalBox)
                  + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Font(18)).ColorAndOpacity(Bright).AutoWrapText(true).Text(FText::FromString(Line))]
                  + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Aqua)
                      .AutoWrapText(true).Text(FText::FromString(Details+TEXT("   ")+Remaining))]
              ]
              + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
              [SNew(STextBlock).Font(Font(20)).ColorAndOpacity(Aqua).Text(FText::FromString(TEXT("＋")))];
        }
        if (bLayoutRow)
        {
            const auto Grip=SNew(SUniformGridPanel).SlotPadding(FMargin(1.5f));
            for (int32 Dot=0;Dot<6;++Dot)
                Grip->AddSlot(Dot%2,Dot/2)
                [SNew(SBox).WidthOverride(3).HeightOverride(3)
                    [SNew(SImage).Image(White()).ColorAndOpacity(bStored ? Gold : Aqua)]];
            Content=SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0).VAlign(VAlign_Center)[Grip]
              + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Text];
        }
        if (bTile)
        {
            Content=SNew(SBox).MinDesiredHeight(63).VAlign(VAlign_Center)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[bContinuation ? SNullWidget::NullWidget : GoodsIcon(Value,28)]
                + SVerticalBox::Slot().AutoHeight()[Text]
            ];
        }
        auto Invoke=[Weak](FString Key)
        {
            if (Weak.IsValid() && !Key.IsEmpty())
            {
                Weak->RefreshFocus();
                Weak->Request(Key);
            }
            return FReply::Handled();
        };
        const auto Button=SNew(SButton)
            .ButtonStyle(Style(bPrimary,bChoice || bPicked || (bProduct && Tip!=TEXT("0"))))
            .ContentPadding(bLayout && bCompact ? FMargin(2,8) : bTile ? FMargin(1,2) : bMain ? FMargin(16,11) : bOpeningPage && !bBroadcast ? FMargin(12,7) : bChoice ? FMargin(15,12) :
                FMargin(bCompact ? 5 : 11,bProduct || bShortcut || bPrimary ? 17 : bNav ? 6 : 8))
            .HAlign(bTile || bShortcut || (bPrimary && !bStory) || bCompact ? HAlign_Center : HAlign_Fill)
            .VAlign(VAlign_Center).IsFocusable(false)
            .AllowDragDrop(!Source.IsEmpty())
            .OnSlateButtonDragDetected(Source.IsEmpty() ? FOnDragDetected() : FOnDragDetected::CreateLambda([Weak,Source,Label,bLayoutRow](const FGeometry&,const FPointerEvent&)
            {
                if (bLayoutRow && Weak.IsValid()) return Weak->BeginLayoutDrag(Source,Label);
                return FReply::Handled().BeginDragDrop(FHarborDrag::Begin(Source,Label));
            }))
            .OnClicked_Lambda([Invoke,Action]{return Invoke(Action);})[Content];
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        Buttons.Emplace(Label,Button);
        if (bLayoutRow) Buttons.Emplace(TEXT("layout/")+Source,Button);
        if (bTile) Buttons.Emplace(TEXT("grid/")+Source,Button);
#endif
        if (bLayoutRow)
        {
            Button->SetCursor(TOptional<EMouseCursor::Type>(EMouseCursor::GrabHand));
            if (!Tip.IsEmpty()) Button->SetToolTipText(FText::FromString(Tip));
        }
        TSharedRef<SWidget> Row=Button;
        if (bBroadcast)
            Row=SNew(SBox).HAlign(HAlign_Center)[SNew(SBox).WidthOverride(223)[Button]];
        if (bProduct)
        {
            auto Detail=SNew(SButton).ButtonStyle(Style(false)).ContentPadding(FMargin(7,10)).IsFocusable(false).VAlign(VAlign_Center)
                .OnClicked_Lambda([Invoke,Secondary]{return Invoke(Secondary);})
                [SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Aqua).Text(FText::FromString(TEXT("详情")))];
            Row=SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[Button]
                + SHorizontalBox::Slot().AutoWidth().Padding(3,0,0,0)[Detail];
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
            FString Item=Label.Mid(4);
            Item=Item.Left(Item.Find(TEXT("    ")));
            Buttons.Emplace(Item+TEXT(" · 批次与报价详情  ›"),Detail);
#endif
        }
        if (bTile)
        {
            if (!Tip.IsEmpty()) Button->SetToolTipText(FText::FromString(Tip));
            if (!Secondary.IsEmpty())
                Row=SNew(SHarborDrop).Receive([Weak,Secondary](const FString& Drag)
                {
                    if (Weak.IsValid() && Weak->OpenPage==TEXT("inventory"))
                    {
                        Weak->RefreshFocus();
                        Weak->Request(Secondary,Drag);
                    }
                })[Button];
        }
        if (bNav) Toolbar->AddSlot().AutoWidth().Padding(3,0)[Button];
        else if (bTile || bShortcut || bApp)
        {
            const int32 Across=bTile ? 5 : bShortcut ? 4 : 2;
            if (!Grid)
            {
                GridIndex=0;
                Add(SAssignNew(Grid,SUniformGridPanel).SlotPadding(FMargin(2)));
            }
            Grid->AddSlot(GridIndex%Across,GridIndex/Across)[Row];
            ++GridIndex;
        }
        else if (bCompact)
        {
            if (!Group) Add(SAssignNew(Group,SHorizontalBox));
            Group->AddSlot().FillWidth(1).Padding(2)[Button];
        }
        else Add(Row);
    }
    lua_pop(L,1);
    for (auto& Pair : Columns) Pair.Value->SetScrollOffset(Offsets.FindRef(Page+TEXT("/")+Pair.Key));
}
bool UYogHarborSubsystem::HandleKey(const FInputKeyEventArgs& Event)
{
    if (!bDistrict || bDisabled || Session<0 || !PC.IsValid() || !Clock.IsValid()) return false;
    const auto Key=Event.Key;
    const bool Press=Event.Event==IE_Pressed;
    if (bTiming)
    {
        if (IsCraft() && (Key==EKeys::SpaceBar || Key==EKeys::Left || Key==EKeys::Right ||
            Key==EKeys::Up || Key==EKeys::Down))
        {
            if (Press || Event.Event==IE_Released)
                CraftInput(!Press ? 0 : Key==EKeys::Left ? 4 : Key==EKeys::Right ? 5 :
                    Key==EKeys::Up ? 6 : Key==EKeys::Down ? 7 : 1);
            return true;
        }
        if (Press && (Key==EKeys::Escape || Key==EKeys::SpaceBar)) Strike(Key==EKeys::Escape);
        return !Key.IsMouseButton() && Key!=EKeys::MouseX && Key!=EKeys::MouseY && Key!=EKeys::Mouse2D;
    }
    if (Game || PC->BuildPlacement->IsPlacing()) return false;
    if (bLayoutKeys && OpenPage==TEXT("layout") && (Key==EKeys::R || Key==EKeys::Enter || Key==EKeys::E || Key==EKeys::Delete || Key==EKeys::RightMouseButton))
    {
        if (Press)
        {
            auto& Slate=FSlateApplication::Get();
            if (Key==EKeys::RightMouseButton)
            {
                if (Slate.IsDragDropping()) Slate.CancelDragDrop();
                else Request(TEXT("layoutKey"),TEXT("cancel"));
            }
            else if (!Slate.IsDragDropping() || Key==EKeys::R)
                Request(TEXT("layoutKey"),Key==EKeys::R ? TEXT("rotate") : Key==EKeys::Delete ? TEXT("stow") : TEXT("confirm"));
        }
        return true;
    }
    if (OpenPage==TEXT("broadcast") && (Key==EKeys::A || Key==EKeys::W || Key==EKeys::D || Key==EKeys::S)) return true;
    if (bSeated && OpenPage.IsEmpty() && Press)
    {
        if (Key==EKeys::A || Key==EKeys::W || Key==EKeys::D || Key==EKeys::S)
        {
            Request(TEXT("stand"));
            return false; // Also register the held key with the walking controller.
        }
        if (Key==EKeys::E || Key==EKeys::T) return true;
    }
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (bDeveloper && Key==EKeys::F9)
    {
        if (Press && (!OpenPage.IsEmpty() || !PC->IsGameplayInputBlocked())) Request(TEXT("gm"));
        return true;
    }
#endif
    if (OpenPage.IsEmpty() && PC->IsGameplayInputBlocked()) return false;
    if (Key==EKeys::E && bOpeningHud && !OpenPage.IsEmpty())
    {
        const auto Focused=FSlateApplication::Get().GetKeyboardFocusedWidget();
        const bool bEditing=Focused && Focused->GetTypeAsString().Contains(TEXT("EditableText"));
        if (Press && !bEditing) Request(TEXT("primary"));
        return true;
    }
    if ((Key==EKeys::Y || Key==EKeys::N) && !OpeningOfferId.IsEmpty() && OpenPage.IsEmpty())
    {
        if (Press) AnswerOpeningOffer(Key==EKeys::Y,OpeningOfferId);
        return true;
    }
    if (Key==EKeys::T && bActive && (OpenPage==TEXT("guide") || OpenPage==TEXT("openGuide") ||
        (OpenPage.IsEmpty() && (bOpeningHud || !GuideStage.IsEmpty() || !GuideTitle.IsEmpty()))))
    {
        if (Press) Request(TEXT("open"),TEXT("guide"));
        return true;
    }
    if (Key==EKeys::Escape || Key==EKeys::H || Key==EKeys::Tab || Key==EKeys::B)
    {
        if (Press) Request(TEXT("open"),Key==EKeys::H ? TEXT("home") : Key==EKeys::Tab ? TEXT("inventory") :
            Key==EKeys::B ? TEXT("layout") : TEXT("pause"));
        return true;
    }
    if ((Key==EKeys::LeftAlt || Key==EKeys::RightAlt) && Event.Event==IE_Released) bShowingDetail=false;
    if (Key==EKeys::SpaceBar && bOpeningHud && bActive &&
        (OpenPage==TEXT("openBook") || OpenPage==TEXT("openGuide") || OpenPage==TEXT("openLetter")))
    {
        if (Press) Clock->SetClockPaused(!Clock->HasPauseSource(TEXT("Manual")));
        RefreshStatus();
        return true;
    }
    if (!OpenPage.IsEmpty() || !bActive) return false;
    if (Key==EKeys::LeftAlt || Key==EKeys::RightAlt)
    {
        bShowingDetail=Event.Event!=IE_Released;
        return true;
    }
    if (Key==EKeys::One || Key==EKeys::Two || Key==EKeys::Three || Key==EKeys::Four || Key==EKeys::Five)
    {
        if (Press) Clock->SetTimeScale(Key==EKeys::One ? 1 : Key==EKeys::Two ? 2 : Key==EKeys::Three ? 3 : Key==EKeys::Four ? 4 : 5);
        RefreshStatus();
        return true;
    }
    if (Key==EKeys::SpaceBar)
    {
        if (Press) Clock->SetClockPaused(!Clock->HasPauseSource(TEXT("Manual")));
        RefreshStatus();
        return true;
    }
    return false;
}

