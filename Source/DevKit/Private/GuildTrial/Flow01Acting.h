#pragma once
#include "Components/PoseableMeshComponent.h"

namespace GuildFlow01::Art
{
// Night Raven guests have their own seated animation. Keep the pose overlay
// for strikes and spells, and only bend the older rigs into a seated pose.
struct FActing
{
    USkeletalMeshComponent* Base=nullptr;
    UPoseableMeshComponent* Display=nullptr;
    TArray<USceneComponent*> Costume,Weapons;
    bool Bent=false,Armed=true;
    bool HasChairClip=false;
    void Make(GuildTrial::FModel& Model)
    {
        Base=Model.Person->GetSkeletalMeshComponent();
        HasChairClip=Model.Look!=INDEX_NONE;
        for(USceneComponent* Part:Base->GetAttachChildren())
        {
            if(!Part || Part->GetAttachSocketName().IsNone())continue;
            Costume.Add(Part);
            if(Part->GetAttachSocketName()==TEXT("hand_r") || Part->GetAttachSocketName()==TEXT("hand_l"))
                Weapons.Add(Part);
        }
        Display=NewObject<UPoseableMeshComponent>(Model.Person);
        Display->SetupAttachment(Base);Display->SetMobility(EComponentMobility::Movable);
        Display->SetCanEverAffectNavigation(false);Display->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Display->SetSkinnedAssetAndUpdate(Base->GetSkeletalMeshAsset());
        for(int I=0;I<Base->GetNumMaterials();++I)Display->SetMaterial(I,Base->GetMaterial(I));
        Display->SetVisibility(false);Display->RegisterComponent();
        Base->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    }
    void Aim(FName From,FName To,FVector Direction,double Amount=1.)
    {
        const auto Space=EBoneSpaces::ComponentSpace;
        auto Bone=Display->GetBoneTransformByName(From,Space);
        const FVector Axis=(Display->GetBoneLocationByName(To,Space)-Bone.GetLocation()).GetSafeNormal();
        if(Axis.IsNearlyZero())return;
        const FQuat Turn=FQuat::FindBetweenNormals(Axis,Direction.GetSafeNormal());
        Bone.SetRotation((FQuat::Slerp(FQuat::Identity,Turn,Amount)*Bone.GetRotation()).GetNormalized());
        Display->SetBoneTransformByName(From,Bone,Space);
    }
    void Perform(bool Seated,bool Carry,double Drink=0.,double Swing=0.,double Channel=0.)
    {
        if(HasChairClip && Seated){Seated=false;Drink=0.;}
        const bool Act=Seated || Drink>0. || Swing>.002 || Channel>.002;
        if(Act!=Bent)
        {
            Bent=Act;
            USceneComponent* Body=Act?static_cast<USceneComponent*>(Display):Base;
            for(auto* Part:Costume)
                Part->AttachToComponent(Body,FAttachmentTransformRules::KeepRelativeTransform,Part->GetAttachSocketName());
            Base->SetVisibility(!Bent,false);Display->SetVisibility(Bent,false);
        }
        if(Armed!=Carry)
        {
            Armed=Carry;for(auto* Part:Weapons)Part->SetVisibility(Carry);
        }
        if(!Bent)return;
        Display->CopyPoseFromSkeletalComponent(Base);
        if(Seated)
        {
            Aim(TEXT("thigh_l"),TEXT("calf_l"),{-.15,1,-.09});
            Aim(TEXT("thigh_r"),TEXT("calf_r"),{.15,1,-.09});
            Aim(TEXT("calf_l"),TEXT("foot_l"),{0,-.16,-1});
            Aim(TEXT("calf_r"),TEXT("foot_r"),{0,-.16,-1});
            Aim(TEXT("upperarm_l"),TEXT("lowerarm_l"),{-.17,.77,-.61});
            Aim(TEXT("upperarm_r"),TEXT("lowerarm_r"),{.17,.77,-.61});
            Aim(TEXT("lowerarm_l"),TEXT("hand_l"),{.14,1,.29});
            Aim(TEXT("lowerarm_r"),TEXT("hand_r"),{-.14,1,.29});
        }
        if(Drink>0.)
        {
            Aim(TEXT("upperarm_r"),TEXT("lowerarm_r"),{.25,.94,-.36},Drink);
            Aim(TEXT("lowerarm_r"),TEXT("hand_r"),{-.49,-.44,.89},Drink);
        }
        if(Swing>0.)
        {
            Aim(TEXT("upperarm_r"),TEXT("lowerarm_r"),{.24,1,.21},Swing);
            Aim(TEXT("lowerarm_r"),TEXT("hand_r"),{-.27,1,-.17},Swing);
        }
        if(Channel>0.)
        {
            Aim(TEXT("upperarm_l"),TEXT("lowerarm_l"),{-.4,1,.07},Channel);
            Aim(TEXT("lowerarm_l"),TEXT("hand_l"),{.2,1,.4},Channel);
        }
        Display->RefreshBoneTransforms();
    }
};
}
