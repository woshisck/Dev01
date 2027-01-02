#pragma once
#include "GuildTrial/Campaign/Calendar.h"

namespace GuildFlow01::Charter
{
enum class EOrder : uint8 { Sand, Claw, Reload };
constexpr const TCHAR* Skills[]={TEXT("扬尘"),TEXT("诅咒之爪"),TEXT("快速重置")};
constexpr const TCHAR* Compass[]={TEXT("向东"),TEXT("向南"),TEXT("向西"),TEXT("向北")};
constexpr int Steps[]={1,Cols,-1,-Cols};
constexpr int RoyalHP=200;
enum class EType : uint8 { Ranger, Fighter, Guard, Mage, Priest, Slime, Assassin, Knight, Gargoyle, Imp, Lord };
struct FStats
{
    const TCHAR* Title;
    int MaxHP,Armor,Power,Tempo,Block,Stay;
};
constexpr const TCHAR* Speeds[]={TEXT("缓慢"),TEXT("慢"),TEXT("标准"),TEXT("快"),TEXT("急速")};
// Quarter beats of a six-tick cycle, so a 25% penalty never drifts.
constexpr int Rates[]={8,12,24,48,72};
constexpr FStats Fighters[]={
    {TEXT("游侠"),28,0,4,3,0,3},{TEXT("冒险者战士"),45,1,7,2,0,4},
    {TEXT("盔甲守卫"),78,4,10,1,0,5},{TEXT("法师"),24,0,8,2,0,4},
    {TEXT("牧师"),34,0,3,2,0,4},{TEXT("大史莱姆"),125,2,9,0,4,0},
    {TEXT("哥布林刺客"),24,0,4,3,1,0},{TEXT("黑骑士"),70,3,12,1,3,0},
    {TEXT("石像鬼"),58,3,9,2,3,0},{TEXT("小妖"),16,0,4,2,1,0},
    {TEXT("魔王"),RoyalHP,4,14,2,99,0}
};
struct FWavePlan{int Start,Size,Weights[5];};
constexpr FWavePlan Easy[]={{1,3,{50,45,0,5,0}},{8,3,{40,40,0,20,0}}};
// The source values in the first milestone row total 95. Draw by weight.
constexpr FWavePlan Hard[]={{1,3,{30,35,10,20,0}},{8,4,{15,25,25,15,20}},{16,3,{10,30,15,25,20}}};
constexpr FWavePlan Chem[]={{1,7,{0,30,0,60,10}}};
inline TConstArrayView<FWavePlan> Formation(EEvent What)
{
    if(What==EEvent::Scouts)return Easy;
    if(What==EEvent::Siege)return Hard;
    if(What==EEvent::Alchemists)return Chem;
    return {};
}
// Draw a lineup from a separate seed. Buying provisions, using a spell or
// killing the vanguard cannot reroll the squad shown on the event board.
struct FLineup
{
    TArray<int,TInlineAllocator<8>> Jobs;
    FLineup(const FWavePlan& Row,int32 Seed,int Index)
    {
        FRandomStream Order(int32(uint32(Seed) ^ (0x9e3779b9u * (uint32(Index)+1))));
        int Total=0;
        for(int Weight:Row.Weights)Total+=Weight;
        for(int J=0;J<Row.Size;++J)
        {
            int Ticket=Order.RandRange(1,Total),Who=0;
            while(Who<4 && Ticket>Row.Weights[Who])Ticket-=Row.Weights[Who++];
            Jobs.Add(Who);
        }
    }
    FString Text()const
    {
        static constexpr const TCHAR* Short[]={TEXT("游侠"),TEXT("战士"),TEXT("守卫"),TEXT("法师"),TEXT("牧师")};
        FString Line;
        for(int J=0;J<5;++J)
        {
            int N=0;
            for(int Job:Jobs)N+=Job==J;
            if(!N)continue;
            if(Line.Len())Line+=TEXT("  ");
            Line+=Short[J];
            if(N>1)Line+=FString::Printf(TEXT("×%d"),N);
        }
        return Line;
    }
};
struct FSpoils
{
    int MinGold,MaxGold,MinSouls,MaxSouls;
    I Equipment[3];
    int Weight[3];
};
constexpr FSpoils Spoils[]={
    {5,20,1,1,{I::Bow,I::Coat,I::None},{20,10,0}},
    {8,15,1,2,{I::Blade,I::Plate,I::None},{15,15,0}},
    {20,30,1,2,{I::Heavy,I::Shield,I::Pike},{20,10,10}},
    {15,22,2,2,{I::Wand,I::Robe,I::None},{15,10,0}},
    {14,20,2,3,{I::Wand,I::None,I::None},{15,0,0}}
};
enum EDose : uint8 { Weak=1, Stiff=2, Tinder=4 };
// The event table draws professions independently of the tavern. Keep each
// order separate until a matching visitor joins a wave. Two dishes served
// to the same visitor affect one person, not two identical professions.
struct FMealQueue
{
    struct FEntry {int Day,Guest,Role;uint8 Status;};
    TArray<FEntry> Pending;
    void Record(int Day,int Guest,int Role,uint8 Status)
    {
        if(!Status || Role<0 || Role>=5)return;
        for(auto& Entry:Pending)if(Entry.Day==Day && Entry.Guest==Guest)
        {Entry.Status|=Status;return;}
        Pending.Add({Day,Guest,Role,Status});
    }
    uint8 Take(int Role)
    {
        for(int J=0;J<Pending.Num();++J)if(Pending[J].Role==Role)
        {
            const uint8 Status=Pending[J].Status;
            Pending.RemoveAt(J);
            return Status;
        }
        return 0;
    }
    FString Summary()const
    {
        if(!Pending.Num())return TEXT("目前没有受加料餐点影响的勇者。");
        FString Result;
        for(int Role=0;Role<5;++Role)
        {
            uint8 Status=0;
            int N=0;
            for(const auto& Entry:Pending)if(Entry.Role==Role){Status|=Entry.Status;++N;}
            if(!N)continue;
            if(Result.Len())Result+=TEXT("   ");
            Result+=FString::Printf(TEXT("%s×%d"),Roles[Role],N);
            if(Status&Weak)Result+=TEXT(" 虚弱");
            if(Status&Stiff)Result+=TEXT(" 僵硬");
            if(Status&Tinder)Result+=TEXT(" 弱火");
        }
        return Result;
    }
};
struct FUnit
{
    EType Type=EType::Ranger;
    int HP=0,CellId=Gate,From=Gate,Group=-1,Stride=0,Charge=0,Heal=0;
    int Stun=0,Bleed=0,Curse=0;
    uint8 Status=0;
    bool Held=false,Skipped=false,Reacted=false;
    double Walk=0.,Duration=.55,Slash=0.,Hit=0.,Fall=0.,Drop=0.,StepTime=0.;
    V2 Position=V2::ZeroVector,Origin=V2::ZeroVector,PriorSlot=V2::ZeroVector;
    // Rules resolve a round immediately. Show the impact on the far
    // side of the threshold instead of back in the previous room.
    double HitWait=0.;
    // Two abreast at the sill. The initiative order is stable for a whole
    // crossing, so defeats and status changes never swap lanes mid-flight.
    double Aisle=0.,GapBefore=0.,ColumnSpan=0.;
    void Through(int Index,int Total)
    {
        const int Row=Index/2,Across=FMath::Min(2,Total-Row*2);
        Aisle=((Index%2)-.5*(Across-1))*108.;
        GapBefore=Row*86.;
        ColumnSpan=(FMath::DivideAndRoundUp(Total,2)-1)*86.;
    }
    double AdvanceOn(double Distance,double Fraction)const
    {
        return Court::Linear()?FMath::Clamp(Fraction*(Distance+ColumnSpan)-GapBefore,0.,Distance):Fraction*Distance;
    }
    double Crossing()const
    {
        if(!Court::Active() || Walk<=0.)return 0.;
        if(const auto* Road=Court::Edge(From,CellId))
        {
            if(Court::Linear())return FMath::Max(0.,Walk-Duration+
                Duration*(FMath::Min(Road->Enter(From)+134.,Road->Length)+GapBefore)/(Road->Length+ColumnSpan));
            const double Inside=Road->Length-Road->Enter(From);
            return FMath::Max(0.,Walk-FMath::Max(0.,Inside-134.)/Court::RoundRun);
        }
        return CellId==Gate?FMath::Max(0.,Walk-466./Court::RoundRun):0.;
    }
    V2 TravelPoint(double Lane)const
    {
        if(Walk<=0.)return Position;
        const double T=1.-Walk/Duration;
        const auto* Road=Court::Edge(From,CellId);
        if(!Road && Court::Linear() && CellId==Gate && From==Gate)
        {
            // The landing is four metres long. Fan out only after the sill.
            const auto Forward=Court::Arrival();
            const auto Centre=Court::Core(Gate);
            const auto Before=V2::DotProduct(Centre-Origin,Forward);
            const auto Distance=Before*T;
            const double Final=FMath::Clamp((Distance-Before+312.)/312.,0.,1.);
            return Origin+Forward*Distance+(Position-Origin-Forward*Before)*Final;
        }
        if(!Road)return FMath::Lerp(Origin,Position,T);
        // Collapse the ranks before the actual sill. Some streets have
        // long bridges, others only an arch between the two interiors.
        const double Out=FMath::Min(Road->Length/3.,Road->Length-Road->Enter(CellId)-81.);
        const double In=FMath::Min(Road->Length/3.,Road->Length-Road->Enter(From)-81.);
        const double Travelled=AdvanceOn(Road->Length,T);
        const double Start=FMath::Clamp(1.-Travelled/FMath::Max(1.,Out),0.,1.);
        const double End=FMath::Clamp(1.-(Road->Length-Travelled)/FMath::Max(1.,In),0.,1.);
        const V2 Near=Road->Sample(From,0.,Lane),Far=Road->Sample(From,Road->Length,Lane);
        return Road->Sample(From,Travelled,Lane)+(Origin-Near)*Start+(Position-Far)*End;
    }
    const FStats& Info()const{return Fighters[int(Type)];}
    bool Human()const{return Type<=EType::Priest;}
    bool Alive()const{return HP>0;}
    bool Has(EDose Effect)const{return (Status&Effect)!=0;}
    FString Ailments()const
    {
        FString List;
        if(Stun)List+=FString::Printf(TEXT("眩晕%d "),Stun);
        if(Bleed)List+=FString::Printf(TEXT("流血%d "),Bleed);
        if(Curse)List+=FString::Printf(TEXT("诅咒%d "),Curse);
        if(Has(Weak))List+=TEXT("虚弱 ");
        if(Has(Stiff))List+=TEXT("僵硬 ");
        if(Has(Tinder))List+=TEXT("弱火 ");
        return List.TrimEnd();
    }
};
struct FRoom
{
    I Base=I::None,Extra=I::None;
    int Direction=0,Prisoners=0;
    bool Used=false;
    int Fee()const{return Base==I::Axe || Base==I::Fire?20:Base==I::Nest?10:0;}
    bool Souls()const{return Base==I::Nest;}
    bool Refundable(const FState& D)const{return Base!=I::None && !Prisoners && (Souls()?D.Souls:D.Gold)>=Fee();}
    bool Accepts(I Id)const
    {
        return (ShelfOf(Id)==EShelf::Base && Base==I::None) ||
               (ShelfOf(Id)==EShelf::Addition && Base!=I::None && Extra==I::None);
    }
    const TCHAR* RoomTitle()const
    {
        switch(Base)
        {
        case I::Slime:return TEXT("大史莱姆");
        case I::Gargoyle:return TEXT("石像鬼");
        case I::Fire:return TEXT("喷火器");
        case I::Axe:return TEXT("摆锤斧");
        case I::Cage:return TEXT("监狱");
        case I::Nest:return TEXT("妖精巢穴");
        default:return TEXT("空房间");
        }
    }
};
struct FZone { int Sand=0,Seal=0,NextTrap=0;bool Smoke=false,Acid=false;double Flash=0.,Spring=0.,Fuse=0.; };
struct FReserve {I Id;int CellId;};
struct FRecovery {I Id;int Days;};
struct FAlert {int CellId;FString Caption;uint32 Tint;double Left=1.3,Wait=0.;};
struct FBattle
{
    TArray<FUnit> Units;
    TArray<FReserve> Groups;
    TArray<FAlert> Cues;
    TArray<FString> Diary;
    FZone Zones[Count];
    V2 Ahead[Count]={};
    EEvent Event=EEvent::Quiet;
    int Rounds=0,Waves=0,Kills=0,Coins=0,Souls=0,Spent=0;
    int32 LineupSeed=0;
    int Cooling[3]={};
    FMealQueue SavedDoses;
    TArray<I> Loot;
    bool Active=false,Auto=false;
    double Anim=0.;
    int Living(bool Human,int Room=-1)const
    {
        int N=0;
        for(const auto& U:Units)if(U.Alive() && U.Human()==Human && (Room<0 || U.CellId==Room))++N;
        return N;
    }
    int Defence(int Room)const
    {
        int Capacity=0;
        for(const auto& U:Units)if(U.Alive() && U.CellId==Room)Capacity+=U.Info().Block;
        return Capacity;
    }
    int GroupsAt(int Room)const
    {
        int N=0;
        for(int J=0;J<Groups.Num();++J)if(Groups[J].CellId==Room && AliveGroup(J))++N;
        return N;
    }
    bool AliveGroup(int J)const
    {
        for(const auto& U:Units)if(U.Group==J && U.Alive())return true;
        return false;
    }
    void Record(int Room,const FString& Line)
    {
        Diary.Add(FString::Printf(TEXT("%02d  ·  %02d 室    %s"),Rounds,Room+1,*Line));
        if(Diary.Num()>200)Diary.RemoveAt(0);
    }
    void Say(int Room,const FString& Line,uint32 Tint=0xffd27e)
    {
        for(int J=Cues.Num()-1;J>=0;--J)if(Cues[J].CellId==Room)Cues.RemoveAt(J);
        Cues.Add({Room,Line,Tint,1.3,Zones[Room].Fuse});
        Record(Room,Line);
    }
    FUnit& Spawn(EType Type,int Room,int Group=-1)
    {
        auto& U=Units.AddDefaulted_GetRef();
        U.Type=Type;U.HP=U.Info().MaxHP;U.CellId=U.From=Room;U.Group=Group;
        U.Origin=U.Position=Cell(Room);
        if(Group!=-1 || Type==EType::Imp)U.Drop=.52;
        return U;
    }
    void Join()
    {
        const auto Plan=Formation(Event);
        if(Waves>=Plan.Num())return;
        const auto& Row=Plan[Waves];
        const FLineup Team(Row,LineupSeed,Waves++);
        for(int J=0;J<Row.Size;++J)
        {
            const int Who=Team.Jobs[J];
            FUnit& U=Spawn(EType(Who),Gate);
            U.Status=SavedDoses.Take(Who);
            if(U.Status)Record(Gate,FString::Printf(TEXT("酒馆的加料餐点生效    %s   ·   %s"),U.Info().Title,*U.Ailments()));
            U.Origin=Court::Active()?Court::Entry(0.,FMath::Clamp(57.*(J-(Row.Size-1)*.5),-205.,205.)):
                Cell(Gate)+Vault::Ledger({-336.,-68.+21.*J});
            if(Court::Linear())
            {
                U.Through(J,Row.Size);
                U.Origin=Court::Origin()+Court::Rail()*(U.Aisle*.61)-
                    Court::Arrival()*FMath::Clamp(U.GapBefore-.5*U.ColumnSpan,-148.,148.);
            }
            U.Walk=U.Duration=Court::Active()?800./Court::RoundRun:.55;
            if(Court::Active())Anim=FMath::Max(Anim,U.Walk);
        }
        Say(Gate,FString::Printf(TEXT("第 %d 波入侵  ·  %d 人"),Waves,Row.Size));
    }
    void Open(EEvent Id,const FState& D,const FRoom* Map,int32 Seed,const FMealQueue& Doses)
    {
        *this=FBattle{};
        Active=true;Event=Id;LineupSeed=Seed;
        SavedDoses=Doses;
        Spawn(EType::Lord,Dais).HP=D.HP;
        for(int J=0;J<Count;++J)
        {
            Ahead[J]=V2::ZeroVector;
            if(D.Open(J) && J!=Dais)
            {
                const auto Path=D.Route(J);
                if(Path.Num()>1)Ahead[J]=(Cell(Path[1])-Cell(J)).GetSafeNormal();
            }
            if(Map[J].Base==I::Slime)Spawn(EType::Slime,J);
            if(Map[J].Base==I::Gargoyle)Spawn(EType::Gargoyle,J);
        }
        Join();
        Arrange();
    }
    void Arrange()
    {
        // Use the width of an unopposed hall. Once blocked the two ranks
        // face each other, leaving the central guard and doorways clear.
        int Slots[2][Count]={},Totals[2][Count]={};
        for(const auto& U:Units)if(U.Alive())++Totals[U.Human()?1:0][U.CellId];
        for(auto& U:Units)if(U.Alive() && U.Type!=EType::Lord)
        {
            const int Room=U.CellId;
            const int Team=U.Human()?1:0;
            const int N=Slots[Team][Room]++;
            const int Size=Totals[Team][Room];
            const bool Marching=Team && !Totals[0][Room];
            const int InFile=Marching?(Size<=4?2:3):FMath::Min(Size,4);
            const int File=N/InFile,Rank=N%InFile;
            const int RowsHere=FMath::Min(InFile,Size-File*InFile);
            const double Y=(Rank-(RowsHere-1)*.5)*(Marching?119.:94.);
            V2 Slot;
            if(Marching)
            {
                const int Files=FMath::DivideAndRoundUp(Size,InFile);
                const double T=FMath::Clamp(double(U.Stride)/(4.*U.Info().Stay),0.,1.);
                const V2 Travel=Ahead[Room]*(T-.5)*2.;
                Slot=V2((File-(Files-1)*.5)*122.+Travel.X*113.,Y+Travel.Y*46.);
            }
            else Slot=V2((Team?-1.:1.)*(103.+File*94.),Y);
            if(U.Type==EType::Slime || U.Type==EType::Gargoyle)Slot=V2::ZeroVector;
            const V2 NextSlot=Court::Active()?
                ((U.Type==EType::Slime || U.Type==EType::Gargoyle)?Court::Nest(Room):Court::Formation(Room,Slot)):
                Cell(Room)+Vault::Ledger(Slot);
            if(!NextSlot.Equals(U.Position,.01) && U.Walk<=0. && U.Drop<=0. && !U.Skipped)
            {U.PriorSlot=U.Position;U.StepTime=.41;}
            if(!U.Skipped || U.Walk>0.)U.Position=NextSlot;
        }
        if(Units.Num() && Units[0].Type==EType::Lord)Units[0].Position=Vault::Altar();
    }
    void Animate(double Delta)
    {
        auto Fade=[Delta](double& Clock){Clock=FMath::Max(0.,Clock-Delta);};
        Fade(Anim);
        for(auto& U:Units)
        {
            if(U.Alive() || U.HitWait>0. || !Court::Active())Fade(U.Walk);
            Fade(U.Slash);Fade(U.Drop);Fade(U.StepTime);
            if(U.HitWait>0.)Fade(U.HitWait);
            else {Fade(U.Hit);Fade(U.Fall);}
        }
        for(auto& Zone:Zones)
        {
            Fade(Zone.Flash);Fade(Zone.Spring);
            if(Zone.Fuse>0.)
            {
                Fade(Zone.Fuse);
                if(Zone.Fuse==0.)Zone.Flash=.53;
            }
        }
        for(auto& Cue:Cues)
        {
            if(Cue.Wait>0.)Fade(Cue.Wait);
            else Fade(Cue.Left);
        }
        Cues.RemoveAll([](const FAlert& Cue){return Cue.Left<=0.;});
    }
    #include "GuildTrial/Campaign/Turns.inl"
    #include "GuildTrial/Campaign/Orders.inl"
};
}
