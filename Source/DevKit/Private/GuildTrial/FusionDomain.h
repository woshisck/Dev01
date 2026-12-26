#pragma once
#include "GuildTrial/Flow01World.h"
#include "InnB/InnBAtlas.h"
#include "InnB/InnBFrame.h"
#include "InnC/GuildLedger.h"
#include "InnB/InnBRules.h"

namespace GuildFlow01
{
// The daily trade simulation and customer roster come from Flow B and C.
// Only the time and the consequences of a raid cross into the 3x4 dungeon.
using BShop=InnB::FRun;
enum class EPlace : uint8
{
    None,Guest,Bench,Rack,Smithy,Garden,Lab,Nest,Dealer,Board,Stock,Palace
};
enum class EDeal : int32
{
    StartInn,Continue,Close,Order,Bench,Rack,Smithy,Garden,Lab,Nest,Dealer,Board,Stock,Palace,
    Talk,Serve,Counterfeit,Dizzy,Greedy,Refuse,CloseDay,FinishDay,OpenCastle,Raid,Retry,RetryPlan,
    BuyCoffer,Heal,Train,Call,Collect,BuyMist,ThrowMist,Ambush,
    Harvest,SowGrain,SowFlower,Grind,Malt,Load,TakeBread,Contract,Pin,BuyFire,
    SellBlade,SellMail,SellStaff,SellWheat,SellFlower,ChangeBlend,Brew,Copy,
    NextPage,PrevPage,Claim
};
inline bool Workroom(EPlace Which)
{
    return Which==EPlace::Bench || Which==EPlace::Rack || Which==EPlace::Smithy || Which==EPlace::Lab;
}
inline bool Downstairs(EPlace D){return Workroom(D) || D==EPlace::Garden || D==EPlace::Nest;}
inline const EPlace Bays[]={EPlace::Bench,EPlace::Rack,EPlace::Smithy,EPlace::Lab};
inline int TradeId(EPlace D)
{
    if(D==EPlace::Garden)return 1;
    if(D==EPlace::Nest)return 3;
    for(int I=0;I<4;++I)if(Bays[I]==D)return I;
    return -1;
}
inline const TCHAR* DeviceName(int I){return Atelier::Site(I)?Atelier::Label(4+I):TEXT("设备");}
inline const TCHAR* Improvement(int I)
{
    static const TCHAR* Descriptions[]={TEXT("每份小麦磨出 2 份面粉"),TEXT("每份麦芽酿出 3 杯酒"),TEXT("锻造与修补用时减半"),TEXT("每份草药调制 2 瓶红药水")};
    return I>=0 && I<4?Descriptions[I]:TEXT("");
}
inline V2 WorkPoint(EPlace Which)
{
    switch(Which)
    {
    case EPlace::Bench:return Tavern().Stations[1];
    case EPlace::Rack:return Tavern().Stations[0];
    case EPlace::Smithy:return SmithSpot;
    case EPlace::Garden:return Herbs;
    case EPlace::Lab:return Kettle;
    case EPlace::Nest:return Tavern().Stations[2];
    case EPlace::Dealer:return Tavern().Trader;
    default:return Tavern().Seats[B];
    }
}
inline V2 StopAt(EPlace Which)
{
    switch(Which)
    {
    case EPlace::Bench:return AtStation(1);
    case EPlace::Rack:return AtStation(0);
    case EPlace::Smithy:return {562,-171};
    case EPlace::Garden:return {-721,658};
    case EPlace::Lab:return {475,552};
    case EPlace::Nest:return AtStation(2);
    case EPlace::Dealer:return {502,314};
    default:return HostSpot;
    }
}
inline V2 WorkPoint(const FState& D,EPlace Spot){return D.Shops.World(TradeId(Spot),WorkPoint(Spot));}
inline V2 StopAt(const FState& D,EPlace Spot){return D.Shops.World(TradeId(Spot),StopAt(Spot));}
inline EPlace ShopPlace(EDeal Command)
{
    return Command>=EDeal::Order && Command<=EDeal::Palace?
        EPlace(int(Command)-int(EDeal::Order)+1):EPlace::None;
}
inline EDeal ShopAction(EPlace D){return EDeal(int(EDeal::Order)+int(D)-1);}
inline const TCHAR* DeskName(EPlace D)
{
    const TCHAR* Names[]={TEXT("夜鸦酒馆"),TEXT("柜台接单"),TEXT("烘焙间"),TEXT("酿酒间"),TEXT("锻造间"),
        TEXT("花圃"),TEXT("炼金间"),TEXT("培育窝"),TEXT("游商"),TEXT("工会布告板"),TEXT("仓库"),TEXT("魔王军补给")};
    return Names[int(D)];
}
inline const TCHAR* ItemName(int GoodId)
{
    return GoodId==InnB::Ale?TEXT("麦芽酒"):GoodId==InnB::Bread?TEXT("黑面包"):
        GoodId==InnB::WornSword?TEXT("残损短剑"):InnB::Goods[GoodId].Name;
}
struct FFormula
{
    EPlace Site;
    int Output,Amount,First,Second;
    const TCHAR* Label;
    const TCHAR* Ingredients;
    double Duration;
};
inline constexpr FFormula MenuBook[]={
    {EPlace::Bench,InnB::Dough,1,InnB::Flour,-1,TEXT("揉面团"),TEXT("面粉 + 井水"),1.6},
    {EPlace::Rack,InnB::Ale,2,InnB::Malt,-1,TEXT("酿麦芽酒 ×2"),TEXT("麦芽 + 井水"),1.8},
    {EPlace::Lab,InnB::Potion,1,InnB::Herb,-1,TEXT("调制红药水"),TEXT("草药 + 井水"),1.8},
    {EPlace::Smithy,InnB::Sword,1,InnB::WornSword,-1,TEXT("打磨短剑"),TEXT("残损短剑"),1.6},
    {EPlace::Smithy,InnB::Coat,1,InnB::WornCoat,-1,TEXT("修补皮甲"),TEXT("破旧皮甲"),1.6},
    {EPlace::Smithy,InnB::Sword,1,InnB::Iron,InnB::Hide,TEXT("锻造短剑"),TEXT("铁锭 + 皮革"),2.2},
    {EPlace::Smithy,InnB::Coat,1,InnB::Iron,InnB::Hide,TEXT("缝制皮甲"),TEXT("铁锭 + 皮革"),2.2},
    {EPlace::Nest,InnB::Slime,1,InnB::Bread,InnB::Ale,TEXT("诱捕史莱姆"),TEXT("黑面包 + 麦芽酒"),2.4},
    {EPlace::Rack,InnB::Malt,1,InnB::Wheat,-1,TEXT("制麦芽"),TEXT("小麦"),1.2},
    {EPlace::Bench,InnB::Flour,1,InnB::Wheat,-1,TEXT("磨面粉"),TEXT("小麦"),1.2}
};
struct FOffer{int Id,Price,Count;};
inline constexpr FOffer Cart[]={
    {InnB::Flour,2,1},{InnB::Malt,2,1},{InnB::Herb,3,1},{InnB::Iron,3,1},{InnB::Hide,2,1},
    {InnB::Bread,4,1},{InnB::Ale,5,1},{InnB::Potion,7,1}
};
struct FInvader
{
    int Slot=-1,Role=-1,HP=0,Damage=0,Armour=0,Memory=-1,Effect=-1;
    bool Blade=false,Buckle=false,Spent=false,Loot=false;
    double Retreat=0.;
};
struct FNightBook
{
    int Gold=0,Reputation=0,Damage=0,Bags=0;
    int Sword=0,Mail=0,Staff=0;
};
}
