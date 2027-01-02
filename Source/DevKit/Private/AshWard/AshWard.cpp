#include "AshWard.h"
#include "Components/RectLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace GuildFlow01::Art::AshWard
{
    static FString Asset(const FString& Folder,const FString& Label)
    {
        return TEXT("/Game/Building/HarborKit/")+Folder+TEXT("/")+Label+TEXT(".")+Label;
    }

    static TSharedPtr<FJsonObject> ReadPalette()
    {
        const FString File=FPaths::ProjectDir()/TEXT("Scripts/GuildTrial/AshWard/pigments.json");
        FString Data;
        TSharedPtr<FJsonObject> Root;
        if(FFileHelper::LoadFileToString(Data,*File) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Root))
        {
            return Root;
        }
        return nullptr;
    }

    static bool ReadTriplet(const FJsonObject& Source,const TCHAR* Key,FVector4& Value,double Low,double High)
    {
        const TArray<TSharedPtr<FJsonValue>>* List=nullptr;
        if(!Source.TryGetArrayField(Key,List) || !List || List->Num()!=3)return false;
        for(int J=0;J<3;++J)
        {
            double V=0.;
            if(!(*List)[J].IsValid() || !(*List)[J]->TryGetNumber(V) || !FMath::IsFinite(V) || V<Low || V>High)return false;
            Value[J]=V;
        }
        return true;
    }

    // Only the practice launcher uses this local interchange file. It is written
    // from the final PCG readback, including each mesh's actual UE slot order.
    bool FSchedule::Read()
    {
        TArray<FString> Lines;
        const FString File=FPaths::ProjectDir()/TEXT("Scripts/GuildTrial/AshWard/ward.csv");
        if(!FFileHelper::LoadFileToStringArray(Lines,*File))return false;
        const auto Palette=ReadPalette();
        FVector4 Gel(0.,0.,0.,1.);
        if(Palette.IsValid() && ReadTriplet(*Palette,TEXT("guardian"),Gel,0.,1.))
        {
            Guardian=FLinearColor(Gel.X,Gel.Y,Gel.Z);
            UE_LOG(LogTemp,Display,TEXT("AshWard | guardian %.4f %.4f %.4f"),Guardian.R,Guardian.G,Guardian.B);
        }
        double Burst=0.;
        if(Palette.IsValid() && Palette->TryGetNumberField(TEXT("burstCandelas"),Burst) && Burst>=0. && Burst<=250.)
        {
            BurstCandelas=static_cast<float>(Burst);
        }
        UE_LOG(LogTemp,Display,TEXT("AshWard | jet %.2f cd per flame"),BurstCandelas);
        int32 N=0;
        for(const FString& Line:Lines)
        {
            if(Line.IsEmpty() || Line.StartsWith(TEXT("#")))continue;
            TArray<FString> R;
            Line.ParseIntoArray(R,TEXT(","),false);
            if(R.Num()<3)return false;
            const int I=FCString::Atoi(*R[1]);
            if(I<0 || I>=12)return false;
            FCell& C=Cells[I];
            auto D=[&R](int Pos){return FCString::Atod(*R[Pos]);};
            auto V=[&D](int Pos){return FVector(D(Pos),D(Pos+1),D(Pos+2));};
            if(R[0]==TEXT("C") && R.Num()==11)
            {
                C.Target=V(2);
                C.Arm=D(5);C.Pitch=D(6);C.Yaw=D(7);C.Field=D(8);C.Mouth[0]=D(9);C.Mouth[1]=D(10);
            }
            else if(R[0]==TEXT("M") && R.Num()>=12)
            {
                FMember& P=C.Members.AddDefaulted_GetRef();
                P.Library=R[2];P.Mesh=R[3];P.Role=R[4];
                P.Inside=int(D(5));P.Second=int(D(6));P.Local=V(7);P.Yaw=D(10);
                if(P.Inside<0 || P.Inside>4 || P.Second<0 || P.Second>4)return false;
                for(int32 J=11;J<R.Num();++J)P.Materials.Add(R[J]);
                ++N;
            }
            else if(R[0]==TEXT("L") && R.Num()==16)
            {
                FSource& L=C.Lights.AddDefaulted_GetRef();
                L.bKey=R[2]==TEXT("key");L.bRect=R[2]!=TEXT("threshold");
                L.Local=V(3);L.Direction=V(6);L.RGB=FLinearColor(D(9),D(10),D(11));
                L.Lumens=D(12);L.Width=D(13);L.Height=D(14);L.Radius=D(15);
            }
            else return false;
        }
        for(const FCell& C:Cells)if(C.Arm<=0. || C.Lights.Num()!=5 || C.Members.Num()<90)return false;
        UE_LOG(LogTemp,Display,TEXT("AshWard | 12 camera poses | %d verified members | 60 local sources"),N);
        return true;
    }

    UStaticMeshComponent* FSchedule::Place(USceneComponent* Parent,const FMember& Part,TMap<FString,UStaticMesh*>& Cache)
    {
        const FString Key=Part.Library+TEXT("_")+Part.Mesh;
        UStaticMesh*& Shape=Cache.FindOrAdd(Key);
        if(!Shape)
        {
            const TCHAR* Folder=Part.Library==TEXT("AW")?TEXT("AshWard/Meshes"):
                Part.Library==TEXT("SC")?TEXT("SlateCourt/Meshes"):TEXT("Frostgate");
            Shape=LoadObject<UStaticMesh>(nullptr,*Asset(Folder,TEXT("SM_")+Key));
            checkf(Shape,TEXT("AshWard missing %s"),*Key);
        }
        auto* Model=NewObject<UStaticMeshComponent>(Parent->GetOwner());
        Model->SetupAttachment(Parent);
        Model->SetMobility(EComponentMobility::Movable);
        Model->SetCanEverAffectNavigation(false);
        Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Model->SetStaticMesh(Shape);
        Model->SetRelativeLocationAndRotation(Part.Local,FRotator(0,Part.Yaw,0));
        const bool Cut=Part.Role==TEXT("Cut") || Part.Role==TEXT("KCut");
        Model->SetCastShadow(!Cut && Part.Role!=TEXT("Lamp"));
        Model->bCastShadowAsTwoSided=true;
        Model->SetLightingChannels(false,Cut,!Cut);
        for(int32 J=0;J<Part.Materials.Num();++J)
        {
            const FString& Id=Part.Materials[J];
            if(Model->GetMaterial(J) && Model->GetMaterial(J)->GetName()==Id)continue;
            auto*& Coat=Coats.FindOrAdd(Id);
            if(!Coat)
            {
                const TCHAR* Folder=(Id.StartsWith(TEXT("MI_AW_")) || Id.StartsWith(TEXT("M_AW_")))?TEXT("AshWard/Palette"):TEXT("SlateCourt/Materials");
                Coat=LoadObject<UMaterialInterface>(nullptr,*Asset(Folder,Id));
                checkf(Coat,TEXT("Missing ward material %s"),*Id);
#if WITH_EDITOR
                Coat->EnsureIsComplete();
#endif
            }
            Model->SetMaterial(J,Coat);
        }
        Model->RegisterComponent();
        return Model;
    }

    void Illuminate(USceneComponent* Parent,const FSource& S,bool bSection)
    {
        AActor* Owner=Parent->GetOwner();
        ULocalLightComponent* C=nullptr;
        FRotator R=S.Direction.Rotation();
        if(S.bRect)
        {
            auto* Rect=NewObject<URectLightComponent>(Owner);
            C=Rect;
            Rect->SetSourceWidth(S.Width);
            Rect->SetSourceHeight(S.Height);
            Rect->SetBarnDoorAngle(S.bKey?(bSection?13.6f:6.1f):32.f);
            Rect->SetBarnDoorLength(S.bKey?80.f:38.f);
            if(S.bKey)R.Pitch+=.36;
        }
        else
        {
            if(bSection)return;
            auto* Point=NewObject<UPointLightComponent>(Owner);
            Point->SetSourceRadius(S.Radius);
            C=Point;
        }
        C->SetupAttachment(Parent);
        C->SetMobility(EComponentMobility::Movable);
        C->SetRelativeLocationAndRotation(S.Local,R);
        C->SetLightingChannels(false,bSection,!bSection);
        C->SetLightColor(S.RGB);
        C->SetIntensityUnits(ELightUnits::Lumens);
        C->SetIntensity(S.Lumens*(bSection?.99f:1.f));
        C->SetAttenuationRadius(S.bRect?1630.f:380.f);
        C->SetCastShadows(!bSection);
        C->ShadowBias=.38f;
        C->SetIndirectLightingIntensity(bSection?0.f:1.95f);
        C->SetVolumetricScatteringIntensity(0.f);
        if(bSection)C->SetSpecularScale(.35f);
        C->RegisterComponent();
    }
    // Read the same linear colour grade that stage.py applies to the overview.
    // The old chamber lighting remains usable with a pre-grade local palette.
    static bool ApplyGrade(FPostProcessSettings& P)
    {
        const auto Root=ReadPalette();
        const TSharedPtr<FJsonObject>* Grade=nullptr;
        if(!Root.IsValid() || !Root->TryGetObjectField(TEXT("grade"),Grade) || !Grade || !Grade->IsValid())return false;
        FVector4 Tint(0.,0.,0.,0.),Gamma(1.,1.,1.,1.);
        double Bloom=0.,Saturation=0.;
        if(!ReadTriplet(**Grade,TEXT("shadow"),Tint,-.1,.1) || !ReadTriplet(**Grade,TEXT("gamma"),Gamma,.5,2.) ||
           !(*Grade)->TryGetNumberField(TEXT("saturation"),Saturation) || !(Saturation>=0. && Saturation<=2.) ||
           !(*Grade)->TryGetNumberField(TEXT("bloom"),Bloom) || !(Bloom>=0. && Bloom<=8.))return false;
        P.ColorSaturation=FVector4(1.,1.,1.,Saturation);
        P.ColorOffsetShadows=Tint;
        P.bOverride_ColorGammaShadows=true;P.ColorGammaShadows=Gamma;
        P.BloomIntensity=static_cast<float>(Bloom);
        UE_LOG(LogTemp,Display,TEXT("AshWard | grade %.4f %.4f %.4f | %.4f %.4f %.4f | saturation %.4f bloom %.4f"),
               Tint.X,Tint.Y,Tint.Z,Gamma.X,Gamma.Y,Gamma.Z,Saturation,Bloom);
        return true;
    }

    void SetCamera(UCameraComponent* Camera)
    {
        auto& P=Camera->PostProcessSettings;
        Camera->PostProcessBlendWeight=1.f;
        P.bOverride_AutoExposureMethod=true;P.AutoExposureMethod=AEM_Manual;
        P.bOverride_AutoExposureApplyPhysicalCameraExposure=true;P.AutoExposureApplyPhysicalCameraExposure=false;
        P.bOverride_AutoExposureBias=true;P.AutoExposureBias=-2.52f;
        P.bOverride_VignetteIntensity=true;P.VignetteIntensity=.19f;
        P.bOverride_LocalExposureHighlightContrastScale=true;P.LocalExposureHighlightContrastScale=1.f;
        P.bOverride_LocalExposureShadowContrastScale=true;P.LocalExposureShadowContrastScale=1.f;
        P.bOverride_FilmSlope=true;P.FilmSlope=.792f;
        P.bOverride_FilmToe=true;P.FilmToe=.404f;
        P.bOverride_ColorSaturation=true;P.ColorSaturation=FVector4(1.,1.,1.,.959);
        P.bOverride_ColorOffsetShadows=true;P.ColorOffsetShadows=FVector4(0.,0.,0.,.0053);
        P.bOverride_BloomIntensity=true;P.BloomIntensity=.13f;
        P.bOverride_MotionBlurAmount=true;P.MotionBlurAmount=0.f;
        P.bOverride_IndirectLightingIntensity=true;P.IndirectLightingIntensity=1.95f;
        P.bOverride_LumenDiffuseColorBoost=true;P.LumenDiffuseColorBoost=1.39f;
        P.bOverride_LensFlareIntensity=true;P.LensFlareIntensity=0.f;
        P.bOverride_AmbientOcclusionIntensity=true;P.AmbientOcclusionIntensity=.74f;
        P.bOverride_AmbientOcclusionRadius=true;P.AmbientOcclusionRadius=53.f;
        if(!ApplyGrade(P))
        {
            UE_LOG(LogTemp,Warning,TEXT("AshWard | invalid or missing grade. Using legacy chamber colours."));
        }
    }
}
