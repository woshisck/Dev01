#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

namespace RavenCast
{
// The scene owns one wardrobe. Actors keep their own animation clocks, while
// their mesh, animation clips and lighting parameters are shared within a run.
struct FWardrobe
{
    enum ELook : int32
    {
        Hostess, Regent, Rek, Cadet, Mia, Scout, Pickpocket, Locksmith, Miner, Apprentice,
        Dawn, SunPriest, Vigil, Farmer, Baker, Brewer, Overlord, Lulu, LookCount
    };
    struct FOutfit
    {
        TStrongObjectPtr<USkeletalMesh> Mesh;
        TStrongObjectPtr<UAnimSequence> Rest,Stride,Work,Extra;
    };
    FOutfit Wardrobe[LookCount];
    TStrongObjectPtr<UMaterialInstanceDynamic> CastPaint;

    static const TCHAR* LookName(int Id)
    {
        static constexpr const TCHAR* Names[]={
            TEXT("01A"),TEXT("01C"),TEXT("02B"),TEXT("03A"),TEXT("04A"),TEXT("05B"),
            TEXT("06A"),TEXT("06B"),TEXT("07A"),TEXT("08A"),TEXT("09A"),TEXT("09B"),
            TEXT("09C"),TEXT("10A"),TEXT("10B"),TEXT("10C"),TEXT("11AC"),TEXT("12B")};
        static_assert(UE_ARRAY_COUNT(Names)==LookCount);
        return Names[Id];
    }
    // B, C and the merged campaign identify customers by persistent role,
    // even when a seat, queue slot or raid slot changes.
    static int OutfitForRole(int Role,bool Chronicle)
    {
        const int Visitors[]={Chronicle?Rek:Cadet,Mia,Apprentice,Chronicle?Cadet:Rek};
        return Role>=0 && Role<4?Visitors[Role]:INDEX_NONE;
    }
    bool LoadPaint(bool NaturalLight)
    {
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/RavenActors/M_NR_Tailored.M_NR_Tailored"));
        if(!Material)return false;
#if WITH_EDITOR
        Material->EnsureIsComplete();
#endif
        CastPaint.Reset(UMaterialInstanceDynamic::Create(Material,GetTransientPackage()));
        if(!CastPaint.IsValid())return false;
        if(NaturalLight)CastPaint->SetScalarParameterValue(TEXT("Story"),0.f);
        return true;
    }
    bool LoadLook(int Id)
    {
        if(Id<0 || Id>=LookCount)return false;
        auto& Kit=Wardrobe[Id];
        if(!Kit.Mesh.IsValid())
        {
            const FString Path=FString::Printf(TEXT("/Game/Building/HarborKit/RavenActors/SK_NR_%s.SK_NR_%s"),LookName(Id),LookName(Id));
            auto Take=[Id](const TCHAR* Clip)
            {
                const FString Name=FString::Printf(TEXT("SK_NR_%s_Anim_%s"),LookName(Id),Clip);
                return LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Building/HarborKit/RavenActors/%s.%s"),*Name,*Name));
            };
            Kit.Mesh.Reset(LoadObject<USkeletalMesh>(nullptr,*Path));
            Kit.Rest.Reset(Take(TEXT("Idle")));Kit.Stride.Reset(Take(TEXT("Move")));
            if(Id>=Rek && Id<=Brewer)Kit.Extra.Reset(Take(TEXT("Sit")));
            Kit.Work.Reset(Take(TEXT("Work")));
        }
        auto Plays=[&Kit](const TStrongObjectPtr<UAnimSequence>& Clip)
        {
            return Clip.IsValid() && Clip->GetSkeleton()==Kit.Mesh->GetSkeleton();
        };
        const bool Ready=Kit.Mesh.IsValid() && Plays(Kit.Rest) && Plays(Kit.Stride) && Plays(Kit.Work)
            && (Id<Rek || Id>Brewer || Plays(Kit.Extra));
        if(!Ready)UE_LOG(LogTemp,Error,TEXT("Incomplete Night Raven appearance %s"),LookName(Id));
        return Ready;
    }
    bool Dress(USkeletalMeshComponent* Body,int Id)
    {
        if(!Body || !CastPaint.IsValid() || !LoadLook(Id))return false;
        auto& Kit=Wardrobe[Id];
        Body->SetSkeletalMesh(Kit.Mesh.Get());
        Body->SetBoundsScale(1.42f);
        Body->SetMaterial(0,CastPaint.Get());
        Body->PlayAnimation(Kit.Rest.Get(),true);
        return true;
    }
    void Pose(USkeletalMeshComponent* Body,int Id,int& Take,bool Moving,float Speed,
              bool Sitting=false,bool Working=false)
    {
        if(!Body || Id<0 || Id>=LookCount)return;
        const auto& Kit=Wardrobe[Id];
        const int Next=Sitting && Kit.Extra.IsValid()?2:Moving?1:Working?3:0;
        if(Next!=Take)
        {
            Body->PlayAnimation(Next==2?Kit.Extra.Get():Next==1?Kit.Stride.Get():Next==3?Kit.Work.Get():Kit.Rest.Get(),true);
            Take=Next;
        }
        Body->GlobalAnimRateScale=Speed;
    }
};

// Captures from the production rig. Never instantiate a second scene for UI.
struct FPortraits
{
    static constexpr int RosePortrait=FWardrobe::LookCount;
    static constexpr int GelPortrait=RosePortrait+1;
    TArray<TStrongObjectPtr<UTexture2D>> Headshots;
    FSlateBrush Brushes[GelPortrait+1];
    static FString Name(int Id)
    {
        return FString(TEXT("NR_"))+(Id==GelPortrait?TEXT("Gel"):Id==RosePortrait?TEXT("14B"):FWardrobe::LookName(Id));
    }
    const FSlateBrush* Get(int Id)const
    {
        return Id>=0 && Id<=GelPortrait && Brushes[Id].GetResourceObject()?&Brushes[Id]:nullptr;
    }
    const FSlateBrush& operator[](int Id)const{return Brushes[Id];}
    bool LoadLook(int Id)
    {
        if(Id<0 || Id>GelPortrait)return false;
        if(Get(Id))return true;
        const FString Path=FPaths::ProjectContentDir()/TEXT("Slate/RavenActors")/(Name(Id)+TEXT(".png"));
        auto* Image=FImageUtils::ImportFileAsTexture2D(Path);
        if(!Image || Image->GetSizeX()!=Image->GetSizeY() || Image->GetSizeX()<128)
        {
            UE_LOG(LogTemp,Error,TEXT("Night Raven portrait unavailable %s"),*Path);
            return false;
        }
        Headshots.Emplace(Image);
        FSlateBrush& Ink=Brushes[Id];
        Ink.DrawAs=ESlateBrushDrawType::RoundedBox;
        Ink.ImageType=ESlateBrushImageType::FullColor;
        Ink.SetResourceObject(Image);
        Ink.SetImageSize(FVector2f(Image->GetSizeX(),Image->GetSizeY()));
        Ink.OutlineSettings.RoundingType=ESlateBrushRoundingType::HalfHeightRadius;
        return true;
    }
    bool Load(bool WithAmbush=false)
    {
        using W=FWardrobe;
        for(int Id:{W::Hostess,W::Regent,W::Lulu,W::Rek,W::Mia,W::Apprentice,W::Cadet,W::Farmer,W::Baker,W::Brewer})
            if(!LoadLook(Id))return false;
        // During a staged update a map can still use its original card icon
        // until the matching shot is captured. A corrupt existing PNG fails.
        if(WithAmbush && FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Slate/RavenActors/NR_14B.png")) &&
           !LoadLook(RosePortrait))return false;
        return LoadLook(GelPortrait);
    }
};
}
