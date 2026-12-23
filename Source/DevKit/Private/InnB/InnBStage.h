#pragma once

// One transient set at a time on TideLane. Coordinates are centimetres in camera axes,
// +X to the right, +Y to the foreground. Poses never advance gameplay state.
namespace InnB
{
constexpr double InnX=-1450., KeepX=1450.;

struct FGuestPose
{
    int Role=-1;                  // gold, teal, violet, red, farmer or absent (-1)
    FVector2D Pos{0,0};
    double Face=90.;
    bool Walking=false;
    bool Seated=false;
    int Meal=0;                   // 1 bread, 2 ale, 4 potion, 8 sword, 16 armour
};
struct FStageFrame
{
    bool AtBar=true;
    bool Chronicle=false,Rebuilt=false;
    int Burner=-1;
    float FireAge=30;
    bool Plant=false,Alchemy=false,Growing=false,Ruined=false,Chest=false,ExtraSpikes=false;
    double ImpAge=20.;
    double Time=0.;
    FVector2D Player{0,115};
    double Face=-90.;
    bool HasGoal=false;
    FVector2D Goal{0,0};
    FGuestPose Guests[2];
    FGuestPose Farmer;
    bool Dough=false, Ferment=false, Trap=false, Caught=false;
    bool Ripe=false, Kneading=false, Luring=false;
    bool Palace=false, Training=false, Forging=false;
    int PaidTable=-1;
    double PaidAge=10.;

    FGuestPose Hero;
    int Items[2]{};               // per branch: bag, slime, bread, ale, mist, potion, sword, armour, flour
    int Path=-1;                  // -1 undecided, 0 spikes, 1 lower room
    double SpikeAge=10., HeroHitAge=10., KingHitAge=10., SlimeAge=10.;
    bool Duel=false, FogActive=false;
    double Sink=0.;
};

struct FStage
{
    enum EColor { Ink,Rail,Pine,Wood,Cream,Gold,Jade,Mint,Red,Water,Sky,Night,Guide,Oak,FadedOak,Grain,Rust,
        Stamped,Patina,Steel,Tin,Zinc,Bolt,Cloth,Denim,Hide,Soot,Ochre,Bone,Wet,WetDark,Void,RimLight,TubeLight,
        Plum,Rock,Rock2,Granite,Wine,Fire,Violet,Aqua,Amber,Teal,Ice,Rose,Leaf,Black,Leather,Skin,Hair,Glow,Mist };
    struct FModel
    {
        ASkeletalMeshActor* Person=nullptr;
        bool Walking=false;
    };
    static constexpr int CastSize=5;
    static constexpr EColor Hues[CastSize]={Amber,Teal,Violet,Red,Ochre};
    UWorld* World=nullptr;
    AActor* Actor=nullptr;
    USceneComponent *Root=nullptr,*Inn=nullptr,*Keep=nullptr;
    UStaticMesh *Cube=nullptr,*Drum=nullptr,*Ball=nullptr,*Cone=nullptr;
    TArray<UMaterialInstanceDynamic*> Paint;
    FModel Player,King,Figures[CastSize];
    TStrongObjectPtr<UAnimSequence> Idle,Walk;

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
        M->SetMaterial(0,Paint[Color]); M->SetRelativeTransform(FTransform(Turn,At,Size/100.));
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
        Part(G,Grain,Pos,{42,23,16},Ball);
        for (double d:{-9.,0.,9.})Part(G,Cream,Pos+FVector(d,0,6.65),{2.4,14,1.55},Ball,FRotator(0,-22,0));
    }

    void Mug(USceneComponent* G,FVector Pos)
    {
        Part(G,Oak,Pos+FVector(0,0,11),{18,18,23},Drum);
        Part(G,Cream,Pos+FVector(0,0,24),{18,18,4},Ball);
        for(double h:{4.,19.})Part(G,Gold,Pos+FVector(0,0,h),{19,19,2.4},Drum);
        Part(G,Gold,Pos+FVector(11,0,12),{5,5,12});
    }
    void Candle(USceneComponent* G,FVector Pos)
    {
        Part(G,Gold,Pos+FVector(0,0,3),{18,18,6},Drum);
        Part(G,Cream,Pos+FVector(0,0,16),{8,8,26},Drum);
        Part(G,Guide,Pos+FVector(0,0,33),{6,6,12},Ball);
        Lamp(G,Pos+FVector(0,0,42),{1.f,.47f,.13f},.85f,170.f);
    }
    void Keg(USceneComponent* G,FVector Pos)
    {
        Part(G,Oak,Pos+FVector(0,0,60),{92,92,120},Drum);
        Part(G,Wood,Pos+FVector(0,0,60),{102,102,81},Drum);
        for(double h:{9.,29.,89.,112.})Part(G,Rail,Pos+FVector(0,0,h),{105,105,7},Drum);
        Part(G,FadedOak,Pos+FVector(0,0,120),{82,82,5},Drum);
        Part(G,Gold,Pos+FVector(0,56,63),{8,8,24},Drum,FRotator(0,0,90));
        Part(G,Gold,Pos+FVector(0,66,56),{7,7,18},Drum);
    }


    // A single set of recognisable props is used at the workbench, on the tables
    // and in the castle so that a card has the same silhouette when it lands.
    void Sack(USceneComponent* G,bool Flour)
    {
        Part(G,Flour?Bone:Amber,{0,0,19},{44,40,41},Ball);
        Part(G,Flour?Cream:Gold,{0,0,39},{23,22,18},Cone,FRotator(180,0,0));
        Part(G,Leather,{0,0,33},{26,26,6},Drum);
        if (Flour)
        {
            for(double D:{-1.,1.}) for(int i=0;i<3;++i)
                Part(G,Ochre,{D*3,20.,14.+4*i},{4,2.8,7},Ball,FRotator(-40*D,0,0));
        }
        else Part(G,Guide,{0,19,18},{17,5,17},Ball);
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

    FModel Figure(USkeletalMesh* Model,EColor ClothColor,int32 Style)
    {
        FActorSpawnParameters P; P.ObjectFlags|=RF_Transient;
        P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* A=World->SpawnActor<ASkeletalMeshActor>(Root->GetComponentLocation(),FRotator::ZeroRotator,P);
        A->SetActorEnableCollision(false);
        auto* M=A->GetSkeletalMeshComponent();
        M->SetMobility(EComponentMobility::Movable); M->SetSkeletalMesh(Model);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCanEverAffectNavigation(false);
        M->PlayAnimation(Idle.Get(),true);
        auto* CastMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HarborCast.M_HarborCast"));
        if (CastMat)
        {
            if (auto* Body=M->CreateDynamicMaterialInstance(0,CastMat))
            {
                Body->SetVectorParameterValue(TEXT("Color"),Style==-1?FLinearColor(.115f,.038f,.095f):
                    Style==-2?FLinearColor(.066f,.021f,.052f):FLinearColor(.062f,.084f,.13f));
                for (int i=1;i<M->GetNumMaterials();i++) M->SetMaterial(i,Body);
            }
        }
        // Work from the actual skeleton's reference pose, as the Harbor wardrobe does.
        const auto& Skeleton=Model->GetRefSkeleton();
        auto Bind=Skeleton.GetRefBonePose();
        for(int i=1;i<Bind.Num();i++)
        {
            const int Parent=Skeleton.GetParentIndex(i);
            if (Parent!=INDEX_NONE) Bind[i]*=Bind[Parent];
        }
        auto Wear=[&](const TCHAR* Bone,UStaticMesh* Mesh,EColor C,FVector Offset,FVector Size,FRotator R=FRotator::ZeroRotator)
        {
            int32 i=Skeleton.FindBoneIndex(FName(Bone)); if (i<0) return;
            auto* Item=NewObject<UStaticMeshComponent>(A);
            Item->SetupAttachment(M,FName(Bone));Item->SetMobility(EComponentMobility::Movable);
            Item->SetCanEverAffectNavigation(false);Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Item->SetStaticMesh(Mesh);Item->SetMaterial(0,Paint[C]);
            Item->SetRelativeTransform(FTransform(R,Bind[i].GetLocation()+Offset,Size/100.).GetRelativeTransform(Bind[i]));
            Item->RegisterComponent();
        };
        const TCHAR *Head=TEXT("head"),*Chest=TEXT("spine_03"),*Waist=TEXT("spine_01");
        const bool bOwner=Style==-1,bLord=Style==-2;
        if(Style==0 && Kiln)
        {
            Wear(Head,Drum,Zinc,{0,-1,23},{39,39,14});
            Wear(Head,Ball,Red,{0,-14,42},{14,32,25});
            for(double D:{-1.,1.})Wear(Chest,Ball,Gold,{D*26,0,10},{27,32,24});
        }
        Wear(Chest,Ball,ClothColor,{0,-1,0},{58,46,49});
        Wear(Waist,Drum,ClothColor,{0,0,0},{46,39,37});
        Wear(Waist,Drum,Leather,{0,0,-6},{47,40,8});
        Wear(Waist,Cube,Gold,{0,19,-5},{11,4,9});
        Wear(Chest,Ball,bOwner?Cloth:Gold,{0,10,12},{37,29,14});
        Wear(Head,Ball,bLord?Black:Skin,{0,3,10},{27,30,30});
        Wear(Head,Ball,bOwner?Hair:bLord?Black:Steel,{0,-4,14},{34,34,33});
        Wear(Head,Ball,bLord?Black:Skin,{0,8,10},{26,23,25});
        for (double I:{-1.,1.})
        {
            Wear(Head,Ball,bLord?Fire:Black,{I*5.8,18.6,10},{3.5,3.8,5.9});
            Wear(Chest,Ball,bOwner?Cream:bLord?Gold:Tin,{I*24,0,8},{22,27,20});
            if (bOwner||bLord)Wear(Head,Cone,bLord?Gold:Rose,{I*15,-1,31},{13,14,25},FRotator(-I*23,0,0));
            if (bOwner)Wear(Head,Ball,Hair,{I*14,-5,2},{13,23,45});
        }
        if (bOwner)
        {
            Wear(Waist,Cone,Plum,{0,-2,-12},{69,62,95});
            Wear(Waist,Cube,Cloth,{0,25,-12},{29,6,39},FRotator(0,0,8));
            Wear(Chest,Ball,Red,{0,23,14},{14,9,8});
        }
        else
        {
            Wear(Head,Drum,Gold,{0,0,22},{36,37,6});
            if (bLord)
            {
                for (double X:{-12.,0.,12.}) Wear(Head,Cone,Gold,{X,9,29},{10,13,X==0?28.:19.});
                Wear(Head,Ball,Fire,{0,17,24},{7,6,10});
            }
            else if (Style==2)
            {
                Wear(Head,Drum,Violet,{0,-3,26},{72,72,5});
                Wear(Head,Cone,Plum,{0,-8,52},{54,51,64},FRotator(9,0,0));
                Wear(Head,Ball,Guide,{0,-12,86},{13,13,13});
            }
            else if (Style==4)
            {
                Wear(Head,Drum,Ochre,{0,-1,24},{68,64,6});
                Wear(Head,Drum,FadedOak,{0,-1,32},{41,40,15});
                Wear(Head,Drum,Jade,{0,-1,28},{42,41,6});
                Wear(Chest,Ball,Bone,{0,-38,2},{55,43,73});
                Wear(Chest,Drum,Leather,{0,-38,31},{35,30,6});
            }
            else Wear(Head,Ball,ClothColor,{0,-6,34},{15,30,26});
            Wear(Chest,Cube,ClothColor,{0,-24,-25},{47,6,84},FRotator(0,0,-11));
            if (Style==2)
            {
                Wear(TEXT("hand_r"),Drum,FadedOak,{0,19,0},{7,7,140});
                Wear(TEXT("hand_r"),Ball,Red,{0,19,73},{24,24,29});
                Wear(TEXT("hand_r"),Drum,Gold,{0,19,87},{12,12,8});
            }
            else if (Style==1)
            {
                // The archer carries a short bow and a leather quiver.
                Wear(Chest,Drum,Leather,{15,-35,8},{22,22,61},FRotator(24,0,0));
                for(int i=-1;i<=1;++i)
                {
                    Wear(Chest,Drum,Oak,{i*6.+28,-35,41},{3,3,40},FRotator(24,0,0));
                    Wear(Chest,Ball,Gold,{i*6.+35,-35,57},{5,5,15},FRotator(24,0,0));
                }
                for(double Side:{-1.,1.})
                    Wear(TEXT("hand_l"),Drum,FadedOak,{0,14,Side*30},{6,6,71},FRotator(0,0,-Side*21));
                Wear(TEXT("hand_l"),Drum,Cloth,{0,0,0},{1.5,1.5,122});
            }
            else if (Style!=4)
            {
                Wear(TEXT("hand_l"),Drum,Gold,{-4,1,5},{49,49,7},FRotator(90,0,0));
                Wear(TEXT("hand_l"),Drum,ClothColor,{-8,1,5},{41,41,6},FRotator(90,0,0));
                Wear(TEXT("hand_r"),Cube,Zinc,{0,29,8},{6,68,8},FRotator(0,0,-15));
                Wear(TEXT("hand_r"),Cube,Gold,{0,6,0},{6,6,24});
            }
        }
        A->SetActorScale3D(FVector(bLord?1.28:1.04));
        return {A,false};
    }
    bool Init(UWorld* InWorld)
    {
        World=InWorld;
        Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        auto* Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Character/Mesh/SK_Mannequin.SK_Mannequin"));
        Idle.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Animations/ThirdPersonIdle.ThirdPersonIdle")));
        Walk.Reset(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Animations/ThirdPersonWalk.ThirdPersonWalk")));
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HoldMetal.M_HoldMetal"));
        auto* Lit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
        if (!Model||!Idle.IsValid()||!Walk.IsValid()||!Cube||!Drum||!Ball||!Cone||!Mat||!Lit) return false;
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
            Paint.Add(M);
        }
        Part(Root,Void,{0,0,-283},{12500,12500,15})->SetCastShadow(false);
        Inn=Group({InnX,0,0}); Keep=Group({KeepX,0,0});
        Tavern();Dungeon();ThroneHall();
        Player=Figure(Model,Plum,-1); King=Figure(Model,Wine,-2);
        for(int i=0;i<CastSize;i++)Figures[i]=Figure(Model,Hues[i],i);
        UE_LOG(LogInnB,Display,TEXT("Stage ready | HarborKit + ThirdPersonWalk | %d components"),Actor->GetComponents().Num());
        return true;
    }
    void Pose(FModel& M,FVector At,double Facing,bool bWalk,float Speed=1.f)
    {
        auto* Person=M.Person;
        if (Person->IsHidden()) Person->SetActorHiddenInGame(false);
        Person->SetActorLocationAndRotation(At,FRotator(0,Facing-45.,0));
        auto* Body=Person->GetSkeletalMeshComponent();
        if (bWalk!=M.Walking)
        {
            M.Walking=bWalk; Body->PlayAnimation(bWalk?Walk.Get():Idle.Get(),true);
        }
        Body->GlobalAnimRateScale=Speed;
    }

    void Sync(const FStageFrame& S,ACharacter* Pawn,float Rate)
    {
        const bool InTavern=S.AtBar && !S.Palace;
        Show(Inn,InTavern);
        Show(Keep,!InTavern && !S.Palace);
        Show(Court,S.Palace);
        bool Visible[CastSize]={};
        if (InTavern)
        {
            const bool Walking=Pawn->GetVelocity().SizeSquared2D()>24.;
            Pose(Player,InnPoint(S.Player,2),Walking?Pawn->GetVelocity().Rotation().Yaw-45.:S.Face,Walking,Rate);
            Serve(S,Rate,Visible);
        }
        else if (S.Palace) TendCourt(S,Rate);
        else Battle(S,Rate,Visible);
        if(Player.Person->IsHidden()==InTavern) Player.Person->SetActorHiddenInGame(!InTavern);
        if(King.Person->IsHidden()!=InTavern) King.Person->SetActorHiddenInGame(InTavern);
        for (int i=0;i<CastSize;++i)
            if (!Visible[i] && !Figures[i].Person->IsHidden()) Figures[i].Person->SetActorHiddenInGame(true);
    }
};
}
