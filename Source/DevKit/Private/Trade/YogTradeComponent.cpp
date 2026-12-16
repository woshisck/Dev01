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

// What a trader with unlimited cash can add to its offer; keeps the totals far from int32 overflow.
static constexpr int32 YogTrade_UnlimitedGoldCap = 999999;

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
	DisplayName = FText::GetEmpty();
	// A trader's stock must not be filled with the player's starting items.
	bSeedStartingStock = false;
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
	if (bIsPlayerBackpack)
	{
		bPlayerCanInsert = true;
		bCanDropOnGround = true;
	}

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
	case EYogTradeResult::OfferTooLow:     return NSLOCTEXT("YogTrade", "OfferTooLow", "Your offer is worth less than theirs.");
	case EYogTradeResult::OfferFull:       return NSLOCTEXT("YogTrade", "OfferFull", "The offer has no free cell.");
	case EYogTradeResult::NotAccepted:     return NSLOCTEXT("YogTrade", "NotAccepted", "They do not take that.");
	}
	return FText::GetEmpty();
}

// ---- Offers ----

static TArray<FYogItemAmount> YogTrade_CollectGrid(const UYogItemContainerComponent* Grid)
{
	TArray<FYogItemAmount> Lines;
	if (!Grid)
	{
		return Lines;
	}
	for (int32 Index = 0; Index < Grid->GetSlotCount(); ++Index)
	{
		const FYogItemStack Stack = Grid->GetSlot(Index);
		YogTrade_AddAmount(Lines, Stack.Item, Stack.Count);
	}
	return Lines;
}

static void YogTrade_EmptyGrid(UYogItemContainerComponent* Grid)
{
	for (const FYogItemAmount& Line : YogTrade_CollectGrid(Grid))
	{
		Grid->RemoveItem(Line.Item, Line.Count);
	}
}

UYogItemContainerComponent* UYogTradeComponent::MakeOfferGrid(const FText& Name)
{
	UYogItemContainerComponent* Grid = NewObject<UYogItemContainerComponent>(GetOwner(), NAME_None, RF_Transient);
	Grid->Columns = FMath::Max(1, SendColumns);
	Grid->Rows = FMath::Max(1, SendRows);
	Grid->DisplayName = Name;
	// Code fills both grids from the shelves; the player never drags into them.
	Grid->bPlayerCanInsert = false;
	Grid->bCanDropOnGround = false;
	Grid->EnsureSlots();
	Grid->OnSlotChanged.AddDynamic(this, &UYogTradeComponent::HandleOfferGridChanged);
	return Grid;
}

void UYogTradeComponent::ReleaseOfferGrid(TObjectPtr<UYogItemContainerComponent>& Grid)
{
	if (Grid)
	{
		Grid->OnSlotChanged.RemoveDynamic(this, &UYogTradeComponent::HandleOfferGridChanged);
		Grid = nullptr;
	}
}

void UYogTradeComponent::HandleOfferGridChanged(int32 SlotIndex)
{
	if (!bSettling)
	{
		OnTradeChanged.Broadcast();
	}
}

int32 UYogTradeComponent::GetReceiveCount(FName Item) const
{
	return ReceiveGrid ? ReceiveGrid->GetCount(Item) : 0;
}

int32 UYogTradeComponent::AddToReceive(FName Item, int32 Count)
{
	if (!bTradingEnabled || !ReceiveGrid || Item.IsNone() || Count <= 0)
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
	return Allowed - ReceiveGrid->AddItem(Item, Allowed);
}

int32 UYogTradeComponent::RemoveFromReceive(FName Item, int32 Count)
{
	if (!ReceiveGrid || Count <= 0)
	{
		return 0;
	}
	const int32 Removed = FMath::Min(Count, ReceiveGrid->GetCount(Item));
	if (Removed <= 0 || !ReceiveGrid->RemoveItem(Item, Removed))
	{
		return 0;
	}
	return Removed;
}

void UYogTradeComponent::ClearReceive()
{
	if (!ReceiveGrid)
	{
		return;
	}
	{
		TGuardValue<bool> Guard(bSettling, true);
		YogTrade_EmptyGrid(ReceiveGrid);
	}
	OnTradeChanged.Broadcast();
}

int32 UYogTradeComponent::AddToSend(FName Item, int32 Count)
{
	UYogItemContainerComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this);
	if (!bTradingEnabled || !SendGrid || !Backpack || Item.IsNone() || Count <= 0)
	{
		return 0;
	}
	if (!AllowedItems.IsEmpty() && !AllowedItems.Contains(Item))
	{
		return 0;
	}
	const int32 Want = FMath::Min(Count, Backpack->GetCount(Item));
	if (Want <= 0)
	{
		return 0;
	}

	int32 Moved = 0;
	{
		TGuardValue<bool> Guard(bSettling, true);
		Moved = Want - SendGrid->AddItem(Item, Want);
		if (Moved > 0)
		{
			Backpack->RemoveItem(Item, Moved);
		}
	}
	if (Moved > 0)
	{
		OnTradeChanged.Broadcast();
	}
	return Moved;
}

int32 UYogTradeComponent::RemoveFromSend(FName Item, int32 Count)
{
	UYogItemContainerComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this);
	if (!SendGrid || !Backpack || Count <= 0)
	{
		return 0;
	}
	const int32 Want = FMath::Min(Count, SendGrid->GetCount(Item));
	if (Want <= 0)
	{
		return 0;
	}

	int32 Moved = 0;
	{
		TGuardValue<bool> Guard(bSettling, true);
		if (!SendGrid->RemoveItem(Item, Want))
		{
			return 0;
		}
		const int32 Leftover = Backpack->AddItem(Item, Want);
		if (Leftover > 0)
		{
			// The bag filled up meanwhile; whatever does not fit stays on the table.
			SendGrid->AddItem(Item, Leftover);
		}
		Moved = Want - Leftover;
	}
	OnTradeChanged.Broadcast();
	return Moved;
}

void UYogTradeComponent::ClearOffers()
{
	if (!bTradeOpen)
	{
		return;
	}
	{
		TGuardValue<bool> Guard(bSettling, true);
		ReturnSentItems();
		YogTrade_EmptyGrid(ReceiveGrid);
	}
	YourGold = 0;
	TheirGold = 0;
	OnTradeChanged.Broadcast();
}

int32 UYogTradeComponent::GetMaxYourGold() const
{
	const UYogRunEconomySubsystem* Economy = YogTrade_GetEconomy(this);
	return Economy ? FMath::Max(0, Economy->GetGold()) : 0;
}

int32 UYogTradeComponent::GetMaxTheirGold() const
{
	return LiveBudget >= 0 ? LiveBudget : YogTrade_UnlimitedGoldCap;
}

void UYogTradeComponent::SetYourGold(int32 Amount)
{
	const int32 Clamped = FMath::Clamp(Amount, 0, GetMaxYourGold());
	if (!bTradeOpen || Clamped == YourGold)
	{
		return;
	}
	YourGold = Clamped;
	OnTradeChanged.Broadcast();
}

void UYogTradeComponent::SetTheirGold(int32 Amount)
{
	const int32 Clamped = FMath::Clamp(Amount, 0, GetMaxTheirGold());
	if (!bTradeOpen || Clamped == TheirGold)
	{
		return;
	}
	TheirGold = Clamped;
	OnTradeChanged.Broadcast();
}

// ---- Deal ----

FYogTradeDeal UYogTradeComponent::EvaluateDeal() const
{
	FYogTradeDeal Deal;
	Deal.Receive = YogTrade_CollectGrid(ReceiveGrid);
	Deal.Send = YogTrade_CollectGrid(SendGrid);
	Deal.YourGold = YourGold;
	Deal.TheirGold = TheirGold;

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
	const int64 YourTotal = SendValue + YourGold;
	const int64 TheirTotal = ReceiveValue + TheirGold;
	Deal.ReceiveValue = YogTrade_ClampValue(ReceiveValue);
	Deal.SendValue = YogTrade_ClampValue(SendValue);
	Deal.YourTotal = YogTrade_ClampValue(YourTotal);
	Deal.TheirTotal = YogTrade_ClampValue(TheirTotal);
	Deal.Surplus = YogTrade_ClampValue(YourTotal - TheirTotal);
	Deal.Net = YogTrade_ClampValue(static_cast<int64>(YourGold) - TheirGold);

	if (Deal.Receive.IsEmpty() && Deal.Send.IsEmpty() && YourGold <= 0 && TheirGold <= 0)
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

	// The whole deal in one line: the trader accepts when its side is not worth more than yours.
	if (YourTotal < TheirTotal)
	{
		Deal.Result = EYogTradeResult::OfferTooLow;
		return Deal;
	}
	if (YourGold > Economy->GetGold())
	{
		Deal.Result = EYogTradeResult::NotEnoughGold;
		return Deal;
	}
	if (LiveBudget >= 0 && TheirGold > LiveBudget)
	{
		Deal.Result = EYogTradeResult::TraderNoBudget;
		return Deal;
	}

	// Your items already left the bag, so the space they freed counts.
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
	if (Deal.YourGold > 0 && !Economy->SpendGold(Deal.YourGold))
	{
		return EYogTradeResult::NotEnoughGold;
	}

	{
		TGuardValue<bool> Guard(bSettling, true);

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
			ReceiveGrid->RemoveItem(Line.Item, Line.Count);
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
	}

	if (Deal.TheirGold > 0)
	{
		Economy->AddGold(Deal.TheirGold);
	}
	if (LiveBudget >= 0)
	{
		LiveBudget = FMath::Max(0, YogTrade_ClampValue(static_cast<int64>(LiveBudget) + Deal.Net));
	}
	YourGold = 0;
	TheirGold = 0;

	UE_LOG(LogYogTrade, Log, TEXT("DEAL at '%s': your offer %d (items %d + Gold %d), their offer %d (items %d + Gold %d). Gold now %d."),
		*GetNameSafe(GetOwner()), Deal.YourTotal, Deal.SendValue, Deal.YourGold, Deal.TheirTotal, Deal.ReceiveValue,
		Deal.TheirGold, Economy->GetGold());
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

	SendGrid = MakeOfferGrid(NSLOCTEXT("YogTrade", "SendGridName", "Your offer"));
	ReceiveGrid = MakeOfferGrid(NSLOCTEXT("YogTrade", "ReceiveGridName", "Their offer"));
	YourGold = 0;
	TheirGold = 0;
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
	TGuardValue<bool> Guard(bSettling, true);
	UYogItemContainerComponent* Backpack = UYogItemBackpackComponent::GetPlayerBackpack(this);
	const APlayerController* PC = HeldController.Get();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;

	for (const FYogItemAmount& Line : YogTrade_CollectGrid(SendGrid))
	{
		SendGrid->RemoveItem(Line.Item, Line.Count);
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
	ReleaseOfferGrid(SendGrid);
	ReleaseOfferGrid(ReceiveGrid);
	YourGold = 0;
	TheirGold = 0;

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
