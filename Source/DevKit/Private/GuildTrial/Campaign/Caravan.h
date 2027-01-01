#pragma once
#include "GuildTrial/Campaign/Calendar.h"

namespace GuildFlow01::Charter
{
struct FSite {int Column,Row,Alert,Exits;const TCHAR* Title;const TCHAR* Hint;};
constexpr FSite Sites[]={
    {0,0,0,12,TEXT("绕行林间"),TEXT("安全接近马车，不取物资")},
    {0,2,1,24,TEXT("直插外围"),TEXT("30 金币或基础素材 ×1")},
    {1,0,0,32,TEXT("散落补给袋"),TEXT("普通药水或食物 ×1")},
    {1,1,1,96,TEXT("破损行李箱"),TEXT("45 金币，有机会找到普通物资")},
    {1,2,2,64,TEXT("带锁铁箱"),TEXT("高价物品或违禁品 ×1")},
    {2,0,-1,384,TEXT("躲入阴影"),TEXT("捡到 20 金币")},
    {2,2,2,768,TEXT("强撬暗格"),TEXT("80 金币或稀有素材 ×1")},
    {3,0,-1,1024,TEXT("清理痕迹"),TEXT("抹除撬痕与脚印")},
    {3,1,2,1024,TEXT("搜刮主货舱"),TEXT("高价物品或违禁品 ×1，40 金币")},
    {3,2,1,1024,TEXT("翻找账本信物"),TEXT("50 金币，结算后怀疑度 −5")},
    {4,1,0,0,TEXT("撤离"),TEXT("按警戒值结算")}
};
struct FCaravan
{
    int Alert=0,Gold=0,Last=-1,Path=0;
    TArray<I> Loot;
    bool Allows(int J)const{return J>=0 && J<10 && (((Last<0?3:Sites[Last].Exits)>>J)&1);}
    bool Choose(int J,FRandomStream& R)
    {
        if(!Allows(J))return false;
        Last=J;Path|=1<<J;Alert=FMath::Max(0,Alert+Sites[J].Alert);
        constexpr I Supply[]={I::Apple,I::Gelatin,I::Wheat};
        constexpr I FoodBag[]={I::FruitBread,I::Bread,I::WeakPotion,I::StickyPotion};
        constexpr I Treasure[]={I::Heavy,I::Bomb,I::Chain,I::Log,I::Wand,I::Axe,I::Rocks,I::Goblins,I::Pick,I::Fire};
        switch(J)
        {
        case 1:if(R.RandRange(0,1))Gold+=30;else Loot.Add(Supply[R.RandRange(0,2)]);break;
        case 2:Loot.Add(FoodBag[R.RandRange(0,3)]);break;
        case 3:Gold+=45;if(R.RandRange(1,100)<=20)Loot.Add(Supply[R.RandRange(0,2)]);break;
        case 4:case 8:Loot.Add(Treasure[R.RandRange(0,UE_ARRAY_COUNT(Treasure)-1)]);if(J==8)Gold+=40;break;
        case 5:Gold+=20;break;
        case 6:if(R.RandRange(0,1))Gold+=80;else Loot.Add(R.RandRange(0,1)?I::Crystal:I::Wing);break;
        case 9:Gold+=50;break;
        default:break;
        }
        return true;
    }
    FString Pack()const
    {
        FString List=FString::Printf(TEXT("%d 金币"),Gold);
        for(I Id:Loot)List+=FString(TEXT("  ·  "))+Name(Id);
        return List;
    }
    FString Settle(FState& D,int& Suspicion,FRandomStream& R)
    {
        if(Last<7 || Last>=10)return FString();
        FString Result=Alert<3?TEXT("顺利脱身"):Alert<5?TEXT("仓皇撤离"):TEXT("撞见巡逻队");
        if(Alert>=5)
        {
            if(!Loot.Num()){Gold-=Gold/2;Result+=TEXT("，丢掉一半金币");}
            else
            {
                int Highest=-1;
                TArray<int> Same;
                for(int J=0;J<Loot.Num();++J)
                {
                    int Value=Price(Loot[J]);
                    for(const auto& Offer:Crown)if(Offer.Id==Loot[J])Value=FMath::Max(Value,Offer.Cost*(Offer.Souls?5:1));
                    if(Value>Highest){Highest=Value;Same.Reset();}
                    if(Value==Highest)Same.Add(J);
                }
                const int Lost=Same[R.RandRange(0,Same.Num()-1)];
                Result+=FString(TEXT("，丢掉"))+Name(Loot[Lost]);Loot.RemoveAt(Lost);
            }
        }
        const int Before=Suspicion;
        Suspicion=FMath::Max(0,Suspicion+(Alert>=5?20:Alert>=3?10:0)-(Last==9?5:0));
        D.Gold+=Gold;
        for(I Id:Loot)++D.Qty(Id);
        Last=10;Path|=1024;
        return Result+FString::Printf(TEXT("   ·   怀疑度 %+d"),Suspicion-Before);
    }
};
}
