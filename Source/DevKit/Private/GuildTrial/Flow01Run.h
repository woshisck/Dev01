#pragma once
#include "GuildTrial/FusionMorning.h"

namespace GuildFlow01
{
// Persistent data is intentionally separated from one raid and one temporary
// workshop. Starting a test does not mutate the saved pre-sandbox state.
struct FRun
{
    FState Data,BeforeBox,BeforeTest;
    EBeat Beat=EBeat::Book, Destination=EBeat::Sit;
    EBag Bag=EBag::Shut;
    int Page=0,Focus=-1,Profile=-1,Speed=1,FloorFlash=-1,Bell=-1;
    bool Second=false,Endless=false,Testing=false,Building=false,Shop=false,WantReset=false;
    bool Seen=false,ShowHP=false,HasChest=false,HasPantry=false,Menu=false;
    double Age=0,Time=0,Glow=0,NoticeTime=0,EntryTime=0;
    FString Notice;
    TArray<int> Road;
    TArray<V2> Way;
    V2 Position=Tavern().Portal;
    double Facing=110,PickTime=0;
    FHero Heroes[3];
    int Monster[Count]={};
    double Jets[Count]={},Bounce[Count]={};
    FResult Result;
    double Along=0,RunBack=0,Cooldown=0,Dust=0,KingStrike=0,KingHit=0;
    double EnemyClock=0,DefenderClock=0;
    int RoomIndex=0,Clash=-1;
    bool Drank=false,HasStaff=false;
    V2 StaffPoint=V2::ZeroVector;
    TArray<FFloat> Floats;
    int UserRate=1;
    #include "GuildTrial/FusionMarket.inl"
    #include "GuildTrial/FusionNight.inl"
    explicit FRun(){Road=Data.Route();}
    bool Inn()const {return (Beat>=EBeat::Sit && Beat<=EBeat::ToCastle) || Beat==EBeat::Free;}
    bool Combat()const {return Beat==EBeat::March || Beat==EBeat::Escape;}
    bool Held()const {return Beat==EBeat::Ash || Beat==EBeat::Panic;}
    bool Timed()const
    {
        return (Beat>=EBeat::Pause && Beat<=EBeat::Ash) || (Beat>=EBeat::Build && Beat<=EBeat::ReadyAgain)
            || Beat==EBeat::Panic || Beat==EBeat::Escape || Beat==EBeat::Drink;
    }
    bool CanTime()const
    {
        return Combat() || Beat==EBeat::Ready || Beat==EBeat::ReadyAgain ||
            (Fusion() && (Inn() || Beat==EBeat::Castle || Beat==EBeat::Sandbox) && !Held() && !Modal());
    }
    bool Seal()const {return Beat==EBeat::ToInn || Beat==EBeat::ToCastle || Beat==EBeat::Rest || Beat==EBeat::Free || Beat==EBeat::Castle || Beat==EBeat::Sandbox;}
    bool Modal()const {return Menu || Shop || WantReset || Beat==EBeat::Results || Beat==EBeat::Panic || Beat==EBeat::Explain;}
    bool CanInspectRoom()const {return !Inn() && Beat>=EBeat::Warning && !Modal() && Beat!=EBeat::Crossing;}
    bool TimeStopped()const{return Held() || ((Timed() || CanTime()) && Speed==0) || Menu ||
        (Live && (Desk==EPlace::Board || Beat==EBeat::Results));}
    bool CanCast()const {return Beat==EBeat::Ash || (Combat() && ShowHP && Cooldown<=0. && Clash==Dais);}
    bool Have(EItem Item)const{return Item!=EItem::None && Data.Qty(Item)>0;}
    bool AcceptTab(EBag T)const
    {
        if(Beat==EBeat::Pack)return T==EBag::Castle;
        if(Beat==EBeat::LayTrap || Beat<EBeat::Pack || Beat==EBeat::Crossing || Held() || Modal())return false;
        if(Live && !Testing)return (Planning() && T==EBag::Castle && !Panel()) || (Trading() && Building && T==EBag::Inn);
        return T==EBag::Castle || (T==EBag::Inn && HasPantry) || (T==EBag::Chest && HasChest);
    }
    void SetBeat(EBeat Step)
    {
        Beat=Step;Age=0.;Focus=Profile=-1;NoticeTime=0;
    }
    void Note(const FString& S,double Seconds=2.3){Notice=S;NoticeTime=Seconds;}
    void Pop(V2 At,const FString& S,uint32 Tint=0xffc366,double Height=198.)
    {Floats.Add({At,S,Tint,1.,Height});}
    void PageNext()
    {
        if(Page<5){++Page;Age=0;}
        else SetBeat(EBeat::Repair);
    }
    void Deselect()
    {
        if(WantReset){WantReset=false;return;}
        if(Menu){Menu=false;return;}
        if(Shop){Shop=false;Bag=EBag::Shut;return;}
        if(Live && (Panel() || Workshop())){CloseDesk();return;}
        Focus=Profile=-1;
    }
    void ChooseRoom(int I)
    {
        if(I<0 || I>=Count || Inn() || Modal())return;
        if(Beat==EBeat::Repair || Beat==EBeat::Recover)
        {
            if(I!=OldTrap)return;
        }
        else if(!CanInspectRoom() || Held() || (Beat>=EBeat::Pause && Beat<=EBeat::Play))return;
        Focus=I;Profile=-1;
    }
    void Repair()
    {
        const int I=Focus;
        const bool First=Beat==EBeat::Repair && I==OldTrap;
        if(!First && Beat!=EBeat::Sandbox && !Planning())return;
        if(I<0 || Data.Rooms[I]!=ERoom::Broken || (!Testing && Data.Gold<RepairCost))return;
        if(!Testing) Data.Gold-=RepairCost;
        Data.Rooms[I]=ERoom::Floor;
        FloorFlash=I;Glow=.94;Focus=-1;Bell=0;Road=Data.Route();
        if(Planning())PlanRoad();
        if(First)SetBeat(EBeat::Spark);
    }
    void Recover()
    {
        if(Planning() && Focus>=0 && Focus<Count)
        {
            auto& Type=Data.Rooms[Focus];
            if(Type!=ERoom::Slime && Type!=ERoom::Fire && Type!=ERoom::Treasure)return;
            ++Data.Qty(Type==ERoom::Slime?EItem::Slime:Type==ERoom::Fire?EItem::Fire:EItem::Coffer);
            Monster[Focus]=0;Type=ERoom::Floor;Bag=EBag::Castle;Bell=0;Focus=-1;return;
        }
        if(Beat!=EBeat::Sandbox && (Beat!=EBeat::Recover || Focus!=OldTrap))return;
        if(Focus<0 || (!Testing && Data.Gold<ReclaimCost))return;
        ERoom& R=Data.Rooms[Focus];
        if(R!=ERoom::Fire && R!=ERoom::Slime)return;
        if(!Testing)Data.Gold-=ReclaimCost;
        ++Data.Qty(R==ERoom::Fire?EItem::Fire:EItem::Slime);
        R=ERoom::Floor;Monster[Focus]=0;FloorFlash=Focus;Glow=.55;
        Focus=-1;Bag=EBag::Castle;Bell=0;
        if(!Testing)SetBeat(EBeat::PutSlime);
    }
    bool CanPlace(EItem Item,int I)const
    {
        if(!Have(Item) || I<0 || I>=Count || Data.Rooms[I]!=ERoom::Floor)return false;
        if(Planning())return Item==EItem::Fire || Item==EItem::Slime || (Item==EItem::Coffer && TreasureCell()<0);
        if(Beat==EBeat::Sandbox)return Item==EItem::Fire || Item==EItem::Slime;
        if(Beat==EBeat::PutSlime)return Item==EItem::Slime && I==OldTrap;
        return Item==EItem::Fire && ((Beat==EBeat::LayTrap && I==OldTrap) || (Beat==EBeat::PutFire && I==NewTrap));
    }
    void Place(EItem Item,int I)
    {
        if(!CanPlace(Item,I)){Note(TEXT("请把物品拖到亮起的空房间。"));return;}
        --Data.Qty(Item);
        Data.Rooms[I]=Item==EItem::Fire?ERoom::Fire:Item==EItem::Coffer?ERoom::Treasure:ERoom::Slime;
        Monster[I]=Item==EItem::Slime?40:0;
        FloorFlash=I;Glow=.68;Focus=-1;Bell=0;
        if(Beat==EBeat::LayTrap){Bag=EBag::Shut;SetBeat(EBeat::Warning);}
        else if(Beat==EBeat::PutSlime)SetBeat(EBeat::PutFire);
        else if(Beat==EBeat::PutFire)SetBeat(EBeat::CloseBuild);
    }
    void ToggleBag(EBag T)
    {
        if(!AcceptTab(T))return;
        Focus=Profile=-1;
        Bag=Bag==T?EBag::Shut:T;
        if(Beat==EBeat::Pack)SetBeat(EBeat::LayTrap);
    }
    void ToggleBuild()
    {
        if(Beat==EBeat::Free)
        {
            if(Live && (Workshop() || Panel()))return;
            if(Live && Building && (!Data.Placed[0] || !Data.Placed[1] || !Data.Placed[2]))
            {Note(TEXT("先把桌椅和吧台放好，再继续接待客人。"));return;}
            Building=!Building;Bag=Building?EBag::Inn:EBag::Shut;
            Way.Reset();Focus=Profile=-1;
        }
        else if(Beat==EBeat::Build || Beat==EBeat::ReadyAgain)
        {
            const bool First=Beat==EBeat::Build;
            if(First)++Data.Qty(EItem::Slime);
            Building=true;Bag=EBag::Castle;
            SetBeat(First?EBeat::Recover:EBeat::CloseBuild);
        }
        else if(Beat==EBeat::CloseBuild){Building=false;Bag=EBag::Shut;SetBeat(EBeat::ReadyAgain);}
    }
    void ToggleBox()
    {
        if(Beat==EBeat::Castle)
        {
            BeforeBox=Data;Testing=true;Data.Qty(EItem::Fire)=Data.Qty(EItem::Slime)=5;
            SetBeat(EBeat::Sandbox);Bag=EBag::Castle;
        }
        else if(Beat==EBeat::Sandbox)
        {
            Data=BeforeBox;Testing=false;SetBeat(EBeat::Castle);Bag=EBag::Shut;
        }
        else return;
        ResetRaid();Road=Data.Route();Glow=0;if(Planning())PrepareNight();
    }
    void Travel()
    {
        if(!Seal() || (Live && !CanTransfer()))return;
        if(Testing)ToggleBox();
        Destination=Endless?(Inn()?EBeat::Castle:EBeat::Free):Inn()?EBeat::Return:EBeat::Sit;
        SetBeat(EBeat::Crossing);
        Bag=EBag::Shut;Way.Reset();Shop=Building=false;Bell=0;
        ResetRaid();Glow=0;
    }
    void Arrive()
    {
        SetBeat(Destination);
        if(Fusion() && Beat==EBeat::Free)
        {
            if(!Live)BeginBusiness(false);
            else if(EndDay)OpenBusiness();
            else{Position=HostSpot;Facing=-90;Desk=EPlace::None;}
            return;
        }
        if(Planning()){PrepareNight();return;}
        if(Inn())
        {
            Position=Fusion()?HostSpot:Tavern().Portal;Facing=Fusion()?-90.:140.;
            if(Beat==EBeat::Sit) Spawn(false);
        }
        if(Beat==EBeat::Return)
        {
            Second=true;Spawn(true);
        }
    }
    int NeededStation()const
    {
        return Beat==EBeat::Ale?0:Beat==EBeat::Bread?1:Beat==EBeat::Baby?2:-1;
    }
    bool Available(int I)const
    {
        return !Live && I>=0 && I<3 && (NeededStation()==I || (Beat==EBeat::Free && !Building));
    }
    bool Near(int I)const
    {
        return V2::Distance(Position,Tavern().Stations[I])<188.;
    }
    void Walk(V2 Goal)
    {
        if(!Inn() || Modal() || Building || WorkLeft>0 || QueueOrder>=0)return;
        Profile=Focus=-1;
        if(FMath::Abs(Goal.X)>829 || FMath::Abs(Goal.Y)>640)return;
        Way=FWalk(Data,Endless).Find(Position,Goal);
        if(!Way.Num()) Note(TEXT("这里过不去，试着绕到另一边。"));
    }
    void Collect(int I)
    {
        if(!Available(I) || !Near(I) || PickTime>0 || Modal())return;
        const EItem Item=Product(I);
        Way.Reset();PickTime=.23;Facing=FMath::RadiansToDegrees(FMath::Atan2(Tavern().Stations[I].Y-Position.Y,Tavern().Stations[I].X-Position.X));
        ++Data.Qty(Item);HasPantry=true;Bag=EBag::Inn;Bell=1;
        Pop(Position,FString(Good(Item).Name)+TEXT("  +1"));
        if(Beat!=EBeat::Free)SetBeat(I==0?EBeat::Bread:I==1?EBeat::Baby:EBeat::Mix);
    }
    void Interact()
    {
        if(!Inn() || Building || Modal())return;
        for(int I=0;I<3;++I)if(Available(I) && Near(I)){Collect(I);return;}
        if(Trading())
        {
            if(Workshop() || Panel())return;
            for(auto Spot:{EPlace::Bench,EPlace::Rack,EPlace::Garden,EPlace::Nest,EPlace::Smithy,EPlace::Lab,EPlace::Dealer})
                if((Position-StopAt(Spot)).Size()<114.){AskFor(Spot);return;}
            if(Seller()>=0)AskFor(EPlace::Guest);
            return;
        }
        if(Beat==EBeat::Free && (Position-Tavern().Trader).Size()<190)OpenTrade();
    }
    void Combine(EItem From,EItem To)
    {
        const bool Recipe=(From==EItem::Bread && To==EItem::Baby) || (To==EItem::Bread && From==EItem::Baby);
        if(!Recipe || !Have(From) || !Have(To) || (Beat!=EBeat::Mix && Beat!=EBeat::Free))
        {Note(TEXT("把面包和小史莱姆拖到一起。"));return;}
        --Data.Qty(From);--Data.Qty(To);++Data.Qty(EItem::Stretch);Bell=1;
        if(Beat==EBeat::Mix)SetBeat(EBeat::ServeA);
        Note(TEXT("合成成功    拉丝面包  +1"),1.55);
    }
    void Give(EItem Item,int Who)
    {
        const bool First=Who==A && Item==EItem::Ale && Beat==EBeat::ServeA;
        const bool Last=Who==C && Item==EItem::Stretch && Beat==EBeat::ServeC;
        if(!Have(Item) || !(First || Last))
        {Note(Beat==EBeat::ServeA?TEXT("先把麦酒交给盔甲战士。"):TEXT("看看客人头上的需求气泡。"));return;}
        --Data.Qty(Item);Data.Gold+=Good(Item).Price;Bell=1;
        SetBeat(First?EBeat::ServeC:EBeat::Thank);
        Pop(Tavern().Seats[Who],FString::Printf(TEXT("+%d 金币"),Good(Item).Price),0xffd378,94);
        if(Last)Bag=EBag::Shut;
    }
    void OpenTrade()
    {
        if(Trading()){AskFor(EPlace::Dealer);return;}
        if(Beat!=EBeat::Free || Building)return;
        Way.Reset();Focus=Profile=-1;Shop=true;Bag=EBag::Chest;
    }
    void Sell(EItem Item)
    {
        if(!Shop || !Have(Item) || Good(Item).Tab!=EBag::Chest || Beat!=EBeat::Free)return;
        --Data.Qty(Item);Data.Gold+=Good(Item).Price;Bell=1;
        Note(FString::Printf(TEXT("已售出%s    +%d 金币"),Good(Item).Name,Good(Item).Price),1.7);
    }
    void RemoveFurniture()
    {
        if(!Building || Beat!=EBeat::Free || Focus<0 || Focus>2 || !Data.Placed[Focus])return;
        Data.Placed[Focus]=false;++Data.Qty(Furniture(Focus));Bag=EBag::Inn;Bell=0;Focus=-1;NoticeTime=0;
    }
    bool Fits(EItem Item,int I)const
    {
        return Beat==EBeat::Free && Building && I>=0 && I<3 && !Data.Placed[I] && Furniture(I)==Item && Have(Item);
    }
    void PutFurniture(EItem Item,int I)
    {
        if(!Fits(Item,I)){Note(TEXT("家具只能放回亮起的对应位置。"));return;}
        Data.Placed[I]=true;--Data.Qty(Item);
        Position=FWalk(Data,true).Safe(Position);
        Focus=-1;Bell=0;NoticeTime=0;
    }
    #include "GuildTrial/Flow01Raid.inl"
};
}
