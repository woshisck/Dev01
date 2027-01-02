#pragma once
#include "CoreMinimal.h"

class UCameraComponent;
class USceneComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class AActor;

namespace GuildFlow01::Art::AshWard
{
    struct FMember
    {
        FString Library,Mesh,Role;
        int Inside=4,Second=4;
        FVector Local=FVector::ZeroVector;
        double Yaw=0.;
        TArray<FString> Materials;
    };
    struct FSource
    {
        FVector Local=FVector::ZeroVector,Direction=FVector::ZeroVector;
        FLinearColor RGB=FLinearColor::White;
        float Lumens=0.f,Width=0.f,Height=0.f,Radius=0.f;
        bool bKey=false,bRect=true;
    };
    struct FCell
    {
        FVector Target=FVector::ZeroVector;
        double Arm=0.,Pitch=0.,Yaw=0.,Field=0.;
        double Mouth[2]{};
        TArray<FMember> Members;
        TArray<FSource> Lights;
    };
    struct FSchedule
    {
        FCell Cells[12];
        float BurstCandelas=24.f;
        FLinearColor Guardian=FLinearColor(.043f,.116f,.096f);
        TMap<FString,UMaterialInterface*> Coats;
        bool Read();
        UStaticMeshComponent* Place(USceneComponent* Parent,const FMember& Part,TMap<FString,UStaticMesh*>& Cache);
    };
    void Illuminate(USceneComponent* Parent,const FSource& Source,bool bSection);
    void SetCamera(UCameraComponent* Camera);
}
