#pragma once
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GuildFlow01::Art
{
// Presentation state only. Tasks and damage still belong to FRun. Each animal
// has its own integrator and its own pair of dynamic material instances.
struct FGelResponse
{
    struct FSpring
    {
        double X=0.,V=0.;
        void Step(double Target,double Omega,double Damping,double Dt)
        {
            V+=(Omega*Omega*(Target-X)-2.*Damping*Omega*V)*Dt;
            X+=V*Dt;
        }
    };
    FSpring Feed,Coil,Launch,Squash,Lean,Sway,Ring,Glide;
    UMaterialInstanceDynamic* Paint[2]{};
    UStaticMeshComponent* Ground=nullptr;
    UMaterialInstanceDynamic* Contact=nullptr;
    int Form=0;
    // Negative selects the task spring driver. Positive samples the original
    // 96-frame hop. Never interpolate from a previous animal or across a cut.
    float Cycle=-1.f;
    void SourceFrame(float Frame,bool Cut)
    {
        for(auto* M:Paint)if(M)
        {
            M->SetScalarParameterValue(TEXT("CyclePrev"),Cut || Cycle<0.f?Frame:Cycle);
            M->SetScalarParameterValue(TEXT("Cycle"),Frame);
        }
        Cycle=Frame;
    }
    FVector2D LastPos=FVector2D::ZeroVector,LastVel=FVector2D::ZeroVector;
    double Reach=24.;
    double LastTime=-1.,Clock=0.,Heading=0.,LastSpeed=0.,Unit=1.;
    FLinearColor Motion=FLinearColor::Black,Duty=FLinearColor::Black,Elastic=FLinearColor::Black;
    bool HasPose=false,HadMotion=false;
    void Bind(UStaticMeshComponent* Part,double Size,UStaticMeshComponent* Patch)
    {
        Ground=Patch;
        Contact=Patch->CreateDynamicMaterialInstance(0);
        Unit=Size;
        for(int I=0;I<2;++I)Paint[I]=Part->CreateDynamicMaterialInstance(I);
    }
    void Pin(double AboveFloor)
    {
        // The projection remains on the floor even when the parent jumps.
        if(Ground)Ground->SetRelativeLocation({0.,0.,.37*Unit-AboveFloor});
    }
    void Reset()
    {
        LastTime=-1.;
        Reach=24.;
        LastVel=FVector2D::ZeroVector;
        LastSpeed=0.;
        Feed=Coil=Launch=Squash=Lean=Sway=Ring=Glide=FSpring{};
        HasPose=false;
    }
    static double Smooth(double Low,double High,double X)
    {
        const double T=FMath::Clamp((X-Low)/(High-Low),0.,1.);
        return T*T*(3.-2.*T);
    }
    void Publish(FLinearColor Movement,FLinearColor Task,FLinearColor Ripple)
    {
        for(auto* M:Paint)if(M)
        {
            M->SetVectorParameterValue(TEXT("MotionPrev"),HasPose?Motion:Movement);
            M->SetVectorParameterValue(TEXT("DutyPrev"),HasPose?Duty:Task);
            M->SetVectorParameterValue(TEXT("ElasticPrev"),HasPose?Elastic:Ripple);
            M->SetVectorParameterValue(TEXT("Motion"),Movement);
            M->SetVectorParameterValue(TEXT("Duty"),Task);
            M->SetVectorParameterValue(TEXT("Elastic"),Ripple);
        }
        if(Contact)
        {
            Contact->SetVectorParameterValue(TEXT("Motion"),FLinearColor(Movement.R,Movement.G,Ripple.R));
            Contact->SetVectorParameterValue(TEXT("Duty"),Task);
        }
        Motion=Movement;Duty=Task;Elastic=Ripple;HasPose=true;
    }
    // Use local displacement instead of frame number. Transporting an entire
    // workroom or orbiting the camera never produces a false acceleration.
    void Advance(double Now,double Scale,bool Frozen,FVector2D Pos,double Yaw,
                 double Feeding,double Preparing,double Striking,double ContactWeight=0.)
    {
        const double Wall=Now-LastTime;
        if(Wall<0. || Wall>.48)Reset();
        const bool Start=LastTime<0.;
        const double Dt=Frozen || Start?0.:FMath::Clamp(Wall*Scale,0.,.45);
        LastTime=Now;
        if(Dt<1.e-7 && !Start)
        {
            if(HadMotion)Publish(Motion,Duty,Elastic);
            HadMotion=false;
            return;
        }
        const double Turn=Start?0.:FMath::FindDeltaAngleDegrees(Heading,Yaw);
        Heading=Start?Yaw:Heading+FMath::Clamp(Turn,-Dt*595.,Dt*595.);
        const FVector2D Dir=FVector2D(0.,1.).GetRotated(Heading);
        const FVector2D SideDir(Dir.Y,-Dir.X);
        const FVector2D Goal=Start?FVector2D::ZeroVector:
            ((Pos-LastPos)/(Dt*FMath::Max(.04,Unit))).GetClampedToMaxSize(820.);
        LastPos=Pos;
        // Substep even when combat is fast-forwarded. Velocity, braking,
        // lateral drag and vertical recovery have distinct settling times.
        for(double Left=Dt;Left>1.e-8;)
        {
            const double Step=FMath::Min(1./160.,Left);Left-=Step;
            const FVector2D Velocity=FMath::Lerp(LastVel,Goal,1.-FMath::Exp(-26.*Step));
            const FVector2D Accel=(Velocity-LastVel)/Step;
            LastVel=Velocity;
            const double Speed=Velocity.Size();
            const double Drag=FMath::Clamp(-FVector2D::DotProduct(Accel,Dir)/6300.,-1.,1.);
            const double Cross=FMath::Clamp(-FVector2D::DotProduct(Accel,SideDir)/5100.,-1.,1.);
            const double Braking=FMath::Clamp((LastSpeed-Speed)/(Step*6500.),0.,1.);
            LastSpeed=Speed;
            Glide.Step(FMath::Min(1.,Speed/226.),17.,.78,Step);
            Feed.Step(Feeding,16.,.79,Step);
            Coil.Step(Preparing,21.,.80,Step);
            Launch.Step(Striking,29.,.66,Step);
            Squash.Step(.13*Launch.X-.29*ContactWeight-.11*Braking-.015*Feed.V,24.,.34,Step);
            Lean.Step(Drag,19.,.48,Step);
            Sway.Step(Cross-.29*FMath::Clamp(Turn/55.,-1.,1.),15.,.56,Step);
            Ring.Step(.45*Lean.X+.63*Sway.X+.16*Squash.V,12.,.43,Step);
            Clock+=Step*(1.+.71*Glide.X);
        }
        Publish(FLinearColor(float(Clock),float(Glide.X),float(Lean.X)),
                FLinearColor(float(Feed.X),float(Coil.X),float(Launch.X)),
                FLinearColor(float(Squash.X),float(Sway.X),float(Ring.X)));
        HadMotion=Dt>0.;
    }
};
}
