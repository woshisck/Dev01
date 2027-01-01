#pragma once
#include "GuildTrial/Campaign/Conflict.h"
#include "GuildTrial/Campaign/Caravan.h"

namespace GuildFlow01::Charter
{
enum class EPage : uint8
{
    Closed, News, Board, Shop, Service, Recipes, Kitchen, Forge, Search, Caravan,
    Direction, Clear, Muster, Win, Defeat, Night, Daybreak, Unit, Guide, Log, Pause, Letter
};
// EAct::Guild already carries a signed 32-bit payload across Slate and the QA
// playback path. Keep the original EDeal range reserved for the legacy shop.
enum class ECall : uint8
{
    Begin, Agree, Decline, Hold, Board, Switch, Sign, Dismiss, Resolve, Log, Help,
    Category, Shelf, Scroll, Examine, Visit, ShopSide, ShopPage, Buy, Sell,
    Talk, Gossip, Offer, Serve, Work, Read, Book, Section, Prepare, Pick, Remove, Cook,
    SelectGear, Process, Search, Conceal, Hide, FinishSearch, Salvage,
    Room, Fix, Collect, ConfirmClear, Orient, Order, CancelAim, Unit, Trigger, Muster,
    Engage, Next, Auto, Proceed, EndDay, Review, BookWork, Inspect, Furniture
};
constexpr int Command(ECall Call,int Arg=0){return 0x10000+(int(Call)<<16)+(Arg&65535);}
inline ECall Decode(int Packed){return ECall((Packed>>16)-1);}
inline int Argument(int Packed){return int(int16(Packed&65535));}
constexpr int PerPage=6;
inline V2 Envoy(){return {-625.,297.};}
inline int Seat(const FState& D,int Guest)
{
    constexpr int Seats[]={7,11,1,5,2,4};
    const int Slot=Seats[Guest];
    if(Dining::Placed(D,Slot/Dining::Stools))return Slot;
    return Guest<4?6+(Guest-2)*3:8+(Guest-4)*2;
}
inline V2 GuestAt(const FState& D,int Guest){return Dining::Chair(Seat(D,Guest));}
inline V2 Casks(){return {-368.,-163.};}
inline V2 Stove(){return {-811.,-454.};}
inline V2 Books(){return {532.,349.};}
inline V2 Workspace(EBench Which)
{
    switch(Which)
    {
    case EBench::Cook:return {-471.,-383.};
    case EBench::Infuse:return {457.,684.};
    case EBench::Distil:return {771.,585.};
    case EBench::Bench:return {404.,-488.};
    case EBench::Furnace:return {766.,-456.};
    default:return {555.,-312.};
    }
}
inline const TCHAR* Occasion(EEvent What)
{
    if(What==EEvent::Siege)return TEXT("里程碑讨伐");
    if(IsRaid(What))return TEXT("讨伐日");
    if(Trader(What))return TEXT("行商到访");
    return TEXT("营业日");
}
struct FSeason
{
    bool Active=false;
    FRandomStream Rng;
    int32 LineupSeed=0;
    FCalendar Date;
    FRoom Rooms[Count];
    FService Bar;
    FWorkshop Lab;
    FSearch Patrol;
    FCaravan Roadside;
    FBattle War;
    TArray<FRecovery> Recovery;
    TArray<FString> Notes,NewItems,History;
    FString Outcome;
    int Suspicion=0,Wins=0,Milestones=0;
    FMealQueue Doses;
    EPage Page=EPage::Closed;
    EBench Desk=EBench::Cook;
    EShelf Shelf=EShelf::Meals;
    EShop Store=EShop::Supply;
    bool Selling=false;
    int Offset=0,Tab=0,Leaf=0,Guest=-1,Area=-1,Aim=-1,Unit=-1;
    int Slot=-1,DayGold=0,DaySouls=0,LastHover=-1;
    double HoverSince=0.;
    I Selected=I::None,Drop=I::None;
    TArray<I> Menu;
    bool Known(const FDish& Dish)const{return !Dish.Hidden() || Lab.Known.Contains(Dish.Out);}
    bool InBattle()const{return War.Active;}
    bool Guarded()const{return Date.Pending || Date.Checkpoint() || !Active;}
    bool Locked(bool Inn)const{return Guarded() || (Inn?Date.Closed:Date.StoodDown);}
    bool CanUse(int Skill)const{return Skill==0 || (Skill==1 && Wins>0) || (Skill==2 && Milestones>0);}
    int Ready(const FState& D,I Id)const
    {
        if(Id==I::None || int(Id)>=Stock)return 0;
        int Total=D.Qty(Id);
        for(const auto& Entry:Recovery)if(Entry.Id==Id)--Total;
        return FMath::Max(0,Total);
    }
    int Remaining(I Id)const
    {
        int Min=MAX_int32;
        for(const auto& Entry:Recovery)if(Entry.Id==Id)Min=FMath::Min(Min,Entry.Days);
        return Min==MAX_int32?0:Min;
    }
    int Cost(FOffer Item)const{return Store==EShop::Black && Date.Today==EEvent::Sale?Item.Cost/2:Item.Cost;}
    int Left(FOffer Item)const{return Item.Limit<0?-1:Item.Limit-Bar.Bought[int(Item.Id)];}
    void SetShelf(EShelf NewShelf){Shelf=NewShelf;Offset=0;Selected=I::None;}
    void Reveal(I Id,const FState& D)
    {
        SetShelf(ShelfOf(Id));
        int Total=0;
        for(int J=0;J<=int(Id);++J)if(ShelfOf(I(J))==Shelf)Total+=FMath::DivideAndRoundUp(D.Qty(I(J)),Kitchen::StackLimit);
        Offset=FMath::Max(0,Total-7);
    }
    int Stacks(const FState& D)const
    {
        int N=0;
        for(int J=0;J<Stock;++J)if(ShelfOf(I(J))==Shelf)N+=FMath::DivideAndRoundUp(D.Qty(I(J)),Kitchen::StackLimit);
        return N;
    }
    bool CanDrop(const FState& D,I Id,int J)const
    {
        if(Locked(false) || !D.Open(J) || Ready(D,Id)<=0)return false;
        if(InBattle())return War.ValidTarget(Id,J);
        return D.Rooms[J].Shell==ERoom::Floor && Rooms[J].Accepts(Id);
    }
    TArray<I> SellList(const FState& D)const
    {
        TArray<I> List;
        for(int J=0;J<Stock;++J)if(Ready(D,I(J))>0 && Buys(Store,I(J)))List.Add(I(J));
        return List;
    }
    void StoreNotes(const FString& Line)
    {
        Notes.Insert(FString::Printf(TEXT("第 %d 天   %s"),Date.Day,*Line),0);
        if(Notes.Num()>90)Notes.Pop();
    }
};
}
