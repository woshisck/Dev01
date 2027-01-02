#pragma once
#include "CoreMinimal.h"
#include "GuildTrial/GuildLaunch.h"
#include "Misc/PackageName.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Camera/CameraComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include <initializer_list>

// Gameflow01. All world coordinates below are in centimetres in the local XY
// plane of a single Harbor diorama. Stable room IDs are save keys. Positions,
// doors and distances in the merged game come from the Night Court floor plan.
namespace GuildFlow01
{
using V2 = FVector2D;
constexpr int Rows=3, Cols=4, Count=Rows*Cols, Gate=0, OldTrap=5, NewTrap=6, Dais=7;
constexpr double Side=400., MarchSpeed=100., AttackInterval=1.5;
constexpr int RepairCost=10, ReclaimCost=20;
enum class ERoom : uint8 { Broken, Floor, Entry, Throne, Fire, Slime, Treasure, Mixed };
// The first twelve ids are in existing morning saves. Append new items only.
enum class EItem : int8
{
    None=-1, Slime, Fire, Ale, Bread, Baby, Stretch, Table, Counter, Sword, Mail, Staff, Coffer,
    SealedPotion, WeakPotion, WeakAle, Gelatin, Apple, Letter, FruitBread, FruitBeer, StickyPotion,
    WeakBread, WeakStretch, WeakFruitBread, WeakFruitBeer, StickyAle, StickyBread, StickyStretch,
    StickyFruitBread, StickyFruitBeer, Wheat,
    // Keep all earlier ids stable. The teaching notebook uses only the first 31.
    Axe, Gargoyle, Nest, Cage, Rocks, Log, Goblins, Knight, Bomb, Chain, Smoke, Acid, Holy,
    Pick, Spirits, Wing, Stars, BurnAle, Wood, Rope, Hide, Iron, Edge, Leather, Crystal, Ingot,
    // Pairs in the order of the smith's ledger, intact then damaged.
    Bow, BadBow, Coat, BadCoat, Blade, BadBlade, Plate, BadPlate, Heavy, BadHeavy,
    Shield, BadShield, Pike, BadPike, Wand, BadWand, Robe, BadRobe, Num
};
enum class EBag : int8 { Shut=-1, Castle, Inn, Chest };
enum class EBeat : uint8
{
    Book, Repair, Spark, Pack, LayTrap, Warning, Arrive, Pause, Inspect, Play, Ready,
    March, Ash, Defeated, Priest, Results, ToInn, Crossing, Sit, Ale, Bread, Baby, Mix,
    ServeA, ServeC, Thank, Memory, Explain, PotionLine, MageLine, ToCastle,
    Return, Build, Recover, PutSlime, PutFire, CloseBuild, ReadyAgain,
    Drink, Panic, Escape, Gather, Rest, Free, Castle, Sandbox, TestEnd,
    // Append new beats after the 47 ids used in existing playtest logs.
    Audience
};
enum class EAct : uint8
{
    Nothing, Block, Next, Back, Go, Repair, Tab, Item, Prepare, Pause, Normal, Fast,
    Attack, Ash, Done, Portal, Take, Anchor, Build, Recover, Remove, Trade, Sell, Close,
    Restart, Confirm, Sandbox, Test, Home, Sound, Menu, Resume, Quit, Replay, Triple, Guild, Meal, ProductSlot, BrewPad,
    InspectCell, FitSlot, Wing, Lesson, PreviewSeats, WorkshopView, Passage, Latch, Fitout, Commission, Overview,
    WorkshopStock, WorkshopTake, WorkshopPut, WorkshopShell, WorkshopZoom, InspectNest,
    Recipes, RecipeTab, RecipeRow, ReadLetter, OpenPot, PotSlot, Distill, Buy, ScrollBag,
    AudienceNext, Crystal, Patron, SendAway, DismissPage, ComingSoon, Practice, Paths
};
constexpr int A=0, B=1, C=2, King=3, Host=4, Merchant=5, HpMax=50;
constexpr int Stock=int(EItem::Num);
#include "GuildTrial/Dusk/Plan.inl"
inline V2 Cell(int I) { if(Court::Active())return Court::Point(I);return {(I%Cols-1.5)*Side,(I/Cols-1.)*Side}; }
inline int CellAt(V2 P)
{
    if(Court::Active())return Court::Pick(P);
    const int X=FMath::FloorToInt(P.X/Side+2.),Y=FMath::FloorToInt(P.Y/Side+1.5);
    return X<0 || Y<0 || X>=Cols || Y>=Rows?-1:Y*Cols+X;
}
#include "GuildTrial/FrostgateRoom.inl"
// Leave the earlier practice boards and replay coordinates intact. In the
// new plan the simulation and the model use the same centimetres.
namespace Previous
{
#include "GuildTrial/FrostgatePlan.inl"
}
namespace Vault
{
    using namespace Previous::Vault;
    struct FStairPosition
    {
        operator double()const{return Court::Active()?-50000.:Previous::Vault::Stair;}
    };
    inline constexpr FStairPosition Stair{};
    inline V2 Site(V2 P){return Court::Active()?P:Previous::Vault::Site(P);}
    inline V2 Ledger(V2 P){return Court::Active()?P:Previous::Vault::Ledger(P);}
    inline V2 Centre(int I){return Court::Active()?Court::Point(I):Previous::Vault::Centre(I);}
    inline bool InsideCut(int I,V2 P)
    {
        return Court::Active()?Court::Within(I,Court::Point(I)+P,36.):Previous::Vault::InsideCut(I,P);
    }
    inline V2 Walk(int L,int R,double T,double Lane)
    {
        return Court::Active()?Court::Walk(L,R,T,Lane):Previous::Vault::Walk(L,R,T,Lane);
    }
    inline V2 Altar(){return Court::Active()?Court::Core(Dais)+V2(0.,-280.):Previous::Vault::Altar();}
    inline double DaisZ(V2 P)
    {
        return Court::Active()?Court::DaisHeight(Court::Point(Dais)+P):Previous::Vault::DaisZ(P);
    }
    inline V2 ReturnSeal(){return Court::Active()?Court::Core(Dais)+V2(320.,300.):Previous::Vault::ReturnSeal();}
    inline const TCHAR* Name(int I,const FChamber& R)
    {
        return Court::Active()?Court::Site(I).Name:Previous::Vault::Name(I,R);
    }
    inline V2 Guard(){return Court::Active()?V2::ZeroVector:Previous::Vault::Guard();}
}
inline const TCHAR* RoomName(FChamber R)
{
    static const TCHAR* const Names[]={TEXT("破损房间"),TEXT("空房间"),TEXT("入口大门"),TEXT("王座厅"),TEXT("喷火陷阱房"),TEXT("大史莱姆房"),TEXT("工会宝箱"),TEXT("混合防守房")};
    static_assert(UE_ARRAY_COUNT(Names)==int(ERoom::Mixed)+1);
    return Names[int(R.Preset())];
}
inline const TCHAR* HeroName(int I)
{
    static const TCHAR* const Names[]={TEXT("盔甲战士"),TEXT("皮甲潜行者"),TEXT("布甲法师"),TEXT("魔王"),TEXT("酒馆看板娘"),TEXT("杂物商人")};
    return Names[I];
}
inline int Life(int I) {return I==King || I==Host ? HpMax : I==A?20:10;}
inline int Attack(int I) {return I==C?10:5;}
struct FGood
{
    const TCHAR* Name;
    EBag Tab;
    const TCHAR* Description;
    int Price;
};
inline const FGood& Good(EItem Item)
{
    using T=EBag;
    static const FGood Goods[]={
        {TEXT("大史莱姆"),T::Castle,TEXT("生命 40  ·  攻击 5  ·  每秒攻击一次\n天性爱吃金属，优先攻击金属护甲，\n对穿戴者造成双倍伤害。"),0},
        {TEXT("喷火陷阱"),T::Castle,TEXT("对首次进入房间的每位勇者\n造成一次 10 点火焰伤害。"),0},
        {TEXT("麦酒"),T::Inn,TEXT("有着浓郁麦香的平价酒，\n深受许多人类的喜爱。"),2},
        {TEXT("面包"),T::Inn,TEXT("人类村民最常吃的主食，能充饥，\n关键时刻也能用来防身。"),2},
        {TEXT("小史莱姆"),T::Inn,TEXT("他们可爱的外形对任何生物都不会\n造成威胁，至少幼年期是这样的。"),0},
        {TEXT("拉丝面包"),T::Inn,TEXT("由你随手加料导致会拉丝的面包，\n味道竟然出奇的受欢迎。"),5},
        {TEXT("圆桌"),T::Inn,TEXT("拖到酒馆中亮起的圆桌位置放下。\n配套的木凳也会一起摆好。"),0},
        {TEXT("吧台"),T::Inn,TEXT("拖到后厨前的长条位置放下。\n配套的高脚凳也会一起摆好。"),0},
        {TEXT("长剑"),T::Chest,TEXT("初次讨伐时，盔甲战士遗落的长剑。\n可出售给酒馆里的游商。"),8},
        {TEXT("盔甲"),T::Chest,TEXT("大史莱姆啃过的金属甲。\n可出售给酒馆里的游商。"),12},
        {TEXT("橡木法杖"),T::Chest,TEXT("法师仓皇逃跑时丢下的法杖。\n可出售给酒馆里的游商。"),10},
        {TEXT("工会宝箱"),T::Castle,TEXT("第一个带宝撤退的勇者会为工会扬名。\n名望 +2，明日多一位顾客。"),0},
        {TEXT("虚弱药水"),T::Chest,TEXT("可直接与饮食混合。\n虚弱  ·  伤害减半，直到驱散或死亡。"),0},
        {TEXT("虚弱药水"),T::Inn,TEXT("可与饮食混合。饮用或被施加后\n造成的伤害减半，直到驱散或死亡。"),0},
        {TEXT("虚弱麦酒"),T::Inn,TEXT("比普通麦酒更容易让人上头。\n虚弱  ·  造成的伤害降至一半。"),2},
        {TEXT("吉利丁片"),T::Inn,TEXT("甜品师的好帮手。"),2},
        {TEXT("苹果"),T::Inn,TEXT("一天一个果。"),2},
        {TEXT("来自大大魔王的信01"),T::Inn,TEXT("点击再次阅读。\n无法售出或丢弃。"),0},
        {TEXT("果馅面包"),T::Inn,TEXT("让人吃完心情愉悦的甜品。"),5},
        {TEXT("果味啤酒"),T::Inn,TEXT("让人不留神就会喝多的果味饮料。"),5},
        {TEXT("粘滞药水"),T::Inn,TEXT("可与饮食混合。僵硬  ·  移动和攻击\n速度降低 25%，直到驱散或死亡。"),0},
        {TEXT("虚弱面包"),T::Inn,TEXT("虚弱  ·  造成的伤害降至一半。"),2},
        {TEXT("虚弱拉丝面包"),T::Inn,TEXT("虚弱  ·  造成的伤害降至一半。"),5},
        {TEXT("虚弱果馅面包"),T::Inn,TEXT("虚弱  ·  造成的伤害降至一半。"),5},
        {TEXT("虚弱果味啤酒"),T::Inn,TEXT("虚弱  ·  造成的伤害降至一半。"),5},
        {TEXT("粘滞麦酒"),T::Inn,TEXT("僵硬  ·  移动和攻击速度降低 25%。"),2},
        {TEXT("粘滞面包"),T::Inn,TEXT("僵硬  ·  移动和攻击速度降低 25%。"),2},
        {TEXT("粘滞拉丝面包"),T::Inn,TEXT("僵硬  ·  移动和攻击速度降低 25%。"),5},
        {TEXT("粘滞果馅面包"),T::Inn,TEXT("僵硬  ·  移动和攻击速度降低 25%。"),5},
        {TEXT("粘滞果味啤酒"),T::Inn,TEXT("僵硬  ·  移动和攻击速度降低 25%。"),5},
        {TEXT("小麦"),T::Inn,TEXT("每份小麦可酿一杯麦酒，或烤一份面包。\n在收摊时向商人补货。"),1},
        #include "GuildTrial/Campaign/Goods.inl"
    };
    static_assert(UE_ARRAY_COUNT(Goods)==Stock);
    return Goods[int(Item)];
}

#include "GuildTrial/FlowRecipes.inl"
#include "GuildTrial/WorkroomLayout.inl"

struct FState
{
    FChamber Rooms[Count]={ERoom::Entry,ERoom::Broken,ERoom::Broken,ERoom::Broken,
                        ERoom::Floor,ERoom::Broken,ERoom::Floor,ERoom::Throne,
                        ERoom::Broken,ERoom::Broken,ERoom::Broken,ERoom::Broken};
    int Goods[Stock]={},Gold=10,Souls=0,Threat=0,HP=HpMax;
    int WingMask=0,DeviceMask=0; // Owned upgrades, including packed equipment.
    FWorkrooms Shops;
    bool OwnsKit(int Id)const
    {return Atelier::Piece(Id) && (Id<4 || (DeviceMask&(1<<(Id-4)))!=0);}
    bool StoredKit(int Id)const{return OwnsKit(Id) && Shops.Find(Id)<0;}
    bool Installed(int I)const
    {return Atelier::Site(I) && Shops.Find(I)>=0 && Shops.Find(I+4)==Shops.Find(I);}
    bool HasWing(int I)const{return (WingMask&(1<<I))!=0;}
    double Edge(int I)const{return HasWing(I)?1360.:800.;}
    bool Anchor=false, Placed[3]={true,true,true};
    int CrystalRaids=0;
    bool HasCrystal=false,Disguised=false,Summoned=false;
    uint32 Recipes=0;
    int& Qty(EItem Item){return Goods[int(Item)];}
    int Qty(EItem Item)const{return Goods[int(Item)];}
    // A removable gate in the library drill. Never persisted into a campaign.
    bool LibraryDrill=false;
    int Doors=Court::Spine;
    bool Joined(int From,int To)const
    {
        return Open(From) && Open(To) && !Shuttered(From,To);
    }
    int Carved()const
    {
        int Result=0;
        for(int J=0;J<Court::Choices;++J)
        {
            const auto& Pair=Court::Pairs()[J];
            if(Joined(Pair.First,Pair.Last))Result|=1<<J;
        }
        return Result;
    }
    bool Shuttered(int From,int To)const
    {
        if(Court::Linear())return (Doors&Court::MaskOf(From,To))==0;
        return LibraryDrill && ((From==9 && To==Dais) || (From==Dais && To==9));
    }
    bool Open(int I) const {return I>=0 && I<Count && Rooms[I]!=ERoom::Broken;}
    bool operator==(const FState& R)const
    {
        for(int I=0;I<Count;++I)if(Rooms[I]!=R.Rooms[I])return false;
        for(int I=0;I<Stock;++I)if(Goods[I]!=R.Goods[I])return false;
        for(int I=0;I<3;++I)if(Placed[I]!=R.Placed[I])return false;
        return Doors==R.Doors && LibraryDrill==R.LibraryDrill && Gold==R.Gold && HP==R.HP && Souls==R.Souls && Threat==R.Threat && Anchor==R.Anchor && WingMask==R.WingMask && DeviceMask==R.DeviceMask && Shops==R.Shops
            && CrystalRaids==R.CrystalRaids && HasCrystal==R.HasCrystal && Disguised==R.Disguised && Summoned==R.Summoned && Recipes==R.Recipes;
    }
    TArray<int> Route(int From=Gate,int To=Dais,int Avoid=-1)const
    {
        if(From<0 || From>=Count || To<0 || To>=Count)return {};
        int Via[Count], Queue[Count], Head=0,Tail=1;
        for(int& I:Via)I=-1;
        Via[From]=From;Queue[0]=From;
        while(Head<Tail && Via[To]<0)
        {
            const int I=Queue[Head++];
            // Search authored connections, including offset doorways and bridges.
            for(int J:Court::Exits(I))
            {
                if(J==Avoid || !Open(J) || Via[J]>=0 || Shuttered(I,J))continue;
                Via[J]=I;Queue[Tail++]=J;
            }
        }
        TArray<int> R;
        if(Via[To]<0)return R;
        for(int I=To;I!=From;I=Via[I])R.Insert(I,0);
        R.Insert(From,0);return R;
    }
};

// Work surfaces and seating are also the source of the picking and path bounds.
inline bool Fusion()
{
    // Unflagged TideLane (including PIE) and the normal launcher use the merged world.
    // Explicit test routes can still replay the original authored story in isolation.
    return GuildLaunch::Entry().Merged;
}
struct FInnLayout
{
    V2 Stations[3],Tables[3],Seats[3],Trader,Portal;
};
inline const FInnLayout& Tavern()
{
    static const FInnLayout Original={
        {{-581,-446},{-210,-455},{180,-450}},{{-502,197},{-14,259},{0,-193}},
        {{-162,-80},{-470,305},{162,-80}},{544,128},{563,-386}};
    static const FInnLayout Trade={
        {{-405,393},{-474,-378},{322,347}},{{-343,-14},{343,-14},{0,301}},
        {{-155,175},{0,164},{155,175}},{622,323},{0,-409}};
    return Fusion()?Trade:Original;
}
inline V2 AtStation(int I)
{
    static const V2 Stops[]={{-445,546},{-475,-235},{291,489}};
    return Fusion()?Stops[I]:Tavern().Stations[I]+V2(0,132);
}
inline const V2 HallSeal(555,52);
inline const V2 SmithSpot(571,-307),Herbs(-875,741),Kettle(427,714),HostSpot(0,459);
inline const V2 StaffDoor(225,621),Landing(0,-406),InnerDoor(0,-765);
inline const V2 CellarOffset(225,1570);
constexpr double CellarZ=-188.;
inline const V2 BarLanding(225,478);
inline EItem Furniture(int I){return I==2?EItem::Counter:EItem::Table;}
inline EItem Product(int I){return EItem(int(EItem::Ale)+I);}
inline V2 Radius(int I){return I==2?V2(355,62):V2(115,110);}

#include "GuildTrial/InnLayout.inl"

struct FWalk
{
    double MinX=-723.,MaxX=723.,MinY=-485.,MaxY=520.;
    struct FRect {V2 L,H;};
    TArray<FRect> Barriers;
    explicit FWalk(const FState& Data,bool bInFree,bool Back=false)
    {
        auto Add=[&](V2 P,V2 R){Barriers.Add({P-R,P+R});};
        if(Fusion())
        {
            if(Back)
            {
                MinX=-916.;MaxX=916.;MinY=-535.;MaxY=533.+Atelier::Apron;
                Dining::CellarWalls(Data,Add);
                return;
            }
            MinX=-Data.Edge(0)+60.;MaxX=Data.Edge(1)-60.;
            Dining::Obstacles(Data,bInFree,Add);
            return;
        }
        for(int I=0;I<3;++I)
        {
            Add(Tavern().Stations[I],{I==1?149.:111.,119.});
            if(Data.Placed[I]) Add(Tavern().Tables[I],Radius(I)+V2(38,37));
        }
        // Fixed scenery still blocks walking with the counter packed away.
        for(double Sign:{-1.,1.})Add({Sign*635.,-200.},{165.,63.});
        Add({-685.,-480.},{94.,90.});
        Add({-632.,454.},{150.,93.});
        Add({695.,-3.},{90.,153.});
        Add({664.,387.},{133.,128.});
        if(Data.Placed[2])for(double Sign:{-1.,1.})Add({Sign*162.,-80.},{69.,73.});
        for(int I=0;I<2;++I)if(Data.Placed[I])
            for(double Sign:{-1.,1.})Add(Tavern().Tables[I]+V2(Sign*(I?139.:144.),0.),{68.,71.});
        if(bInFree){Add(Tavern().Trader,{69,70});Add({-664,256},{64,62});Add({176,300},{58,68});}
        else{Add(Tavern().Seats[A],{58,65});Add(Tavern().Seats[C],{58,65});}
    }
    static bool Inside(V2 P,FRect R){return P.X>R.L.X && P.X<R.H.X && P.Y>R.L.Y && P.Y<R.H.Y;}
    bool Valid(V2 P) const
    {
        if(P.X<MinX || P.X>MaxX || P.Y<MinY || P.Y>MaxY)return false;
        for(auto R:Barriers)if(Inside(P,R))return false;
        return true;
    }
    V2 Safe(V2 P)const
    {
        P.X=FMath::Clamp(P.X,MinX+3.,MaxX-3.);P.Y=FMath::Clamp(P.Y,MinY+5.,MaxY-4.);
        if(Valid(P))return P;
        V2 Nearest(471,-256);
        double Best=1.e9;
        auto Try=[&](V2 Q)
        {
            const double D=(P-Q).SizeSquared();
            if(D<Best && Valid(Q)){Nearest=Q;Best=D;}
        };
        for(auto R:Barriers)
        {
            Try({R.L.X-1,P.Y});Try({R.H.X+1,P.Y});Try({P.X,R.L.Y-1});Try({P.X,R.H.Y+1});
            for(double X:{R.L.X-2,R.H.X+2})for(double Y:{R.L.Y-2,R.H.Y+2})Try({X,Y});
        }
        return Nearest;
    }
    bool Clear(V2 From,V2 To)const
    {
        for(const auto& R:Barriers)
        {
            double Near=0,Far=1;
            auto Slab=[&](double X,double D,double L,double H)
            {
                if(FMath::Abs(D)<1.e-5)return X>L && X<H;
                const double U=(L-X)/D,V=(H-X)/D;
                Near=FMath::Max(Near,FMath::Min(U,V));Far=FMath::Min(Far,FMath::Max(U,V));
                return Near<Far;
            };
            if(Slab(From.X,To.X-From.X,R.L.X,R.H.X) && Slab(From.Y,To.Y-From.Y,R.L.Y,R.H.Y))return false;
        }
        return true;
    }
    TArray<V2> Find(V2 From,V2 Goal)const
    {
        TArray<V2> P={Safe(From),Safe(Goal)};
        for(const auto& R:Barriers)
            for(double X:{R.L.X-2,R.H.X+2})for(double Y:{R.L.Y-2,R.H.Y+2})
                if(Valid({X,Y}))P.Add({X,Y});
        TArray<double> Cost;Cost.Init(1.e9,P.Num());Cost[0]=0;
        TArray<int> Prev;Prev.Init(-1,P.Num());
        TArray<bool> Done;Done.Init(false,P.Num());
        for(;;)
        {
            int N=-1;
            for(int I=0;I<P.Num();++I)if(!Done[I] && (N<0 || Cost[I]<Cost[N]))N=I;
            if(N<0 || N==1 || Cost[N]>=1.e9)break;
            Done[N]=true;
            for(int J=1;J<P.Num();++J)
            {
                const double D=Cost[N]+V2::Distance(P[N],P[J]);
                if(!Done[J] && D<Cost[J] && Clear(P[N],P[J])){Cost[J]=D;Prev[J]=N;}
            }
        }
        TArray<V2> Path;
        if(Prev[1]<0)return Path;
        for(int I=1;I>0;I=Prev[I])Path.Insert(P[I],0);
        if((From-P[0]).Size()>1.)Path.Insert(P[0],0);
        return Path;
    }
};

struct FHero
{
    bool Present=false, Flee=false, Gone=false, Shield=false, Potion=false;
    bool Weak=false,Stiff=false;
    TArray<int> Itinerary;
    double Power(int I)const{return Attack(I)*(Weak?.5:1.);}
    double Pace()const{return Stiff?.75:1.;}
    int HP=0, Sanity=-1;
    double Blind=0, Swing=0, Hurt=0, Fall=0, Turn=90;
    V2 At=V2::ZeroVector;
    uint16 Visited=0;
    bool Alive()const{return Present && !Gone && HP>0;}
    bool Forward()const{return Alive() && !Flee;}
};
struct FResult
{
    int Kills=0,Escaped=0,Coin=0,Souls=0,Threat=0,Blocks=0;
    bool Won=false;
};
struct FFloat
{
    V2 At;
    FString Text;
    uint32 Color;
    double Remaining=1.,Height=198;
};
}
