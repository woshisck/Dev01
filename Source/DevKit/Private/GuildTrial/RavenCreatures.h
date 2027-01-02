#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "GuildTrial/NightRoseMotion.h"
#include "GuildTrial/RavenGel.h"
#include "UObject/StrongObjectPtr.h"

namespace RavenCast
{
// Body is the host's existing motion / visibility group. Each instance keeps its
// own material history and springs, even when it shares a room with other gel.
struct FGelKit
{
    TStrongObjectPtr<UStaticMesh> JadeMesh,SentryMesh,ScoutMesh,GroundPlane;
    TStrongObjectPtr<UMaterialInterface> GroundPaint;
    UStaticMesh* Emerald(int Variant)const
    {
        return Variant==2?ScoutMesh.Get():Variant==1?SentryMesh.Get():JadeMesh.Get();
    }
    bool LoadGel()
    {
        JadeMesh.Reset(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/SM_NR_EmeraldQueen.SM_NR_EmeraldQueen")));
        SentryMesh.Reset(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/SM_NR_EmeraldSentry.SM_NR_EmeraldSentry")));
        ScoutMesh.Reset(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/CastleWatch/SM_NR_EmeraldScout.SM_NR_EmeraldScout")));
        GroundPlane.Reset(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
        GroundPaint.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/M_NR_GelContact.M_NR_GelContact")));
        if(!GroundPlane.IsValid() || !GroundPaint.IsValid())return false;
        for(int Form=0;Form<3;++Form)
        {
            auto* Mesh=Emerald(Form);
            if(!Mesh || Mesh->GetStaticMaterials().Num()!=2 || Mesh->GetMaterial(0)!=JadeMesh->GetMaterial(0)
                || Mesh->GetMaterial(1)!=JadeMesh->GetMaterial(1))return false;
        }
#if WITH_EDITOR
        GroundPaint->EnsureIsComplete();
#endif
        for(int I=0;I<2;++I)
        {
            auto* Material=JadeMesh->GetMaterial(I);
            if(!Material)return false;
#if WITH_EDITOR
            Material->EnsureIsComplete();
#endif
        }
        UE_LOG(LogTemp,Display,TEXT("CastleWatch Emerald | 13A | queen, sentry, scout | 96 frames | task springs"));
        return true;
    }
    UStaticMeshComponent* SpawnGel(AActor* Owner,USceneComponent* Body,GuildFlow01::Art::FGelResponse& Gel,
                                   double Size,bool Cellar=false,int Variant=INDEX_NONE,UStaticMesh* Companion=nullptr)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Owner);
        Part->SetupAttachment(Body);
        Part->SetMobility(EComponentMobility::Movable);
        Gel.Form=Variant!=INDEX_NONE?Variant:Size<.54?2:Size<.74?1:0;
        Part->SetStaticMesh(Companion?Companion:Emerald(Gel.Form));
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetRelativeScale3D(FVector(Size));
        Part->SetLightingChannels(!Cellar,Cellar,false);
        Part->SetBoundsScale(1.25f);
        Part->RegisterComponent();
        auto* Patch=NewObject<UStaticMeshComponent>(Owner);
        Patch->SetupAttachment(Body);
        Patch->SetMobility(EComponentMobility::Movable);
        Patch->SetStaticMesh(GroundPlane.Get());
        Patch->SetMaterial(0,GroundPaint.Get());
        Patch->SetCanEverAffectNavigation(false);
        Patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Patch->SetCastShadow(false);
        Patch->SetTranslucentSortPriority(-4);
        Patch->SetRelativeScale3D(FVector(Size*3.54));
        Patch->RegisterComponent();
        Gel.Bind(Part,Size,Patch);
        return Part;
    }
};

// 14B is the recruited ambusher's appearance. Nothing here can spend an item,
// pick a target, trigger damage or alter the player's two forms.
struct FNightRose
{
    UStaticMeshComponent* Visual=nullptr;
    UMaterialInstanceDynamic* BodyPaint=nullptr;
    bool IsReady()const{return Visual && BodyPaint;}
    bool Spawn(AActor* Owner,USceneComponent* Parent,double Size)
    {
        const TCHAR* Path=TEXT("/Game/Building/HarborKit/RavenActors/NightRose/SM_NR_NightRose.SM_NR_NightRose");
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh || !Mesh->GetMaterial(0))
        {
            UE_LOG(LogTemp,Warning,TEXT("Night Rose unavailable, keeping the original ambush visual"));
            return false;
        }
#if WITH_EDITOR
        Mesh->GetMaterial(0)->EnsureIsComplete();
#endif
        Visual=NewObject<UStaticMeshComponent>(Owner);
        Visual->SetupAttachment(Parent);
        Visual->SetMobility(EComponentMobility::Movable);
        Visual->SetStaticMesh(Mesh);
        Visual->SetCanEverAffectNavigation(false);
        Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Visual->SetRelativeScale3D(FVector(Size));
        Visual->SetBoundsScale(2.4f);
        BodyPaint=Visual->CreateDynamicMaterialInstance(0);
        if(!BodyPaint){Visual=nullptr;return false;}
        Visual->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("Night Rose 14B | ambush mesh ready | scale %.2f"),Size);
        return true;
    }
    void Ambush(FVector From,FVector Aim,double Clock,double ImpAge)
    {
        if(!IsReady())return;
        NightRose::FShot Shot;
        Shot.From=From;Shot.Aim=Aim;Shot.Clock=Clock;
        // EnterRoom and the merged raid both resolve instantly. The first
        // displayed strike frame is contact. An armed trap only hovers.
        if(ImpAge>=0. && ImpAge<.5)
        {
            Shot.Move=NightRose::EMove::Wing;
            Shot.Age=NightRose::AtContact(Shot.Move,ImpAge);
            Shot.bContact=true;
        }
        NightRose::Apply(Visual,BodyPaint,Shot,NightRose::Evaluate(Shot));
    }
};
}
