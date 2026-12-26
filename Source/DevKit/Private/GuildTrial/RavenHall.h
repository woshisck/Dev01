#pragma once

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Night Raven assets retain the Blender room origin. Keep the gameplay anchor
// independent of that origin: changing a table must not move its interaction.
namespace RavenHall
{
inline UStaticMeshComponent* Mesh(AActor* Owner,USceneComponent* Parent,const TCHAR* Key,
    FVector Offset={},FVector Scale=FVector::OneVector,bool Casts=true,double Yaw=0.)
{
    const FString Name(Key);
    const TCHAR* Folder=Name.StartsWith(TEXT("SM_NRB_"))?TEXT("NightRavenBakery"):
        Name.StartsWith(TEXT("SM_NR_Wing"))?TEXT("NightRavenWings"):
        Name.StartsWith(TEXT("SM_FG_"))?TEXT("Frostgate"):TEXT("NightRaven");
    const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/%s/%s.%s"),Folder,Key,Key);
    auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
    if(!Model || !Model->GetMaterial(0))
    {
        UE_LOG(LogTemp,Error,TEXT("Night Raven furnishing missing or unpainted: %s"),*Path);
        return nullptr;
    }
    auto* Item=NewObject<UStaticMeshComponent>(Owner);
    Item->SetupAttachment(Parent);
    Item->SetMobility(EComponentMobility::Movable);
    Item->SetCanEverAffectNavigation(false);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item->SetStaticMesh(Model);
    Item->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),Offset,Scale));
    Item->SetCastShadow(Casts);
    Item->RegisterComponent();
    return Item;
}

inline UStaticMeshComponent* At(AActor* Owner,USceneComponent* Parent,const TCHAR* Key,
    FVector Target,FVector Pivot,FVector Scale=FVector::OneVector,double Yaw=0.)
{
    return Mesh(Owner,Parent,Key,Target-FRotator(0,Yaw,0).RotateVector(Pivot*Scale),Scale,true,Yaw);
}

inline bool Mount(AActor* Owner,USceneComponent* Inn,bool FrontDoor=true,bool Medal=true,
    FVector Size=FVector(.837,.714,.805),USceneComponent* Rear=nullptr,
    USceneComponent* West=nullptr,USceneComponent* East=nullptr)
{
    if(!Rear)Rear=Inn;
    bool Complete=true;
    auto Fit=[&](USceneComponent* Root,const TCHAR* Key,FVector Pos={},bool Shadow=true)
    {
        Complete&=Mesh(Owner,Root,Key,Pos*Size,Size,Shadow)!=nullptr;
    };
    Fit(Inn,TEXT("SM_NR_Floor"));
    Fit(Rear,TEXT("SM_NR_BackWall"));
    Fit(Rear,TEXT("SM_NR_Door"));
    Fit(West?West:Inn,TEXT("SM_NR_WestWall"),{},false);
    Fit(East?East:Inn,TEXT("SM_NR_EastWall"),{},false);
    Fit(Inn,TEXT("SM_NR_Dust"),{},false);
    Fit(Inn,TEXT("SM_NR_Runner"),{0,FrontDoor?0.:370.,0});
    if(Medal)Fit(Inn,TEXT("SM_NR_Seal"),{0,-18.,0});
    // The apron has a low open centre. The closed trim belongs to the loft.
    Fit(Inn,TEXT("SM_NR_WingApron"),{},false);
    for(double Sign:{-1.,1.})
    {
        auto* Light=NewObject<UPointLightComponent>(Owner);
        Light->SetupAttachment(Inn);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocation(FVector(370.*Sign,-90,424)*Size);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetLightColor(FLinearColor(1.f,.72f,.45f));
        Light->SetIntensity(Sign<0.?38.f:51.f);
        Light->SetAttenuationRadius(940.f);
        Light->SetSourceRadius(77.f);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
    }
    return Complete;
}
}
