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

namespace HarborView
{
    const FLinearColor Ink(.012f,.029f,.041f,.97f);
    const FLinearColor Bright(.89f,.95f,.95f);
    const FLinearColor Aqua(.34f,.86f,.81f);
    const FLinearColor Gold(1.f,.71f,.34f);
    const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
    FSlateFontInfo Font(int Size) { return FCoreStyle::GetDefaultFontStyle("Regular",Size); }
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
    SAssignNew(Root, SOverlay)
    .Visibility(EVisibility::SelfHitTestInvisible)
    + SOverlay::Slot()
    [
        SAssignNew(Markers,SBox).Visibility(EVisibility::HitTestInvisible)
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,22)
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
    + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(18,80,22,78)
    [
        SAssignNew(Body,SBox).Visibility(EVisibility::Collapsed)
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
    [
        SAssignNew(TimingBody,SBox).WidthOverride(440).Visibility(EVisibility::Collapsed)
    ];
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(Root.ToSharedRef(),40);
}

void UYogHarborSubsystem::Panel(lua_State* L, const FString& Page, const FString& Title, bool bWide)
{
    using namespace HarborView;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    Buttons.Reset();
    PanelText.Reset();
#endif
    if (!OpenPage.IsEmpty() && List) Offsets.Add(OpenPage,List->GetScrollOffset());
    if (Page.IsEmpty())
    {
        Body->SetVisibility(EVisibility::Collapsed);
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
    const bool bLayout=Page==TEXT("layout");
    const bool bMenu=Page==TEXT("menu");
    const bool bShort=bMenu || Page==TEXT("ending") || Page==TEXT("pause") || Page==TEXT("settings") ||
        Page==TEXT("decision") || Page==TEXT("person") || Page==TEXT("bed") || Page==TEXT("goals") || Page==TEXT("route");
    Body->SetHAlign(bLayout ? HAlign_Right : HAlign_Center);
    Body->SetVAlign(bShort ? VAlign_Center : VAlign_Fill);
    Body->SetVisibility(EVisibility::Visible);
    Body->SetContent(
        SNew(SBox).WidthOverride(bLayout ? 475.f : bWide ? 750.f : bMenu ? 590.f : 570.f)
        [
        SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Ink).Padding(bMenu ? 32.f : 18.f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(4,0,4,12)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)
                [ SNew(STextBlock).Font(Font(bMenu ? 34 : 20)).ColorAndOpacity(Aqua)
                    .Text(FText::FromString(bMenu ? Title : TEXT("第七码头   /   ")+Title)) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [ SNew(STextBlock).Font(Font(11)).ColorAndOpacity(Gold)
                    .Text(FText::FromString(bMenu ? TEXT("第七码头    /    01") : TEXT("方舟商埠"))) ]
            ]
            + SVerticalBox::Slot().FillHeight(1)
            [
                SAssignNew(List,SScrollBox).ScrollBarThickness(FVector2D(6,6))
            ]
        ]
        ]);
    lua_getfield(L,-1,"rows");
    const int Num=static_cast<int>(lua_rawlen(L,-1));
    TSharedPtr<SHorizontalBox> Group;
    for (int I=1; I<=Num; ++I)
    {
        lua_rawgeti(L,-1,I);
        const FString Label=Field(L,1);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        PanelText+=Label+TEXT("\n");
#endif
        const FString Action=Field(L,2);
        const FString Kind=Field(L,3);
        const bool bHead=Kind==TEXT("head");
        const FString Value=Field(L,4);
        lua_pop(L,1);
        const bool bCompact=!bHead && !Action.IsEmpty() && Kind!=TEXT("edit") &&
            (Label.StartsWith(TEXT("数量 ")) || Label.StartsWith(TEXT("单价 ")) || Label.EndsWith(TEXT("移一格"))
             || Label==TEXT("‹  返回") || Label==TEXT("关闭    H"));
        if (!bCompact) Group.Reset();
        const auto Text=SNew(STextBlock).Font(Font(bMenu && !Action.IsEmpty() ? 16 : bHead ? 15 : 13)).AutoWrapText(true)
            .ColorAndOpacity(bHead ? Gold : Bright).Text(FText::FromString(Label));
        if (Kind==TEXT("edit"))
        {
            List->AddSlot().Padding(4)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(.45f).VAlign(VAlign_Center)[Text]
                + SHorizontalBox::Slot().FillWidth(.55f)
                [
                    SNew(SEditableTextBox).Text(FText::FromString(Value)).SelectAllTextWhenFocused(true)
                    .HintText(FText::FromString(TEXT("输入后按回车")))
                    .OnTextCommitted_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this),Action](const FText& In,ETextCommit::Type Type)
                    {
                        if (Weak.IsValid() && Type==ETextCommit::OnEnter)
                            Weak->Request(Action,In.ToString().Left(128));
                    })
                ]
            ];
            continue;
        }
        if (Action.IsEmpty())
        {
            List->AddSlot().Padding(6,bHead ? 10 : 5,6,4)[Text];
            continue;
        }
        const bool bPrimary=Label.Contains(TEXT("确认")) || Label.StartsWith(TEXT("开始新局")) ||
            Label.StartsWith(TEXT("继续 ·")) || Label.StartsWith(TEXT("接受报价")) || Label.StartsWith(TEXT("加入生产"));
        const auto Button=SNew(SButton)
            .ButtonColorAndOpacity(bPrimary ? FLinearColor(.16f,.95f,.74f) : FLinearColor(.16f,.37f,.44f))
            .ContentPadding(bMenu ? FMargin(18,12) : FMargin(bCompact ? 4 : 10,6))
            .IsFocusable(false)
            .OnClicked_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this),Action]()
            {
                if (Weak.IsValid())
                {
                    Weak->RefreshFocus();
                    Weak->Request(Action);
                }
                return FReply::Handled();
            })[Text];
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        Buttons.Emplace(Label,Button);
#endif
        if (bCompact)
        {
            if (!Group) List->AddSlot()[SAssignNew(Group,SHorizontalBox)];
            Group->AddSlot().FillWidth(1).Padding(2)[Button];
        }
        else List->AddSlot().Padding(2)[Button];
    }
    lua_pop(L,1);
    List->SetScrollOffset(Offsets.FindRef(Page));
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

void UYogHarborSubsystem::BeginTiming()
{
    using namespace HarborView;
    bTiming=true;
    Hits=Points=0;
    Phase=0;
    PC->SetBlockGameInput(true);
    TimingBody->SetVisibility(EVisibility::Visible);
    TimingBody->SetContent(SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Ink).Padding(24)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Aqua)
            .Text(FText::FromString(TEXT("手工作业   /   把握节奏")))]
        + SVerticalBox::Slot().AutoHeight().Padding(0,12)[SAssignNew(TimingLabel,STextBlock).Font(Font(13)).ColorAndOpacity(Bright)]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).ColorAndOpacity(Gold).Text(FText::FromString(TEXT("▼")))]
        + SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(25)[SAssignNew(TimingBar,SProgressBar).FillColorAndOpacity(Aqua)]]
        + SVerticalBox::Slot().AutoHeight().Padding(0,12)[SNew(SButton).IsFocusable(false).ContentPadding(12)
            .Text(FText::FromString(TEXT("接近中点时按下   ·   空格")))
            .OnClicked_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this)]{ if (Weak.IsValid()) Weak->Strike(false); return FReply::Handled(); })]
        + SVerticalBox::Slot().AutoHeight()[SNew(SButton).IsFocusable(false)
            .Text(FText::FromString(TEXT("本份转普通制作   ·   Esc")))
            .OnClicked_Lambda([Weak=TWeakObjectPtr<UYogHarborSubsystem>(this)]{ if (Weak.IsValid()) Weak->Strike(true); return FReply::Handled(); })]
    ]);
}

void UYogHarborSubsystem::Timing(float DeltaTime)
{
    Phase+=DeltaTime/RoundSeconds;
    TimingBar->SetPercent(FMath::Clamp(Phase,0.f,1.f));
    TimingLabel->SetText(FText::FromString(FString::Printf(TEXT("第 %d / %d 次    均分 %d    及格 %d"),Hits+1,Rounds,Hits ? Points/Hits : 0,PassScore)));
    if (Phase>=1) Strike(false);
}

void UYogHarborSubsystem::Strike(bool bCancel)
{
    if (!bTiming) return;
    Points+=FMath::Max(0,FMath::RoundToInt(100.f-200.f*FMath::Abs(Phase-.5f)));
    Phase=0;
    if (++Hits<Rounds && !bCancel) return;
    bTiming=false;
    TimingBody->SetVisibility(EVisibility::Collapsed);
    PC->SetBlockGameInput(false);
    const int Score=Points/Rounds;
    Request(TEXT("score"),bCancel ? FString(TEXT("cancel:0")) : FString::Printf(TEXT("%s:%d"),Score>=PassScore ? TEXT("win") : TEXT("fail"),Score));
}
