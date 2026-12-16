#include "UI/YogTradeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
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

static constexpr float Trade_TradeSlotSize = 40.f;
static constexpr float Trade_BagSlotSize = 30.f;
static constexpr float Trade_SummaryWidth = 330.f;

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
	if (StockGrid)
	{
		StockGrid->SetSlotActivatedHandler(FYogSlotActivatedDelegate::CreateUObject(this, &UYogTradeWidget::HandleStockClicked));
		StockGrid->SetContainer(InTrader);
		StockGrid->SetTitle(LOCTEXT("StockTitle", "Their goods"));
		StockGrid->SetHint(LOCTEXT("StockHint", "Click: add 1 to your order  |  Shift+click: add all  |  Right-click: take 1 back"));
	}
	if (SendGrid)
	{
		SendGrid->SetContainer(InTrader->GetSendGrid());
		SendGrid->SetTitle(LOCTEXT("SendTitle", "Your offer"));
		SendGrid->SetHint(LOCTEXT("SendHint", "Drag items here from your bag to send them"));
	}
	if (BagGrid)
	{
		BagGrid->SetContainer(UYogItemBackpackComponent::GetPlayerBackpack(this));
		BagGrid->SetTitle(LOCTEXT("BagTitle", "Your bag"));
		BagGrid->SetHint(FText::GetEmpty());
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

void UYogTradeWidget::HandleTradeChanged()
{
	LastStatus = FText::GetEmpty();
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
		RebuildSummary(Deal, Gold);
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
		Owner->ClearReceive();
	}
}

void UYogTradeWidget::ClosePanel()
{
	if (UYogTradeComponent* Owner = Trader.Get())
	{
		Owner->CloseTrade();
	}
}

void UYogTradeWidget::HandleStockClicked(UYogItemContainerComponent* Container, int32 SlotIndex, FKey Button, bool bShift)
{
	UYogTradeComponent* Owner = Trader.Get();
	if (!Owner || !Container)
	{
		return;
	}
	const FYogItemStack Stack = Container->GetSlot(SlotIndex);
	if (Stack.IsEmpty())
	{
		return;
	}

	if (Button == EKeys::LeftMouseButton)
	{
		const int32 Added = Owner->AddToReceive(Stack.Item, bShift ? Stack.Count : 1);
		if (Added <= 0)
		{
			LastStatus = UYogTradeComponent::DescribeResult(
				Owner->GetBuyPrice(Stack.Item) <= 0 && !Owner->bUnpricedItemsFree ? EYogTradeResult::NotForSale : EYogTradeResult::OutOfStock);
			Refresh();
		}
	}
	else if (Button == EKeys::RightMouseButton)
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

UTextBlock* UYogTradeWidget::AddLabel(UVerticalBox* Box, const FText& Text, const FLinearColor& Color)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetColorAndOpacity(FSlateColor(Color));
	Label->SetAutoWrapText(true);
	Label->SetWrapTextAt(Trade_SummaryWidth - 20.f);
	if (UVerticalBoxSlot* RowSlot = Box->AddChildToVerticalBox(Label))
	{
		RowSlot->SetPadding(FMargin(0.f, 2.f));
	}
	return Label;
}

UButton* UYogTradeWidget::MakeButton(const FText& Caption, TFunction<void()> Callback, bool bFixed)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Caption);

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor(0.08f, 0.08f, 0.12f, 1.f));
	Button->SetContent(Label);

	UYogUiClickProxy* Proxy = NewObject<UYogUiClickProxy>(this);
	Proxy->Callback = MoveTemp(Callback);
	Button->OnClicked.AddDynamic(Proxy, &UYogUiClickProxy::HandleClicked);
	(bFixed ? ButtonProxies : RowProxies).Add(Proxy);
	return Button;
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
	Backing->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.04f, 0.94f));
	Backing->SetPadding(FMargin(16.f));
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

	TitleLabel = AddLabel(Content, LOCTEXT("DefaultTitle", "Trade"), FLinearColor(1.f, 0.85f, 0.45f, 1.f));
	TitleLabel->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 16));
	GoldLabel = AddLabel(Content, FText::GetEmpty(), FLinearColor(1.f, 0.85f, 0.45f, 1.f));

	UHorizontalBox* TopRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TradeTopRow"));
	if (UVerticalBoxSlot* TopSlot = Content->AddChildToVerticalBox(TopRow))
	{
		TopSlot->SetPadding(FMargin(0.f, 6.f));
	}

	StockGrid = MakeGrid(Trade_TradeSlotSize);
	if (StockGrid)
	{
		if (UHorizontalBoxSlot* StockSlot = TopRow->AddChildToHorizontalBox(StockGrid))
		{
			StockSlot->SetVerticalAlignment(VAlign_Top);
			StockSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
	}
	SendGrid = MakeGrid(Trade_TradeSlotSize);
	if (SendGrid)
	{
		if (UHorizontalBoxSlot* SendSlot = TopRow->AddChildToHorizontalBox(SendGrid))
		{
			SendSlot->SetVerticalAlignment(VAlign_Top);
			SendSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
	}

	USizeBox* SummarySize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("TradeSummarySize"));
	SummarySize->SetMinDesiredWidth(Trade_SummaryWidth);
	SummaryBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TradeSummary"));
	SummarySize->SetContent(SummaryBox);
	if (UHorizontalBoxSlot* SummarySlot = TopRow->AddChildToHorizontalBox(SummarySize))
	{
		SummarySlot->SetVerticalAlignment(VAlign_Top);
	}

	BagGrid = MakeGrid(Trade_BagSlotSize);
	if (BagGrid)
	{
		if (UVerticalBoxSlot* BagSlot = Content->AddChildToVerticalBox(BagGrid))
		{
			BagSlot->SetHorizontalAlignment(HAlign_Left);
		}
	}

	UHorizontalBox* ButtonRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TradeButtons"));
	if (UVerticalBoxSlot* ButtonRowSlot = Content->AddChildToVerticalBox(ButtonRow))
	{
		ButtonRowSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	}

	const TWeakObjectPtr<UYogTradeWidget> WeakThis(this);
	ConfirmButton = MakeButton(LOCTEXT("Confirm", "Confirm deal"),
		[WeakThis]()
		{
			if (UYogTradeWidget* Widget = WeakThis.Get())
			{
				Widget->ConfirmDeal();
			}
		}, true);
	UButton* ClearButton = MakeButton(LOCTEXT("ClearOrder", "Clear order"),
		[WeakThis]()
		{
			if (UYogTradeWidget* Widget = WeakThis.Get())
			{
				Widget->ClearOrder();
			}
		}, true);
	UButton* CloseButton = MakeButton(LOCTEXT("Close", "Cancel and close"),
		[WeakThis]()
		{
			if (UYogTradeWidget* Widget = WeakThis.Get())
			{
				Widget->ClosePanel();
			}
		}, true);
	for (UButton* Button : { ConfirmButton.Get(), ClearButton, CloseButton })
	{
		if (UHorizontalBoxSlot* ButtonSlot = ButtonRow->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
	}

	bFallbackLayout = true;
}

void UYogTradeWidget::RebuildSummary(const FYogTradeDeal& Deal, int32 PlayerGold)
{
	if (!SummaryBox || !WidgetTree)
	{
		return;
	}
	const UYogTradeComponent* Owner = Trader.Get();
	if (!Owner)
	{
		return;
	}

	SummaryBox->ClearChildren();
	RowProxies.Reset();

	const FLinearColor Gold(1.f, 0.85f, 0.45f, 1.f);
	const FLinearColor Grey(0.7f, 0.7f, 0.72f, 1.f);
	const FLinearColor White(0.95f, 0.95f, 0.95f, 1.f);
	const FLinearColor Warn(1.f, 0.55f, 0.45f, 1.f);
	const TWeakObjectPtr<UYogTradeWidget> WeakThis(this);
	const TWeakObjectPtr<UYogTradeComponent> WeakOwner = Trader;

	if (GoldLabel)
	{
		FText GoldText = FText::Format(LOCTEXT("PlayerGold", "Your Gold: {0}"), FText::AsNumber(PlayerGold));
		if (Owner->GetBudget() >= 0)
		{
			GoldText = FText::Format(LOCTEXT("GoldAndCash", "{0}     Their cash: {1}"), GoldText, FText::AsNumber(Owner->GetBudget()));
		}
		GoldLabel->SetText(GoldText);
	}

	// Price list, with a +1 button so unlimited-stock rows (which have no cell in the grid) can be ordered too.
	if (!Owner->PriceList.IsEmpty())
	{
		AddLabel(SummaryBox, LOCTEXT("PricesHeader", "Prices"), Gold);
		for (const FYogTradePrice& Price : Owner->PriceList)
		{
			const FName Item = Price.Item;
			const int32 Stock = Owner->GetStock(Item);
			FText Line = Trade_ItemName(this, Item);
			if (Price.BuyPrice > 0)
			{
				const FText StockText = Stock < 0 ? LOCTEXT("StockUnlimited", "unlimited") : FText::AsNumber(Stock);
				Line = FText::Format(LOCTEXT("PriceBuy", "{0}   you pay {1}  (stock {2})"), Line, FText::AsNumber(Price.BuyPrice), StockText);
			}
			if (Price.SellPrice > 0)
			{
				Line = FText::Format(LOCTEXT("PriceSell", "{0}   they pay {1}"), Line, FText::AsNumber(Price.SellPrice));
			}

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			SummaryBox->AddChildToVerticalBox(Row);
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(Line);
			Label->SetColorAndOpacity(FSlateColor(Grey));
			Label->SetAutoWrapText(true);
			Label->SetWrapTextAt(Trade_SummaryWidth - 70.f);
			if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
			{
				LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				LabelSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (Price.BuyPrice > 0)
			{
				UButton* AddButton = MakeButton(LOCTEXT("Add1", "+1"),
					[WeakThis, WeakOwner, Item]()
					{
						UYogTradeWidget* Widget = WeakThis.Get();
						UYogTradeComponent* Trade = WeakOwner.Get();
						if (Widget && Trade && Trade->AddToReceive(Item, 1) <= 0)
						{
							Widget->LastStatus = UYogTradeComponent::DescribeResult(EYogTradeResult::OutOfStock);
							Widget->Refresh();
						}
					}, false);
				if (UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(AddButton))
				{
					ButtonSlot->SetPadding(FMargin(4.f, 0.f));
				}
			}
		}
	}

	AddLabel(SummaryBox, LOCTEXT("ReceiveHeader", "You receive"), Gold);
	if (Deal.Receive.IsEmpty())
	{
		AddLabel(SummaryBox, LOCTEXT("None", "(nothing)"), Grey);
	}
	for (const FYogItemAmount& Line : Deal.Receive)
	{
		const FName Item = Line.Item;
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		SummaryBox->AddChildToVerticalBox(Row);

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FText::Format(LOCTEXT("ReceiveLine", "{0} x{1}  =  {2} Gold"),
			Trade_ItemName(this, Item), FText::AsNumber(Line.Count),
			FText::AsNumber(static_cast<int64>(Owner->GetBuyPrice(Item)) * Line.Count)));
		Label->SetColorAndOpacity(FSlateColor(White));
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}
		UButton* RemoveButton = MakeButton(LOCTEXT("Remove1", "-1"),
			[WeakOwner, Item]()
			{
				if (UYogTradeComponent* Trade = WeakOwner.Get())
				{
					Trade->RemoveFromReceive(Item, 1);
				}
			}, false);
		if (UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(RemoveButton))
		{
			ButtonSlot->SetPadding(FMargin(4.f, 0.f));
		}
	}

	AddLabel(SummaryBox, LOCTEXT("SendHeader", "You send"), Gold);
	if (Deal.Send.IsEmpty())
	{
		AddLabel(SummaryBox, LOCTEXT("None", "(nothing)"), Grey);
	}
	for (const FYogItemAmount& Line : Deal.Send)
	{
		AddLabel(SummaryBox,
			FText::Format(LOCTEXT("SendLine", "{0} x{1}  =  {2} Gold"),
				Trade_ItemName(this, Line.Item), FText::AsNumber(Line.Count),
				FText::AsNumber(static_cast<int64>(Owner->GetSellPrice(Line.Item)) * Line.Count)),
			White);
	}

	FText NetText = LOCTEXT("NetEven", "Even: no Gold changes hands");
	if (Deal.Net > 0)
	{
		NetText = FText::Format(LOCTEXT("NetPay", "You pay {0} Gold"), FText::AsNumber(Deal.Net));
	}
	else if (Deal.Net < 0)
	{
		NetText = FText::Format(LOCTEXT("NetReceive", "They pay you {0} Gold"), FText::AsNumber(-Deal.Net));
	}
	AddLabel(SummaryBox, NetText, Gold);

	if (!LastStatus.IsEmpty())
	{
		AddLabel(SummaryBox, LastStatus, White);
	}
	else if (Deal.Result != EYogTradeResult::Ok && Deal.Result != EYogTradeResult::EmptyDeal)
	{
		AddLabel(SummaryBox, UYogTradeComponent::DescribeResult(Deal.Result), Warn);
	}

	if (ConfirmButton)
	{
		ConfirmButton->SetIsEnabled(Deal.Result == EYogTradeResult::Ok);
	}
}

#undef LOCTEXT_NAMESPACE
