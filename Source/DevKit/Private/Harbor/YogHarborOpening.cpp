#include "Harbor/YogHarborSubsystem.h"
#include "Animation/SkeletalMeshActor.h"
#include "Camera/CameraComponent.h"
#include "Character/YogBuildPlayerController.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UnLua.h"

namespace HarborWardrobe
{
    void BindPose(AActor* Owner,USkinnedMeshComponent* Target);
}

namespace HarborOpening
{
    enum EColor { Ink, Rail, Pine, Wood, Cream, Gold, Jade, Mint, Red, Water, Sky, Night, Guide, Oak, FadedOak, Grain, Rust,
        Stamped, Patina, Steel, Tin, Zinc, Bolt, Cloth, Denim, Hide, Soot, Ochre, Bone, Wet, WetDark, Void, TubeLight };
    const FLinearColor Palette[]={
        {.024f,.028f,.033f},{.072f,.089f,.111f},{.096f,.081f,.076f},{.165f,.146f,.133f},
        {.44f,.43f,.39f},{.31f,.235f,.151f},{.085f,.125f,.147f},{.177f,.225f,.23f},
        {.22f,.09f,.054f},{.047f,.077f,.11f},{.33f,.381f,.414f},{.008f,.018f,.032f},{1.f,.78f,.14f},
        {.126f,.108f,.104f},{.194f,.17f,.141f},{.128f,.119f,.119f},{.168f,.079f,.046f},
        {.114f,.137f,.167f},{.045f,.056f,.076f},{.17f,.189f,.207f},{.292f,.31f,.329f},
        {.479f,.524f,.556f},{.229f,.243f,.25f},{.311f,.287f,.267f},{.083f,.101f,.129f},
        {.133f,.106f,.092f},{.019f,.023f,.028f},{.231f,.104f,.065f},{.5f,.46f,.391f},
        {.119f,.141f,.174f},{.092f,.106f,.134f},{0,0,0},{1,1,1}
    };
    static_assert(UE_ARRAY_COUNT(Palette)==TubeLight+1);
    
    // Transient set dressing shares a material per tint. Only the deck and the
    // bulkhead boxes block movement. Prop footprints belong to the corresponding place.
    struct FSet
    {
        AActor* Actor;
        USceneComponent* Root;
        UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        UStaticMesh* Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        TArray<UMaterialInstanceDynamic*> Paint;

        explicit FSet(AActor* Owner) : Actor(Owner)
        {
            Root=NewObject<USceneComponent>(Actor);
            Actor->SetRootComponent(Root);
            Root->SetMobility(EComponentMobility::Movable);
            Root->RegisterComponent();
            auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            auto* Sheet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HoldMetal.M_HoldMetal"));
            auto* Black=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HoldDark.M_HoldDark"));
            for (int32 Key=0;Key<UE_ARRAY_COUNT(Palette);++Key)
            {
                auto* Mat=UMaterialInstanceDynamic::Create(Key==Void && Black ? Black : Sheet ? Sheet : Base,Actor);
                if (Mat && Key!=Void)
                {
                    Mat->SetVectorParameterValue(TEXT("Color"),Palette[Key]);
                    Mat->SetScalarParameterValue(TEXT("Wet"),Key==Wet || Key==WetDark ? .54f:.0f);
                    Mat->SetScalarParameterValue(TEXT("Metal"),Key>=Cloth && Key<=Hide ? .02f : Key==Tin || Key==Zinc ? .57f:.26f);
                }
                Paint.Add(Mat);
            }
            // A lit gold strip disappears in shade or on a sunlit worktop. Keep only
            // the narrow edge self-lit, retaining the lit material if absent in a cook.
            if (auto* Edge=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"),nullptr,LOAD_NoWarn))
            {
                if (auto* Glow=UMaterialInstanceDynamic::Create(Edge,Actor))
                {
                    Glow->SetVectorParameterValue(TEXT("Color"),FLinearColor(2.1f,1.19f,.24f));
                    Paint[Guide]=Glow;
                    auto* Tube=UMaterialInstanceDynamic::Create(Edge,Actor);
                    Tube->SetVectorParameterValue(TEXT("Color"),FLinearColor(.86f,1.02f,1.26f));
                    Paint[TubeLight]=Tube;
                }
            }
        }

        USceneComponent* Group(FVector At,USceneComponent* Parent=nullptr,FName Name=NAME_None)
        {
            auto* Node=NewObject<USceneComponent>(Actor,Name);
            Node->SetupAttachment(Parent ? Parent : Root);
            Node->SetMobility(EComponentMobility::Movable);
            Node->SetRelativeLocation(At);
            Node->RegisterComponent();
            return Node;
        }

        UStaticMeshComponent* Part(USceneComponent* Parent,EColor Color,FVector At,FVector Size,
                                   UStaticMesh* Shape=nullptr,FRotator Turn=FRotator::ZeroRotator,bool bSolid=false)
        {
            auto* M=NewObject<UStaticMeshComponent>(Actor);
            M->SetupAttachment(Parent);
            M->SetMobility(EComponentMobility::Movable);
            M->SetCanEverAffectNavigation(false);
            M->SetStaticMesh(Shape ? Shape : Cube);
            M->SetMaterial(0,Paint[Color]);
            M->SetRelativeTransform(FTransform(Turn,At,Size/100.));
            M->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
            M->SetCollisionResponseToAllChannels(ECR_Block);
            M->SetCastShadow(Size.GetMin()>1.);
            M->RegisterComponent();
            return M;
        }

        void Lamp(USceneComponent* Parent,FVector At,FLinearColor Tint,float Strength,float Radius)
        {
            auto* Point=NewObject<UPointLightComponent>(Actor);
            Point->SetupAttachment(Parent);
            Point->SetMobility(EComponentMobility::Movable);
            Point->SetRelativeLocation(At);
            Point->SetLightColor(Tint);
            Point->SetIntensityUnits(ELightUnits::Candelas);
            Point->SetIntensity(Strength);
            Point->SetSourceRadius(13.f);
            Point->SetSoftSourceRadius(12.f);
            if (Strength<10.f) Point->ComponentTags.Add(TEXT("RoomLamp"));
            Point->SetAttenuationRadius(Radius);
            Point->SetCastShadows(false);
            Point->RegisterComponent();
        }

        // Physical trim follows the prop in world space. It has depth and cannot
        // stamp a flat screen-space outline across the player standing in front.
        USceneComponent* Highlight(USceneComponent* Parent,const FString& Id)
        {
            auto* H=Group(FVector::ZeroVector,Parent);
            auto Bar=[&](FVector Center,FVector Size)
            {
                Part(H,Guide,Center,Size)->SetCastShadow(false);
            };
            auto Rim=[&](FVector Center,double X,double Y)
            {
                for (double S : {-1.,1.})
                {
                    Bar(Center+FVector(0,S*Y,0),{2*X+4,4,5});
                    Bar(Center+FVector(S*X,0,0),{4,2*Y,5});
                }
            };
            auto Arch=[&](FVector Center,double Width,double Height)
            {
                Bar(Center+FVector(0,0,Height),{Width+4,5,5});
                for (double S : {-1.,1.})
                    Bar(Center+FVector(S*Width*.5,0,Height*.5),{5,5,Height});
            };
            FVector At(0,0,155);
            if (Id==TEXT("stall"))
            {
                Rim({4,0,106},51,83);
                Bar({39,0,234},{6,150,6});
                for (double S : {-1.,1.}) Bar({39,74*S,170},{6,5,128});
                At={-13,0,175};
            }
            else if (Id==TEXT("repair"))
            {
                Rim({0,0,93},72,42);
                At={0,103,157};
            }
            else if (Id==TEXT("door") || Id==TEXT("returnDoor"))
            {
                Arch({0,17,3},124,Id==TEXT("door") ? 146. : 214.);
                Rim({0,0,7},62,41);
                At={0,79,103};
            }
            else if (Id==TEXT("neighbor"))
            {
                Rim({0,22,114},76,24);
                Arch({0,19,113},135,80);
                At={0,76,158};
            }
            else if (Id==TEXT("shop") || Id==TEXT("sideStall"))
            {
                Rim({0,0,98},63,37);
                Bar({0,48,157},{142,6,6});
                for (double S : {-1.,1.}) Bar({S*54,-20,134},{5,5,76});
                At={0,80,130};
            }
            else if (Id==TEXT("prep"))
            {
                Rim({0,0,90},59,40);
                At={0,-47,152};
            }
            else if (Id==TEXT("rod"))
            {
                Rim({0,0,83},63,33);
                At={0,-44,123};
            }
            else if (Id==TEXT("kitchen"))
            {
                Rim({0,0,92},72,42);
                At={-47,37,169};
            }
            else if (Id==TEXT("filter")) Rim({0,0,126},32,32);
            else if (Id==TEXT("bed")) Rim({0,0,53},64,41);
            else if (Id==TEXT("table")) Rim({0,0,77},54,46);
            else Rim({0,0,85},42,40);
            Lamp(H,At,{1.f,.56f,.2f},4.7f,147.f);
            H->SetVisibility(false,true);
            return H;
        }

        // Imported fish have different modelling units, pivots and axes. Bring the
        // long dimension to local X and lay the broad side along the cutting board.
        void Fish(USceneComponent* Parent,UStaticMesh* Model,FVector Center,double Length,
                  FRotator Tilt=FRotator::ZeroRotator)
        {
            if (!Model) return;
            const auto Bounds=Model->GetBounds();
            const FVector Size=Bounds.BoxExtent*2.;
            int32 Long=0,Thin=0;
            for (int32 I=1; I<3; ++I)
            {
                if (Size[I]>Size[Long]) Long=I;
                if (Size[I]<Size[Thin]) Thin=I;
            }
            if (Long==Thin || Size[Long]<.01) return;
            const double Factor=Length/Size[Long];
            const FVector Axis[]={FVector::ForwardVector,FVector::RightVector,FVector::UpVector};
            const FQuat Turn=Tilt.Quaternion()*FRotationMatrix::MakeFromXZ(Axis[Long],Axis[Thin]).ToQuat().Inverse();
            auto* FishMesh=NewObject<UStaticMeshComponent>(Actor);
            FishMesh->SetupAttachment(Parent);
            FishMesh->SetMobility(EComponentMobility::Movable);
            FishMesh->SetStaticMesh(Model);
            FishMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            FishMesh->SetCanEverAffectNavigation(false);
            FishMesh->SetRelativeTransform(FTransform(Turn,Center-Turn.RotateVector(Bounds.Origin*Factor),FVector(Factor)));
            FishMesh->RegisterComponent();
        }

        void FishingPier(USceneComponent* Parent)
        {
            // Fishing runs over the pontoon rail. Keep the boardwalk clear behind it.
            for (int I=-3; I<=3; ++I)
                Part(Parent,I%2==0 ? Oak : Wood,{I*21.,21,2},{20,134,4});
            for (double Side : {-1.,1.})
            {
                Part(Parent,Pine,{Side*54,0,49},{13,15,94});
                Part(Parent,Rail,{Side*54,0,89},{15,16,11});
                Part(Parent,Gold,{Side*54,0,95},{16,17,3});
            }
            Part(Parent,Ink,{0,0,51},{113,9,7});
            Part(Parent,Wood,{0,0,81},{128,22,8});
            // Enamel bucket, bait box, and an offset reel under the grip.
            Part(Parent,Jade,{-31,-11,27},{42,42,46},Drum);
            Part(Parent,Rail,{-31,-11,50},{47,47,5},Drum);
            Part(Parent,Water,{-31,-11,53},{40,40,2},Drum);
            Part(Parent,Red,{29,-4,18},{37,34,28});
            Part(Parent,Cream,{29,-4,32},{40,36,5});
            Part(Parent,Ink,{29,-22,27},{6,2,10});
            auto Beam=[&](FVector From,FVector To,double Diameter,EColor Tint)
            {
                const FVector Leg=To-From;
                Part(Parent,Tint,(To+From)*.5,{Diameter,Diameter,Leg.Size()},Drum,
                     FRotationMatrix::MakeFromZ(Leg).Rotator());
            };
            Beam({13,-36,69},{14,29,103},8,Ink);
            Beam({14,29,103},{16,137,158},5,Gold);
            Beam({16,137,158},{17,211,181},3,Cream);
            Part(Parent,Gold,{17,-19,65},{18,18,10},Drum,FRotator(90,0,0));
            Part(Parent,Rail,{24,-19,65},{13,13,5},Drum,FRotator(90,0,0));
            auto* Float=Group({17,211,-117},Parent,TEXT("PierBobber"));
            Part(Float,Red,{0,0,9},{13,13,22},Drum);
            Part(Float,Cream,{0,0,18},{13,13,8},Drum);
            // A reflective bead stays legible in the shade under the sea wall.
            Part(Float,Guide,{0,0,25},{6,6,10},Drum)->SetCastShadow(false);
            auto* Line=Group({17,211,181},Parent,TEXT("PierLine"));
            Part(Line,Cream,{0,0,-.5},{1,1,1})->SetCastShadow(false);
        }

#include "YogHarborCabinProps.inl"
#include "YogHarborHold.inl"

        void Smokehouse(USceneComponent* Table,UStaticMesh* Catch)
        {
            // Each visual group owns its children. A vent can stay fitted after a
            // batch is collected; a lit fire never implies an extra finished fish.
            // Bolt the cabinet to the rear edge of the table. Its entire footprint
            // stays in this cell, including in saves which use the row behind it.
            auto Mount=[&](FName Name)
            {
                auto* Node=Group({-5,-54,76},Table,Name);
                Node->SetRelativeScale3D(FVector(.64));
                return Node;
            };
            auto* Rack=Mount(TEXT("SmokeFrame"));
            auto* Fire=Mount(TEXT("SmokeCharge"));
            auto* Tray=Mount(TEXT("SmokeTray"));
            auto* Vent=Mount(TEXT("SmokeFlue"));
            Part(Rack,Rail,{0,0,-5},{118,77,9});
            for (double S : {-1.,1.})
            {
                Part(Rack,Ink,{S*48,31,-37},{7,7,65});
                Part(Rack,Ink,{S*48,0,-29},{7,77,6},nullptr,FRotator(0,0,38));
            }
            Part(Rack,Ink,{0,0,23},{110,68,44});
            Part(Rack,Rail,{0,0,46},{115,73,7});
            Part(Rack,Wood,{0,34,22},{92,5,26});
            Part(Rack,Ink,{0,37,22},{69,2,19});
            Part(Rack,Rail,{0,-31,100},{104,8,113});
            for (double S : {-1.,1.})
            {
                Part(Rack,Pine,{S*52,0,104},{7,69,110});
                Part(Rack,Gold,{S*52,31,113},{5,8,104});
            }
            for (double Z : {67.,127.})
            {
                Part(Rack,Ink,{0,0,Z},{107,5,4});
                Part(Rack,Ink,{0,22,Z},{107,5,4});
            }
            Part(Rack,Pine,{0,-3,158},{119,82,9});
            Part(Rack,Ink,{0,-3,163},{119,83,3});
            Part(Vent,Rail,{-31,-6,190},{27,27,54},Drum);
            Part(Vent,Ink,{-31,-6,194},{32,32,6},Drum);
            Part(Vent,Rail,{-31,-6,218},{41,41,6},Drum);
            Part(Vent,Gold,{-31,-6,169},{31,31,5},Drum);
            Fish(Fire,Catch,{0,22,100},47,FRotator(89,0,90));
            Part(Fire,Guide,{0,38,22},{66,2,16})->SetCastShadow(false);
            for (int I=-3; I<=3; ++I)
                Part(Fire,Ink,{I*9.,40,22},{4,3,20});
            Lamp(Fire,{0,53,30},{1.f,.21f,.04f},10.5f,119.f);
            Part(Tray,Gold,{0,24,73},{70,29,4});
            Fish(Tray,Catch,{0,24,81},48);
            Part(Tray,Mint,{39,36,46},{16,3,8});
        }

        void Facade(USceneComponent* D)
        {
            // The existing TideLane footprint becomes the exterior of the two
            // dwellings. Cover its original open shop without changing the map.
            Part(D,Rail,{0,-262,115},{793,472,230},nullptr,FRotator::ZeroRotator,true);
            Part(D,Pine,{-486,-357,105},{178,312,210},nullptr,FRotator::ZeroRotator,true);
            for (int i=-2;i<=2;++i)
            {
                const double X=i*157.;
                Part(D,i==0 ? Jade : Wood,{X,-26,111},{148,13,217});
                Part(D,Ink,{X-76,-17,117},{11,29,234});
                if (i)
                {
                    Part(D,Ink,{X,-12,136},{128,13,90});
                    Part(D,i==-1 ? Gold : Water,{X,-3,136},{115,6,77});
                    Part(D,Rail,{X,1,136},{8,7,80});
                    Part(D,Rail,{X,1,136},{118,7,6});
                    Part(D,Pine,{X,4,87},{129,23,8});
                }
                Part(D,Ink,{X,-8,231},{16,60,10});
                for (int j=-1;j<=1;++j)
                {
                    const double At=X+j*51.;
                    Part(D,(i+j)%3 ? Jade : Rail,{At,-257,236},{50,554,8});
                }
            }
            Part(D,Rail,{0,22,224},{802,9,21});
            Part(D,Gold,{0,26,219},{801,5,4});
            Part(D,Jade,{-486,-358,223},{179,335,17});
            Part(D,Ink,{-486,-203,213},{182,12,16});
            for (double X : {-245.,250.})
            {
                Part(D,Ink,{X,-363,262},{78,78,56},Drum);
                Part(D,Gold,{X,-363,290},{79,79,8},Drum);
                Part(D,Rail,{X,-363,319},{47,47,66},Drum);
                Part(D,Ink,{X,-363,354},{68,68,8},Drum);
            }
            Lamp(D,{0,63,203},{1,.52f,.17f},3.4f,240);
        }

        void Gate(USceneComponent* G,bool bHome)
        {
            const double H=bHome ? 147. : 217.;
            for (double S : {-1.,1.})
            {
                Part(G,Ink,{S*65,0,H/2},{14,28,H});
                Part(G,Gold,{S*65,0,H-4},{18,34,9});
            }
            Part(G,Jade,{0,0,H/2},{119,12,H});
            for (int i=-2;i<=2;++i) Part(G,Rail,{i*22.,7,H*.27},{2,3,H*.5});
            Part(G,Rail,{0,9,H*.69},{58,58,6},Drum,FRotator(0,0,90));
            Part(G,Gold,{0,14,H*.69},{49,49,6},Drum,FRotator(0,0,90));
            Part(G,Water,{0,19,H*.69},{42,42,5},Drum,FRotator(0,0,90));
            Part(G,Cream,{-7,23,H*.69+7},{4,4,18},nullptr,FRotator(30,0,0));
            Part(G,Gold,{-44,15,H*.44},{18,11,6});
            Part(G,Ink,{0,0,H+4},{151,31,13});
            if (bHome)
            {
                Part(G,Gold,{0,0,H+13},{81,15,6});
                Lamp(G,{-69,71,H+18},{1,.59f,.18f},2.3f,234);
            }
            Part(G,Gold,{0,0,2},{124,82,4});
            for (int i=-2;i<=2;++i) Part(G,Rail,{i*23.,0,5},{17,74,2});
        }
    };
}

// Apply after tone mapping, which dithers the unlit hull surround up to
// one blue code value. Keep the player camera and every other level isolated.
void UYogHarborSubsystem::SetHoldMatte(bool bEnable)
{
    if (!PC.IsValid() || !PC->GetPawn()) return;
    auto* Camera=PC->GetPawn()->FindComponentByClass<UCameraComponent>();
    if (!Camera) return;
    constexpr auto MattePath=TEXT("/Game/Building/HarborKit/M_HoldMatte.M_HoldMatte");
    auto* Material=bEnable ? LoadObject<UMaterialInterface>(nullptr,MattePath)
                           : FindObject<UMaterialInterface>(nullptr,MattePath);
    if (!Material) return;
    if (bEnable) Camera->AddOrUpdateBlendable(Material);
    else Camera->RemoveBlendable(Material);
}

void UYogHarborSubsystem::BuildOpeningScene()
{
    using namespace HarborOpening;
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Set=GetWorld()->SpawnActor<AActor>(Origin,FRotator::ZeroRotator,Params);
    if (!Set) return;
    OpeningSet=Set;
    FSet B(Set);
    Set->SetActorLocation(Origin);
    B.Room();
    auto* Carp=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/Fish/SM_Carp.SM_Carp"));
    auto* Minnow=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/Fish/SM_Minnow.SM_Minnow"));
    auto* Salmon=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Building/Fish/SM_Salmon.SM_Salmon"));

    for (const auto& P : Places)
    {
        auto* G=B.Group(P.Center-Origin);
        if (P.Id==TEXT("kitchen") || P.Id==TEXT("filter") || P.Id==TEXT("bench") || P.Id==TEXT("crate"))
        {
            G->SetRelativeRotation(FRotator(0,(P.Spot-P.Center).Rotation().Yaw-90.,0));
            LayoutModels.Add(P.Id,G);
        }
        OpeningHighlights.Add(P.Id,B.Highlight(G,P.Id));
        if (P.Id==TEXT("kitchen"))
        {
            B.Stove(G,Carp);
            B.Hood(G);
            auto* Plate=B.Group({-24,0,118},G);
            B.Part(Plate,Gold,{0,0,0},{50,50,5},B.Drum);
            B.Part(Plate,Cream,{0,0,3},{46,46,3},B.Drum);
            B.Fish(Plate,Minnow,{0,0,9},42,FRotator(0,16,0));
            CookedPlate=Plate;
        }
        else if (P.Id==TEXT("filter")) B.FilterTank(G);
        else if (P.Id==TEXT("bench")) B.Breaker(G);
        else if (P.Id==TEXT("crate")) B.CarryBox(G);
        else if (P.Id==TEXT("bed")) B.Cot(G);
        else if (P.Id==TEXT("store")) B.Trunk(G);
        else if (P.Id==TEXT("rod")) B.FishingPier(G);
        else if (P.Id==TEXT("door") || P.Id==TEXT("returnDoor"))
        {
            B.Gate(G,P.Id==TEXT("door"));
            if (P.Id==TEXT("returnDoor"))
            {
                B.Facade(G);
                auto* Food=B.Group({-151,16,135},G);
                auto* Tools=B.Group({-151,16,135},G);
                auto* Open=B.Group({0,56,181},G);
                B.Part(Food,Gold,{0,0,0},{54,10,18});
                B.Part(Food,Gold,{-28,0,0},{10,12,33});
                B.Part(Food,Ink,{14,6,2},{6,4,6});
                B.Part(Tools,Gold,{0,0,0},{13,10,54});
                for (double Offset : {-11.,11.}) B.Part(Tools,Gold,{Offset,0,25},{12,11,20});
                B.Part(Open,Gold,{0,0,0},{64,8,11});
                StreetFood=Food; StreetTools=Tools; StreetOpen=Open;
            }
        }
        else if (P.Id==TEXT("shop"))
        {
            B.Part(G,Pine,{0,47,83},{117,33,12});
            B.Part(G,Cream,{0,47,90},{114,29,4});
            B.Fish(G,Salmon,{-21,48,97},59,FRotator(0,7,0));
            B.Fish(G,Carp,{32,49,98},42,FRotator(0,-11,0));
        }
        else if (P.Id==TEXT("table"))
        {
            B.Smokehouse(G,Minnow);
            for (double X : {-38.,38.}) for (double Y : {-32.,32.})
                B.Part(G,Pine,{X,Y,36},{9,9,72});
            B.Part(G,Stamped,{0,0,35},{102,87,68});
            B.Part(G,Steel,{0,0,71},{108,92,9});
            for (double H : {12.,57.})
            {
                B.Part(G,Patina,{51,0,H},{4,89,6});
                B.Part(G,Tin,{0,44,H},{103,4,5});
            }
            B.Part(G,Jade,{7,0,76},{68,91,1});
            B.Part(G,Cream,{34,-22,84},{14,14,16},B.Drum);
            B.Part(G,Pine,{34,-22,93},{12,12,2},B.Drum);
            auto* Box=B.Group({-7,6,77},G);
            LunchBox=Box;
            B.Part(Box,Red,{0,0,10},{45,35,20});
            B.Part(Box,Cream,{0,0,21},{48,38,6});
            B.Part(Box,Red,{0,0,25},{8,39,3});
            for (double S : {-1.,1.}) B.Part(Box,Ink,{6+S*3,0,29},{2,33,3});
        }
        else if (P.Id==TEXT("shelf"))
        {
            B.Pantry(G);
            auto* Book=B.Group({12,-17,98},G);
            B.Part(Book,Ochre,{0,0,1},{42,57,4});
            B.Part(Book,Bone,{0,0,6},{39,53,6});
            B.Part(Book,Denim,{0,0,10},{42,57,3});
            B.Part(Book,Tin,{0,0,12},{17,22,2});
            ManualBook=Book;
            B.Lamp(G,{-55,38,196},{.75f,.81f,1.f},1.75f,222);
        }
        else if (P.Id==TEXT("repair"))
        {
            B.ViseBench(G);
            auto* Latch=B.Group({39,43,56},G);
            Lock=Latch;
            B.Part(Latch,Gold,{0,4,0},{16,6,16});
            B.Part(Latch,Soot,{0,8,1},{3,2,7});
            for (double S : {-1.,1.}) B.Part(Latch,Tin,{S*5,4,11},{3,3,8});
            B.Part(Latch,Tin,{0,4,15},{13,3,3});
        }
        else if (P.Id==TEXT("neighbor"))
        {
            B.Part(G,Ink,{0,-20,100},{157,45,200});
            B.Part(G,Wood,{0,3,69},{142,9,105});
            // Put the sill and its solid front between the visitor and the lane.
            B.Part(G,Pine,{0,63,53},{144,12,106});
            B.Part(G,Wood,{0,69,58},{133,4,76});
            B.Part(G,Gold,{0,72,20},{137,5,6});
            B.Part(G,Water,{0,5,149},{137,9,86});
            B.Part(G,Gold,{0,63,103},{152,30,11});
            for (int i=-3;i<=3;++i)
                B.Part(G,i%2==0 ? Cream : Red,{i*23.,-2,219},{23,48,10},nullptr,FRotator(0,0,8));
            for (int i=-1;i<=1;++i)
            {
                B.Part(G,Wood,{i*61.,12,149},{8,10,79});
                if (i<0) continue;
                B.Part(G,Red,{i*28.+11,63,119},{19,19,22},B.Drum);
                B.Part(G,Mint,{i*28.+11,63,136},{23,23,14},B.Drum);
            }
            B.Lamp(G,{-23,98,205},{1,.81f,.58f},2.7f,230);
        }
        else if (P.Id==TEXT("stall"))
        {
            // Recessed selling hatch. The seal encloses all visible geometry.
            B.Part(G,Patina,{8,0,47},{74,148,94});
            for(int j=-1;j<=1;++j)
            {
                B.Part(G,Stamped,{-30,j*49.,50},{5,47,83});
                B.Part(G,Steel,{-34,j*49.,80},{5,23,4});
            }
            B.Part(G,Steel,{4,0,98},{101,166,11});
            B.Part(G,Wet,{4,0,105},{99,164,4});
            for (double S : {-1.,1.})
            {
                B.Part(G,Patina,{64,S*79,164},{40,14,177});
                B.Part(G,Steel,{43,S*79,172},{7,15,154});
                B.Part(G,Bolt,{40,S*79,199},{9,17,11});
            }
            B.Part(G,Patina,{67,0,247},{45,174,15});
            B.Part(G,TubeLight,{41,0,237},{6,91,3});
            B.Lamp(G,{-39,9,192},{.69f,.81f,1.f},2.9f,309);
            // A small mechanical scale beside the tray.
            B.Part(G,Patina,{-6,-55,112},{34,30,8});
            B.Part(G,Steel,{-6,-55,125},{24,22,22});
            B.Part(G,Bone,{-19,-55,125},{17,17,3},B.Drum,FRotator(90,0,0));
            B.Part(G,Soot,{-21,-55,125},{2,2,12},nullptr,FRotator(0,0,35));
            B.Part(G,Tin,{-6,-55,139},{36,36,4},B.Drum);
            B.Part(G,Steel,{-6,-55,141},{31,31,3},B.Drum);
            for(double Y : {46.,66.})
            {
                B.Part(G,Tin,{14,Y,119},{15,15,24},B.Drum);
                B.Part(G,Soot,{14,Y,131},{13,13,1},B.Drum);
            }
            auto* Lid=B.Group({60,0,233},G);
            Shutter=Lid;
            for (int i=-3;i<=3;++i) B.Part(Lid,i%2==0 ? Wood : Pine,{0,i*20.,-64},{8,19.5,128});
            for (double S : {-1.,1.})
            {
                B.Part(Lid,Pine,{-6,0,-64+S*47},{7,143,12});
                B.Part(Lid,Gold,{-10,S*48,-11},{5,14,25});
            }
            B.Part(Lid,Gold,{-12,0,-108},{8,32,7});
            auto* Parcel=B.Group({-7,0,107},G);
            WindowParcel=Parcel;
            B.Part(Parcel,Pine,{0,0,16},{55,80,32});
            B.Part(Parcel,Wood,{0,0,34},{58,83,7});
            for (double S : {-1.,1.})
            {
                B.Part(Parcel,Cream,{0,S*26,38},{58,6,2});
                B.Part(Parcel,Cream,{-28,S*26,19},{3,6,38});
            }
            B.Part(Parcel,Red,{0,0,39},{26,30,3});
            B.Part(Parcel,Cream,{0,0,41},{16,5,2});
            B.Part(Parcel,Cream,{0,0,41},{5,16,2});
            auto* Open=B.Group({34,74,204},G);
            SaleLamp=Open;
            B.Part(Open,Mint,{0,0,0},{17,17,29},B.Drum);
            B.Lamp(Open,{-13,0,0},{.06f,1,.58f},2.4f,186);
            auto* Alarm=B.Group({20,-79,256},G);
            WarningLamp=Alarm;
            B.Part(Alarm,Red,{0,0,0},{32,32,38},B.Drum);
            B.Lamp(Alarm,{-74,0,-66},{1,.022f,.003f},26.f,590);

            for (int k=0; k<6; ++k)
            {
                auto* Stock=B.Group({25.-(k/3)*34,-43.+(k%3)*42,108},G);
                WindowStock.Add(Stock);
                B.Part(Stock,Cream,{0,0,0},{31,31,5},B.Drum);
                B.Fish(Stock,Minnow,{0,0,6},29,FRotator(0,56,0));
            }
            // One physical hanging board. Bowl and steam, or a toothed gear and wrench.
            for (int i=0; i<2; ++i)
            {
                auto* Board=B.Group({40,-84,203},G);
                Board->SetRelativeScale3D(FVector(.67));
                Board->SetRelativeRotation(FRotator(-19,-35,0));
                B.Part(Board,Gold,{0,0,0},{12,95,91});
                B.Part(Board,i ? Jade : Red,{-7,0,0},{6,85,81});
                if (i)
                {
                    RepairSign=Board;
                    for (int j=0; j<4; ++j) B.Part(Board,Cream,{-12,-8,-7},{5,11,52},nullptr,FRotator(0,0,j*45.));
                    B.Part(Board,Cream,{-13,-8,-7},{42,42,7},B.Drum,FRotator(90,0,0));
                    B.Part(Board,Jade,{-18,-8,-7},{22,22,5},B.Drum,FRotator(90,0,0));
                    B.Part(Board,Gold,{-23,1,0},{6,9,62},nullptr,FRotator(0,0,42));
                    for (double Y : {12.,29.}) B.Part(Board,Gold,{-23,Y,24},{6,7,21},nullptr,FRotator(0,0,32));
                }
                else
                {
                    FoodSign=Board;
                    B.Part(Board,Cream,{-15,0,-6},{8,64,8});
                    B.Part(Board,Cream,{-15,0,-15},{8,49,12});
                    B.Part(Board,Cream,{-15,0,-25},{8,32,9});
                    for (double Y : {-17.,0.,17.}) B.Part(Board,Cream,{-15,Y,17},{8,6,22},nullptr,FRotator(0,0,15));
                }
            }
        }
    }
    // Stored items have no station, collision or light until committed. Only
    // their unlit fittings are needed for the full-size drag preview.
    for (const TCHAR* Id : {TEXT("filter"),TEXT("bench"),TEXT("crate"),TEXT("kitchen")})
    {
        if (LayoutModels.Contains(Id)) continue;
        auto* Model=B.Group(FVector::ZeroVector);
        const FString Key=Id;
        LayoutModels.Add(Key,Model);
        if (Key==TEXT("filter")) B.FilterTank(Model);
        else if (Key==TEXT("bench")) B.Breaker(Model);
        else if (Key==TEXT("crate")) B.CarryBox(Model);
        else B.Stove(Model,Carp);
        Model->SetVisibility(false,true);
    }
}

namespace HarborOpening
{
    // Copy the ordinary visitor pose at the counter. Rotate the right arm
    // towards the actual plate; the authoritative transfer stays in Lua.
    static void ReachForTray(ASkeletalMeshActor* Person,const USceneComponent* Plate)
    {
        auto* Body=Person->GetSkeletalMeshComponent();
        auto* Reach=Person->FindComponentByClass<UPoseableMeshComponent>();
        if (Plate && !Reach)
        {
            Reach=NewObject<UPoseableMeshComponent>(Person);
            Reach->SetupAttachment(Body);
            Reach->SetCanEverAffectNavigation(false);
            Reach->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Reach->SetSkinnedAssetAndUpdate(Body->GetSkinnedAsset());
            for (int32 I=0; I<Body->GetNumMaterials(); ++I) Reach->SetMaterial(I,Body->GetMaterial(I));
            Reach->RegisterComponent();
        }
        if (!Reach) return;
        if (Body->IsVisible()==(Plate!=nullptr))
            HarborWardrobe::BindPose(Person,Plate ? static_cast<USkinnedMeshComponent*>(Reach) : Body);
        Reach->SetVisibility(Plate!=nullptr);
        Body->SetVisibility(Plate==nullptr);
        if (!Plate) return;

        Reach->CopyPoseFromSkeletalComponent(Body);
        const FName Shoulder(TEXT("upperarm_r")),Elbow(TEXT("lowerarm_r")),Wrist(TEXT("hand_r"));
        constexpr auto Space=EBoneSpaces::WorldSpace;
        FTransform Upper=Reach->GetBoneTransformByName(Shoulder,Space);
        FTransform Lower=Reach->GetBoneTransformByName(Elbow,Space);
        const FVector Arm=Lower.GetLocation()-Upper.GetLocation();
        const FVector Forearm=Reach->GetBoneTransformByName(Wrist,Space).GetLocation()-Lower.GetLocation();
        const FVector Target=Plate->GetComponentLocation()+FVector(0,0,13);
        const FVector Bend=(Target-Upper.GetLocation()+FVector(0,-12,-12)).GetSafeNormal();
        const FVector Joint=Upper.GetLocation()+Bend*Arm.Size();
        Upper.SetRotation(FQuat::FindBetweenNormals(Arm.GetSafeNormal(),Bend)*Upper.GetRotation());
        Lower.SetLocation(Joint);
        Lower.SetRotation(FQuat::FindBetweenNormals(Forearm.GetSafeNormal(),(Target-Joint).GetSafeNormal())*Lower.GetRotation());
        Reach->SetBoneTransformByName(Shoulder,Upper,Space);
        Reach->SetBoneTransformByName(Elbow,Lower,Space);
    }
}

void UYogHarborSubsystem::UpdateOpeningScene(lua_State* L,bool bRestoring)
{
    if (!bOpeningScene || !PC.IsValid() || !PC->GetPawn()) return;
    auto Flag=[L](const char* Key)
    {
        lua_getfield(L,-1,Key);
        const bool bValue=lua_toboolean(L,-1)!=0;
        lua_pop(L,1);
        return bValue;
    };
    auto Show=[](TWeakObjectPtr<USceneComponent> Group,bool bVisible)
    {
        if (Group.IsValid() && Group->IsVisible()!=bVisible) Group->SetVisibility(bVisible,true);
    };
    auto Find=[this](const TCHAR* Id)
    {
        return Places.FindByPredicate([Id](const FYogHarborPlace& P){return P.Id==Id;});
    };

    const bool bNew=!OpeningSet.IsValid();
    if (bNew) BuildOpeningScene();
    const bool bOutside=Flag("outside");
    const bool bCrossing=bOnStreet!=bOutside;
    bOnStreet=bOutside;
    if (bCrossing || bNew || bRestoring)
    {
        SetHoldMatte(!bOutside);
        for (auto& P : Places)
        {
            const bool bStreet=FVector::DistSquared2D(P.Center,DockOrigin())<3000.*3000.;
            if (P.Actor.IsValid()) P.Actor->SetActorHiddenInGame(bStreet!=bOutside);
        }
        for (auto& Pair : StaffActors)
            if (Pair.Value.IsValid()) Pair.Value->SetActorHiddenInGame((Pair.Key<0)!=bOutside);
    }
    APawn* Pawn=PC->GetPawn();
    const bool bMisplaced=FVector::DistSquared2D(Pawn->GetActorLocation(),bOutside ? DockOrigin() : Origin)>3000.*3000.;
    if (bRestoring || bCrossing || bMisplaced)
    {
        const TCHAR* Entry=bOutside ? TEXT("returnDoor") : bRestoring || !bCrossing ? TEXT("bed") : TEXT("door");
        if (const auto* Place=Find(Entry))
        {
            if (auto* Avatar=Cast<ACharacter>(Pawn)) Avatar->GetCharacterMovement()->StopMovementImmediately();
            const FVector Start=Place->Spot+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+2);
            Pawn->SetActorLocationAndRotation(Start,FRotator(0,bOutside ? 90 : -30,0),false,nullptr,ETeleportType::TeleportPhysics);
            Path.Reset();
            WalkSeconds=0;
            FocusLock.Reset();
            UpdatePeople(0.f);
            UE_LOG(LogTemp,Display,TEXT("[Harbor] TideLane entered %s via %s at %s"),
                bOutside ? TEXT("street") : TEXT("room"),Entry,*Start.ToString());
        }
    }

    const bool bLit=Flag("lit");
    if (OpeningSet.IsValid() && (bNew || bLit!=bRoomLit))
    {
        bRoomLit=bLit;
        TInlineComponentArray<UPointLightComponent*> Lights(OpeningSet.Get());
        for (auto* RoomLight : Lights)
        {
            // Leave the street and safety indicators alone during the blackout.
            if (RoomLight->ComponentHasTag(TEXT("RoomLamp")) &&
                FVector::DistSquared2D(RoomLight->GetComponentLocation(),Origin)<1500.*1500.)
                RoomLight->SetVisibility(bLit);
        }
    }
    bRaised=Flag("shutter");
    if (bRestoring || bNew)
    {
        ShutterAngle=bRaised ? 93.f : 0.f;
        if (Shutter.IsValid()) Shutter->SetRelativeRotation(FRotator(ShutterAngle,0,0));
    }
    lua_getfield(L,-1,"sign");
    const char* Raw=lua_tostring(L,-1);
    const FString Sign=Raw ? UTF8_TO_TCHAR(Raw) : TEXT("");
    lua_pop(L,1);
    lua_getfield(L,-1,"tray");
    const int32 Count=static_cast<int32>(lua_tointeger(L,-1));
    lua_pop(L,1);
    Show(SaleLamp,bRaised && Flag("selling"));
    Show(WindowParcel,bRaised && Flag("package"));
    for (const auto& Highlight : OpeningHighlights)
    {
        const auto* Place=Highlight.Key==GuideTarget ? Find(*Highlight.Key) : nullptr;
        Show(Highlight.Value,Place && Place->Actor.IsValid() && !Place->Actor->IsHidden() &&
             (OpenPage.IsEmpty() || OpenPage.StartsWith(TEXT("open"))) && GamePath.IsEmpty() && bActive);
    }
    if (OpeningSet.IsValid())
    {
        // Both the bobber and line end track the actual water surface at each tide.
        auto* Bobber=FindObjectFast<USceneComponent>(OpeningSet.Get(),TEXT("PierBobber"));
        auto* Line=FindObjectFast<USceneComponent>(OpeningSet.Get(),TEXT("PierLine"));
        if (Bobber && Line)
        {
            const double WaterZ=TideSurface.IsValid() ? TideSurface->GetActorLocation().Z : -117.;
            FVector Point=Bobber->GetComponentLocation();
            Point.Z=WaterZ;
            Bobber->SetWorldLocation(Point);
            Line->SetRelativeScale3D({1,1,FMath::Max(1.,Line->GetComponentLocation().Z-WaterZ-29.)});
        }
        const bool bBuilt=Flag("rackBuilt");
        const bool bDone=bBuilt && Flag("rackDone");
        auto Display=[&](FName Key,bool bVisible)
        {
            auto* Node=FindObjectFast<USceneComponent>(OpeningSet.Get(),Key);
            if (Node && Node->IsVisible()!=bVisible) Node->SetVisibility(bVisible,true);
        };
        Display(TEXT("SmokeFrame"),bBuilt);
        Display(TEXT("SmokeCharge"),bBuilt && !bDone && Flag("rackLoaded"));
        Display(TEXT("SmokeTray"),bDone);
        Display(TEXT("SmokeFlue"),bBuilt && Flag("rackUpgraded"));
    }
    Show(CookedPlate,Flag("plate"));
    Show(ManualBook,Flag("bookOnShelf"));
    Show(StreetFood,Sign==TEXT("food"));
    Show(StreetTools,Sign==TEXT("repair"));
    Show(StreetOpen,bRaised && Flag("selling"));
    Show(FoodSign,Sign==TEXT("food"));
    Show(RepairSign,Sign==TEXT("repair"));
    Show(LunchBox,Flag("lunchbox"));
    Show(Lock,!Flag("unlockedCabinet"));
    Show(WarningLamp,Flag("alarm"));
    for (int32 i=0; i<WindowStock.Num(); ++i) Show(WindowStock[i],i<Count);
    const bool bAtWindow=bRaised && !bOutside && Flag("customer");
    const auto* Neighbor=bOutside && Flag("neighborAnswered") ? Find(TEXT("neighbor")) : nullptr;
    if ((bAtWindow || Neighbor) && !WindowVisitor.IsValid())
    {
        if (const auto* Counter=Find(TEXT("stall")))
        {
            WindowVisitor=SpawnPerson(-901,Counter->Center+FVector(93,-14,3),1);
            if (WindowVisitor.IsValid()) WindowVisitor->SetActorRotation(FRotator(0,90,0));
        }
    }
    if (WindowVisitor.IsValid())
    {
        WindowVisitor->SetActorHiddenInGame(!bAtWindow && !Neighbor);
        if (Neighbor)
        {
            HarborOpening::ReachForTray(WindowVisitor.Get(),nullptr);
            WindowVisitor->SetActorLocationAndRotation(Neighbor->Center+FVector(-27,36,2),FRotator(0.,-8.,0.));
        }
        if (bAtWindow)
        {
            lua_getfield(L,-1,"windowPhase");
            const int32 VisitPhase=static_cast<int32>(lua_tointeger(L,-1));
            lua_pop(L,1);
            if (const auto* Counter=Find(TEXT("stall")))
            {
                const int32 Slot=FMath::Min(3,Count)-1;
                const auto* Tray=(VisitPhase==3 && WindowStock.IsValidIndex(Slot)) ? WindowStock[Slot].Get() : nullptr;
                FVector Offset(93,-14,3);
                if (VisitPhase==1) Offset=FVector(137,-46,3);
                else if (VisitPhase==4) Offset=FVector(143,34,3);
                else if (Tray) Offset=FVector(77,FMath::Clamp(Tray->GetComponentLocation().Y-Counter->Center.Y+20.,-45.,45.),3);
                WindowVisitor->SetActorLocationAndRotation(Counter->Center+Offset,FRotator(0,VisitPhase==4 ? -52 : 90,0));
                HarborOpening::ReachForTray(WindowVisitor.Get(),Tray);
            }
        }
    }
    if (bRestoring || bCrossing || bNew) RefreshFocus();
}
