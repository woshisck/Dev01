#include "UI/YogTradeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Economy/YogRecipeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "System/YogRunEconomySubsystem.h"
#include "Trade/YogTradeComponent.h"
#include "UI/YogItemContainerWidget.h"
#include "UI/YogUiClickProxy.h"

#define LOCTEXT_NAMESPACE "YogTradeWidget"

static constexpr float Trade_GridSlotSize = 44.f;
static constexpr float Trade_PanelWidth = 400.f;
static constexpr float Trade_SwapSize = 64.f;

static FLinearColor Trade_Hex(uint8 R, uint8 G, uint8 B, uint8 A = 255)
{
	return FLinearColor::FromSRGBColor(FColor(R, G, B, A));
}

static const FLinearColor Trade_BackFill = Trade_Hex(11, 12, 15, 245);
static const FLinearColor Trade_ActionFill = Trade_Hex(17, 19, 24);
static const FLinearColor Trade_YourFill = Trade_Hex(15, 24, 41);
static const FLinearColor Trade_YourLine = Trade_Hex(47, 78, 128);
static const FLinearColor Trade_TheirFill = Trade_Hex(15, 29, 15);
static const FLinearColor Trade_TheirLine = Trade_Hex(53, 87, 47);
static const FLinearColor Trade_TagFill = Trade_Hex(0, 0, 0, 110);
static const FLinearColor Trade_ButtonFill = Trade_Hex(26, 29, 36);
static const FLinearColor Trade_ConfirmFill = Trade_Hex(138, 106, 42);
static const FLinearColor Trade_ConfirmText = Trade_Hex(255, 233, 184);
static const FLinearColor Trade_Line = Trade_Hex(44, 47, 54);
static const FLinearColor Trade_Blue = Trade_Hex(121, 166, 232);
static const FLinearColor Trade_Green = Trade_Hex(127, 203, 110);
static const FLinearColor Trade_Red = Trade_Hex(232, 112, 95);
static const FLinearColor Trade_Gold = Trade_Hex(217, 179, 106);
static const FLinearColor Trade_CoinFill = Trade_Hex(217, 168, 50);
static const FLinearColor Trade_CoinLine = Trade_Hex(243, 210, 124);
static const FLinearColor Trade_Dim = Trade_Hex(154, 148, 132);
static const FLinearColor Trade_Text = Trade_Hex(232, 226, 210);

static FSlateBrush Trade_RoundedBrush(const FLinearColor& Fill, const FLinearColor& Outline, float Radius)
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(Fill);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Brush.OutlineSettings.CornerRadii = FVector4(Radius, Radius, Radius, Radius);
	Brush.OutlineSettings.Color = FSlateColor(Outline);
	Brush.OutlineSettings.Width = 1.f;
	return Brush;
}

namespace
{
	/** One row of a shelf: an item a side could still add to its offer. */
	struct FTrade_ShelfEntry
	{
		FName Item;
		/** -1 = unlimited. */
		int32 Available = 0;
		int32 Price = 0;
		bool bEnabled = true;
	};
}

static FText Trade_ItemName(const UObject* WorldContextObject, FName Item)
{
	const UYogRecipeSubsystem* Recipes = UYogRecipeSubsystem::GetRecipeSubsystem(WorldContextObject);
	FYogItemRow Row;
	if (Recipes && Recipes->FindItem(Item, Row) && !Row.DisplayName.IsEmpty())
	{
		return Row.DisplayName;
	}
	return FText::FromName(Item);
}

static int32 Trade_PlayerGold(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UYogRunEconomySubsystem* Economy = GameInstance ? GameInstance->GetSubsystem<UYogRunEconomySubsystem>() : nullptr;
	return Economy ? Economy->GetGold() : 0;
}

/** Sums a container's stacks per item, in first-seen order. */
static void Trade_AddStacks(TArray<FTrade_ShelfEntry>& Entries, const UYogItemContainerComponent* Container)
{
	if (!Container)
	{
		return;
	}
	for (int32 Index = 0; Index < Container->GetSlotCount(); ++Index)
	{
		const FYogItemStack Stack = Container->GetSlot(Index);
		if (Stack.IsEmpty())
		{
			continue;
		}
		FTrade_ShelfEntry* Existing = Entries.FindByPredicate([&Stack](const FTrade_ShelfEntry& Entry) { return Entry.Item == Stack.Item; });
		if (!Existing)
		{
			Existing = &Entries.AddDefaulted_GetRef();
			Existing->Item = Stack.Item;
		}
		Existing->Available += Stack.Count;
	}
}

void UYogTradeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Built here rather than in NativeConstruct: by then the slate widget has already been
	// generated from an empty WidgetTree. A WBP subclass arrives with its RootWidget and is left alone.
	BuildFallbackLayout();
}

void UYogTradeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->OnTradeChanged.AddUniqueDynamic(this, &UYogTradeWidget::HandleTradeChanged);
	}
}

void UYogTradeWidget::NativeDestruct()
{
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->OnTradeChanged.RemoveDynamic(this, &UYogTradeWidget::HandleTradeChanged);
	}
	Super::NativeDestruct();
}

void UYogTradeWidget::SetTrader(UYogTradeComponent* InTrader)
{
	if (UYogTradeComponent* Previous = Trader.Get())
	{
		Previous->OnTradeChanged.RemoveDynamic(this, &UYogTradeWidget::HandleTradeChanged);
	}
	Trader = InTrader;
	LastStatus = FText::GetEmpty();
	if (!InTrader)
	{
		return;
	}
	InTrader->OnTradeChanged.AddUniqueDynamic(this, &UYogTradeWidget::HandleTradeChanged);

	if (!bFallbackLayout)
	{
		return;
	}

	if (TitleLabel)
	{
		TitleLabel->SetText(InTrader->DisplayName.IsEmpty() ? LOCTEXT("DefaultTitle", "Trade") : InTrader->DisplayName);
	}
	if (YourView.Grid)
	{
		YourView.Grid->SetSlotActivatedHandler(FYogSlotActivatedDelegate::CreateUObject(this, &UYogTradeWidget::HandleSendClicked));
		YourView.Grid->SetContainer(InTrader->GetSendGrid());
		YourView.Grid->SetTitle(LOCTEXT("YourItems", "Items"));
		YourView.Grid->SetHint(LOCTEXT("YourHint", "Add items or Gold you want to offer. Click an item here to take it back."));
	}
	if (TheirView.Grid)
	{
		TheirView.Grid->SetSlotActivatedHandler(FYogSlotActivatedDelegate::CreateUObject(this, &UYogTradeWidget::HandleReceiveClicked));
		TheirView.Grid->SetContainer(InTrader->GetReceiveGrid());
		TheirView.Grid->SetTitle(LOCTEXT("TheirItems", "Items"));
		TheirView.Grid->SetHint(LOCTEXT("TheirHint", "Pick what you want from their goods. Click an item here to put it back."));
	}
}

UYogItemContainerComponent* UYogTradeWidget::GetStockContainer() const
{
	return Trader.Get();
}

UYogItemContainerComponent* UYogTradeWidget::GetSendContainer() const
{
	const UYogTradeComponent* Owner = Trader.Get();
	return Owner ? Owner->GetSendGrid() : nullptr;
}

UYogItemContainerComponent* UYogTradeWidget::GetReceiveContainer() const
{
	const UYogTradeComponent* Owner = Trader.Get();
	return Owner ? Owner->GetReceiveGrid() : nullptr;
}

void UYogTradeWidget::HandleTradeChanged()
{
	LastStatus = FText::GetEmpty();
	Refresh();
}

void UYogTradeWidget::HandleYourGoldCommitted(float Value, ETextCommit::Type CommitMethod)
{
	if (bSyncingGold)
	{
		return;
	}
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->SetYourGold(FMath::RoundToInt(Value));
	}
	// Also when the stored value did not change: the box may show an amount the clamp refused.
	Refresh();
}

void UYogTradeWidget::HandleTheirGoldCommitted(float Value, ETextCommit::Type CommitMethod)
{
	if (bSyncingGold)
	{
		return;
	}
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->SetTheirGold(FMath::RoundToInt(Value));
	}
	Refresh();
}

void UYogTradeWidget::Refresh()
{
	const UYogTradeComponent* Owner = Trader.Get();
	if (!Owner)
	{
		return;
	}
	const FYogTradeDeal Deal = Owner->EvaluateDeal();
	const int32 Gold = Trade_PlayerGold(this);
	if (bFallbackLayout)
	{
		RebuildDeal(Deal, Gold);
	}
	OnPanelRefreshed(Deal, Gold, LastStatus);
}

EYogTradeResult UYogTradeWidget::ConfirmDeal()
{
	UYogTradeComponent* Owner = Trader.Get();
	if (!Owner)
	{
		return EYogTradeResult::NoPlayer;
	}
	const EYogTradeResult Result = Owner->ConfirmDeal();
	LastStatus = Result == EYogTradeResult::Ok ? LOCTEXT("DealDone", "Deal done.") : UYogTradeComponent::DescribeResult(Result);
	Refresh();
	return Result;
}

void UYogTradeWidget::ClearOrder()
{
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->ClearOffers();
	}
}

void UYogTradeWidget::ClosePanel()
{
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->CloseTrade();
	}
}

void UYogTradeWidget::HandleSendClicked(UYogItemContainerComponent* Container, int32 SlotIndex, FKey Button, bool bShift)
{
	UYogTradeComponent* Owner = Trader.Get();
	if (!Owner || !Container)
	{
		return;
	}
	const FYogItemStack Stack = Container->GetSlot(SlotIndex);
	if (!Stack.IsEmpty())
	{
		Owner->RemoveFromSend(Stack.Item, bShift ? Stack.Count : 1);
	}
}

void UYogTradeWidget::HandleReceiveClicked(UYogItemContainerComponent* Container, int32 SlotIndex, FKey Button, bool bShift)
{
	UYogTradeComponent* Owner = Trader.Get();
	if (!Owner || !Container)
	{
		return;
	}
	const FYogItemStack Stack = Container->GetSlot(SlotIndex);
	if (!Stack.IsEmpty())
	{
		Owner->RemoveFromReceive(Stack.Item, bShift ? Stack.Count : 1);
	}
}

// ---- Built-in layout ----

UYogItemContainerWidget* UYogTradeWidget::MakeGrid(float SlotSize)
{
	UClass* GridClass = GridWidgetClass ? GridWidgetClass.Get() : UYogItemContainerWidget::StaticClass();
	UYogItemContainerWidget* Grid = CreateWidget<UYogItemContainerWidget>(this, GridClass);
	if (Grid)
	{
		Grid->SlotSize = SlotSize;
	}
	return Grid;
}

UTextBlock* UYogTradeWidget::MakeText(const FText& Text, const FLinearColor& Color, int32 FontSize, bool bBold)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetColorAndOpacity(FSlateColor(Color));
	Label->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FontSize));
	return Label;
}

UTextBlock* UYogTradeWidget::AddLabel(UVerticalBox* Box, const FText& Text, const FLinearColor& Color, int32 FontSize)
{
	UTextBlock* Label = MakeText(Text, Color, FontSize);
	Label->SetAutoWrapText(true);
	Label->SetWrapTextAt(Trade_PanelWidth - 60.f);
	if (UVerticalBoxSlot* RowSlot = Box->AddChildToVerticalBox(Label))
	{
		RowSlot->SetPadding(FMargin(0.f, 2.f));
	}
	return Label;
}

UButton* UYogTradeWidget::MakeButton(const FText& Caption, TFunction<void()> Callback, TArray<TObjectPtr<UYogUiClickProxy>>& Store)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(Trade_ButtonFill);
	Button->SetContent(MakeText(Caption, Trade_Text, 12));

	UYogUiClickProxy* Proxy = NewObject<UYogUiClickProxy>(this);
	Proxy->Callback = MoveTemp(Callback);
	Button->OnClicked.AddDynamic(Proxy, &UYogUiClickProxy::HandleClicked);
	Store.Add(Proxy);
	return Button;
}

USizeBox* UYogTradeWidget::MakePanel(float MinWidth, const FLinearColor& Fill, const FLinearColor& Outline,
	UTextBlock*& OutTitle, UTextBlock*& OutTag, UVerticalBox*& OutBody)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetMinDesiredWidth(MinWidth);

	UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Frame->SetBrush(Trade_RoundedBrush(Fill, Outline, 6.f));
	Frame->SetPadding(FMargin(0.f));
	Size->SetContent(Frame);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Frame->SetContent(Column);

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* HeaderSlot = Column->AddChildToVerticalBox(Header))
	{
		HeaderSlot->SetPadding(FMargin(18.f, 12.f));
	}

	OutTitle = MakeText(FText::GetEmpty(), Trade_Text, 16, true);
	if (UHorizontalBoxSlot* TitleSlot = Header->AddChildToHorizontalBox(OutTitle))
	{
		TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TitleSlot->SetVerticalAlignment(VAlign_Center);
	}

	UBorder* TagFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	TagFrame->SetBrush(Trade_RoundedBrush(Trade_TagFill, FLinearColor::Transparent, 4.f));
	TagFrame->SetPadding(FMargin(8.f, 3.f));
	OutTag = MakeText(FText::GetEmpty(), Trade_Dim, 11);
	TagFrame->SetContent(OutTag);
	if (UHorizontalBoxSlot* TagSlot = Header->AddChildToHorizontalBox(TagFrame))
	{
		TagSlot->SetVerticalAlignment(VAlign_Center);
	}

	USizeBox* Separator = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Separator->SetHeightOverride(1.f);
	UBorder* SeparatorLine = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	SeparatorLine->SetBrushColor(Outline);
	Separator->SetContent(SeparatorLine);
	Column->AddChildToVerticalBox(Separator);

	OutBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UVerticalBoxSlot* BodySlot = Column->AddChildToVerticalBox(OutBody))
	{
		BodySlot->SetPadding(FMargin(14.f, 12.f));
	}
	return Size;
}

USizeBox* UYogTradeWidget::BuildOfferPanel(bool bYours)
{
	FYogTradeOfferView& View = bYours ? YourView : TheirView;
	const FLinearColor Accent = bYours ? Trade_Blue : Trade_Green;
	const TWeakObjectPtr<UYogTradeWidget> WeakThis(this);

	UTextBlock* Title = nullptr;
	UTextBlock* Tag = nullptr;
	UVerticalBox* Body = nullptr;
	USizeBox* Panel = MakePanel(Trade_PanelWidth, bYours ? Trade_YourFill : Trade_TheirFill, bYours ? Trade_YourLine : Trade_TheirLine,
		Title, Tag, Body);
	Title->SetText(bYours ? LOCTEXT("YourOffer", "YOUR OFFER") : LOCTEXT("TheirOffer", "THEIR OFFER"));
	Title->SetColorAndOpacity(FSlateColor(Accent));
	View.TagLabel = Tag;

	View.Grid = MakeGrid(Trade_GridSlotSize);
	if (View.Grid)
	{
		if (UVerticalBoxSlot* GridSlot = Body->AddChildToVerticalBox(View.Grid))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

	// Gold: a coin, a label and a stepper.
	UHorizontalBox* GoldRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* GoldSlot = Body->AddChildToVerticalBox(GoldRow))
	{
		GoldSlot->SetPadding(FMargin(4.f, 12.f, 4.f, 4.f));
	}

	USizeBox* CoinSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	CoinSize->SetWidthOverride(30.f);
	CoinSize->SetHeightOverride(30.f);
	UBorder* Coin = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Coin->SetBrush(Trade_RoundedBrush(Trade_CoinFill, Trade_CoinLine, 15.f));
	CoinSize->SetContent(Coin);
	if (UHorizontalBoxSlot* CoinSlot = GoldRow->AddChildToHorizontalBox(CoinSize))
	{
		CoinSlot->SetVerticalAlignment(VAlign_Center);
		CoinSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
	}

	UVerticalBox* GoldColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GoldRow->AddChildToHorizontalBox(GoldColumn);
	GoldColumn->AddChildToVerticalBox(MakeText(bYours ? LOCTEXT("YouAddGold", "YOU ADD GOLD") : LOCTEXT("TheyAddGold", "THEY ADD GOLD"), Trade_Dim, 10));

	UHorizontalBox* Stepper = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	GoldColumn->AddChildToVerticalBox(Stepper);

	const auto AddStep = [this, &Stepper, WeakThis, bYours](const FText& Caption, int32 Delta)
	{
		UButton* Step = MakeButton(Caption,
			[WeakThis, bYours, Delta]()
			{
				const UYogTradeWidget* Widget = WeakThis.Get();
				UYogTradeComponent* Trade = Widget ? Widget->Trader.Get() : nullptr;
				if (!Trade)
				{
					return;
				}
				if (bYours)
				{
					Trade->SetYourGold(Trade->GetYourGold() + Delta);
				}
				else
				{
					Trade->SetTheirGold(Trade->GetTheirGold() + Delta);
				}
			}, ButtonProxies);
		Stepper->AddChildToHorizontalBox(Step);
	};

	AddStep(LOCTEXT("StepMinus10", "-10"), -10);
	AddStep(LOCTEXT("StepMinus1", "-"), -1);

	View.GoldSpin = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass());
	View.GoldSpin->SetMinValue(0.f);
	View.GoldSpin->SetMaxValue(0.f);
	View.GoldSpin->SetDelta(1.f);
	View.GoldSpin->SetMinFractionalDigits(0);
	View.GoldSpin->SetMaxFractionalDigits(0);
	View.GoldSpin->SetEnableSlider(false);
	View.GoldSpin->SetJustification(ETextJustify::Center);
	View.GoldSpin->SetMinDesiredWidth(80.f);
	if (bYours)
	{
		View.GoldSpin->OnValueCommitted.AddDynamic(this, &UYogTradeWidget::HandleYourGoldCommitted);
	}
	else
	{
		View.GoldSpin->OnValueCommitted.AddDynamic(this, &UYogTradeWidget::HandleTheirGoldCommitted);
	}
	Stepper->AddChildToHorizontalBox(View.GoldSpin);

	AddStep(LOCTEXT("StepPlus1", "+"), 1);
	AddStep(LOCTEXT("StepPlus10", "+10"), 10);

	// Total value.
	UHorizontalBox* TotalRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TotalSlot = Body->AddChildToVerticalBox(TotalRow))
	{
		TotalSlot->SetPadding(FMargin(4.f, 10.f, 4.f, 4.f));
	}
	if (UHorizontalBoxSlot* TotalNameSlot = TotalRow->AddChildToHorizontalBox(MakeText(LOCTEXT("TotalValue", "TOTAL VALUE"), Trade_Dim, 12)))
	{
		TotalNameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TotalNameSlot->SetVerticalAlignment(VAlign_Center);
	}
	View.TotalLabel = MakeText(FText::GetEmpty(), Trade_Text, 20, true);
	TotalRow->AddChildToHorizontalBox(View.TotalLabel);

	// Shelf: what this side could still add.
	UVerticalBox* ShelfSection = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UVerticalBoxSlot* ShelfSlot = Body->AddChildToVerticalBox(ShelfSection))
	{
		ShelfSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}
	AddLabel(ShelfSection, bYours ? LOCTEXT("YourShelf", "From your bag  (click to add 1)") : LOCTEXT("TheirShelf", "From their goods  (click to add 1)"),
		Trade_Dim, 10);
	View.ShelfBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ShelfSection->AddChildToVerticalBox(View.ShelfBox);
	return Panel;
}

void UYogTradeWidget::BuildFallbackLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TradeRoot"));
	WidgetTree->RootWidget = Canvas;

	// One solid backing under every grid, so a stack released in a gap counts as dropped on the UI
	// (kept) rather than on the world (thrown on the ground).
	UBorder* Backing = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TradeBacking"));
	Backing->SetBrush(Trade_RoundedBrush(Trade_BackFill, Trade_Line, 10.f));
	Backing->SetPadding(FMargin(20.f));
	Backing->SetVisibility(ESlateVisibility::Visible);
	if (UCanvasPanelSlot* BackingSlot = Canvas->AddChildToCanvas(Backing))
	{
		BackingSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		BackingSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		BackingSlot->SetPosition(FVector2D::ZeroVector);
		BackingSlot->SetAutoSize(true);
	}

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TradeContent"));
	Backing->SetContent(Content);

	TitleLabel = MakeText(LOCTEXT("DefaultTitle", "Trade"), Trade_Gold, 22, true);
	if (UVerticalBoxSlot* TitleSlot = Content->AddChildToVerticalBox(TitleLabel))
	{
		TitleSlot->SetPadding(FMargin(4.f, 0.f, 0.f, 14.f));
	}

	// The two offers, with the deal verdict between them.
	UHorizontalBox* Offers = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TradeOffers"));
	Content->AddChildToVerticalBox(Offers);

	if (UHorizontalBoxSlot* YourSlot = Offers->AddChildToHorizontalBox(BuildOfferPanel(true)))
	{
		YourSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		YourSlot->SetVerticalAlignment(VAlign_Top);
	}

	USizeBox* SwapSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SwapSize->SetWidthOverride(Trade_SwapSize);
	SwapSize->SetHeightOverride(Trade_SwapSize);
	SwapFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	SwapFrame->SetBrush(Trade_RoundedBrush(Trade_ActionFill, Trade_Dim, Trade_SwapSize * 0.5f));
	SwapFrame->SetHorizontalAlignment(HAlign_Center);
	SwapFrame->SetVerticalAlignment(VAlign_Center);
	SwapLabel = MakeText(LOCTEXT("SwapGlyph", "<>"), Trade_Dim, 20, true);
	SwapFrame->SetContent(SwapLabel);
	SwapSize->SetContent(SwapFrame);
	if (UHorizontalBoxSlot* SwapSlot = Offers->AddChildToHorizontalBox(SwapSize))
	{
		SwapSlot->SetVerticalAlignment(VAlign_Center);
		SwapSlot->SetPadding(FMargin(14.f, 0.f));
	}

	if (UHorizontalBoxSlot* TheirSlot = Offers->AddChildToHorizontalBox(BuildOfferPanel(false)))
	{
		TheirSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TheirSlot->SetVerticalAlignment(VAlign_Top);
	}

	// Below: what changes hands, then the verdict and the buttons.
	UHorizontalBox* Bottom = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TradeBottom"));
	if (UVerticalBoxSlot* BottomSlot = Content->AddChildToVerticalBox(Bottom))
	{
		BottomSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
	}

	USizeBox* SummarySize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SummarySize->SetMinDesiredWidth(Trade_PanelWidth);
	UBorder* SummaryFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	SummaryFrame->SetBrush(Trade_RoundedBrush(Trade_ActionFill, Trade_Line, 6.f));
	SummaryFrame->SetPadding(FMargin(16.f, 12.f));
	SummarySize->SetContent(SummaryFrame);
	UHorizontalBox* SummaryRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	SummaryFrame->SetContent(SummaryRow);
	if (UHorizontalBoxSlot* SummarySlot = Bottom->AddChildToHorizontalBox(SummarySize))
	{
		SummarySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SummarySlot->SetVerticalAlignment(VAlign_Fill);
	}

	UVerticalBox* ReceiveColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ReceiveColumn->AddChildToVerticalBox(MakeText(LOCTEXT("YouReceive", "YOU WILL RECEIVE"), Trade_Green, 13, true));
	ReceiveLinesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ReceiveColumn->AddChildToVerticalBox(ReceiveLinesBox);
	if (UHorizontalBoxSlot* ReceiveSlot = SummaryRow->AddChildToHorizontalBox(ReceiveColumn))
	{
		ReceiveSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UVerticalBox* GiveColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GiveColumn->AddChildToVerticalBox(MakeText(LOCTEXT("YouGive", "YOU WILL GIVE"), Trade_Red, 13, true));
	GiveLinesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GiveColumn->AddChildToVerticalBox(GiveLinesBox);
	if (UHorizontalBoxSlot* GiveSlot = SummaryRow->AddChildToHorizontalBox(GiveColumn))
	{
		GiveSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		GiveSlot->SetPadding(FMargin(16.f, 0.f, 0.f, 0.f));
	}

	// Keeps the two bottom boxes aligned with the two offer panels above them.
	USizeBox* BottomGap = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BottomGap->SetWidthOverride(Trade_SwapSize + 28.f);
	Bottom->AddChildToHorizontalBox(BottomGap);

	USizeBox* ActionSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ActionSize->SetMinDesiredWidth(Trade_PanelWidth);
	UBorder* ActionFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ActionFrame->SetBrush(Trade_RoundedBrush(Trade_ActionFill, Trade_Line, 6.f));
	ActionFrame->SetPadding(FMargin(16.f, 12.f));
	ActionSize->SetContent(ActionFrame);
	UVerticalBox* ActionColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ActionFrame->SetContent(ActionColumn);
	if (UHorizontalBoxSlot* ActionSlot = Bottom->AddChildToHorizontalBox(ActionSize))
	{
		ActionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ActionSlot->SetVerticalAlignment(VAlign_Fill);
	}

	VerdictLabel = MakeText(FText::GetEmpty(), Trade_Dim, 12);
	VerdictLabel->SetAutoWrapText(true);
	VerdictLabel->SetWrapTextAt(Trade_PanelWidth - 70.f);
	if (UVerticalBoxSlot* VerdictSlot = ActionColumn->AddChildToVerticalBox(VerdictLabel))
	{
		VerdictSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	}

	UHorizontalBox* ButtonRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TradeButtons"));
	ActionColumn->AddChildToVerticalBox(ButtonRow);

	const TWeakObjectPtr<UYogTradeWidget> WeakThis(this);
	UButton* CancelButton = MakeButton(LOCTEXT("Cancel", "CANCEL"),
		[WeakThis]()
		{
			if (UYogTradeWidget* Widget = WeakThis.Get())
			{
				Widget->ClosePanel();
			}
		}, ButtonProxies);
	ConfirmButton = MakeButton(LOCTEXT("Confirm", "CONFIRM TRADE"),
		[WeakThis]()
		{
			if (UYogTradeWidget* Widget = WeakThis.Get())
			{
				Widget->ConfirmDeal();
			}
		}, ButtonProxies);
	ConfirmButton->SetBackgroundColor(Trade_ConfirmFill);
	if (UTextBlock* ConfirmLabel = Cast<UTextBlock>(ConfirmButton->GetContent()))
	{
		ConfirmLabel->SetColorAndOpacity(FSlateColor(Trade_ConfirmText));
		ConfirmLabel->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 13));
	}
	if (UHorizontalBoxSlot* CancelSlot = ButtonRow->AddChildToHorizontalBox(CancelButton))
	{
		CancelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CancelSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		CancelSlot->SetHorizontalAlignment(HAlign_Fill);
	}
	if (UHorizontalBoxSlot* ConfirmSlot = ButtonRow->AddChildToHorizontalBox(ConfirmButton))
	{
		ConfirmSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ConfirmSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	AddLabel(ActionColumn, LOCTEXT("FinalNote", "Trade is final and cannot be undone."), Trade_Dim, 10);

	bFallbackLayout = true;
}

void UYogTradeWidget::RebuildShelf(bool bYours)
{
	FYogTradeOfferView& View = bYours ? YourView : TheirView;
	const UYogTradeComponent* Owner = Trader.Get();
	if (!View.ShelfBox || !WidgetTree || !Owner)
	{
		return;
	}
	View.ShelfBox->ClearChildren();

	TArray<FTrade_ShelfEntry> Entries;
	if (bYours)
	{
		// Items you already put on the table left the bag, so the bag count is what is still free to add.
		Trade_AddStacks(Entries, UYogItemBackpackComponent::GetPlayerBackpack(this));
		for (FTrade_ShelfEntry& Entry : Entries)
		{
			Entry.Price = Owner->GetSellPrice(Entry.Item);
			Entry.bEnabled = Owner->AllowedItems.IsEmpty() || Owner->AllowedItems.Contains(Entry.Item);
		}
	}
	else
	{
		Trade_AddStacks(Entries, Owner);
		for (const FYogTradePrice& Price : Owner->PriceList)
		{
			if (!Price.bUnlimitedStock)
			{
				continue;
			}
			FTrade_ShelfEntry* Existing = Entries.FindByPredicate([&Price](const FTrade_ShelfEntry& Entry) { return Entry.Item == Price.Item; });
			if (!Existing)
			{
				Existing = &Entries.AddDefaulted_GetRef();
				Existing->Item = Price.Item;
			}
			Existing->Available = -1;
		}
		for (FTrade_ShelfEntry& Entry : Entries)
		{
			if (Entry.Available >= 0)
			{
				Entry.Available -= Owner->GetReceiveCount(Entry.Item);
			}
			Entry.Price = Owner->GetBuyPrice(Entry.Item);
			Entry.bEnabled = Entry.Price > 0 || Owner->bUnpricedItemsFree;
		}
	}

	const TWeakObjectPtr<UYogTradeWidget> WeakThis(this);
	const TWeakObjectPtr<UYogTradeComponent> WeakOwner = Trader;
	bool bAny = false;
	for (const FTrade_ShelfEntry& Entry : Entries)
	{
		if (Entry.Available == 0)
		{
			continue;
		}
		bAny = true;

		const FName Item = Entry.Item;
		const int32 Available = Entry.Available;
		const auto MakeAdd = [WeakThis, WeakOwner, bYours, Item](int32 Count)
		{
			return [WeakThis, WeakOwner, bYours, Item, Count]()
			{
				UYogTradeWidget* Widget = WeakThis.Get();
				UYogTradeComponent* Trade = WeakOwner.Get();
				if (!Widget || !Trade)
				{
					return;
				}
				const int32 Added = bYours ? Trade->AddToSend(Item, Count) : Trade->AddToReceive(Item, Count);
				if (Added <= 0)
				{
					Widget->LastStatus = UYogTradeComponent::DescribeResult(EYogTradeResult::OfferFull);
					Widget->Refresh();
				}
			};
		};

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* RowSlot = View.ShelfBox->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(0.f, 2.f));
		}

		const FText Caption = Available < 0
			? FText::Format(LOCTEXT("ShelfUnlimited", "{0}  (unlimited)"), Trade_ItemName(this, Item))
			: FText::Format(LOCTEXT("ShelfCount", "{0}  x{1}"), Trade_ItemName(this, Item), FText::AsNumber(Available));
		UButton* Chip = MakeButton(Caption, MakeAdd(1), ShelfProxies);
		Chip->SetIsEnabled(Entry.bEnabled);
		if (UHorizontalBoxSlot* ChipSlot = Row->AddChildToHorizontalBox(Chip))
		{
			ChipSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ChipSlot->SetHorizontalAlignment(HAlign_Fill);
		}

		FText PriceText;
		if (!Entry.bEnabled)
		{
			PriceText = bYours ? LOCTEXT("NotAccepted", "not accepted") : LOCTEXT("NotForSale", "not for sale");
		}
		else if (Entry.Price > 0)
		{
			PriceText = FText::Format(LOCTEXT("ShelfPrice", "{0} Gold"), FText::AsNumber(Entry.Price));
		}
		else
		{
			PriceText = bYours ? LOCTEXT("PriceGift", "gift") : LOCTEXT("PriceFree", "free");
		}
		if (UHorizontalBoxSlot* PriceSlot = Row->AddChildToHorizontalBox(MakeText(PriceText, Trade_Gold, 11)))
		{
			PriceSlot->SetVerticalAlignment(VAlign_Center);
			PriceSlot->SetPadding(FMargin(8.f, 0.f));
		}

		if (Available > 1 && Entry.bEnabled)
		{
			Row->AddChildToHorizontalBox(MakeButton(LOCTEXT("ShelfAll", "All"), MakeAdd(Available), ShelfProxies));
		}
	}

	if (!bAny)
	{
		AddLabel(View.ShelfBox, bYours ? LOCTEXT("YourShelfEmpty", "Nothing left to offer.") : LOCTEXT("TheirShelfEmpty", "Nothing left to take."),
			Trade_Dim, 11);
	}
}

void UYogTradeWidget::RebuildSummary(const FYogTradeDeal& Deal)
{
	if (!ReceiveLinesBox || !GiveLinesBox || !WidgetTree)
	{
		return;
	}
	ReceiveLinesBox->ClearChildren();
	GiveLinesBox->ClearChildren();

	const auto Fill = [this](UVerticalBox* Box, const TArray<FYogItemAmount>& Lines, int32 GoldAmount)
	{
		for (const FYogItemAmount& Line : Lines)
		{
			AddLabel(Box, FText::Format(LOCTEXT("SummaryLine", "{0} x{1}"), Trade_ItemName(this, Line.Item), FText::AsNumber(Line.Count)), Trade_Text, 12);
		}
		if (GoldAmount > 0)
		{
			AddLabel(Box, FText::Format(LOCTEXT("SummaryGold", "{0} Gold"), FText::AsNumber(GoldAmount)), Trade_Gold, 12);
		}
		if (Lines.IsEmpty() && GoldAmount <= 0)
		{
			AddLabel(Box, LOCTEXT("SummaryNone", "-"), Trade_Dim, 12);
		}
	};
	Fill(ReceiveLinesBox, Deal.Receive, Deal.TheirGold);
	Fill(GiveLinesBox, Deal.Send, Deal.YourGold);
}

void UYogTradeWidget::RebuildDeal(const FYogTradeDeal& Deal, int32 PlayerGold)
{
	const UYogTradeComponent* Owner = Trader.Get();
	if (!Owner || !WidgetTree)
	{
		return;
	}

	if (YourView.TagLabel)
	{
		YourView.TagLabel->SetText(FText::Format(LOCTEXT("YourGoldTag", "Gold {0}"), FText::AsNumber(PlayerGold)));
	}
	if (TheirView.TagLabel)
	{
		TheirView.TagLabel->SetText(Owner->GetBudget() >= 0
			? FText::Format(LOCTEXT("TheirCashTag", "Cash {0}"), FText::AsNumber(Owner->GetBudget()))
			: LOCTEXT("TheirOpenTag", "Open"));
	}
	if (YourView.TotalLabel)
	{
		YourView.TotalLabel->SetText(FText::Format(LOCTEXT("TotalGold", "{0} Gold"), FText::AsNumber(Deal.YourTotal)));
	}
	if (TheirView.TotalLabel)
	{
		TheirView.TotalLabel->SetText(FText::Format(LOCTEXT("TotalGold", "{0} Gold"), FText::AsNumber(Deal.TheirTotal)));
	}

	bSyncingGold = true;
	if (YourView.GoldSpin)
	{
		YourView.GoldSpin->SetMaxValue(static_cast<float>(Owner->GetMaxYourGold()));
		YourView.GoldSpin->SetValue(static_cast<float>(Deal.YourGold));
	}
	if (TheirView.GoldSpin)
	{
		TheirView.GoldSpin->SetMaxValue(static_cast<float>(Owner->GetMaxTheirGold()));
		TheirView.GoldSpin->SetValue(static_cast<float>(Deal.TheirGold));
	}
	bSyncingGold = false;

	RebuildShelf(true);
	RebuildShelf(false);
	RebuildSummary(Deal);

	// The verdict: one comparison of the two totals.
	FText Verdict = FText::GetEmpty();
	FLinearColor VerdictColor = Trade_Dim;
	FLinearColor SwapColor = Trade_Dim;
	if (!LastStatus.IsEmpty())
	{
		Verdict = LastStatus;
		VerdictColor = Trade_Text;
	}
	else if (Deal.Result == EYogTradeResult::EmptyDeal)
	{
		Verdict = LOCTEXT("VerdictEmpty", "Add items or Gold to start a deal.");
	}
	else if (Deal.Result == EYogTradeResult::OfferTooLow)
	{
		Verdict = FText::Format(LOCTEXT("VerdictShort", "Your offer is short by {0} Gold."), FText::AsNumber(-Deal.Surplus));
		VerdictColor = Trade_Red;
		SwapColor = Trade_Red;
	}
	else if (Deal.Result == EYogTradeResult::Ok)
	{
		if (Deal.Surplus > 0)
		{
			Verdict = FText::Format(LOCTEXT("VerdictGift", "Your offer is worth {0} Gold more than theirs. The extra is a gift."), FText::AsNumber(Deal.Surplus));
			VerdictColor = Trade_Gold;
			SwapColor = Trade_Gold;
		}
		else
		{
			Verdict = LOCTEXT("VerdictEven", "Both offers are worth the same. Ready to trade.");
			VerdictColor = Trade_Green;
			SwapColor = Trade_Green;
		}
	}
	else
	{
		Verdict = UYogTradeComponent::DescribeResult(Deal.Result);
		VerdictColor = Trade_Red;
		SwapColor = Trade_Red;
	}

	if (VerdictLabel)
	{
		VerdictLabel->SetText(Verdict);
		VerdictLabel->SetColorAndOpacity(FSlateColor(VerdictColor));
	}
	if (SwapFrame)
	{
		SwapFrame->SetBrush(Trade_RoundedBrush(Trade_ActionFill, SwapColor, Trade_SwapSize * 0.5f));
	}
	if (SwapLabel)
	{
		SwapLabel->SetColorAndOpacity(FSlateColor(SwapColor));
	}
	if (ConfirmButton)
	{
		ConfirmButton->SetIsEnabled(Deal.Result == EYogTradeResult::Ok);
	}
}

#undef LOCTEXT_NAMESPACE
