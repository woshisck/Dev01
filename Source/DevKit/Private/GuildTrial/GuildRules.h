#pragma once
#include "CoreMinimal.h"

namespace GuildTrial
{
// The only safe breaks are outside a raid. Inside the gate each invader,
// the guard and the throne run on their own clocks.
enum class EStage : uint8 { Ruin, Empty, Lit, Ready, Raid, Rescue, Plan, Win, Lost };
enum class ELeg : uint8 { Pending, Entry, ToRoom, Room, Across, Hall, Advance, Siege, Flee, Down, Gone };
enum class EJob : uint8 { Idle, Walk, Brew, Serve };
enum class EOffer : uint8 { None, Beer, Tainted, Elixir, Syrup };
enum class ECmd : uint8
{
    None, Restart, Resume, Quit, Pause, Journal, Previous, Later, Confirm, Sound, Pace, Retry,
    Fix, Fire, Guard, Open, Bait, Blind, Portal, Remodel,
    Villager, Knight, Wizard, Barrel, Ale, Bitter, Potion, Fake, Serve, Cancel
};
enum ERole : int32 { Knight, Raider, Mage, Local, CastSize };
inline const TCHAR* Who(int32 Role)
{
    switch (Role)
    {
    case Knight:return TEXT("骑士雷克");
    case Raider:return TEXT("战士阿洛");
    case Mage:return TEXT("法师芙蕾");
    default:return TEXT("村民柯林");
    }
}
inline const TCHAR* Goods(EOffer What)
{
    switch (What)
    {
    case EOffer::Beer:return TEXT("麦酒");
    case EOffer::Tainted:return TEXT("苦苔酒");
    case EOffer::Elixir:return TEXT("真火抗药");
    case EOffer::Syrup:return TEXT("假火抗药");
    default:return TEXT("");
    }
}
struct FInvader
{
    int32 Role=Knight, MaxHP=0, HP=0, Morale=2;
    ELeg Leg=ELeg::Pending, DiedAt=ELeg::Room;
    float Age=0, Duration=0, Swing=0, SaidUntil=-1, Impact=-20, HitAt=-20;
    bool Detour=false;
    int32 Damage=0;
    FString Words;
    bool Visible() const {return Leg!=ELeg::Pending && Leg!=ELeg::Gone;}
    bool AtSeat() const {return Leg==ELeg::Siege;}
    double Progress() const {return Duration>0? FMath::Clamp(Age/Duration,0.f,1.f):0.;}
    void Enter(ELeg To,float Seconds=0)
    {
        Leg=To;Age=0;Duration=Seconds;
    }
};
struct FGuest
{
    bool Spoke=false, Served=false;
    float Arrive=-1, Leave=-1;
    EOffer Sold=EOffer::None;
    static constexpr float WalkTime=4.2f;
    bool Present(float Now) const {return Arrive>=0 && Now>=Arrive && (Leave<0 || Now<Leave+WalkTime);}
    bool Ready(float Now) const {return Present(Now) && !Served && Now>=Arrive+WalkTime;}
};
struct FRecord
{
    FString Where, Message;
};
struct FSession
{
    static constexpr int32 MaxLife=20;
    static constexpr float BlindTime=10.f, Recharge=21.f;
    // Separate the first trap, the second arrival and the next trap by at
    // least seven seconds at normal speed, with both heroes still in motion.
    static constexpr float SecondArrival=23.5f, LureWindow=15.f;
    EStage Stage=EStage::Ruin;
    bool Tavern=false, ReturnRaid=false, Gas=false, Remembered=false, Lured=false;
    bool Tricked=false, Fooled=false, Resisted=false, Fled=false, Cooked=false;
    int32 Life=MaxLife, Shield=2, Gold=1, Essence=0, Loot=0, GuardHP=12;
    int32 Deaths=0, Threat=0, Misses=0, Casts=0, Sales=0;
    int32 SavedLife=0, SavedGold=0, SavedCount=0, SavedCasts=0, SavedMisses=0;
    int32 Beer=0, Talking=INDEX_NONE, LastCustomer=INDEX_NONE;
    float Played=0, LocalTime=0, RaidTime=0, Brewed=-10, Paid=-10, Blind=0, RechargeLeft=0;
    float KingClock=0, GuardClock=0, KingHit=-20, GuardHit=-20, ShieldHit=-20, BlindAt=-20;
    float SyrupAt=-20, LordSwing=-20, GuardSwing=-20, ThrownAt=-20, Built=-20, Burst[2]={-20,-20};
    FInvader Heroes[2];
    FGuest Guests[CastSize];
    EOffer Cart=EOffer::None;
    EJob Job=EJob::Idle;
    TArray<FVector2D> Route;
    FVector2D Position={-128,-187};
    float Work=0, Elapsed=0;
    TArray<FRecord> Record;
    FString News;
    bool Inn() const {return Tavern;}
    bool Over() const {return Stage==EStage::Win || Stage==EStage::Lost;}
    bool Fighting() const {return Stage==EStage::Raid;}
    bool Busy() const {return Job==EJob::Brew || Job==EJob::Serve;}
    bool CanBait() const
    {
        return Fighting() && !ReturnRaid && !Lured && Heroes[1].Leg==ELeg::Entry && Gold>0;
    }
    bool Siege() const {return Heroes[0].AtSeat() || Heroes[1].AtSeat();}
    bool CanBlind() const {return Fighting() && Siege() && RechargeLeft<=0;}
    bool AllServed() const {return Guests[Local].Served && Guests[Knight].Served && Guests[Mage].Served;}
    bool CanOpen() const {return !Tavern && (Stage==EStage::Ready || (Stage==EStage::Plan && AllServed()));}
    bool CanChange() const {return !Tavern && Stage==EStage::Plan && Guests[Knight].Spoke && (Gas || (Gold>=3 && Essence>=1));}
    bool CanVisit() const {return (Stage==EStage::Rescue || Stage==EStage::Plan) && !Busy();}
    bool ActiveGuest(int32 Role) const {return Tavern && Role>=0 && Role<CastSize && Guests[Role].Ready(LocalTime);}
    bool CanBrew() const {return ActiveGuest(Local) && Talking==Local && !Busy() && !Cooked;}
    bool CanServe() const
    {
        if (!ActiveGuest(Talking) || Busy())return false;
        if (Talking==Knight) return Cart==EOffer::Elixir || Cart==EOffer::Syrup;
        return Beer>0 && (Cart==EOffer::Beer || (Cart==EOffer::Tainted && Talking==Mage));
    }
    int32 PaidFor(int32 Role) const {return Role==Knight?4:3;}
    const TCHAR* Chapter() const
    {
        if (Inn())return TEXT("村庄酒馆");
        if (Stage==EStage::Plan || ReturnRaid)return TEXT("故人重返");
        return Stage==EStage::Raid || Stage==EStage::Rescue ? TEXT("初次守城"):TEXT("修复城堡");
    }
    void Note(const FString& Line)
    {
        News=Line;
        Record.Add(FRecord{Chapter(),Line});
        UE_LOG(LogGuildTrial,Display,TEXT("[%.1f | %s] %s | life=%d gold=%d essence=%d"),Played,Chapter(),*Line,Life,Gold,Essence);
    }
    void Say(FInvader& H,const FString& Text,float For=6.f)
    {
        H.Words=Text; H.SaidUntil=Played+For;
    }
    void Fresh()
    {
        *this=FSession();
        Note(TEXT("我溜号躲过了讨伐，回来时只剩一颗恶魔之心。它选我做了新魔王。"));
    }
    void Visit()
    {
        if (!CanVisit())return;
        if (Stage==EStage::Rescue)
        {
            SavedLife=Life;SavedGold=Gold;SavedCount=Record.Num();SavedCasts=Casts;SavedMisses=Misses;
            Stage=EStage::Plan;
            Guests[Local].Arrive=0;
        }
        Tavern=!Tavern;
        Job=EJob::Idle; Work=Elapsed=0;Route.Reset();
        Talking=INDEX_NONE;Cart=EOffer::None;
        if (Tavern && LocalTime==0)
            Note(TEXT("传送门开在酒馆后厨。老板吓得丢下围裙，我系上它，成了看板娘。"));
    }
    // Practice the same encounter with different choices. Never read a Harbor save.
    void Retry()
    {
        if (!Over() || SavedCount<=0)return;
        FSession Again;
        Again.Stage=EStage::Rescue; Again.Played=Played;
        Again.Life=SavedLife;Again.Gold=SavedGold;
        Again.Essence=Again.Deaths=Again.Loot=2;
        Again.Casts=SavedCasts;Again.Misses=SavedMisses;
        Again.Remembered=Remembered;Again.Lured=Lured;
        Again.Record.Append(Record.GetData(),SavedCount);
        *this=MoveTemp(Again); Visit();
    }
    void Talk(int32 Role)
    {
        if (!ActiveGuest(Role) || Busy())return;
        if (Talking!=Role)Cart=EOffer::None;
        Talking=Role;
        auto& V=Guests[Role];
        if (!V.Spoke)
        {
            V.Spoke=true;
            if (Role==Knight) Note(TEXT("雷克记得第二排第二间是火房。他要买火抗药，下次仍走这条近路。"));
            else if (Role==Mage) Note(TEXT("芙蕾最怕毒。苦苔酒和毒气房各吓掉一点胆量，两次就逃。"));
            else Note(TEXT("柯林点了一杯麦酒。点酒桶接酒，送到柜台再收钱。"));
        }
        if (Role==Local && Beer>0)Cart=EOffer::Beer;
    }
    void FinishWork()
    {
        const EJob Done=Job;
        Job=EJob::Idle;Work=0;Route.Reset();
        if (Done==EJob::Brew && CanBrew())
        {
            Cooked=true;Beer=2;Brewed=LocalTime;Cart=EOffer::Beer;
            Note(TEXT("接好两杯麦酒。一杯给柯林，另一杯留给下位客人。"));
        }
        if (Done!=EJob::Serve || !CanServe())return;
        auto& V=Guests[Talking];
        V.Sold=Cart;V.Served=true;V.Leave=LocalTime+2.4f;
        if (Talking!=Knight)--Beer;
        Gold+=PaidFor(Talking);++Sales;
        LastCustomer=Talking; Paid=LocalTime;
        Note(FString::Printf(TEXT("%s买了%s，收下 %d 金。"),Who(Talking),Goods(Cart),PaidFor(Talking)));
        if (Talking==Local)
        {
            Guests[Knight].Arrive=LocalTime+3.f;
            Guests[Mage].Arrive=LocalTime+8.f;
        }
        Talking=INDEX_NONE;Cart=EOffer::None;
    }
    void StartRaid()
    {
        if (!CanOpen())return;
        ReturnRaid=Stage==EStage::Plan;
        Stage=EStage::Raid;
        RaidTime=Blind=RechargeLeft=KingClock=GuardClock=0;
        Shield=2;GuardHP=12;
        for (int i=0;i<2;++i)
        {
            auto& H=Heroes[i]; H=FInvader();
            H.Role=i==0?Knight:ReturnRaid?Mage:Raider;
            H.MaxHP=H.HP=i==0?(ReturnRaid?36:34):18;
        }
        Note(ReturnRaid?TEXT("雷克带着你卖的药回来了。他相信火房还在老位置。"):
                        TEXT("先遣队来了。雷克走正门，进火房会损失 12 点生命。"));
    }
    void Hurt(FInvader& H,int32 Amount)
    {
        H.Impact=Played;H.Damage=FMath::Min(Amount,H.HP);H.HP-=H.Damage;
        if (H.HP>0)return;
        H.DiedAt=H.Leg; H.Enter(ELeg::Down,3.6f);
        ++Essence;++Loot;++Deaths;
        Note(FString::Printf(TEXT("%s倒下了。拾取 1 份灵魂精华和%s。"),Who(H.Role),
            H.Role==Knight?TEXT("旧锁甲"):H.Role==Mage?TEXT("短杖"):TEXT("铁剑")));
        Say(H,H.Role==Knight && !ReturnRaid?TEXT("牧师的召回术！"):TEXT("倒下了"));
    }
    void Trap(FInvader& H,bool Second)
    {
        Burst[Second?1:0]=Played;
        if (Gas && !Second)
        {
            if (H.Role==Knight)
            {
                Fooled=true;
                Say(H,TEXT("我记得明明是火！"),7.f);
                Note(TEXT("雷克照旧记忆冲进毒气房，受到 8 点伤害。火抗药挡不住毒。"));
            }
            else
            {
                --H.Morale;
                if (!H.Morale)
                {
                    Say(H,TEXT("酒里有毒，这里也有！"),7.f);
                    Note(TEXT("苦苔酒和毒气各扣 1 点胆量。芙蕾胆量归零，正沿原路逃跑。"));
                    H.Enter(ELeg::Flee,12.f);
                    return;
                }
                Say(H,TEXT("毒气！还好没喝苦酒。"),7.f);
                Note(TEXT("芙蕾遇到毒气，胆量还剩 1 点，受伤后继续前进。"));
            }
            Hurt(H,8);return;
        }
        if (H.Role==Knight)
        {
            if (!ReturnRaid)
            {
                Remembered=true;
                Say(H,TEXT("第二排第二间，有火！"),8.f);
                Note(TEXT("火焰烧掉雷克 12 点生命。他记住了火房的位置（2,2）。"));
            }
            else if (Guests[Knight].Sold==EOffer::Elixir)
            {
                Resisted=true;
                Say(H,TEXT("好药！一点也不烫。"),7.f);
                Note(TEXT("真火抗药生效。雷克挡下了全部 12 点火焰伤害。"));
                return;
            }
            else
            {
                Tricked=true;SyrupAt=Played;
                Say(H,TEXT("这药怎么是糖水？！"),7.f);
                Note(TEXT("假火抗药露馅。雷克喝了糖水，照样被烧掉 12 点生命。"));
            }
        }
        else
        {
            Say(H,TEXT("烫！"),5.f);
            Note(FString::Printf(TEXT("%s走进火房，被烧掉 12 点生命。"),Who(H.Role)));
        }
        Hurt(H,12);
    }
    void TickHero(FInvader& H,float Dt)
    {
        H.Age+=Dt;
        const bool End=H.Age>=H.Duration;
        switch (H.Leg)
        {
        case ELeg::Pending:
            if (H.Role!=Knight && RaidTime<SecondArrival)break;
            H.Enter(ELeg::Entry,H.Role==Raider?LureWindow:6.f);
            if (H.Role==Raider)
            {
                Say(H,TEXT("谁的钱袋掉了？"),12.f);
                Note(TEXT("阿洛贪财。在他离开门口前，把金袋扔进守卫房就能引他绕路。"));
            }
            else if (H.Role==Mage)
            {
                if (Guests[Mage].Sold==EOffer::Tainted)
                {
                    --H.Morale;Say(H,TEXT("酒里有苦苔！"),7.f);
                    Note(TEXT("芙蕾喝了苦苔酒，中毒后胆量只剩 1 点。再遇毒气就会逃走。"));
                }
                else Say(H,TEXT("只要没毒就好。"),6.f);
            }
            else Say(H,ReturnRaid?TEXT("有药了，照旧走！"):TEXT("抄近路，直取王座！"));
            break;
        case ELeg::Entry:
            if (End)
            {
                if (H.Role==Raider && !Lured) Note(TEXT("阿洛没听到金币声，跟着雷克走了中路。"));
                H.Enter(ELeg::ToRoom,H.Detour?14.f:9.f);
            }
            break;
        case ELeg::ToRoom:
            if (End)
            {
                H.Enter(ELeg::Room,7.5f);
                if (!H.Detour) Trap(H,false);
                else
                {
                    H.Swing=2.4f;GuardClock=1.7f;
                    Say(H,TEXT("这钱袋有人看着？！"));
                    Note(TEXT("阿洛追着钱袋撞上了史莱姆。守卫会自动迎战。"));
                }
            }
            break;
        case ELeg::Room:
            if (H.Detour && GuardHP>0)
            {
                GuardClock-=Dt; H.Swing-=Dt;
                if (GuardClock<=0)
                {
                    GuardClock=3.6f;GuardSwing=Played;Hurt(H,6);
                    if (!H.HP)break;
                }
                if (H.Swing<=0)
                {
                    GuardHP=FMath::Max(0,GuardHP-4);GuardHit=H.HitAt=Played;H.Swing=4.3f;
                }
            }
            else if (End) H.Enter(ELeg::Across,H.Detour?14.f:9.f);
            break;
        case ELeg::Across:
            if (End)
            {
                H.Enter(ELeg::Hall,Gas?7.5f:1.4f);
                if (Gas)Trap(H,true);
            }
            break;
        case ELeg::Hall:
            if (End)H.Enter(ELeg::Advance,6.8f);
            break;
        case ELeg::Advance:
            if (End)
            {
                if (!Siege()) KingClock=3.f;
                H.Enter(ELeg::Siege);H.Swing=2.3f;
                Say(H,TEXT("找到魔王了！"),3.f);
                Note(FString::Printf(TEXT("%s冲进王座厅。%s"),Who(H.Role),
                    Shield?TEXT("石像鬼会挡下攻击，再反伤 1 点。"):TEXT("石像鬼已经碎了。")));
            }
            break;
        case ELeg::Siege:
            H.Swing-=Dt;
            if (H.Swing<=0)
            {
                H.HitAt=Played;
                H.Swing=H.Role==Mage?4.6f:3.9f;
                if (Blind>0)
                {
                    ++Misses;Say(H,TEXT("看不见，打空了！"),3.2f);
                }
                else if (Shield>0)
                {
                    --Shield;ShieldHit=Played;
                    Note(Shield?TEXT("石像鬼替你挡了一击，还能再挡一次。"):TEXT("石像鬼挡完最后一击。接下来会伤到魔王。"));
                    Hurt(H,1);
                }
                else
                {
                    const int32 Hit=H.Role==Knight?(ReturnRaid?5:4):3;
                    Life=FMath::Max(0,Life-Hit);KingHit=Played;
                    Note(FString::Printf(TEXT("%s击中魔王。魔王损失 %d 点生命。"),Who(H.Role),Hit));
                    if (Life<=0)Stage=EStage::Lost;
                }
            }
            break;
        case ELeg::Flee:
            if (End)
            {
                Fled=true;Threat+=10;H.Enter(ELeg::Gone);
                Note(TEXT("芙蕾逃回村里报信，威胁 +10。她没能攻击王座，也没留下战利品。"));
            }
            break;
        case ELeg::Down:
            if (End)H.Enter(ELeg::Gone);
            break;
        default:break;
        }
    }
    // Keep simultaneous hits, trap entry and skill expiry in the same order
    // regardless of the render rate and of the player's speed control.
    double Carry=0.;
    void Tick(float Frame)
    {
        constexpr double Step=1./60.;
        Carry+=Frame;
        while (Carry>=Step && !Over())
        {
            Carry-=Step;
            Simulate(float(Step));
        }
    }
    void Simulate(float Dt)
    {
        Played+=Dt;
        if (Inn())LocalTime+=Dt;
        if (!Fighting())return;
        RaidTime+=Dt;
        Blind=FMath::Max(0.f,Blind-Dt);
        RechargeLeft=FMath::Max(0.f,RechargeLeft-Dt);
        for (auto& H:Heroes)
        {
            TickHero(H,Dt);
            if (Over())return;
        }
        if (Siege())
        {
            KingClock-=Dt;
            if (KingClock<=0)
            {
                KingClock=3.2f;LordSwing=Played;
                Hurt(Heroes[0].AtSeat()?Heroes[0]:Heroes[1],4);
            }
        }
        if (Heroes[0].Leg==ELeg::Gone && Heroes[1].Leg==ELeg::Gone)
        {
            Stage=ReturnRaid?EStage::Win:EStage::Rescue;
            Note(ReturnRaid?TEXT("王座守住了。看看酒馆里的买卖给守城帮了多少忙。"):
                TEXT("牧师复活了雷克。他还记得那间火房，正往村里找药。"));
        }
    }
    void Act(ECmd Cmd)
    {
        switch(Cmd)
        {
        case ECmd::Fix:
            if (Stage==EStage::Ruin)
            {
                Stage=EStage::Empty;Built=Played;
                Note(TEXT("碎石清干净了。把火焰陷阱放进去，空房就会变成火房。"));
            }
            break;
        case ECmd::Fire:
            if (Stage==EStage::Empty)
            {
                Stage=EStage::Lit;Built=Played;
                Note(TEXT("火焰陷阱会烧掉过路勇者 12 点生命。下路还没有人看守。"));
            }
            break;
        case ECmd::Guard:
            if (Stage==EStage::Lit)
            {
                Stage=EStage::Ready;Built=Played;
                Note(TEXT("史莱姆守住了下路。亮点指向勇者默认走的近路。"));
            }
            break;
        case ECmd::Open: StartRaid();break;
        case ECmd::Bait:
            if (CanBait())
            {
                --Gold;Lured=true;ThrownAt=Played;
                auto& H=Heroes[1];H.Detour=true;
                H.Duration=FMath::Min(H.Duration,FMath::Max(5.f,H.Age+3.2f));
                Say(H,TEXT("金币！我先去捡！"),7.f);
                Note(TEXT("花 1 金把阿洛引向下路，他会先遇上史莱姆。"));
            }
            break;
        case ECmd::Blind:
            if (CanBlind())
            {
                Blind=BlindTime;RechargeLeft=Recharge;BlindAt=Played;++Casts;
                Note(TEXT("石灰命中了王座前的勇者。勇者打空时，石像鬼不会消耗格挡次数。"));
            }
            break;
        case ECmd::Portal:Visit();break;
        case ECmd::Remodel:
            if (CanChange())
            {
                Gas=!Gas; Built=Played;
                Gold+=Gas?-3:3; Essence+=Gas?-1:1;
                Note(Gas?TEXT("原地放毒气，火房挪到下一间。雷克还记得旧位置。"):
                    TEXT("火房已搬回原处。退回 3 金和 1 份灵魂精华。"));
            }
            break;
        case ECmd::Villager:Talk(Local);break;
        case ECmd::Knight:Talk(Knight);break;
        case ECmd::Wizard:Talk(Mage);break;
        case ECmd::Potion:case ECmd::Fake:
            if (!Busy() && Talking==Knight)Cart=Cmd==ECmd::Potion?EOffer::Elixir:EOffer::Syrup;
            break;
        case ECmd::Ale:case ECmd::Bitter:
            if (!Busy() && Talking==Mage)Cart=Cmd==ECmd::Ale?EOffer::Beer:EOffer::Tainted;
            break;
        case ECmd::Cancel:Talking=INDEX_NONE;Cart=EOffer::None;break;
        default:break;
        }
    }
};
}
