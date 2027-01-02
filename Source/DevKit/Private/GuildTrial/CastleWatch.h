#pragma once
#include "GuildTrial/RavenCreatures.h"

namespace GuildFlow01::Art::WatchArt
{
#include "GuildTrial/EmeraldTracks.inl"
#include "GuildTrial/BroomTrack.inl"

// Clips.csv contains a final duplicate row for every clip, so the sampler can
// interpolate across its own seam, without ever reading the following take.
enum class EAction : uint8 { Rest, March, Duty, Reform, Catch };
struct FTake
{
    int First,Frames;
    double Speed;
    float Sample(double Time)const
    {
        return float(First+FMath::Fmod(FMath::Max(0.,Time)*24.,double(Frames)));
    }
};
inline constexpr FTake Clips[3][5]={
    {{192,72,0.},{265,22,71.1273},{288,144,0.},{578,144,0.},{433,144,0.}},
    {{723,72,0.},{796,24,57.4},{821,144,0.},{966,144,0.},{723,72,0.}},
    {{1111,72,0.},{1184,18,68.2667},{1203,144,0.},{1348,144,0.},{1111,72,0.}}
};
inline constexpr int Shots=9;
inline int Chamber(int Shot)
{
    constexpr int Rooms[Shots]={2,5,9,2,5,2,9,5,2};
    return Rooms[FMath::Clamp(Shot,0,Shots-1)];
}
inline const TCHAR* Title(int Shot)
{
    constexpr const TCHAR* Names[Shots]={
        TEXT("月窗哨厅  ·  交班"),TEXT("困兽室  ·  翠冠一家"),TEXT("军械室  ·  接住脑袋"),
        TEXT("月窗哨厅  ·  格挡与突刺"),TEXT("困兽室  ·  清扫值日"),TEXT("月窗哨厅  ·  散架与重组"),
        TEXT("军械室  ·  夜玫瑰"),TEXT("困兽室  ·  石翼猎兽"),TEXT("月窗哨厅  ·  巡逻")};
    return Names[FMath::Clamp(Shot,0,Shots-1)];
}

struct FSoldier
{
    USceneComponent* Pivot=nullptr;
    UStaticMeshComponent* Body=nullptr;
    UMaterialInstanceDynamic* Coat=nullptr;
    UMaterialInstanceDynamic* FloorInk=nullptr;
    UStaticMeshComponent* Dust=nullptr;
    UMaterialInstanceDynamic* Stream=nullptr;
    int LastFrame=-1;
    float Row=-1.f;
    int Take=-1;
    void Pose(int Which,EAction Action,double Time,bool Cut)
    {
        const FTake& Clip=Clips[Which][int(Action)];
        const float Next=Clip.Sample(Time);
        const bool Skip=Cut || Take!=Clip.First || Row<0.f;
        Coat->SetScalarParameterValue(TEXT("FrameRowPrev"),Skip?Next:Row);
        Coat->SetScalarParameterValue(TEXT("FrameRow"),Next);
        FloorInk->SetScalarParameterValue(TEXT("FrameRow"),Next);
        const FVector2D Slope=FVector2D(.236,.294).GetRotated(-Pivot->GetRelativeRotation().Yaw);
        FloorInk->SetVectorParameterValue(TEXT("Slope"),FLinearColor(float(Slope.X),float(Slope.Y),0.f));
        const int FX=Action==EAction::Duty?Which:Action==EAction::Catch?3:Action==EAction::Reform?4+Which:-1;
        const int At=FMath::Clamp(int(Next-Clip.First),0,143);
        const int Track=FX*144+At;
        // Discontinuous meshes. Never interpolate indices or carry motion
        // vectors across birth/death of a particle. Skip empty intervals.
        auto In=[At](int Low,int High){return At>=Low && At<=High;};
        const bool Lit=FX==0?(In(37,56) || In(69,75) || In(88,106)):
            FX==1?(In(34,53) || In(55,62) || In(80,105) || In(123,129)):
            FX==2?(In(0,85) || In(90,98) || In(113,143)):
            FX==3?(In(34,118) || In(125,134)):
            FX>=4 && (In(6,17) || In(31,59) || In(70,136));
        if(Dust->IsVisible()!=Lit)Dust->SetVisibility(Lit);
        if(Lit && (Skip || Track!=LastFrame))
        {
            Stream->SetScalarParameterValue(TEXT("TakeFrame"),float(Track));
            Stream->SetScalarParameterValue(TEXT("TakeFramePrev"),float(Track));
        }
        LastFrame=Lit?Track:-1;
        Row=Next;Take=Clip.First;
    }
};

struct FStonewing
{
    UStaticMeshComponent* Mesh=nullptr;
    UMaterialInstanceDynamic* Skin=nullptr;
    FLinearColor Last=FLinearColor::Black,Follow=FLinearColor::Black;
    bool Bind(UStaticMeshComponent* InMesh)
    {
        Mesh=InMesh;
        if(!Mesh)return false;
        auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/M_NR_Stonewing.M_NR_Stonewing"));
        if(!M)return false;
#if WITH_EDITOR
        M->EnsureIsComplete();
#endif
        Mesh->SetBoundsScale(1.48f);
        Mesh->SetCastShadow(true);
        Skin=Mesh->CreateDynamicMaterialInstance(0,M);
        return Skin!=nullptr;
    }
    void Pose(double Time,bool Cut,bool Pounce,double Impact=1.)
    {
        if(!Skin)return;
        const double T=Impact<1.?1.7+2.4*Impact:FMath::Fmod(Time,6.);
        Pounce|=Impact<1.;
        auto Wave=[T](double Driven,double Followed,double FallAt,double EndAt)
        {return FGelResponse::Smooth(Driven,Followed,T)*(1.-FGelResponse::Smooth(FallAt,EndAt,T));};
        const double Ready=Pounce?Wave(1.68,2.43,2.5,2.79):0.;
        const double Snap=Pounce?Wave(2.47,2.81,2.95,3.8):0.;
        const double Flare=Pounce?Wave(1.86,2.64,2.76,3.27)-.65*Wave(2.73,3.16,3.32,4.13):0.;
        const double Rise=FMath::Sin(T*2.*PI/3.);
        const FLinearColor Driven{float(Rise),float(Ready),float(Snap)};
        const FLinearColor Followed(float(Flare+.16*FMath::Sin((T-.27)*2.*PI/3.)),
            float(FMath::Sin(T*2.*PI/6.)*(1.-Snap)),float(.5+.5*FMath::Cos(T*4.*PI/3.)));
        Skin->SetVectorParameterValue(TEXT("StagePrev"),Cut?Driven:Last);
        Skin->SetVectorParameterValue(TEXT("SecondaryPrev"),Cut?Followed:Follow);
        Skin->SetVectorParameterValue(TEXT("Stage"),Driven);
        Skin->SetVectorParameterValue(TEXT("Secondary"),Followed);
        Last=Driven;Follow=Followed;
    }
};
}
