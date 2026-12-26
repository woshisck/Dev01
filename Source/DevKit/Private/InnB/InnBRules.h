#pragma once
namespace InnB
{
enum class EPlace { Letter, Shop, Dusk, Keep, Rumor, Books, Palace, Fallen, Morning, Plan, Report };
enum class EPanel { None, Guest, Market, Bench, Cabinet, Trap, Forge, Stock, Garden, Lab, Shut };
enum class ETask { Idle, Walk, Serve, Mix, Load, Collect, Catch, Craft, Train, Brew };
enum class EVisit { Waiting, In, Counter, ToTable, Eating, Out, Refused, Gone };
enum class ELeg { Door, Branch, Room, Join, Gate, King, Duel, Down };
enum class ECmd {
    None, Begin, Left, Right, Leave, Deliver, Reject, Farmer, Mill, Cabinet, Hatch, Mix, Load, Collect,
    BuyFlour, BuyAle, BuyIron, BuyHide, BuyMalt, BuyHerb, Forge, Train, Stock, ShopMore, BuyBread, BuyTrap, BuyMist, Mend, Catch, Castle, Ledger, Home, Sleep,
    Cancel, Pause, Continue, Restart, Confirm, Help, Retry, Sound, Speed, TrayTarget, Upper, Lower,
    MorningOpen, Closed, TakeBreak, Garden, SowGrain, SowFlower, Gather, MillGrain, MaltGrain, Lab, Grind,
    Stir, Distill, Repeat, SellBatch, CollectGoo, AdoptImp, Talk, Lie, SpikeGold, SpikeDaze, ClearDose,
    Fix, BuildChest, BuildSpikes, ClearRoom, Fight, Retort, TurnPage, Flash, StockNext, SelectOne, SelectTwo,
    SelectThree, SelectFour, SelectFive, VisitBar, VisitKeep, Nursery, Rooms, SellGrain, SellFlower,
    Guild, Previous, Later, PostUp, PostDown, Commission, Special, MoveFire, SetGuard, Gate, RestorePlan,
    Mon, Tue, Wed, Thu, Fri, Sat, SunDay, RewindDay, Replan, ResumeDay, NewWeek, Backdrop,
    Bread, Ale, Potion, Sword, Coat, Flour, Water, Iron, Dough, Gold, Slime, Mist, WornSword, WornCoat, Herb, Malt, Hide, Goo, Nail, Bloom, Wheat, Greed, Dizzy, Imp, End
};
enum EGood : int32 { Bread, Ale, Potion, Sword, Coat, Flour, Water, Iron, Dough, Gold, Slime, Mist, WornSword, WornCoat, Herb, Malt, Hide, Goo, Nail, Bloom, Wheat, Greed, Dizzy, Imp, Count };
inline ECmd Pick(int I){return ECmd(int(ECmd::Bread)+I);}
inline int Id(ECmd C){return int(C)-int(ECmd::Bread);}
inline bool Item(ECmd C){return C>=ECmd::Bread && C<ECmd::End;}
struct FGood { const TCHAR* Name; int Price; int Bit; const TCHAR* Desc; };
constexpr FGood Goods[Count]={
    {TEXT("劣质黑面包"),3,4,TEXT("填饱肚子，战斗属性不变。")},
    {TEXT("劣质麦芽酒"),4,8,TEXT("解渴，战斗属性不变。")},
    {TEXT("红药水"),6,32,TEXT("随身药水，入城时生命增加 3。")},
    {TEXT("短剑"),8,64,TEXT("入城时攻击增加 1。")},
    {TEXT("皮甲"),8,128,TEXT("入城时防御增加 1。")},
    {TEXT("面粉"),0,256,TEXT("加井水揉面，送进发酵室过夜。")},
    {TEXT("井水"),0,0,TEXT("酒馆水井免费取用。")},
    {TEXT("铁锭"),0,512,TEXT("在铁匠台搭配皮革锻造装备。")},
    {TEXT("面团"),0,1024,TEXT("放入发酵室，过一夜做成 4 份黑面包。")},
    {TEXT("一袋金币"),0,1,TEXT("花 1 金，贪财的勇者会追着钱袋走。")},
    {TEXT("史莱姆"),0,2,TEXT("伏击伤害随等级从 7 提升到 9、11。")},
    {TEXT("迷雾"),0,16,TEXT("迷路 5 秒，损失 3 生命。")},
    {TEXT("残损短剑"),0,0,TEXT("在铁匠台打磨成短剑。")},
    {TEXT("破旧皮甲"),0,0,TEXT("在铁匠台修补成皮甲。")},
    {TEXT("草药"),0,0,TEXT("加井水，在工作台制作红药水。")},
    {TEXT("麦芽"),0,0,TEXT("加井水，一次酿两杯麦芽酒。")},
    {TEXT("皮革"),0,0,TEXT("和铁锭一起锻造短剑或皮甲。")},
    {TEXT("史莱姆黏液"),0,0,TEXT("培育窝每晚可采集，和月光花调成眩晕剂。")},
    {TEXT("小恶魔指甲"),0,0,TEXT("喂小恶魔麦芽酒，和月光花调成贪婪剂。")},
    {TEXT("月光花"),0,0,TEXT("在花圃种植，两种魔药都要用。")},
    {TEXT("小麦"),0,0,TEXT("在花圃制成面粉或麦芽。")},
    {TEXT("贪婪剂"),0,0,TEXT("遇金币必追，入房后分心少攻一次。")},
    {TEXT("眩晕剂"),0,0,TEXT("遇史莱姆眩晕，延迟四秒并少攻两次。")},
    {TEXT("小恶魔"),0,2048,TEXT("伏击扣 5 生命，偷回 2 金。")}
};
struct FProfile {const TCHAR* Name; const TCHAR* Job; const TCHAR* Habit; int Bait,Hp,Atk,Def;};
constexpr FProfile Guests[]={
    {TEXT("阿洛"),TEXT("见习剑士"),TEXT("贪财"),Gold,16,5,2},
    {TEXT("米娅"),TEXT("林地游侠"),TEXT("贪吃"),Bread,15,5,2},
    {TEXT("希露"),TEXT("巡游药师"),TEXT("好酒"),Ale,17,6,1},
    {TEXT("莱恩"),TEXT("佣兵"),TEXT("贪财"),Gold,20,6,2}
};
inline const FVector2D Door(0,-338), MillSpot(-530,-85), RackSpot(530,-85), ForgeSpot(535,95);
inline double TableX(int N) {return N?244.:-244.;}
inline FVector2D Chair(int N){return {TableX(N),-114};}
inline FVector2D Room(int N){return {0,N?222.:-222.};}
inline FVector2D Visitor(double T,int Index)
{
    const FVector2D Bend(Index?130.:-130.,-217);
    return T<.5? FMath::Lerp(Door,Bend,T*2.):FMath::Lerp(Bend,Chair(Index),T*2.-1.);
}
struct FVisit
{
    int Role=0,Want=Bread,Seat=0;
    EVisit State=EVisit::Waiting;
    float Age=0;
    bool Paid=false,Talked=false,Lied=false,Exposed=false;
    int Effect=-1;
    bool Special=false;
    // Defaults preserve the two-seat InnB stage. GuildFusion supplies measured
    // travel times for the actual chair selected at the point of sale.
    float TableTravel=2.1f,MealTime=3.4f,DoorTravel=2.6f;
    void Change(EVisit To){State=To;Age=0;}
};
struct FStock
{
    FGuildLedger Guild;
    static constexpr int MaxLife=38;
    int Qty[Count]={3,3,0,0,0,0,0,0,0,4,0,0,0,0,0,1,0};
    int Fame=0,Defeated=0,Remember[4]={-1,-1,-1,-1},BonusGuest=0;
    int Life=MaxLife,Essence=0;
    bool HasTrap=false;
    int SlimeLevel=1;
    int SlimeDamage()const{return 7+(SlimeLevel-1)*2;}
    int& Coins(){return Qty[Gold];}
};
// Switching scenes swaps only the local controls. Orders, crops, inventory and
// the dungeon encounter belong to the whole run, regardless of the camera.
struct FDesk
{
    EPlace Place=EPlace::Letter;
    EPanel Panel=EPanel::None;
    ETask Task=ETask::Idle;
    float Work=0,Elapsed=0,At=0,NoticeTime=0,ActionAge=20;
    int Talking=-1,Tray=-1,Recipe=Dough,Slots=0;
    int BookPage=0,Magic=-1,Blend=Dizzy,Made=-1;
    double Powder=0.,Swirl=0.;
    FString Notice;
    bool Busy()const{return Task!=ETask::Idle && Task!=ETask::Walk;}
};
struct FRun : FStock, FDesk
{
    bool Chronicle=FParse::Param(FCommandLine::Get(),TEXT("InnCTutorial"));
    FDesk Other;
    FVector2D Position{0,356};
    double Face=-90.;
    TArray<FVector2D> Route;
    float Clock=0,PaidAge=20;
    int Day=1,Sales=0,Revenue=0,Costs=0,Slain=0,PaidTable=-1,Num=2;
    FVisit Orders[4];
    bool DynamicSeating=false;
    bool Formula=false,Baking=false,Ripe=false,FreshBread=false,GotCard=false;
    float FarmerAge=0;
    // Each invasion has a fixed movement speed. Input never advances it.
    FStock BeforeRaid;
    int Index=0,EnemyLife=0,EnemyMax=0,EnemyAtk=0,EnemyDef=0,Path=-1;
    int Placed[2]{},Lures=0,Hits=0;
    ELeg Leg=ELeg::Door;
    FVector2D Hero{-574,0};
    double Facing=0;
    float Age=0,SpikeAge=20,HeroHitAge=20,KingHitAge=20,SlimeAge=20,Fog=0;
    bool HeroTurn=true;
    bool InBar()const {return Place==EPlace::Morning||Place==EPlace::Letter||Place==EPlace::Shop||Place==EPlace::Dusk;}
    bool Night()const {return Place==EPlace::Keep;}
    bool AllDone()const
    {
        for(int i=0;i<Num;i++)if(Orders[i].State!=EVisit::Gone)return false;
        return true;
    }
    bool AtPalace()const{return Place==EPlace::Palace;}
    bool CanTrain()const{return AtPalace() && HasTrap && Qty[Slime]>0 && Qty[Bread]>0 && SlimeLevel<3;}
    // Defence results must stay fixed when the player returns to repair loot or buy supplies.
    int RaidLoot[Count]={},RaidSpending=0,RaidLoss=0;
    int Loot(int I)const{return RaidLoot[I];}
    bool InWorkshop()const{return Panel==EPanel::Bench || Panel==EPanel::Forge || Panel==EPanel::Trap;}
    int SeatAt(int N)const
    {
        for(int i=0;i<Num;i++)if(Orders[i].Seat==N && Orders[i].State==EVisit::Counter)return i;
        return -1;
    }
    void Say(const FString& Text,float Duration=5.f){Notice=Text;NoticeTime=Duration;}
    void ClearPanel(){Magic=-1;BookPage=0;Panel=EPanel::None;Talking=-1;Tray=-1;Slots=0;}
    void Go(EPlace To){ClearPanel();Place=To;At=0;NoticeTime=0;}
    #include "InnB/InnBTravel.inl"
    #include "InnB/InnBBusiness.inl"
    #include "InnC/Week.inl"
    #include "InnC/Expedition.inl"
    void Trade(int Good,int Price,int Amount)
    {
        if(Day==1 && !RaidWon && Good!=Flour && (Good!=Malt || !Formula))return;
        if(Coins()<Price){Say(TEXT("金币不够，这笔买卖先放一放。"));return;}
        Coins()-=Price;Costs+=Price;Qty[Good]+=Amount;
        if(Good==Flour && !Formula)
        {
            Formula=true;ClearPanel();
            Say(TEXT("农户送了配方。去左边的工作台，把面粉和井水揉在一起。"),8);
        }
        else Say(FString::Printf(TEXT("买入%s × %d　花了 %d 金"),Goods[Good].Name,Amount,Price));
    }
    bool CanServe()const
    {
        return Panel==EPanel::Guest && Talking>=0 && Orders[Talking].State==EVisit::Counter &&
            Tray==Orders[Talking].Want && Qty[Tray]>0;
    }
    bool CanLoad()const{return Qty[Dough]>0 && !Ripe && !Baking;}
    bool CanEndShop()const{return InBar() && ReadyToFight();}
    int Worn()const{return Recipe==Sword?WornSword:WornCoat;}
    int Ingredient()const{return Recipe==Dough?Flour:Recipe==Ale?Malt:Herb;}
    bool Restoring()const{return Panel==EPanel::Forge && (Slots&(1<<Worn()))!=0;}
    int Need()const
    {
        if(Panel==EPanel::Trap)return (1<<Bread)|(1<<Ale);
        if(Panel==EPanel::Forge)return Restoring()?1<<Worn():(1<<Iron)|(1<<Hide);
        return (1<<Ingredient())|(1<<Water);
    }
    bool CanMake()const
    {
        if(!InWorkshop() || Slots!=Need())return false;
        for(int i=0;i<Count;++i)if(i!=Water && (Slots&(1<<i)) && Qty[i]<=0)return false;
        if(Panel==EPanel::Trap)return AtPalace() && HasTrap;
        if(!InBar())return false;
        if(Panel==EPanel::Forge)return Day>1 && (Recipe==Sword || Recipe==Coat);
        return Recipe==Ale || (Recipe==Potion && Day>1) ||
            (Recipe==Dough && Formula && !Baking && !Ripe && !Qty[Dough]);
    }
    void Select(int I)
    {
        if(Panel==EPanel::Guest)
        {
            if(Qty[I]<=0){Say(TEXT("货架上没有这件货。先去备货，客人会等你。"));return;}
            Tray=I==Tray?-1:I;
            if(Tray>=0 && I!=Orders[Talking].Want) Say(FString::Printf(TEXT("客人想要%s"),Goods[Orders[Talking].Want].Name));
            else NoticeTime=0;
        }
        else if(InWorkshop())
        {
            if(I!=Water && !Qty[I]){Say(TEXT("材料不足"),2);return;}
            if(Panel==EPanel::Forge)
            {
                if(I==Worn()){Slots=Restoring()?0:1<<I;NoticeTime=0;return;}
                if(I!=Iron && I!=Hide)return;
                if(Restoring())Slots=0;
            }
            if(!(Need()&(1<<I)))return;
            Slots^=1<<I;NoticeTime=0;
        }
    }
    static float Duration(ETask T)
    {
        return T==ETask::Walk?0.f:T==ETask::Serve?1.25f:T==ETask::Mix||T==ETask::Craft?3.1f:T==ETask::Catch?3.8f:T==ETask::Train?2.5f:1.6f;
    }
    void Finish()
    {
        switch(Task)
        {
        case ETask::Brew: CompleteBrew();break;
        case ETask::Mix:
            if(!CanMake())break;
            --Qty[Flour];++Qty[Dough];Say(TEXT("揉好的面团还不能卖。送去右边的发酵室过夜。"));break;
        case ETask::Craft:
            if(CanMake())
            {
                for(int i=0;i<Count;i++)if(i!=Water && (Slots&(1<<i)))--Qty[i];
                Qty[Recipe]+=Recipe==Ale?2:1;
            }
            break;
        case ETask::Load:
            if(!CanLoad())break;
            --Qty[Dough];Baking=true;Say(TEXT("面团已入柜。过一夜，能收 4 份黑面包。"));break;
        case ETask::Collect:
            if(!Ripe)break;
            Qty[Bread]+=4;Ripe=false;FreshBread=true;Say(TEXT("收获 4 份劣质黑面包，可以卖给勇者或诱捕史莱姆。"));break;
        case ETask::Catch:
            if(!CanMake())break;
            --Qty[Bread];--Qty[Ale];++Qty[Slime];GotCard=true;
            Say(TEXT("诱捕成功！史莱姆卡已入库。下次守城时拖进房间伏击。"),9);break;
        case ETask::Train:
            if(CanTrain()){--Qty[Bread];++SlimeLevel;}
            break;
        default: break;
        }
        if(Task!=ETask::Walk) ClearPanel();
        Task=ETask::Idle;Work=Elapsed=0;
    }
    bool ChestUsed=false,Escape=false,FlashUsed=false,Triggered=false;
    int Escaped=0,Stolen=0,Shield=0,Effect=-1;
    float EffectAge=20,ImpAge=20,BlockAge=20;
    bool HasBox()const{return Day>=2 && Blueprint==1 && !ChestUsed;}
    bool HasSpikes(int R)const{return (R==0 && !Chronicle) || (R==1 && Day>=2 && Blueprint==2);}
    bool Retreat(int R)const{return R==1 && HasBox();}
    bool Recalls()const{return Returner(Orders[Index].Role);}
    int RoomDamage(int R)const
    {
        const int Bits=Placed[R];
        return BurnFor(R)+(HasSpikes(R)?5:0)+((Bits&2)?SlimeDamage():0)+((Bits&16)?3:0)+((Bits&2048)?5:0);
    }
    int Predict(int R,int Extra,int PartyIndex=-1)const
    {
        const int Bits=Placed[R]|Extra;
        const auto& Order=Orders[PartyIndex<0?Index:PartyIndex];
        const int Role=Order.Role;
        const int Desired=Profile(Role).Bait;
        int Score=(HasBox() && R==1)?2:0;
        if(Chronicle)Score+=PartyScore(R,Role);
        else if(Recalls() && Remember[Role]==R)--Score;
        if(!R && Order.Lied)Score+=3;
        if(Bits&Goods[Desired].Bit)Score+=4;
        else if(Desired==Bread && (Bits&(256|1024)))Score+=2;
        else if(Bits&(32|64|128|512))Score+=2;
        if(Order.Effect==Greed && (Bits&1))Score+=10;
        return Score;
    }
    int PredictFor(int I)const{return Predict(0,0,I)>Predict(1,0,I)?0:1;}
    void Ward()
    {
        if(Night() && Leg==ELeg::Duel && !FlashUsed && !Shield)
        {FlashUsed=true;Shield=1;Say(TEXT("石像鬼会挡住下一击。"));}
    }
    const FProfile& Opponent()const{return Profile(Orders[Index].Role);}
    int Raiders()const {return Chronicle?InvasionSize(Day):Day==1?1:FMath::Min(Day,Num);}
    void BeginEnemy()
    {
        const auto& Stats=Opponent();
        const int Bought=Orders[Index].Paid?Orders[Index].Want:-1;
        EnemyLife=EnemyMax=Stats.Hp+(Bought==Potion?3:0);
        EnemyAtk=Stats.Atk+(Bought==Sword?1:0);
        EnemyDef=Stats.Def+(Bought==Coat?1:0);
        FlashUsed=Triggered=Escape=false;Shield=0;ImpAge=EffectAge=20;Effect=Orders[Index].Effect;
        Leg=ELeg::Door;Hero={-574,0};Age=0;Facing=0;Fog=0;Path=-1;HeroTurn=true;
        SpikeAge=HeroHitAge=KingHitAge=SlimeAge=20;
        if(Chronicle){EnterQuest();return;}
        if(Day==1)Say(TEXT("阿洛认钱。把一袋金币拖进上路的尖刺房，看他会不会改道。"),8);
        else if(RouteChoice()==0)Say(TEXT("上路的诱饵已经起效。留意勇者的路线和预计损血。"),7);
        else if(Qty[Stats.Bait])Say(FString::Printf(TEXT("%s来了。把%s拖进上路的尖刺房，就能引他改道。"),
            Stats.Name,Goods[Stats.Bait].Name),7);
        else Say(TEXT("没有这位勇者最喜欢的诱饵。可以用值钱的物品引路，或让勇者直奔王座。"),7);
    }
    void BeginRaid(bool Retry=false)
    {
        if(InBar())SwitchView();
        if(Retry)static_cast<FStock&>(*this)=BeforeRaid;
        else
        {
            if(Planning()){int Cost=PlanCost();if(Coins()<Cost)return;Coins()-=Cost;Costs+=Cost;}
            BeforeRaid=*this;
        }
        if(Chronicle)Guild.Heat=0;
        for(int& Amount:RaidLoot)Amount=0;
        RaidSpending=RaidLoss=Escaped=Stolen=0;ChestUsed=RaidWon=false;
        Go(EPlace::Keep);Index=Slain=Lures=Hits=0;
        Placed[0]=Placed[1]=0;BeginEnemy();
        if(Chronicle && GuardAt>=0 && Qty[Slime]>0)Drop(Slime,GuardAt);
    }
    int Appeal(int R,int Extra=0)const
    {
        return Predict(R,Extra);
    }
    int PreviewRoute(int I,int R)const
    {
        if(Leg!=ELeg::Door || !CanPlace(I,R))return RouteChoice();
        return Appeal(0,R==0?Goods[I].Bit:0)>Appeal(1,R==1?Goods[I].Bit:0)?0:1;
    }
    int RouteChoice()const
    {
        return Path>=0?Path:Appeal(0)>Appeal(1)?0:1;
    }
    bool CanPlace(int I,int R)const
    {
        if(!Night()||I<0||I>=Count||R<0||R>1||Qty[I]<=0||Goods[I].Bit==0)return false;
        if(Chronicle && R==1 && !Restored)return false;
        if(Other.Busy() && Qty[I]==1 &&
            ((Other.Task==ETask::Load && I==Dough) || (Other.Slots&(1<<I))))return false;
        const bool More=Index+1<Raiders();
        const bool Ambush=I==Slime||I==Mist||I==Imp;
        // The current hero will consume everything in the committed room.
        if(Leg==ELeg::Branch && R==Path && !Ambush)return false;
        if(!More && (Leg>ELeg::Branch || (Leg==ELeg::Branch && (!Ambush || R!=Path))))return false;
        return !(Placed[R] & (Ambush?(I==Mist?16:2|2048):~(2|16|2048)));
    }
    void Drop(int I,int R)
    {
        if(!CanPlace(I,R))
        {
            Say(TEXT("没消耗卡牌。请放进亮起的房间，同类位置只放一件。"));return;
        }
        --Qty[I];Placed[R]|=Goods[I].Bit;
        if(I==Slime)Say(TEXT("史莱姆已埋伏。"));
        else if(I==Imp)Say(TEXT("小恶魔已埋伏，命中会偷回 2 金。"));
        else if(I==Mist)Say(TEXT("迷雾已铺开，勇者将迷路 5 秒，损失 3 点生命。"));
        else if(Leg!=ELeg::Door)Say(TEXT("这名勇者已选好路线。诱饵留给下一位。"));
        else if(!Appeal(R))Say(FString::Printf(TEXT("%s没有动心。试试%s，或者点房间取回。"),Opponent().Name,Goods[Opponent().Bait].Name));
        else Say(FString::Printf(TEXT("%s注意到了%s，准备走%s路。"),Opponent().Name,Goods[I].Name,RouteChoice()?TEXT("下"):TEXT("上")));
    }
    void Recall(int R)
    {
        if(!Night()||!Placed[R])return;
        if(Leg==ELeg::Branch && R==Path){Say(TEXT("勇者已经踏上这条路，不能撤回了。"));return;}
        for(int i=0;i<Count;i++)if(Placed[R]&Goods[i].Bit)++Qty[i];
        Placed[R]=0;Say(TEXT("已取回尚未触发的卡牌。"));
    }
    // Show the same salvage in the live reward panel that was added to inventory.
    bool Drops(int I)const
    {
        const int Role=Orders[Index].Role;
        if(I==WornSword)return Day==1 || Role==3 || Role==0;
        if(I==WornCoat)return Day==1 || Role==1 || Role==0;
        return I==Herb && Role==2;
    }
    void Hurt(int Amount)
    {
        EnemyLife=FMath::Max(0,EnemyLife-Amount);HeroHitAge=0;
        if(!EnemyLife)
        {
            ++Slain;++Essence;
            int Role=Orders[Index].Role;Remember[Role]=Path;Defeated|=1<<Role;
            // These are physical, damaged items. Retry restores the pre-raid inventory.
            for(int I:{WornSword,WornCoat,Herb})if(Drops(I)){++Qty[I];++RaidLoot[I];}
            Leg=ELeg::Down;Age=0;
            Say(FString::Printf(TEXT("%s倒下了，战利品已入库。"),Opponent().Name));
        }
    }
    void EnterRoom()
    {
        const int Used=Placed[Path];
        const bool Fear=RunsAway(Path);
        Placed[Path]=0;
        Leg=ELeg::Room;Age=0;
        ContactHit=0;
        if(Chronicle){Burn(Path);if(!EnemyLife)return;}
        const int PriorLife=EnemyLife;
        if(Effect==Greed && (Used&1)){Triggered=true;Shield=1;EffectAge=0;}
        if(HasSpikes(Path)){SpikeAge=0;Hurt(5);}
        if(EnemyLife && (Used&16)){Fog=5;Hurt(3);}
        if(EnemyLife && (Used&2))
        {
            SlimeAge=0;
            if(Effect==Dizzy){Triggered=true;Shield=2;Fog+=4;EffectAge=0;}
            Hurt(SlimeDamage());
        }
        if(EnemyLife && (Used&2048)){ImpAge=0;Coins()+=2;Stolen+=2;Hurt(5);}
        ContactHit+=PriorLife-EnemyLife;
        if(EnemyLife && Fear)
        {
            Frightened=Escape=true;Leg=ELeg::Down;Age=0;
            React(Mist,TEXT("看不清了，撤！回去叫人！"));
        }
        else if(EnemyLife && Retreat(Path))
        {
            ChestUsed=Escape=true;++Escaped;Fame+=2;BonusGuest=1;
            Leg=ELeg::Down;Age=0;
        }
    }
    float WalkSpeed()const
    {
        // Leave enough time to read the first card. Once committed, keep the
        // hero walking without requiring confirmation room by room.
        if(Leg==ELeg::Door)return Day==1?13.f:23.f+Orders[Index].Role*2.f;
        return (Day==1?32.f:39.f)+Orders[Index].Role*2.f;
    }
    bool WalkTo(FVector2D Target,float Dt)
    {
        const auto Delta=Target-Hero;
        Facing=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
        const double Distance=WalkSpeed()*Dt;
        if(Delta.Size()<=Distance){Hero=Target;Age=0;return true;}
        Hero+=Delta.GetSafeNormal()*Distance;
        return false;
    }
    int KingDamage()const{return FMath::Max(1,8-EnemyDef);}
    int HeroDamage()const{return FMath::Max(1,EnemyAtk-2);}
    int Forecast(int R)const
    {
        // The throne duel always opens with the visitor's attack. Before a
        // branch is crossed include only the effects actually lying in wait.
        int HP=EnemyLife;
        int Miss=Shield;
        if(Leg<=ELeg::Branch)
        {
            HP-=RoomDamage(R);
            if(Effect==Greed && (Placed[R]&1))Miss=1;
            if(Effect==Dizzy && (Placed[R]&2))Miss=2;
        }
        if(Retreat(R) || Leg==ELeg::Down)return 0;
        if(Chronicle)return PredictedLoss(HP,Miss,R);
        int Rounds=FMath::DivideAndRoundUp(FMath::Max(0,HP),KingDamage());
        if(Leg==ELeg::Duel && !HeroTurn)Rounds=FMath::Max(0,Rounds-1);
        return HeroDamage()*FMath::Max(0,Rounds-Miss);
    }
    void Raid(float Dt)
    {
        BurstAge+=Dt;ReactionAge+=Dt;
        Age+=Dt;BlockAge+=Dt;ImpAge+=Dt;EffectAge+=Dt;SpikeAge+=Dt;SlimeAge+=Dt;KingHitAge+=Dt;HeroHitAge+=Dt;
        switch(Leg)
        {
        case ELeg::Door:
            if(WalkTo({-305,0},Dt))
            {
                Path=RouteChoice();Leg=ELeg::Branch;
                if(Appeal(Path)>0)++Lures;
                Say(Path?TEXT("勇者走了下路。进房前仍能布置魔物。"):Chronicle?TEXT("勇者走了上路。进房前仍能布置魔物。"):TEXT("勇者被引向上路，路上有尖刺。"),6);
            }
            break;
        case ELeg::Branch: if(WalkTo(Room(Path),Dt))EnterRoom();break;
        case ELeg::Room: if(Age>=2.f+Fog){Leg=ELeg::Join;Age=0;}break;
        case ELeg::Join:
            if(WalkTo({293,0},Dt))
            {
                if(Chronicle && (FireSlot==2 || ExpectedFire==2))TouchGate();
                else Leg=ELeg::King;
            }
            break;
        case ELeg::Gate: if(Age>2.6f){Leg=ELeg::King;Age=0;}break;
        case ELeg::King:
            if(WalkTo({455,0},Dt))
            {
                Leg=ELeg::Duel;Facing=0;
                Say(TEXT("勇者先攻。每击伤害等于攻击减对手防御，最低 1 点。"),4.f);
            }
            break;
        case ELeg::Duel:
            if(Age>=1.65f)
            {
                Age=0;
                if(HeroTurn)
                {
                    if(Shield>0){--Shield;BlockAge=0;}
                    else {Life=FMath::Max(0,Life-HeroDamage());KingHitAge=0;++Hits;}
                    ReadDamage();
                    if(!Life)Go(EPlace::Fallen);
                }
                else
                {
                    ContactHit=KingDamage();Hurt(ContactHit);
                    if(Tampered(Coat) && !Broken)
                    {
                        Broken=true;EnemyDef=FMath::Max(0,Opponent().Def-1);
                        React(WornCoat,TEXT("这皮甲只保一次？！"));
                    }
                }
                HeroTurn=!HeroTurn;
            }
            break;
        case ELeg::Down:
            if(Age>=(Escape?4.2f:3.2f))
            {
                if(Chronicle)WritePost();
                if(Index+1<Raiders()){++Index;BeginEnemy();}
                else
                {
                    for(int i=0;i<2;i++)Recall(i);
                    RaidSpending=BeforeRaid.Qty[Gold]+Stolen-Coins();
                    RaidLoss=BeforeRaid.Life-Life;
                    if(Chronicle)++Guild.Wins;
                    RaidWon=true;Go(Day==1 || Chronicle?EPlace::Rumor:EPlace::Books);
                }
            }
            break;
        }
    }
    void Tick(float Dt)
    {
        Clock+=Dt;At+=Dt;PaidAge+=Dt;
        for(int j=0;j<2;++j)if(Crop[j]>=0)Growth[j]=FMath::Min(Growth[j]+Dt,GrowTime(Crop[j]));
        if(Place==EPlace::Shop)Customers(Dt);
        if(Place==EPlace::Dusk)FarmerAge+=Dt;
        if(Place==EPlace::Keep)Raid(Dt);
    }
    void FillFrame(FStageFrame& F)const
    {
        F.Ruined=Day>=2 && !Restored;F.Chest=HasBox();F.ExtraSpikes=Day>=2 && Blueprint==2;
        if(Chronicle)
        {
            F.Chronicle=true;F.Rebuilt=Foundry;F.Burner=FireSlot;
            F.FireAge=BurstAge;F.Ruined=!Restored;
        }
        F.Plant=Day>=2;F.Alchemy=Day>=3;F.Growing=Crop[0]>=0 || Crop[1]>=0;
        F.AtBar=InBar();F.Time=Clock;F.Player=Position;F.Face=Face;
        F.HasGoal=Route.Num()>0;if(F.HasGoal)F.Goal=Route.Last();
        F.Dough=Qty[Dough]>0;F.Ferment=Baking||Ripe;F.Palace=AtPalace() || Place==EPlace::Books || Place==EPlace::Report;F.Trap=HasTrap;F.Caught=Qty[Slime]>0;
        F.Training=Task==ETask::Train;
        F.Forging=Task==ETask::Craft && Panel==EPanel::Forge && Work>0;
        F.Ripe=Ripe; F.Kneading=Task==ETask::Mix && Work>0; F.Luring=Task==ETask::Catch && Work>0;
        F.PaidTable=PaidTable;F.PaidAge=PaidAge;
        if(Place==EPlace::Shop)
        {
            for(int i=0;i<Num;i++)
            {
                const auto& O=Orders[i];auto& G=F.Guests[O.Seat];
                if(O.State==EVisit::Gone || O.State==EVisit::Waiting)continue;
                G.Role=O.Role;G.Seated=O.State==EVisit::Eating;
                G.Walking=!G.Seated && O.State!=EVisit::Counter;
                G.Face=90.; G.Pos={0,141};
                if(O.State==EVisit::In)G.Pos=FMath::Lerp(Door,G.Pos,FMath::Min(1.,O.Age/3.2));
                else if(O.State==EVisit::Refused){G.Pos=FMath::Lerp(G.Pos,Door,FMath::Min(1.,O.Age/2.6));G.Face=-90.;}
                else if(O.State==EVisit::ToTable)
                {
                    const double T=FMath::Min(1.,O.Age/2.1);
                    const FVector2D Turn(O.Seat?105.:-105.,-114.);
                    G.Pos=T<.66?FMath::Lerp(G.Pos,Turn,T/.66):FMath::Lerp(Turn,Chair(O.Seat),(T-.66)/.34);
                    G.Face=T<.66?(O.Seat?-67.:-113.):(O.Seat?0.:180.);
                }
                else if(O.State==EVisit::Out)
                {
                    G.Pos=Visitor(1.-FMath::Min(1.,O.Age/2.6),O.Seat);G.Face=O.Seat?224.:316.;
                }
                else if(G.Seated)G.Pos=Chair(O.Seat);
                G.Meal=G.Seated?1<<O.Want:0;
            }
        }
        if(Place==EPlace::Dusk)
        {
            F.Farmer.Role=4; F.Farmer.Pos=FMath::Lerp(Door,FVector2D(0,-122),FMath::Min(1.,FarmerAge/3.));
            F.Farmer.Walking=FarmerAge<3;
        }
        if(!F.AtBar)
        {
            F.Hero.Role=Night()||Place==EPlace::Fallen?Orders[Index].Role:-1;
            F.Hero.Pos=Hero;F.Hero.Face=Facing;
            if(Night() && Escape)
            {
                double T=FMath::Clamp((Age-.5)/3.4,0.,1.);
                F.Hero.Pos=T<.6?FMath::Lerp(Hero,FVector2D(-305.,0.),T/.6):FMath::Lerp(FVector2D(-305.,0.),FVector2D(-574.,0.),(T-.6)/.4);
                F.Hero.Face=T<.6?-144.:180.;
            }
            F.Hero.Walking=Escape||Leg==ELeg::Door || Leg==ELeg::Branch || Leg==ELeg::Join || Leg==ELeg::King;
            F.Items[0]=Placed[0];F.Items[1]=Placed[1];
            if(Chronicle && Planning() && GuardAt>=0 && Qty[Slime])F.Items[GuardAt]|=2;
            F.Path=Planning()?1:Night() && Leg<=ELeg::Room?RouteChoice():-1;
            if(Chronicle && Planning())F.Path=Quiet()?-1:PredictFor(0);
            F.Duel=Leg==ELeg::Duel;F.Sink=!Escape && Leg==ELeg::Down?FMath::Clamp((Age-.5)/2.,0.,1.):0.;
            F.ImpAge=ImpAge;F.FogActive=Leg==ELeg::Room && Age<Fog;
            F.SpikeAge=SpikeAge;F.HeroHitAge=HeroHitAge;F.KingHitAge=KingHitAge;F.SlimeAge=SlimeAge;
        }
    }
};
}
