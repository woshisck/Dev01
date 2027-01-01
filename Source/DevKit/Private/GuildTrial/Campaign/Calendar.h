#pragma once
#include "GuildTrial/Campaign/Ledger.h"

namespace GuildFlow01::Charter
{
enum class EEvent : uint8 { Quiet, Pedlar, Market, Scouts, Siege, Search, Wreck, Alchemists, Sale };
struct FHeadline {const TCHAR* Title;const TCHAR* Body;};
constexpr FHeadline Stories[]={
    {TEXT("平淡无事"),TEXT("村道上没有陌生的脚印。今天照常营业，给过路的冒险者和村民备些吃喝吧。")},
    {TEXT("行商借宿"),TEXT("今日从远方来了一名矮人行商，在酒馆停留一天。他带来了家乡的特产，也很愿意在酒馆里补充一些物资。")},
    {TEXT("黑市商人"),TEXT("一名鬼鬼祟祟的黑袍旅者悄悄向你亮出小臂上的烙印。那块黑水商会的印记代表着他的身份，以及那些见不得光的违禁品。")},
    {TEXT("业余探险队"),TEXT("斥候发现一队探险者正朝着城堡行进。这一行人似乎准备得不够充足，队尾还有三人没跟上。")},
    {TEXT("标准讨伐队"),TEXT("城防哨塔接连升起警报。一支装备齐整的勇者讨伐队正沿主道逼近，重甲前锋开路，后续梯队还带着法师和牧师。")},
    {TEXT("定期盘查"),TEXT("城防稽查队带着文书与嗅探犬突击造访酒馆，声称要清查可疑物资与非法销赃。他们在试探你是不是露出马脚的魔物。")},
    {TEXT("遇袭的商队残骸"),TEXT("一支商队在半路遇袭，马车残骸与货箱还卡在险地。趁城防巡逻队赶到之前，正是派人搜刮一番的好时机。")},
    {TEXT("药剂师远征队"),TEXT("一支药剂师远征队在酒馆外扎营。他们带着蒸馏器、样本瓶与狂热的学术执念，盯上了地牢中的魔物和实验材料。")},
    {TEXT("黑市清仓"),TEXT("黑水商会的联络人压低声音。今天有一批货急着出清，只要有现钱，就能用远低于市价的成本把好东西抱走。")}
};
inline const FHeadline& Headline(EEvent Id){return Stories[int(Id)];}
inline bool IsRaid(EEvent Id){return Id==EEvent::Scouts || Id==EEvent::Siege || Id==EEvent::Alchemists;}
inline bool Trader(EEvent Id){return Id==EEvent::Pedlar || Id==EEvent::Market || Id==EEvent::Sale;}
struct FCalendar
{
    int Day=0,Chance=25,Roll=0;
    EEvent Ordinary=EEvent::Quiet,Extra=EEvent::Quiet,Today=EEvent::Quiet;
    bool Pending=false,Held=false,Special=false,Selected=false,Closed=false,StoodDown=false;
    bool Resolved=false,Escalated=false;
    void Dawn(FRandomStream& R)
    {
        // Both slots advance even on misses. Omit all entries marked 暂无 before drawing.
        ++Day;
        const EEvent Base[]={EEvent::Quiet,R.RandRange(0,1)?EEvent::Pedlar:EEvent::Market,
                             EEvent::Scouts,R.RandRange(0,1)?EEvent::Quiet:EEvent::Pedlar,EEvent::Siege};
        constexpr EEvent High[]={EEvent::Search,EEvent::Wreck,EEvent::Alchemists,EEvent::Sale};
        Ordinary=Base[(Day-1)%5];
        Extra=Day>=6?High[(Day-6)%4]:EEvent::Quiet;
        Roll=Day>=6?R.RandRange(1,100):0;
        const bool Drawn=Roll>0 && Roll<=Chance;
        Special=Drawn && Ordinary!=EEvent::Siege;
        if(Day>=6)Chance=Drawn?25:FMath::Min(100,Chance+25);
        Today=Special?Extra:Ordinary;
        Pending=true;Held=Selected=Closed=StoodDown=Resolved=Escalated=false;
    }
    bool Raid()const{return !Pending && IsRaid(Today) && !Resolved;}
    bool Checkpoint()const{return !Pending && !Resolved && (Today==EEvent::Search || Today==EEvent::Wreck);}
    bool Decide(bool Accept,int Suspicion)
    {
        if(!Pending)return false;
        Selected=Special && Accept;
        Pending=Held=false;Today=Selected?Extra:Ordinary;
        if(Today==EEvent::Search && Suspicion>200){Escalated=true;Today=EEvent::Siege;}
        return true;
    }
};

enum class EShop : uint8 { Supply, Pedlar, Black, Crown };
struct FOffer{I Id;int Cost,Limit=1;bool Souls=false;};
constexpr FOffer Dealer[]={{I::Apple,2,-1},{I::Gelatin,2,-1},{I::Wheat,1,-1}};
constexpr FOffer Pedlar[]={{I::Axe,30},{I::Bomb,30},{I::Pick,100},{I::Log,40},{I::Spirits,10,20}};
constexpr FOffer Black[]={{I::Fire,30},{I::Bomb,30},{I::Wing,10,10},{I::Axe,40},{I::WeakPotion,40},{I::StickyPotion,40}};
constexpr FOffer Crown[]={{I::Fire,5,-1,true},{I::Axe,5,-1,true},{I::Rocks,10,-1,true},{I::Log,8,-1,true},
    {I::Slime,10,-1},{I::Gargoyle,5,-1},{I::Goblins,5,-1,true},{I::Knight,15,-1,true},{I::Bomb,1,-1,true},
    {I::Chain,2,-1,true},{I::Nest,10,-1,true},{I::Cage,5,-1,true}};
inline TConstArrayView<FOffer> Offers(EShop Id)
{
    switch(Id)
    {
    case EShop::Supply:return Dealer;
    case EShop::Pedlar:return Pedlar;
    case EShop::Black:return Black;
    default:return Crown;
    }
}
inline bool Buys(EShop Id,I Item)
{
    if(!Price(Item))return false;
    if(Id==EShop::Black)return true;
    return Id==EShop::Pedlar && (Food(Item) || Drink(Item) || (ShelfOf(Item)==EShelf::Gear && !Broken(Item)));
}
constexpr const TCHAR* Merchants[]={TEXT("常驻供货商"),TEXT("矮人行商"),TEXT("黑市商人"),TEXT("大大魔王")};
constexpr const TCHAR* Roles[]={TEXT("游侠"),TEXT("冒险者战士"),TEXT("盔甲守卫"),TEXT("法师"),TEXT("牧师"),TEXT("村民")};
constexpr int Hungry=1,Thirsty=2;
struct FGuest
{
    int Role=5,Wants=0,Remaining=0,Stars=0;
    uint8 Poison=0;
    FString Tip,Reply;
    bool Heard=false;
    double Departed=-1;
    TArray<V2> ExitPath;
    bool Seated(double Now)const{return Remaining || Departed<0. || Now-Departed<3.;}
    bool Accepts(I Item)const{return (Remaining&Hungry && Food(Item)) || (Remaining&Thirsty && Drink(Item));}
    FString Request()const
    {
        if(!Remaining)return Reply;
        return Remaining==3?TEXT("来份吃的和酒"):Remaining==2?TEXT("我好渴"):TEXT("想吃点东西");
    }
};
struct FService
{
    TArray<FGuest> Guests;
    int Bought[Stock]={};
    int Tips=0,Earnings=0;
    void Open(FRandomStream& R)
    {
        *this=FService{};
        const int Visitors=R.RandRange(4,6);
        for(int J=0;J<Visitors;++J)
        {
            FGuest& G=Guests.AddDefaulted_GetRef();
            if(J<2)
            {
                G.Role=R.RandRange(0,2);
                constexpr const TCHAR* Clues[]={TEXT("游侠只待三回合，别等他走了才放陷阱。"),
                    TEXT("战士通常打头阵。酒里有点怪味，他也喝不出来。"),
                    TEXT("盔甲守卫走得慢，铁甲再厚也挡不住火。")};
                G.Tip=Clues[G.Role];
            }
            G.Wants=G.Remaining=R.RandRange(1,3);
        }
    }
    int Waiting()const
    {
        int N=0;
        for(const auto& Guest:Guests)N+=Guest.Remaining!=0;
        return N;
    }
    FString Chatter(double Age,int Day)const
    {
        if(Day==1 && !Earnings && Age<16.)return TEXT("点客人挑选现货    ·    紫色气泡里有情报");
        if(!Waiting())return TEXT("客人已离席，可以继续备货或结束营业");
        const int Beat=int(Age/9.);
        if(Age-Beat*9.>5.)return {};
        FRandomStream Pick(Day*319+Beat);
        const int Start=Pick.RandRange(0,Guests.Num()-1);
        for(int J=0;J<Guests.Num();++J)
        {
            const auto& Guest=Guests[(J+Start)%Guests.Num()];
            if(!Guest.Remaining)continue;
            if(Guest.Stars<0)return TEXT("客人嘀咕着「店里好像少了些桌椅。」");
            if(Guest.Stars>0)return TEXT("客人赞叹道「这味道，别处还真吃不着！」");
            const TCHAR* Talk[]={TEXT("游侠「快进快出，路上多一步都别停。」"),TEXT("战士「听说有人拿麦酒和面做面包？」"),
                TEXT("盔甲守卫「这身甲够厚，就是怕火。」"),TEXT("村民「隔壁商人只肯收完好的铁剑。」"),
                TEXT("村民「苹果和面包烤在一块儿，香得很。」"),TEXT("村民「酒里放点苹果，果香能飘满整间屋。」")};
            return Talk[Guest.Role==5?Pick.RandRange(3,5):Guest.Role];
        }
        return {};
    }
    int Count(int Mark)const
    {
        int N=0;
        for(const auto& G:Guests)
        {
            const int Score=G.Remaining?-1:FMath::Clamp(G.Stars,-1,1);
            N+=Score==Mark;
        }
        return N;
    }
};

// Patrols check types and pieces of furniture, never individual stack slots.
struct FTier { int MaxValue,Kinds,Places,Bribe; };
constexpr FTier Tiers[]={{30,1,2,50},{60,1,2,80},{100,2,3,150},{150,3,3,200},{180,4,4,300},{200,5,5,-1}};
constexpr const TCHAR* Hides[]={TEXT("西侧圆桌"),TEXT("东侧圆桌"),TEXT("吧台内柜"),TEXT("供货木柜"),TEXT("酒桶夹层"),TEXT("后厨书架")};
struct FSearch
{
    I Cache[UE_ARRAY_COUNT(Hides)]={};
    I Carry=I::None;
    TArray<I> Targets;
    TArray<int> Draw;
    FTier Level=Tiers[0];
    bool Hiding=false;
    void Begin(int Suspicion,const FState& D,FRandomStream& R)
    {
        Hiding=false;Carry=I::None;Targets.Reset();Draw.Reset();
        for(const auto& T:Tiers)if(Suspicion<=T.MaxValue){Level=T;break;}
        TArray<I> Pool;
        for(int J=0;J<Stock;++J)if(Contraband(I(J)))Pool.Add(I(J));
        while(Targets.Num()<Level.Kinds && Pool.Num())
        {
            const int J=R.RandRange(0,Pool.Num()-1);
            Targets.Add(Pool[J]);Pool.RemoveAtSwap(J);
        }
        TArray<int> Locations;
        for(int J=0;J<int(UE_ARRAY_COUNT(Hides));++J)
        {
            Cache[J]=I::None;
            if(J>=3 || D.Placed[J])Locations.Add(J);
        }
        while(Draw.Num()<Level.Places && Locations.Num())
        {
            const int J=R.RandRange(0,Locations.Num()-1);
            Draw.Add(Locations[J]);Locations.RemoveAtSwap(J);
        }
    }
    int Where(I Id)const
    {
        for(int J=0;J<int(UE_ARRAY_COUNT(Hides));++J)if(Cache[J]==Id)return J;
        return -1;
    }
    I Found(const FState& D,FRandomStream& R)const
    {
        if(Hiding)
        {
            for(int J:Draw)if(Cache[J]!=I::None)return Cache[J];
            return I::None;
        }
        TArray<I> Matches;
        for(I Id:Targets)if(D.Qty(Id))Matches.Add(Id);
        return Matches.Num()?Matches[R.RandRange(0,Matches.Num()-1)]:I::None;
    }
};
}
