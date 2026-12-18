#include "Harbor/YogHarborSubsystem.h"

#include "Character/YogBuildPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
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
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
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
    const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
    FSlateFontInfo Font(int Size) { return FCoreStyle::GetDefaultFontStyle("Regular",Size); }
    const FSlateBrush* PanelBrush()
    {
        static const FSlateRoundedBoxBrush Border(FLinearColor::White,12.f,FLinearColor(.035f,.113f,.151f),1.f);
        return &Border;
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
}

void UYogHarborSubsystem::RefreshStatus()
{
    const FString Speed=Clock->HasPauseSource(TEXT("Manual")) ? TEXT("    已暂停 [空格]") :
        FString::Printf(TEXT("    ×%d [1–5]"),Clock->GetTimeScale());
    Status->SetText(FText::FromString(HudSummary+(bActive ? Speed : FString())));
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
    SAssignNew(Root, SOverlay)
    .Visibility(EVisibility::SelfHitTestInvisible)
    + SOverlay::Slot()
    [
        SAssignNew(Markers,SBox).Visibility(EVisibility::HitTestInvisible)
    ]
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(26,0,0,28)[Messages]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,14)
    [
        SNew(SButton).IsFocusable(false).ContentPadding(FMargin(18,8))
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
    const bool bMenu=Page==TEXT("menu");
    const bool bHome=Page==TEXT("home");
    const bool bShop=Page==TEXT("shop");
    const bool bBag=Page==TEXT("inventory");
    const bool bMulti=bShop || bBag || Page==TEXT("wallet") || Page==TEXT("staff");
    lua_getfield(L,-1,"wrist");
    const bool bSide=bLayout || (!bMulti && !bWide && lua_toboolean(L,-1)!=0);
    lua_pop(L,1);
    const bool bWallet=Page==TEXT("wallet");
    const bool bShort=bMenu || bWallet || Page==TEXT("ending") || Page==TEXT("pause") || Page==TEXT("settings") ||
        Page==TEXT("decision") || Page==TEXT("person") || Page==TEXT("bed") || Page==TEXT("goals") || Page==TEXT("route");
    Body->SetHAlign(bSide ? HAlign_Right : HAlign_Center);
    Body->SetVAlign(bShort ? VAlign_Center : VAlign_Fill);
    Body->SetVisibility(EVisibility::Visible);
    const auto Toolbar=SNew(SHorizontalBox);
    const auto Deck=SNew(SHorizontalBox);
    const auto Footer=SNew(SVerticalBox);
    const auto Feedback=SNew(SVerticalBox);
    const FString Heading=bMenu ? Title : bHome ? TEXT("手环   /   今日概览") : TEXT("第七码头   /   ")+Title;
    const float Width=bWallet ? (bWide ? 1400.f : 1090.f) : bMulti ? (bWide ? 1580.f : 1430.f) : bWide ? 850.f : bSide ? 570.f : bMenu ? 620.f : 655.f;
    Body->SetContent(SNew(SBox).WidthOverride(Width).MaxDesiredHeight(bWallet && !bWide ? 720.f : 1800.f)
    [
        SNew(SBorder).BorderImage(PanelBrush()).BorderBackgroundColor(Ink).Padding(bMenu ? 31.f : 18.f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(5,0,3,10)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [SNew(STextBlock).Font(Font(bMenu ? 32 : 21)).ColorAndOpacity(Bright).AutoWrapText(true)
                    .Text(FText::FromString(Heading))]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Toolbar]
            ]
            + SVerticalBox::Slot().AutoHeight()[Feedback]
            + SVerticalBox::Slot().FillHeight(1)[Deck]
        ]
    ]);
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
        else Scroll->AddSlot().Padding(3,4)[Widget];
    };
    auto Icon=[&](const FString& Id,int32 Size)->TSharedRef<SWidget>
    {
        if (Id.IsEmpty() || !FPaths::ValidatePath(Id) || Id.Contains(TEXT("/")) || Id.Contains(TEXT("\\"))) return SNullWidget::NullWidget;
        if (!GoodsIcons.Contains(Id))
        {
            const FName Path(*(FPaths::ProjectContentDir()/TEXT("Script/Harbor/Icons")/(Id+TEXT(".png"))));
            const auto Pixels=FSlateApplication::Get().GetRenderer()->GenerateDynamicImageResource(Path);
            if (Pixels.X>0) GoodsIcons.Add(Id,MakeShared<FSlateDynamicImageBrush>(Path,FVector2f(48.f,48.f)));
            else
            {
                GoodsIcons.Add(Id,nullptr);
                UE_LOG(LogTemp,Warning,TEXT("Harbor missing goods icon %s"),*Id);
            }
        }
        return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[SNew(SImage).Image(GoodsIcons[Id].Get())];
    };
    for (int32 I=1;I<=Num;++I)
    {
        lua_rawgeti(L,-1,I);
        FString Label=Field(L,1);
        const FString Action=Field(L,2),Kind=Field(L,3),Value=Field(L,4);
        const FString Source=Field(L,5),Secondary=Field(L,6),Tip=Field(L,7);
        const bool bPicked=Kind==TEXT("tile") && Field(L,8)==TEXT("selected");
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
        const bool bPrimary=!Action.IsEmpty() && !bEdit && (Label.StartsWith(TEXT("确认")) ||
            Label.StartsWith(TEXT("开始新局")) || Label.StartsWith(TEXT("继续 ·")) ||
            Label.StartsWith(TEXT("接受报价")) || Label.StartsWith(TEXT("全部领取")));
        if (!bCompact) Group.Reset();
        if (LastKind!=Kind || (!bTile && !bShortcut && !bApp)) Grid.Reset();
        LastKind=Kind;
        FString DisplayLabel=Label;
        if (bShortcut || bApp) DisplayLabel.RemoveFromEnd(TEXT("    ›"));
        const bool bAlert=Kind==TEXT("deadline") || Label.Contains(TEXT("将失去所有权"));
        const auto Text=SNew(STextBlock).Font(Font(bTile ? 13 : bHead || bShortcut || bPrimary ? 17 : bShop || bWallet || bHome ? 15 : 13))
            .AutoWrapText(true).Justification(bTile || bShortcut ? ETextJustify::Center : ETextJustify::Left)
            .ColorAndOpacity(bAlert ? FLinearColor(1.f,.58f,.19f) : bHead ? Aqua : bPrimary ? Ink : bShortcut || bNav ? Aqua : Bright)
            .Text(FText::FromString(DisplayLabel));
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
        if (bProduct)
        {
            FString Line,Price,Details;
            Label.Split(TEXT("    "),&Line,&Price);
            FString Remaining;
            Price.Split(TEXT("    "),&Details,&Remaining);
            Content=SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth().Padding(2,0,12,0).VAlign(VAlign_Center)[Icon(Value,62)]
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
        if (bTile)
        {
            Content=SNew(SBox).MinDesiredHeight(63).VAlign(VAlign_Center)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[bContinuation ? SNullWidget::NullWidget : Icon(Value,28)]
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
            .ButtonStyle(Style(bPrimary,bPicked || (bProduct && Tip!=TEXT("0"))))
            .ContentPadding(bTile ? FMargin(1,2) : FMargin(bCompact ? 5 : 11,bProduct || bShortcut || bPrimary ? 17 : bNav ? 6 : 8))
            .HAlign(bTile || bShortcut || bPrimary || bCompact ? HAlign_Center : HAlign_Fill)
            .VAlign(VAlign_Center).IsFocusable(false)
            .AllowDragDrop(!Source.IsEmpty())
            .OnSlateButtonDragDetected(Source.IsEmpty() ? FOnDragDetected() : FOnDragDetected::CreateLambda([Source,Label](const FGeometry&,const FPointerEvent&)
            {
                return FReply::Handled().BeginDragDrop(FHarborDrag::Begin(Source,Label));
            }))
            .OnClicked_Lambda([Invoke,Action]{return Invoke(Action);})[Content];
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        Buttons.Emplace(Label,Button);
        if (bTile) Buttons.Emplace(TEXT("grid/")+Source,Button);
#endif
        TSharedRef<SWidget> Row=Button;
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
        if (Press && (Key==EKeys::Escape || Key==EKeys::SpaceBar)) Strike(Key==EKeys::Escape);
        return !Key.IsMouseButton() && Key!=EKeys::MouseX && Key!=EKeys::MouseY && Key!=EKeys::Mouse2D;
    }
    if (Game || PC->BuildPlacement->IsPlacing()) return false;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (bDeveloper && Key==EKeys::F9)
    {
        if (Press && (!OpenPage.IsEmpty() || !PC->IsGameplayInputBlocked())) Request(TEXT("gm"));
        return true;
    }
#endif
    if (OpenPage.IsEmpty() && PC->IsGameplayInputBlocked()) return false;
    if (Key==EKeys::Escape || Key==EKeys::H || Key==EKeys::Tab || Key==EKeys::B)
    {
        if (Press) Request(TEXT("open"),Key==EKeys::H ? TEXT("home") : Key==EKeys::Tab ? TEXT("inventory") :
            Key==EKeys::B ? TEXT("layout") : TEXT("pause"));
        return true;
    }
    if ((Key==EKeys::LeftAlt || Key==EKeys::RightAlt) && Event.Event==IE_Released) bShowingDetail=false;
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

