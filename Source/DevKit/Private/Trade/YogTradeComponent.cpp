#include "Trade/YogTradeComponent.h"

#include "Character/PlayerCharacterBase.h"
#include "Character/YogPlayerControllerBase.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/YogGroundItemSubsystem.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Smuggling/YogConversationSubsystem.h"
#include "System/YogRunEconomySubsystem.h"
#include "UI/YogTradeWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogTrade, Log, All);

static constexpr int32 YogTrade_WidgetZOrder = 25;

static UYogRunEconomySubsystem* YogTrade_GetEconomy(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UYogRunEconomySubsystem>() : nullptr;
}

static void YogTrade_AddAmount(TArray<FYogItemAmount>& List, FName Item, int32 Count)
{
	if (Item.IsNone() || Count <= 0)
	{
		return;
	}
	if (FYogItemAmount* Existing = List.FindByPredicate([Item](const FYogItemAmount& Entry) { return Entry.Item == Item; }))
	{
		Existing->Count += Count;
		return;
	}
	FYogItemAmount& Entry = List.AddDefaulted_GetRef();
	Entry.Item = Item;
	Entry.Count = Count;
}

static int32 YogTrade_ClampValue(int64 Value)
{
	return static_cast<int32>(FMath::Clamp<int64>(Value, MIN_int32, MAX_int32));
}

UYogTradeComponent::UYogTradeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	Columns = 6;
	Rows = 4;
	// The stock is changed by deals only; the player never drops items straight into it.
	bPlayerCanInsert = false;
	bCanDropOnGround = false;
	ConversationOptionText = NSLOCTEXT("YogTrade", "ConversationOption", "Trade");
}

UYogTradeComponent* UYogTradeComponent::FindTradeOn(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UYogTradeComponent>() : nullptr;
}

void UYogTradeComponent::BeginPlay()
{
	Super::BeginPlay();

	LiveBudget = Budget;

	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->OnConversationEvent.AddDynamic(this, &UYogTradeComponent::HandleConversationEvent);
	}
}

void UYogTradeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseTrade();
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		Conversation->OnConversationEvent.RemoveDynamic(this, &UYogTradeComponent::HandleConversationEvent);
	}
	Super::EndPlay(EndPlayReason);
}

void UYogTradeComponent::HandleConversationEvent(FName EventName, FName Npc)
{
	if (TradeEventName.IsNone() || EventName != TradeEventName)
	{
		return;
	}
	const UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this);
	if (!Conversation || Conversation->GetConversationNpcActor() != GetOwner())
	{
		return;
	}
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	OpenTrade(PC ? Cast<APlayerCharacterBase>(PC->GetPawn()) : nullptr);
}

bool UYogTradeComponent::ShouldOfferInConversation(FName NodeId) const
{
	return CanOpenTrade();
}

// ---- Prices and stock ----

const FYogTradePrice* UYogTradeComponent::FindPrice(FName Item) const
{
	return PriceList.FindByPredicate([Item](const FYogTradePrice& Price)
	{
		return Price.Item == Item;
	});
}

bool UYogTradeComponent::IsUnlimited(FName Item) const
{
	const FYogTradePrice* Price = FindPrice(Item);
	return Price && Price->bUnlimitedStock;
}

int32 UYogTradeComponent::GetStock(FName Item) const
{
	return IsUnlimited(Item) ? -1 : GetCount(Item);
}

int32 UYogTradeComponent::GetBuyPrice(FName Item) const
{
	const FYogTradePrice* Price = FindPrice(Item);
	return Price ? FMath::Max(0, Price->BuyPrice) : 0;
}

int32 UYogTradeComponent::GetSellPrice(FName Item) const
{
	const FYogTradePrice* Price = FindPrice(Item);
	return Price ? FMath::Max(0, Price->SellPrice) : 0;
}

FText UYogTradeComponent::DescribeResult(EYogTradeResult Result)
{
	switch (Result)
	{
	case EYogTradeResult::Ok:              return NSLOCTEXT("YogTrade", "Ok", "Done.");
	case EYogTradeResult::TradingDisabled: return NSLOCTEXT("YogTrade", "TradingDisabled", "Not trading right now.");
	case EYogTradeResult::EmptyDeal:       return NSLOCTEXT("YogTrade", "EmptyDeal", "Nothing to trade yet.");
	case EYogTradeResult::NotForSale:      return NSLOCTEXT("YogTrade", "NotForSale", "Not for sale.");
	case EYogTradeResult::OutOfStock:      return NSLOCTEXT("YogTrade", "OutOfStock", "Not enough stock.");
	case EYogTradeResult::NotEnoughGold:   return NSLOCTEXT("YogTrade", "NotEnoughGold", "Not enough Gold.");
	case EYogTradeResult::NoSpace:         return NSLOCTEXT("YogTrade", "NoSpace", "Your backpack is full.");
	case EYogTradeResult::TraderNoBudget:  return NSLOCTEXT("YogTrade", "TraderNoBudget", "They cannot afford that.");
	case EYogTradeResult::TraderFull:      return NSLOCTEXT("YogTrade", "TraderFull", "They have no room for that.");
	case EYogTradeResult::NoPlayer:        return NSLOCTEXT("YogTrade", "NoPlayer", "Trade is unavailable.");
	}
	return FText::GetEmpty();
}

// ---- The order ----

int32 UYogTradeComponent::GetReceiveCount(FName Item) const
{
	const FYogItemAmount* Entry = ReceiveOrder.FindByPredicate([Item](const FYogItemAmount& Line) { return Line.Item == Item; });
	return Entry ? Entry->Count : 0;
}

int32 UYogTradeComponent::AddToReceive(FName Item, int32 Count)
{
	if (!bTradingEnabled || Item.IsNone() || Count <= 0)
	{
		return 0;
	}
	if (GetBuyPrice(Item) <= 0 && !bUnpricedItemsFree)
	{
		return 0;
	}

	int32 Allowed = Count;
	const int32 Stock = GetStock(Item);
	if (Stock >= 0)
	{
		Allowed = FMath::Min(Count, Stock - GetReceiveCount(Item));
	}
	if (Allowed <= 0)
	{
		return 0;
	}

	YogTrade_AddAmount(ReceiveOrder, Item, Allowed);
	OnTradeChanged.Broadcast();
	return Allowed;
}

int32 UYogTradeComponent::RemoveFromReceive(FName Item, int32 Count)
{
	if (Count <= 0)
	{
		return 0;
	}
	const int32 Index = ReceiveOrder.IndexOfByPredicate([Item](const FYogItemAmount& Line) { return Line.Item == Item; });
	if (Index == INDEX_NONE)
	{
		return 0;
	}

	const int32 Removed = FMath::Min(Count, ReceiveOrder[Index].Count);
	ReceiveOrder[Index].Count -= Removed;
	if (ReceiveOrder[Index].Count <= 0)
	{
		ReceiveOrder.RemoveAt(Index);
	}
	OnTradeChanged.Broadcast();
	return Removed;
}

void UYogTradeComponent::ClearReceive()
{
	if (ReceiveOrder.IsEmpty())
	{
		return;
	}
	ReceiveOrder.Reset();
	OnTradeChanged.Broadcast();
}

TArray<FYogItemAmount> UYogTradeComponent::CollectSendGrid() const
{
	TArray<FYogItemAmount> Sent;
	if (!SendGrid)
	{
		return Sent;
	}
	for (int32 Index = 0; Index < SendGrid->GetSlotCount(); ++Index)
	{
		const FYogItemStack Stack = SendGrid->GetSlot(Index);
		YogTrade_AddAmount(Sent, Stack.Item, Stack.Count);
	}
	return Sent;
}

void UYogTradeComponent::HandleSendGridChanged(int32 SlotIndex)
{
	OnTradeChanged.Broadcast();
}

// ---- Deal ----

FYogTradeDeal UYogTradeComponent::EvaluateDeal() const
{
	FYogTradeDeal Deal;
	Deal.Receive = ReceiveOrder;
	Deal.Send = CollectSendGrid();

	if (!bTradingEnabled)
	{
		Deal.Result = EYogTradeResult::TradingDisabled;
		return Deal;
	}

	int64 ReceiveValue = 0;
	int64 SendValue = 0;
	for (const FYogItemAmount& Line : Deal.Receive)
	{
		const int32 Price = GetBuyPrice(Line.Item);
		if (Price <= 0 && !bUnpricedItemsFree)
		{
			Deal.Result = EYogTradeResult::NotForSale;
			return Deal;
		}
		if (!IsUnlimited(Line.Item) && GetCount(Line.Item) < Line.Count)
		{
			Deal.Result = EYogTradeResult::OutOfStock;
			return Deal;
		}
		ReceiveValue += static_cast<int64>(Price) * Line.Count;
	}
	for (const FYogItemAmount& Line : Deal.Send)
	{
		SendValue += static_cast<int64>(GetSellPrice(Line.Item)) * Line.Count;
	}
	Deal.ReceiveValue = YogTrade_ClampValue(ReceiveValue);
	Deal.SendValue = YogTrade_ClampValue(SendValue);
	Deal.Net = YogTrade_ClampValue(ReceiveValue - SendValue);

	if (Deal.Receive.IsEmpty() && Deal.Send.IsEmpty())
	{
		Deal.Result = EYogTradeResult::EmptyDeal;
		return Deal;
	}

	const UYogRunEconomySubsystem* Economy = YogTrade_GetEconomy(this);
	const UYogItemContainerComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this);
	if (!Economy || !Backpack)
	{
		Deal.Result = EYogTradeResult::NoPlayer;
		return Deal;
	}
	if (Deal.Net > 0 && Economy->GetGold() < Deal.Net)
	{
		Deal.Result = EYogTradeResult::NotEnoughGold;
		return Deal;
	}
	if (Deal.Net < 0 && LiveBudget >= 0 && LiveBudget < -static_cast<int64>(Deal.Net))
	{
		Deal.Result = EYogTradeResult::TraderNoBudget;
		return Deal;
	}

	// The sent items already left the bag, so the space they freed counts.
	if (!Backpack->CanFitAll(Deal.Receive))
	{
		Deal.Result = EYogTradeResult::NoSpace;
		return Deal;
	}

	// Checked before the taken goods leave the stock, so a deal that only fits after that is refused.
	TArray<FYogItemAmount> Stored;
	for (const FYogItemAmount& Line : Deal.Send)
	{
		if (!IsUnlimited(Line.Item))
		{
			YogTrade_AddAmount(Stored, Line.Item, Line.Count);
		}
	}
	if (!CanFitAll(Stored))
	{
		Deal.Result = EYogTradeResult::TraderFull;
		return Deal;
	}

	Deal.Result = EYogTradeResult::Ok;
	return Deal;
}

EYogTradeResult UYogTradeComponent::ConfirmDeal()
{
	const FYogTradeDeal Deal = EvaluateDeal();
	if (Deal.Result != EYogTradeResult::Ok)
	{
		return Deal.Result;
	}

	UYogRunEconomySubsystem* Economy = YogTrade_GetEconomy(this);
	UYogItemContainerComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this);

	// Gold first: it is the one step that can still be refused, and refusing it leaves everything untouched.
	if (Deal.Net > 0 && !Economy->SpendGold(Deal.Net))
	{
		return EYogTradeResult::NotEnoughGold;
	}

	for (const FYogItemAmount& Line : Deal.Receive)
	{
		if (!IsUnlimited(Line.Item) && !RemoveItem(Line.Item, Line.Count))
		{
			UE_LOG(LogYogTrade, Warning, TEXT("DEAL at '%s': stock of %s changed during settlement."),
				*GetNameSafe(GetOwner()), *Line.Item.ToString());
		}
		const int32 Leftover = Backpack->AddItem(Line.Item, Line.Count);
		if (Leftover > 0)
		{
			UE_LOG(LogYogTrade, Warning, TEXT("DEAL at '%s': backpack refused %d x %s after the space check."),
				*GetNameSafe(GetOwner()), Leftover, *Line.Item.ToString());
		}
	}

	for (const FYogItemAmount& Line : Deal.Send)
	{
		int32 Taken = Line.Count;
		if (!IsUnlimited(Line.Item))
		{
			Taken = Line.Count - AddItem(Line.Item, Line.Count);
		}
		SendGrid->RemoveItem(Line.Item, Taken);
	}

	if (Deal.Net < 0)
	{
		Economy->AddGold(-Deal.Net);
	}
	if (LiveBudget >= 0)
	{
		LiveBudget = FMath::Max(0, YogTrade_ClampValue(static_cast<int64>(LiveBudget) + Deal.Net));
	}
	ReceiveOrder.Reset();

	UE_LOG(LogYogTrade, Log, TEXT("DEAL at '%s': received %d line(s) worth %d, sent %d line(s) worth %d, net %d Gold. Gold now %d."),
		*GetNameSafe(GetOwner()), Deal.Receive.Num(), Deal.ReceiveValue, Deal.Send.Num(), Deal.SendValue, Deal.Net,
		Economy->GetGold());
	OnDealCompleted.Broadcast(Deal);
	OnTradeChanged.Broadcast();
	return EYogTradeResult::Ok;
}

// ---- Panel ----

void UYogTradeComponent::SetTradingEnabled(bool bEnabled)
{
	if (bTradingEnabled == bEnabled)
	{
		return;
	}
	bTradingEnabled = bEnabled;
	if (!bEnabled)
	{
		CloseTrade();
	}
}

bool UYogTradeComponent::CanOpenTrade() const
{
	return bTradingEnabled && !bTradeOpen;
}

bool UYogTradeComponent::OpenTrade(APlayerCharacterBase* Player)
{
	if (!Player || !CanOpenTrade())
	{
		return false;
	}
	APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (!PC)
	{
		return false;
	}

	UClass* PanelClass = WidgetClass ? WidgetClass.Get() : UYogTradeWidget::StaticClass();
	TradeWidget = CreateWidget<UYogTradeWidget>(PC, PanelClass);
	if (!TradeWidget)
	{
		// A panel nobody can see or close would leave the player held forever.
		UE_LOG(LogYogTrade, Warning, TEXT("Could not create the trade panel for '%s'."), *GetNameSafe(GetOwner()));
		return false;
	}

	SendGrid = NewObject<UYogItemContainerComponent>(GetOwner(), NAME_None, RF_Transient);
	SendGrid->Columns = FMath::Max(1, SendColumns);
	SendGrid->Rows = FMath::Max(1, SendRows);
	SendGrid->DisplayName = NSLOCTEXT("YogTrade", "SendGridName", "Your offer");
	SendGrid->bPlayerCanInsert = true;
	SendGrid->bCanDropOnGround = false;
	SendGrid->AllowedItems = AllowedItems;
	SendGrid->EnsureSlots();
	SendGrid->OnSlotChanged.AddDynamic(this, &UYogTradeComponent::HandleSendGridChanged);

	ReceiveOrder.Reset();
	bTradeOpen = true;
	HeldController = PC;
	TradeWidget->SetTrader(this);
	TradeWidget->AddToViewport(YogTrade_WidgetZOrder);
	TradeWidget->Refresh();

	// A conversation already holds the player; only take the hold when nobody else has it, so closing
	// the panel does not release a hold that belongs to the conversation behind it.
	AYogPlayerControllerBase* BaseController = Cast<AYogPlayerControllerBase>(PC);
	bOwnsPlayerHold = BaseController && !BaseController->IsConversationModeActive();
	if (bOwnsPlayerHold)
	{
		BaseController->EnterConversationMode();
	}
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		if (Conversation->IsInConversation() && Conversation->GetConversationNpcActor() == GetOwner())
		{
			Conversation->NotifyTradePanel(true);
		}
	}
	OnTradeOpened.Broadcast();
	return true;
}

void UYogTradeComponent::ReturnSentItems()
{
	if (!SendGrid)
	{
		return;
	}
	UYogItemContainerComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this);
	const APlayerController* PC = HeldController.Get();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;

	for (const FYogItemAmount& Line : CollectSendGrid())
	{
		int32 Leftover = Backpack ? Backpack->AddItem(Line.Item, Line.Count) : Line.Count;
		if (Leftover <= 0)
		{
			continue;
		}
		// The bag filled up meanwhile (a pickup while the panel was open); never destroy the player's goods.
		if (UYogGroundItemSubsystem* GroundItems = UYogGroundItemSubsystem::GetGroundItems(this))
		{
			const FVector Where = Pawn ? Pawn->GetActorLocation() : (GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector);
			if (GroundItems->DropItem(Line.Item, Leftover, Where, nullptr) != 0)
			{
				Leftover = 0;
			}
		}
		if (Leftover > 0)
		{
			UE_LOG(LogYogTrade, Warning, TEXT("Cancelled deal at '%s' lost %d x %s: no space in the bag or on the ground."),
				*GetNameSafe(GetOwner()), Leftover, *Line.Item.ToString());
		}
	}
}

void UYogTradeComponent::CloseTrade()
{
	if (!bTradeOpen)
	{
		return;
	}
	bTradeOpen = false;

	ReturnSentItems();
	if (SendGrid)
	{
		SendGrid->OnSlotChanged.RemoveDynamic(this, &UYogTradeComponent::HandleSendGridChanged);
		SendGrid = nullptr;
	}
	ReceiveOrder.Reset();

	if (TradeWidget)
	{
		TradeWidget->RemoveFromParent();
		TradeWidget = nullptr;
	}
	if (bOwnsPlayerHold)
	{
		if (AYogPlayerControllerBase* BaseController = Cast<AYogPlayerControllerBase>(HeldController.Get()))
		{
			BaseController->ExitConversationMode();
		}
	}
	bOwnsPlayerHold = false;
	HeldController.Reset();
	if (UYogConversationSubsystem* Conversation = UYogConversationSubsystem::GetConversationSubsystem(this))
	{
		if (Conversation->IsInConversation() && Conversation->GetConversationNpcActor() == GetOwner())
		{
			Conversation->NotifyTradePanel(false);
		}
	}
	OnTradeClosed.Broadcast();
}
