#pragma once
#include "GuildTrial/FusionMorning.h"
#include "GuildTrial/Campaign/Season.h"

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
    double Monster[Count]={};
    double Jets[Count]={},Bounce[Count]={};
    FResult Result;
    double Along=0,RunBack=0,Cooldown=0,Dust=0,KingStrike=0,KingHit=0;
    double EnemyClock=0,DefenderClock=0;
    int RoomIndex=0,Clash=-1;
    bool Drank=false,HasStaff=false;
    V2 StaffPoint=V2::ZeroVector;
    TArray<FFloat> Floats;
    bool Preview=false;
    bool FullHouse()const{return Trading() && Building && Preview;}
    int UserRate=1;
    #include "GuildTrial/FusionMarket.inl"
    #include "GuildTrial/FusionNight.inl"
    #include "GuildTrial/FlowChapter.inl"
    #include "GuildTrial/FlowWaves.inl"
    #include "GuildTrial/Campaign/Conduct.inl"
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
    bool Seal()const
    {
        if(Formal())return !Year.InBattle() && !Building;
        return Beat==EBeat::ToInn || Beat==EBeat::ToCastle || Beat==EBeat::Rest || Beat==EBeat::Free ||
               Beat==EBeat::Castle || Beat==EBeat::Sandbox;
    }
    bool Modal()const {return Menu || Shop || WantReset || Sheet!=EPage::None || Beat==EBeat::Audience || Beat==EBeat::Results || Beat==EBeat::Panic || Beat==EBeat::Explain;}
    bool CanInspectRoom()const {return !Inn() && Beat>=EBeat::Warning && !Modal() && Beat!=EBeat::Crossing;}
    bool TimeStopped()const{return Held() || ((Timed() || CanTime()) && Speed==0) || Menu ||
        (Live && (Desk==EPlace::Board || Beat==EBeat::Results));}
    bool CanCast()const {return Beat==EBeat::Ash || (Combat() && ShowHP && Cooldown<=0. && Clash==Dais);}
    bool Have(EItem Item)const{return int(Item)>=0 && int(Item)<Stock && Data.Qty(Item)>0;}
    bool AcceptTab(EBag T)const
    {
        if(Beat==EBeat::Pack)return T==EBag::Castle;
        if(Beat==EBeat::LayTrap || Beat<EBeat::Pack || Beat==EBeat::Crossing || Held() || Modal())return false;
        if(Live && !Testing)return (Planning() && T==EBag::Castle && !Panel()) || (Trading() && Building && T==EBag::Inn);
        if(Chapter())return T==EBag::Castle || (T==EBag::Inn && (HasPantry || HasChest));
        return T==EBag::Castle || (T==EBag::Inn && HasPantry) || (T==EBag::Chest && HasChest);
    }
    void SetBeat(EBeat Step)
    {
        EndWire();Beat=Step;Age=0.;Focus=Profile=-1;NoticeTime=0;RoomView=-1;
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
        if(Wiring && !Modal()){if(WireFrom>=0)WireFrom=-1;else EndWire();return;}
        if(Sheet!=EPage::None){CloseSheet();return;}
        if(Formal() && !Menu && !WantReset){Year.Aim=Year.Area=-1;Year.Drop=EItem::None;return;}
        if(WantReset){WantReset=false;return;}
        if(Menu){Menu=false;return;}
        if(Shop)
        {
            Shop=false;Bag=EBag::Shut;
            if(ClosingShop){ClosingShop=false;Travel();}
            return;
        }
        if(Fitting){Equip(-1);return;}
        if(Live && (Panel() || Workshop())){CloseDesk();return;}
        Focus=Profile=-1;
    }
    void ChooseRoom(int I)
    {
        if(!Court::Listed(I) || Inn() || Modal())return;
        if(Wiring){WireAction(Court::InspectBay+I);return;}
        if(Formal()){TargetRoom(I);return;}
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
    #include "GuildTrial/FrostgateBuild.inl"
    void ToggleBag(EBag T)
    {
        if(!AcceptTab(T))return;
        RibbonStart=0;
        Focus=Profile=-1;
        Bag=Bag==T?EBag::Shut:T;
        if(Beat==EBeat::Pack)SetBeat(EBeat::LayTrap);
    }
    void ToggleBuild()
    {
        if(Beat==EBeat::Free)
        {
            if(Chapter() && (Backstage || OnStairs() || Modal()))return;
            if(Formal() && !Building && !Authorize())return;
            if(Live && (Workshop() || Panel() || Backstage || CrewBusy()))return;
            if(Live && Building && (!Data.Placed[0] || !Data.Placed[1] || !Data.Placed[2]))
            {Note(TEXT("先把桌椅和吧台放好，再继续接待客人。"));return;}
            Preview=false;Building=!Building;Bag=Building?EBag::Inn:EBag::Shut;
            if(Formal())Year.SetShelf(Building?Charter::EShelf::Special:Charter::EShelf::Meals);
            Way.Reset();Focus=Profile=-1;
        }
        else if(Beat==EBeat::Build || Beat==EBeat::ReadyAgain)
        {
            const bool First=Beat==EBeat::Build;
            if(First && !Chapter())++Data.Qty(EItem::Slime);
            Building=true;Bag=EBag::Castle;
            SetBeat(First?EBeat::Recover:EBeat::CloseBuild);
        }
        else if(Beat==EBeat::CloseBuild){Building=false;Bag=EBag::Shut;SetBeat(EBeat::ReadyAgain);}
    }
    void ToggleBox()
    {
        if(Chapter() && (Sheet!=EPage::None || (Data.Summoned && !Testing)))return;
        Farewell=0.;RibbonStart=0;ShowPath=false;
        if(Beat==EBeat::Castle)
        {
            BeforeBox=Data;Testing=true;Data.Qty(EItem::Fire)=Data.Qty(EItem::Slime)=5;
            if(Chapter())Data.CrystalRaids=0;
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
        if(Formal()){ChangeSide();return;}
        if(!Seal() || (Live && !CanTransfer()))return;
        if(Chapter() && (Modal() || OnStairs() || Building || Backstage || Data.Summoned))return;
        if(Chapter() && Beat==EBeat::Free && ServedSinceTrade)
        {
            OpenTrade();ClosingShop=Shop;
            return;
        }
        Farewell=0.;ShowPath=false;RibbonStart=0;
        if(Testing)ToggleBox();
        Destination=Endless?(Inn()?EBeat::Castle:EBeat::Free):Inn()?EBeat::Return:EBeat::Sit;
        if(Chapter() && Destination==EBeat::Return)Destination=EBeat::Audience;
        SetBeat(EBeat::Crossing);
        Bag=EBag::Shut;Way.Reset();Shop=Building=false;Bell=0;
        ResetRaid();Glow=0;
    }
    void Arrive()
    {
        SetBeat(Destination);
        if(Fusion() && !Chapter() && Beat==EBeat::Free)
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
            if(Beat==EBeat::Free && Chapter())
            {
                Data.DeviceMask|=1<<3;Data.Shops.Sites[3].Machine=3;
                Position=FWalk(Data,true).Safe(HostSpot);RestingGuests();
            }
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
        if(Chapter())return Backstage && StationOpen() && !Building && I>=0 && I<3;
        return (!Fusion() || Backstage) && !Live && I>=0 && I<3 && (NeededStation()==I || (Beat==EBeat::Free && !Building));
    }
    bool Near(int I)const
    {
        return !OnStairs() && (!Fusion() || Backstage) && V2::Distance(Position,Tavern().Stations[I])<188.;
    }
    void Walk(V2 Goal)
    {
        if(!Inn() || Modal() || Building || WorkLeft>0 || QueueOrder>=0)return;
        Profile=Focus=-1;
        const double Limit=Backstage?1010.:Fusion()?Data.Edge(Goal.X>0?1:0)+29.:829.;
        if(FMath::Abs(Goal.X)>Limit || (Backstage?(Goal.Y< -640. || Goal.Y>640.+Atelier::Apron):FMath::Abs(Goal.Y)>640.))return;
        Way=FWalk(Data,Endless,Backstage).Find(Position,Goal);
        if(!Way.Num()) Note(TEXT("这里过不去，试着绕到另一边。"));
    }
    void Collect(int I)
    {
        if(Chapter()){MakeNow(I);return;}
        if(!Available(I) || !Near(I) || PickTime>0 || Modal())return;
        const EItem Item=Product(I);
        Way.Reset();PickTime=.23;Facing=FMath::RadiansToDegrees(FMath::Atan2(Tavern().Stations[I].Y-Position.Y,Tavern().Stations[I].X-Position.X));
        if(Fusion() && I==2 && !Live && !Chapter())ChangeFloor(false);
        ++Data.Qty(Item);HasPantry=true;Bag=EBag::Inn;Bell=1;
        Pop(Position,FString(Good(Item).Name)+TEXT("  +1"));
        if(Beat!=EBeat::Free)
        {
            SetBeat(I==0?EBeat::Bread:I==1?EBeat::Baby:EBeat::Mix);
        }
    }
    void Interact()
    {
        if(!Inn() || Building || Modal() || OnStairs())return;
        if(Chapter() && Backstage)return;
        for(int I=0;I<3;++I)if(Available(I) && Near(I)){Collect(I);return;}
        if(Trading())
        {
            if(Workshop() || Panel() || Fitting)return;
            for(auto Spot:{EPlace::Bench,EPlace::Rack,EPlace::Garden,EPlace::Nest,EPlace::Smithy,EPlace::Lab,EPlace::Dealer})
                if(Downstairs(Spot)==Backstage && (!Backstage || Data.Shops.Find(TradeId(Spot))>=0) && (Position-StopAt(Data,Spot)).Size()<114.){AskFor(Spot);return;}
            if(!Backstage && Seller()>=0)AskFor(EPlace::Guest);
            return;
        }
        if(Beat==EBeat::Free && !Backstage && (Position-Tavern().Trader).Size()<190)OpenTrade();
    }
    void Combine(EItem From,EItem To)
    {
        if(Chapter()){Blend(From,To);return;}
        const bool Recipe=(From==EItem::Bread && To==EItem::Baby) || (To==EItem::Bread && From==EItem::Baby);
        if(!Recipe || !Have(From) || !Have(To) || (Beat!=EBeat::Mix && Beat!=EBeat::Free))
        {Note(TEXT("把面包和小史莱姆拖到一起。"));return;}
        --Data.Qty(From);--Data.Qty(To);++Data.Qty(EItem::Stretch);Bell=1;
        if(Beat==EBeat::Mix)SetBeat(EBeat::ServeA);
        Note(TEXT("合成成功    拉丝面包  +1"),1.55);
    }
    void Give(EItem Item,int Who)
    {
        if(Chapter()){Serve(Item,Who);return;}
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
        if(Formal()){CounterAction(DayCall::Visit,0);return;}
        if(Trading()){AskFor(EPlace::Dealer);return;}
        if(!DealerHere() || Building || Backstage || OnStairs() || Modal())return;
        RibbonStart=0;
        Way.Reset();Focus=Profile=-1;Shop=true;ServedSinceTrade=false;Bag=Chapter()?EBag::Inn:EBag::Chest;
    }
    void Sell(EItem Item)
    {
        if(!Shop || !Have(Item) || Good(Item).Tab!=EBag::Chest || Good(Item).Price<=0 || !DealerHere())return;
        --Data.Qty(Item);Data.Gold+=Good(Item).Price;Bell=1;
        Note(FString::Printf(TEXT("已售出%s    +%d 金币"),Good(Item).Name,Good(Item).Price),1.7);
    }
    void RemoveFurniture()
    {
        if(!Building || Beat!=EBeat::Free || Focus<0 || Focus>2 || !Data.Placed[Focus])return;
        if(Formal() && !Authorize())return;
        if(Live && TableInUse(Focus)){Note(TEXT("还有客人在用，等客人离开再收起。"));return;}
        const auto Item=Furniture(Focus);
        Data.Placed[Focus]=false;++Data.Qty(Item);Bag=EBag::Inn;Bell=0;Focus=-1;NoticeTime=0;
        if(Formal())Year.Reveal(Item,Data);
        else if(Chapter())ShowItem(Item);
    }
    bool Fits(EItem Item,int I)const
    {
        return (!Formal() || !Year.Locked(true)) && Beat==EBeat::Free && Building && I>=0 && I<3 && !Data.Placed[I] && Furniture(I)==Item && Have(Item);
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
