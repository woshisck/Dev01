#pragma once
#include "InnB/InnBFrame.h"
#include "GuildTrial/RavenHall.h"
#include "GuildTrial/RavenWardrobe.h"
#include "GuildTrial/RavenCreatures.h"

// One transient set at a time on TideLane. Coordinates are centimetres in camera axes,
// +X to the right, +Y to the foreground. Poses never advance gameplay state.
namespace InnB
{
constexpr double InnX=-1450., KeepX=1450.;

struct FStage
{
    enum EColor { Ink,Rail,Pine,Wood,Cream,Gold,Jade,Mint,Red,Water,Sky,Night,Guide,Oak,FadedOak,Grain,Rust,
        Stamped,Patina,Steel,Tin,Zinc,Bolt,Cloth,Denim,Hide,Soot,Ochre,Bone,Wet,WetDark,Void,RimLight,TubeLight,
        Plum,Rock,Rock2,Granite,Wine,Fire,Violet,Aqua,Amber,Teal,Ice,Rose,Leaf,Black,Leather,Skin,Hair,Glow,Mist };
    using FWardrobe=RavenCast::FWardrobe;
    using FGelResponse=GuildFlow01::Art::FGelResponse;
    struct FModel
    {
        USkeletalMeshComponent* Body=nullptr;
        int Look=INDEX_NONE,Take=INDEX_NONE;
    };
    static constexpr int CastSize=5;
    FWardrobe Outfits;
    RavenCast::FPortraits Faces;
    RavenCast::FGelKit GelKit;
    bool Moonlit=false,SetReady=true;
    UWorld* World=nullptr;
    AActor* Actor=nullptr;
    USceneComponent *Root=nullptr,*Inn=nullptr,*Keep=nullptr;
    UStaticMesh *Cube=nullptr,*Drum=nullptr,*Ball=nullptr,*Cone=nullptr;
    TArray<TStrongObjectPtr<UMaterialInstanceDynamic>> Paint;
    FModel Player,King,Assistant,Supervisor,Figures[CastSize];

    // Keep the Harbor pawn and all existing collision boxes as the simulation.
    // Only the visible furniture and figures are mounted on this stage.
    void Fit(USceneComponent* Parent,const TCHAR* Key,FVector At={},FVector Size=FVector::OneVector,bool Casts=true,double Yaw=0.)
    {
        if(!RavenHall::Mesh(Actor,Parent,Key,At,Size,Casts,Yaw))SetReady=false;
    }
    void MountAt(USceneComponent* Parent,const TCHAR* Key,FVector At,FVector Pivot,FVector Size)
    {
        if(!RavenHall::At(Actor,Parent,Key,At,Pivot,Size))SetReady=false;
    }
    static void Show(USceneComponent* Node,bool Visible)
    {
        if (Node->IsVisible()!=Visible) Node->SetVisibility(Visible,true);
    }
    static double Pulse(double Age,double Duration=.6)
    {
        return FMath::Sin(PI*FMath::Clamp(Age/Duration,0.,1.));
    }
    FVector Point(double X,double Y,double Z=0) const { return Root->GetComponentTransform().TransformPosition({X,Y,Z}); }
    FVector InnPoint(FVector2D P,double Z=0) const { return Point(InnX+P.X,P.Y,Z); }
    FVector RoomPoint(double X,double Y,double Z=0) const {return Point(KeepX+X,Y,Z);}
    FVector2D Plane(FVector Location) const
    {
        const auto Local=Root->GetComponentTransform().InverseTransformPosition(Location);
        return {Local.X-InnX,Local.Y};
    }
    USceneComponent* Group(FVector At,USceneComponent* Parent=nullptr,FName Name=NAME_None)
    {
        auto* N=NewObject<USceneComponent>(Actor,Name);
        N->SetupAttachment(Parent?Parent:Root);
        N->SetMobility(EComponentMobility::Movable); N->SetRelativeLocation(At); N->RegisterComponent();return N;
    }
    UStaticMeshComponent* Part(USceneComponent* Parent,EColor Color,FVector At,FVector Size,UStaticMesh* Shape=nullptr,
        FRotator Turn=FRotator::ZeroRotator,bool bSolid=false)
    {
        auto* M=NewObject<UStaticMeshComponent>(Actor);
        M->SetupAttachment(Parent); M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);M->SetStaticMesh(Shape?Shape:Cube);
        M->SetMaterial(0,Paint[Color].Get()); M->SetRelativeTransform(FTransform(Turn,At,Size/100.));
        M->SetCollisionEnabled(bSolid?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        M->SetCollisionResponseToAllChannels(ECR_Block);M->SetCastShadow(Size.GetMin()>2.);
        M->RegisterComponent();return M;
    }
    void Block(USceneComponent* Parent,FVector At,FVector Size)
    {
        auto* Box=NewObject<UBoxComponent>(Actor);
        Box->SetupAttachment(Parent);Box->SetMobility(EComponentMobility::Movable);
        Box->SetRelativeLocation(At);Box->SetBoxExtent(Size*.5);Box->SetCanEverAffectNavigation(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);Box->RegisterComponent();
    }
    void Lamp(USceneComponent* Parent,FVector At,FLinearColor Tint,float Strength,float Radius)
    {
        auto* L=NewObject<UPointLightComponent>(Actor);
        L->SetupAttachment(Parent); L->SetMobility(EComponentMobility::Movable); L->SetRelativeLocation(At);
        L->SetLightColor(Tint);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Strength);
        L->SetSourceRadius(22);L->SetAttenuationRadius(Radius);L->SetCastShadows(false);L->RegisterComponent();
    }
    void Loaf(USceneComponent* G,FVector Pos)
    {
        Fit(G,TEXT("SM_NRB_Batard"),Pos-FVector(0,0,9),{.78,.78,.73});
    }
    void Mug(USceneComponent* G,FVector Pos)
    {
        Part(G,Oak,Pos+FVector(0,0,11),{18,18,23},Drum);
        Part(G,Cream,Pos+FVector(0,0,24),{18,18,4},Ball);
        for(double h:{4.,19.})Part(G,Gold,Pos+FVector(0,0,h),{19,19,2.4},Drum);
        Part(G,Gold,Pos+FVector(11,0,12),{5,5,12});
    }
    // A single set of recognisable props is used at the workbench, on the tables
    // and in the castle so that a card has the same silhouette when it lands.
    void Sack(USceneComponent* G,bool Flour)
    {
        if(Flour)
        {
            Fit(G,TEXT("SM_NRB_Tied"),{},FVector(.51));
            return;
        }
        Part(G,Amber,{0,0,19},{44,40,41},Ball);
        Part(G,Gold,{0,0,39},{23,22,18},Cone,FRotator(180,0,0));
        Part(G,Leather,{0,0,33},{26,26,6},Drum);
        Part(G,Guide,{0,19,18},{17,5,17},Ball);
    }
    void Good(USceneComponent* G,int Kind)
    {
        switch (Kind)
        {
        case 0: Loaf(G,{0,0,9});break;
        case 1: Mug(G,{0,0,0});break;
        case 2:
            Part(G,Red,{0,0,15},{26,26,30},Ball);
            Part(G,Gold,{0,0,30},{14,14,8},Drum);
            Part(G,Oak,{0,0,38},{11,11,9},Drum);
            for (int i:{0,1}) Part(G,TubeLight,{0,12,16},{i?12.:5.,3,i?5.:12.});
            break;
        case 3:
            Part(G,Zinc,{0,-11,5},{8,50,7});
            Part(G,Tin,{0,-40,5},{10,8,13},Cone,FRotator(0,0,-90));
            Part(G,Gold,{0,12,5},{26,7,10});
            Part(G,Leather,{0,23,5},{7,18,7});
            Part(G,Gold,{0,33,5},{10,8,9},Ball);
            break;
        case 4:
            Part(G,Leather,{0,0,15},{36,28,36},Ball);
            Part(G,Gold,{0,0,6},{31,24,6},Drum);
            Part(G,Gold,{0,0,29},{19,15,6},Drum);
            for (double D:{-1.,1.}) Part(G,Oak,{D*18,0,25},{17,25,13},Ball);
            Part(G,Guide,{0,14,17},{9,3,9},nullptr,FRotator(45,0,0));
            break;
        case 5: Sack(G,true);break;
        }
    }

    #include "InnB/StageTavern.inl"
    #include "InnC/StageHearth.inl"
    #include "InnB/StageVault.inl"

    bool Dress(FModel& Figure,int Look,double Scale=1.)
    {
        Figure.Look=Look;
        auto* Body=Figure.Body=NewObject<USkeletalMeshComponent>(Actor);
        Body->SetupAttachment(Root);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCanEverAffectNavigation(false);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetRelativeScale3D(FVector(Scale));
        Body->SetVisibility(false);
        Body->RegisterComponent();
        return Outfits.Dress(Body,Look);
    }
    const FSlateBrush* Portrait(int Badge,bool Chronicle,bool Merchant) const
    {
        int Id=INDEX_NONE;
        if(Badge>=VisitorFace && Badge<=MercFace)Id=FWardrobe::OutfitForRole(Badge-VisitorFace,Chronicle);
        else if(Badge==Hostess)Id=FWardrobe::Hostess;
        else if(Badge==Demon)Id=Merchant?FWardrobe::Overlord:FWardrobe::Regent;
        else if(Badge==FarmerFace)Id=FWardrobe::Farmer;
        else if(Badge==Pixie)Id=FWardrobe::Lulu;
        else if(Badge==BigSlime)Id=RavenCast::FPortraits::GelPortrait;
        return Id==INDEX_NONE?nullptr:Faces.Get(Id);
    }
    bool Init(UWorld* InWorld)
    {
        World=InWorld;
        Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        const bool Chronicle=FParse::Param(FCommandLine::Get(),TEXT("InnCTutorial"));
        if(!Outfits.LoadPaint(FParse::Param(FCommandLine::Get(),TEXT("NaturalCast"))) ||
           !GelKit.LoadGel() || !Faces.Load(true) || !Faces.LoadLook(FWardrobe::Overlord))return false;
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HoldMetal.M_HoldMetal"));
        auto* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
        if (!Cube||!Drum||!Ball||!Cone||!Mat||!Lit) return false;
        FActorSpawnParameters P;P.ObjectFlags|=RF_Transient;
        Actor=World->SpawnActor<AActor>(P);
        Root=NewObject<USceneComponent>(Actor);Actor->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);Root->RegisterComponent();
        Actor->SetActorLocationAndRotation({32000,32000,2800},FRotator(0,45,0));
        static const uint32 Colors[]={
            0x302634,0x554351,0x4c2922,0x9b572b,0xf6d8a0,0xe8a846,0x288568,0x34edac,0xd64d43,0x416f98,0x8acaff,0x201d35,
            0xffc868,0x804125,0xc9823b,0x724124,0x863a1c,0x534650,0x575e63,0x767a82,0xadacaa,0xdbd9ce,0xb0a592,0xf7edd9,
            0x35415b,0x452322,0x251f29,0x93481f,0xdab48d,0x75596f,0x554352,0x000000,0xffac4b,0xffffef,
            0x63295e,0x665d84,0x534870,0x978aab,0x832138,0xff541a,0x964cc6,0x5ae6ff,0xf99f35,0x40beac,0x658bff,0xf55469,0x85c44f,0x181425,0x743b29,0xedab78,0x852660,0xf7dd91,0x7af8a1
        };
        static_assert(UE_ARRAY_COUNT(Colors)==Mist+1);
        for (int i=0;i<=Mist;i++)
        {
            const uint32 V=Colors[i];
            const bool bLight=i==Guide||i==TubeLight||i==Fire||i==Aqua||i==RimLight||i==Mist;
            auto* M=UMaterialInstanceDynamic::Create(i==Void||bLight?Lit:Mat,Actor);
            if (i==Void) M->SetVectorParameterValue(TEXT("Color"),FLinearColor(.0039f,.0043f,.0099f));
            else
            {
                const FLinearColor Tint=FLinearColor::FromSRGBColor(FColor(V>>16,(V>>8)&255,V&255));
                M->SetVectorParameterValue(TEXT("Color"),bLight?Tint*2.f:Tint);
                if (!bLight)
                {
                    M->SetScalarParameterValue(TEXT("Metal"),(i==Tin||i==Gold||i==Zinc)?.42f:.025f);
                    M->SetScalarParameterValue(TEXT("Wet"),0.f);
                }
            }
            Paint.Emplace(M);
        }
        Part(Root,Void,{0,0,-283},{12500,12500,15})->SetCastShadow(false);
        Inn=Group({InnX,0,0}); Keep=Group({KeepX,0,0});
        if(!RavenHall::Mount(Actor,Inn))return false;
        Tavern();Dungeon();ThroneHall();
        if(!SetReady || !Dress(Player,FWardrobe::Hostess) || !Dress(King,FWardrobe::Regent)
            || !Dress(Assistant,FWardrobe::Lulu,1.42) || !Dress(Supervisor,FWardrobe::Overlord)
            || !Dress(Figures[4],FWardrobe::Farmer))return false;
        for(int i=0;i<4;i++)
            if(!Dress(Figures[i],FWardrobe::OutfitForRole(i,Chronicle)))return false;
        UE_LOG(LogInnB,Display,TEXT("Stage ready | NightRaven + Bakery + Frostgate + RavenActors | role 0=%s | %d components"),
            FWardrobe::LookName(Figures[0].Look),Actor->GetComponents().Num());
        return true;
    }
    void Pose(FModel& Model,FVector At,double Facing,bool Moving,float Speed,bool Sitting=false,bool Working=false)
    {
        if(Sitting)At.Z+=34.;
        Show(Model.Body,true);
        Model.Body->SetWorldLocationAndRotation(At,FRotator(0,Facing-45.,0));
        Outfits.Pose(Model.Body,Model.Look,Model.Take,Moving,Speed,Sitting,Working);
    }

    void Sync(const FStageFrame& S,ACharacter* Pawn,float Rate,bool Supplies)
    {
        const bool InTavern=S.AtBar && !S.Palace;
        Show(Inn,InTavern);
        Show(Keep,!InTavern && !S.Palace);
        Show(Court,S.Palace);
        if(Moonlit==InTavern)
        {
            Moonlit=!InTavern;
            Outfits.CastPaint->SetScalarParameterValue(TEXT("Moonlight"),Moonlit?1.f:0.f);
        }
        bool Visible[CastSize]={};
        Show(Player.Body,InTavern);
        Show(King.Body,!InTavern);
        Show(Assistant.Body,InTavern);
        Show(Supervisor.Body,Supplies);
        if(Supplies)Pose(Supervisor,RoomPoint(164,27,3),134.,false,Rate,false,true);
        if (InTavern)
        {
            const bool Walking=Pawn->GetVelocity().SizeSquared2D()>24.;
            Pose(Player,InnPoint(S.Player,3),Walking?Pawn->GetVelocity().Rotation().Yaw-45.:S.Face,Walking,Rate,false,S.PaidAge<1.7);
            Pose(Assistant,InnPoint({290,287},140.+6.*FMath::Sin(S.Time*2.)),148.,false,Rate,false,S.PaidAge<1.7);
            Serve(S,Rate,Visible);
        }
        else if (S.Palace) TendCourt(S,Rate);
        else Battle(S,Rate,Visible);
        for(int i=0;i<CastSize;++i)if(!Visible[i])Show(Figures[i].Body,false);
    }
};
}
