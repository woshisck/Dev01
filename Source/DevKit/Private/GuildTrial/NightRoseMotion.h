#pragma once
// Night Rose 14B. Pure presentation. Times are in simulation seconds, distances in cm.
// Host owns movement, targeting, damage, statuses and ordering of actions.
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace NightRose
{
enum class EMove : uint8 { Rest, Travel, Wing, Thorn, Gaze, Garden, Fade, Hurt, Down, Triumph };

struct FShot
{
    EMove Move = EMove::Rest;
    double Age = 0.;           // Local action age. May be evaluated backwards for visual review.
    double Clock = 0.;         // Actor clock, advanced by the host on unpaused simulation ticks.
    FVector From = FVector::ZeroVector;
    FVector Aim = FVector(170.,0.,0.); // Ground point, snapshot the actual target before a release.
    double Facing = 0.;        // UE yaw fallback at coincident positions.
    double Speed = 0.;         // 0..1 for hovering and trailing cloth.
    double Side = 0.;          // -1..1 lateral lean.
    bool bContact = false;     // Only when the host reports a hit.
    bool bSiphon = false;      // Only when the host reports healing.
};

// Reference frames at 60 fps. These are presentation markers, not gameplay callbacks.
inline double Cue(EMove M)
{
    switch(M)
    {
        case EMove::Wing:   return 27./60.;
        case EMove::Thorn:  return 47./60.; // first arrival, releases 29, 39, 49
        case EMove::Gaze:   return 47./60.;
        case EMove::Garden: return 73./60.;
        case EMove::Fade:   return  8./60.;
        default: return 0.;
    }
}
inline double Length(EMove M)
{
    switch(M)
    {
        case EMove::Wing: return 57./60.;
        case EMove::Thorn: return 82./60.;
        case EMove::Gaze: return 83./60.;
        case EMove::Garden: return 127./60.; // 99 for the body, then the last petals
        case EMove::Fade: return 35./60.;
        case EMove::Hurt: return 28./60.;
        case EMove::Down: return 78./60.;    // holds the last pose
        case EMove::Triumph: return 2.;
        default: return 0.;                 // driven by actor clock
    }
}
// Flow C: negative seconds before EnterRoom, zero at actual resolve, positive afterwards.
// Without a reliable approach prediction, start at zero on the confirmed event.
inline double AtContact(EMove M,double SinceContact)
{
    return FMath::Max(0.,Cue(M)+SinceContact);
}
// For a repeated basic hit only. Use the unmodified defender clock and .42 s contact tail.
// Never interrupts the host to squeeze an extra strike between two beats.
inline FShot GuardWing(FShot Shot, bool Engaged, double DefenderClock, double Bounce)
{
    Shot.Move=EMove::Wing;
    if(Bounce>0.)
        Shot.Age=FMath::Lerp(Cue(Shot.Move),Length(Shot.Move),1.-FMath::Clamp(Bounce/.42,0.,1.));
    else if(Engaged && DefenderClock>.46)
        Shot.Age=Cue(Shot.Move)*FMath::Clamp((DefenderClock-.46)/.54,0.,1.);
    else { Shot.Move=EMove::Rest; Shot.Age=0.; }
    return Shot;
}
namespace Detail {
inline double sat(double x){return FMath::Clamp(x,0.,1.);}
inline double ease(double x){double y=sat(x);return y*y*(3.-2.*y);}

struct Attitude {
    double charge=0,strike=0,gesture=0,yaw=0,bank=0,reach=0;
    double fan=0,fold=0,up=0,slap=0,pain=0,drop=0,cheer=0,power=0,dash=0;
};
inline double crest(double t,double a,double b,double c,double d){
    return ease((t-a)/(b-a))*(1.-ease((t-c)/(d-c)));
}
inline Attitude attitude(EMove Move, double t, double bank){
    Attitude r{};
    if(Move==EMove::Wing){
        double pre=crest(t,0.,16.,19.,28.);
        double cut=crest(t,17.,26.,31.,53.);
        r.charge=pre;r.strike=cut;r.gesture=crest(t,0.,15.,31.,54.);
        r.yaw=1.14*pre-1.36*crest(t,20.,34.,37.,57.);
        r.bank=-.13*pre+.22*cut;
        r.reach=-.189*pre+.362*cut;
        r.fan=.45*pre+.73*cut;
        r.slap=crest(t,15.,26.,33.,51.);
        r.up=.086*pre+.068*cut;
        r.power=.65*pre+.98*cut;
    }else if(Move==EMove::Thorn){
        double volley=crest(t,23.,29.,30.,37.)+crest(t,33.,39.,40.,47.)+crest(t,43.,49.,51.,70.);
        r.charge=crest(t,0.,20.,22.,32.);
        r.gesture=crest(t,2.,21.,52.,71.);
        r.strike=.48*crest(t,19.,29.,50.,69.)+.64*volley;
        r.yaw=.57*r.charge-.15*r.strike+.43*crest(t,29.,38.,40.,49.);
        r.up=.087*r.gesture+.056*r.charge-.049*volley;
        r.fan=.65*r.gesture;r.reach=-.14*r.charge+.15*volley;
        r.power=.76*r.gesture+.3*volley;
    }else if(Move==EMove::Gaze){
        r.charge=crest(t,1.,35.,39.,50.);
        r.strike=crest(t,38.,47.,52.,73.);
        r.gesture=crest(t,0.,28.,59.,78.);
        r.reach=.09*r.charge-.19*r.strike;
        r.yaw=.21*r.charge-.34*r.strike;
        r.fan=1.09*r.gesture;
        r.up=.15*r.gesture+.086*r.strike;
        r.cheer=.83*r.strike;
        r.power=.5*r.charge+r.strike;
    }else if(Move==EMove::Garden){
        r.charge=crest(t,1.,44.,62.,75.);
        r.gesture=crest(t,0.,32.,74.,96.);
        r.cheer=crest(t,10.,53.,65.,78.);
        r.strike=crest(t,64.,74.,76.,96.);
        r.reach=-.199*r.charge+.47*r.strike;
        r.up=.32*r.charge-.045*r.strike;
        r.yaw=.37*r.gesture-.55*r.strike;
        r.fan=1.19*r.gesture;
        r.power=.74*r.charge+1.1*r.strike;
    }else if(Move==EMove::Fade){
        r.dash=crest(t,0.,8.,19.,34.);
        r.fold=r.dash;r.up=.155*r.dash;
        r.reach=.32*r.dash;r.bank=.29*bank*r.dash;
        r.power=.9*r.dash;
    }else if(Move==EMove::Hurt){
        r.pain=crest(t,-1.,5.,10.,27.);
        r.yaw=-.39*r.pain;r.bank=-.16*r.pain;
        r.reach=-.46*r.pain+.104*crest(t,9.,18.,20.,28.);
        r.up=.03*r.pain-.059*crest(t,10.,18.,19.,28.);
        r.fold=.52*r.pain;
    }else if(Move==EMove::Down){
        r.drop=ease((t-5.)/55.);
        r.pain=crest(t,-1.,7.,13.,32.);
        r.fold=.5*r.pain+.95*r.drop;
        r.reach=-.46*r.pain;r.bank=-.105*r.pain;
        r.up=.07*r.pain;
    }else if(Move==EMove::Triumph){
        r.charge=.72*crest(t,0.,23.,37.,61.);
        r.strike=.53*crest(t,31.,60.,74.,106.);
        r.cheer=.81*ease((t-27.)/38.)-.52*ease((t-88.)/32.);
        r.gesture=.58*ease(t/34.);
        r.yaw=.38*r.charge-.28*r.strike;
        r.bank=-.04*r.cheer;
        r.fan=.79*r.gesture;
        r.up=.153*r.cheer;
        r.power=.58*crest(t,2.,42.,71.,102.);
    }
    return r;
}
} // Detail

struct FPose
{
    FVector Body;        // World-space visual location, never the game entity or its collision.
    double Yaw;
    double Tick;
    double Forward;
    Detail::Attitude Shape;
};
inline FPose Evaluate(const FShot& S)
{
    using namespace Detail;
    const FVector V=S.Aim-S.From;
    const double Len=V.Size2D();
    const double Yaw=Len>.01?FMath::RadiansToDegrees(atan2(V.Y,V.X)):S.Facing;
    const double T=FMath::Max(0.,S.Age*60.);
    const double Side=FMath::Clamp(S.Side,-1.,1.);
    double Offset=0.;
    if(S.Move==EMove::Wing)
    {
        const double Step=FMath::Clamp(Len-125.,0.,58.);
        Offset=Step*crest(T,13.,27.,32.,56.);
    }
    if(S.Move==EMove::Fade) Offset=Len*ease((T-4.)/19.);
    auto R=attitude(S.Move,T,Side);
    if(S.Move==EMove::Triumph)
    {
        const double Settle=1.-ease((T-89.)/31.);
        R.cheer*=Settle; R.gesture*=Settle; R.bank*=Settle; R.yaw*=Settle;
        R.up*=Settle; R.fan*=Settle;
    }
    return {S.From+FRotator(0,Yaw,0).Vector()*Offset,Yaw,T,Offset,R};
}

inline void Apply(UStaticMeshComponent* Visual, UMaterialInstanceDynamic* Mat,
                  const FShot& S,const FPose& P)
{
    if(!Visual || !Mat) return;
    // SM_NR_NightRose faces +Y. Its component must be a collision-free visual child.
    Visual->SetWorldLocationAndRotation(P.Body,FRotator(0.,P.Yaw-90.,0.));
    const auto& R=P.Shape;
    auto V=[Mat](FName Name,double X,double Y,double Z){
        Mat->SetVectorParameterValue(Name,FLinearColor(float(X),float(Y),float(Z),1.f));
    };
    const double Speed=Detail::sat(S.Speed);
    Mat->SetScalarParameterValue(TEXT("Age"),float(S.Clock));
    Mat->SetScalarParameterValue(TEXT("Flash"),S.Move==EMove::Hurt?float(1.-Detail::sat(P.Tick/11.)):0.f);
    V(TEXT("Cast"),R.charge,R.strike,R.gesture);
    V(TEXT("Torque"),R.yaw,R.bank,R.reach);
    V(TEXT("Mantle"),R.fan,R.fold,R.up);
    V(TEXT("React"),R.slap,R.pain,R.drop);
    V(TEXT("Bloom"),R.cheer,R.power,R.dash);
    V(TEXT("Flight"),Speed,.8*Speed,FMath::Clamp(S.Side,-1.,1.));
}
} // NightRose
