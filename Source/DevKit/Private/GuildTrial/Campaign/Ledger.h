#pragma once
#include "GuildTrial/Flow01World.h"

// Shared by the stock ribbon, service menu, crafting, inspection and settlement.
// A recipe's identity is the finished item. Tutorial discoveries transfer by id.
namespace GuildFlow01::Charter
{
using I=EItem;
enum class EShelf : uint8 { Meals, Supply, Gear, Base, Addition, Allies, Weapons, Special };
constexpr const TCHAR* Shelves[]={TEXT("料理"),TEXT("素材"),TEXT("装备"),TEXT("基础"),TEXT("加盖"),TEXT("援军"),TEXT("战备消耗品"),TEXT("特殊")};
constexpr const TCHAR* Categories[]={TEXT("仓库"),TEXT("建造"),TEXT("战斗"),TEXT("特殊")};
inline int Category(EShelf Shelf){return Shelf<=EShelf::Gear?0:Shelf<=EShelf::Addition?1:Shelf<=EShelf::Weapons?2:3;}
inline bool Drink(I Id){return Kitchen::Drink(Id) || Id==I::Spirits || Id==I::BurnAle;}
inline bool Food(I Id){return (Kitchen::Food(Id) && Id!=I::Apple) || Id==I::Stars;}
inline bool Gear(I Id){return Id>=I::Bow && Id<I::Num;}
inline bool Broken(I Id){return Gear(Id) && ((int(Id)-int(I::Bow))%2==1);}
inline I Sound(I Id){return Broken(Id)?I(int(Id)-1):Id;}
inline EShelf ShelfOf(I Id)
{
    if(Drink(Id) || Food(Id))return EShelf::Meals;
    if(Gear(Id) || Id==I::Pick || (Id>=I::Sword && Id<=I::Staff))return EShelf::Gear;
    if(Id==I::Slime || Id==I::Fire || (Id>=I::Axe && Id<=I::Cage))return EShelf::Base;
    if(Id==I::Log || Id==I::Rocks)return EShelf::Addition;
    if(Id==I::Goblins || Id==I::Knight)return EShelf::Allies;
    if(Id>=I::Bomb && Id<=I::Holy)return EShelf::Weapons;
    if(Id==I::Table || Id==I::Counter || Id==I::Letter || Id==I::Coffer)return EShelf::Special;
    return EShelf::Supply;
}
inline const TCHAR* Name(I Id){return Id==I::None?TEXT("空位"):Id==I::Fire?TEXT("喷火器"):Good(Id).Name;}
inline int Price(I Id)
{
    if(Id==I::None)return 0;
    if(Id==I::WeakAle || Id==I::WeakPotion || Id==I::StickyPotion)return 5;
    if(Id==I::Fire)return 15;
    return Good(Id).Price;
}
inline bool Contraband(I Id)
{
    switch(Id)
    {
    case I::Wing:case I::Bomb:case I::WeakPotion:case I::StickyPotion:case I::BurnAle:case I::WeakAle:
    case I::Stretch:case I::Stars:case I::Fire:case I::Axe:case I::Rocks:case I::Log:case I::Chain:return true;
    default:return false;
    }
}
inline FString Copy(I Id)
{
    switch(Id)
    {
    case I::Fire:return TEXT("进入房间即喷火，此后每隔一回合对全体造成 7 点穿甲火焰伤害。");
    case I::Slime:return TEXT("生命 125，护甲 2，攻击 9。阻挡 4，每三回合出手一次。");
    case I::Wheat:return TEXT("酒桶或火炉每次消耗 1 份。常驻供货商有售。");
    case I::FruitBeer:return TEXT("带着苹果的甜香，很容易喝多。");
    case I::FruitBread:return TEXT("香甜的果馅能让客人心情愉悦。");
    case I::WeakAle:return TEXT("饮用后虚弱，造成的伤害减半。");
    case I::None:return FString();
    default:return FString(Good(Id).Description).Replace(TEXT("\n"),TEXT(""));
    }
}

enum class EBench : uint8 { Cook, Infuse, Distil, Bench, Furnace, Anvil };
constexpr const TCHAR* Benches[]={TEXT("料理台"),TEXT("炼金桌"),TEXT("坩埚"),TEXT("工作台"),TEXT("熔炉"),TEXT("铁砧")};
constexpr const TCHAR* Sections[]={TEXT("人类饮食"),TEXT("黑暗料理"),TEXT("加料的东西"),TEXT("药剂秘方")};
struct FDish
{
    I Out,First,Other;
    EBench Bench;
    int Section,Days=0,Left=1,Right=1;
    bool Hidden()const{return Section==1 || Section==2;}
    bool Match(I X,int NX,I Y,int NY)const
    {
        if(X==Other){Swap(X,Y);Swap(NX,NY);}
        return X==First && Y==Other && NX==Left && NY==Right;
    }
};
constexpr FDish Dishes[]={
    {I::FruitBread,I::Bread,I::Apple,EBench::Cook,0},
    {I::FruitBeer,I::Ale,I::Apple,EBench::Cook,0},
    {I::Stretch,Kitchen::BreadOrder.Left,Kitchen::BreadOrder.Right,EBench::Cook,1},
    {I::Stars,I::Wing,I::Baby,EBench::Cook,1,0,5,2},
    {I::WeakAle,Kitchen::DrinkOrder.Left,Kitchen::DrinkOrder.Right,EBench::Infuse,2},
    {I::BurnAle,I::Bomb,I::Ale,EBench::Infuse,2},
    {I::WeakPotion,I::Gelatin,I::Baby,EBench::Distil,3,1},
    {I::StickyPotion,I::Apple,I::Baby,EBench::Distil,3,1}
};
constexpr int DishCount=UE_ARRAY_COUNT(Dishes);
inline bool Ingredient(EBench Bench,I Id)
{
    for(const auto& D:Dishes)if(D.Bench==Bench && (D.First==Id || D.Other==Id))return true;
    return false;
}
struct FParts
{
    int Days;
    I First;
    int Left;
    I Other;
    int Right,Fee,RepairDays,Ingots;
};
constexpr FParts Parts[]={
    {1,I::Wood,2,I::Rope,1,0,0,0},{0,I::Wood,1,I::Rope,1,5,1,0},
    {1,I::Hide,2,I::Rope,1,0,0,0},{0,I::Hide,1,I::None,0,6,1,0},
    {1,I::Iron,1,I::Edge,1,0,0,1},{0,I::Edge,1,I::None,0,8,1,0},
    {1,I::Iron,2,I::Leather,1,0,0,1},{0,I::Iron,1,I::Leather,1,10,1,0},
    {2,I::Iron,3,I::None,0,0,0,2},{2,I::Iron,2,I::None,0,16,1,1},
    {1,I::Iron,2,I::None,0,0,0,1},{1,I::Iron,1,I::None,0,9,1,1},
    {2,I::Wood,2,I::Iron,2,0,0,1},{1,I::Wood,1,I::Iron,1,12,1,1},
    {0,I::Wood,2,I::Crystal,1,0,0,0},{0,I::Crystal,1,I::None,0,0,0,0},
    {0,I::Rope,2,I::None,0,0,0,0},{0,I::Rope,1,I::None,0,0,0,0}
};
static_assert(UE_ARRAY_COUNT(Parts)==int(I::BadRobe)-int(I::Bow)+1);
inline const FParts& Yields(I Id){check(Gear(Id));return Parts[int(Id)-int(I::Bow)];}
inline FString Units(I Id,int N){return FString::Printf(TEXT("%s ×%d"),Name(Id),N);}
inline FString Marks(I Id)
{
    FString Tags=Shelves[int(ShelfOf(Id))];
    if(Gear(Id))
    {
        Tags+=Broken(Id)?TEXT(" · 破损"):TEXT(" · 完好");
        Tags+=TEXT(" · 可拆解");
        if(Yields(Id).Fee)Tags+=TEXT(" · 可修理");
        Tags+=TEXT(" · 可销赃");
    }
    if(Contraband(Id))Tags+=TEXT(" · 违禁品");
    return Tags;
}
enum class EJob : uint8 { Dismantle, Repair, Melt, Potion };
constexpr const TCHAR* Methods[]={TEXT("拆解"),TEXT("修理"),TEXT("熔炼"),TEXT("炼药")};
struct FJob
{
    I Id=I::None;
    EJob Mode=EJob::Dismantle;
    int Days=0,Amount=0,Metal=0;
    FString Finish(FState& D)const
    {
        if(Mode==EJob::Melt)
        {
            D.Qty(I::Ingot)+=Metal;
            return Metal?Units(I::Ingot,Metal):TEXT("只剩灰烬，无金属产出");
        }
        if(Mode!=EJob::Dismantle)
        {
            const auto Result=Mode==EJob::Repair?Sound(Id):Id;
            ++D.Qty(Result);return Units(Result,1);
        }
        const auto& Y=Yields(Id);
        D.Qty(Y.First)+=Y.Left;
        FString Result=Units(Y.First,Y.Left);
        if(Y.Right){D.Qty(Y.Other)+=Y.Right;Result+=TEXT("、")+Units(Y.Other,Y.Right);}
        return Result;
    }
};
struct FWorkshop
{
    FJob Jobs[4]; // two benches, common furnace, cauldron
    TSet<I> Known;
    TSet<uint64> Mistakes;
    I Input[2]={I::None,I::None};
    int Num[2]={};
    void Reset(){for(int J=0;J<2;++J){Input[J]=I::None;Num[J]=0;}}
    uint64 Pair(EBench Station)const
    {
        const int J=Input[0]>Input[1]?1:0;
        return (uint64(Station)<<32)|(uint64(uint8(Input[J]))<<24)|(uint64(Num[J])<<16)|
               (uint64(uint8(Input[1-J]))<<8)|uint64(Num[1-J]);
    }
    int Lane(I Id,EJob Mode)const
    {
        if(Mode==EJob::Melt)return !Jobs[2].Days || Sound(Id)==Jobs[2].Id?2:-1;
        if(Mode==EJob::Potion)return Jobs[3].Days?-1:3;
        return !Jobs[0].Days?0:!Jobs[1].Days?1:-1;
    }
    void Advance(FState& D,TArray<FString>& Output)
    {
        for(auto& Job:Jobs)if(Job.Days && !--Job.Days)
        {
            Output.Add(FString(Methods[int(Job.Mode)])+TEXT("完成   ")+Job.Finish(D));
            Job=FJob{};
        }
    }
};
}
