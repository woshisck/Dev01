#include "Harbor/YogHarborSubsystem.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Building/YogBuildPlacementComponent.h"
#include "Character/YogBuildPlayerController.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"
#include "Time/YogGameClockSubsystem.h"
#include "UnLua.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace HarborTide
{
    // Harbor's deck is at world Z=0. Its static sea stays in place at -117 cm.
    // The flood layer and foam never enter the pawn, navigation or focus queries.
    constexpr double SurfaceZ[]={-117.,-76.,-12.,-55.};

    AActor* SpawnLayer(UWorld* World,double Height)
    {
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/MI_Water.MI_Water"));
        auto* Foam=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/MI_Foam.MI_Foam"));
        if (!Cube || !Water || !Foam) return nullptr;
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Layer=World->SpawnActor<AActor>(FVector(0,0,Height),FRotator::ZeroRotator,Params);
        if (!Layer) return nullptr;
        Layer->SetActorEnableCollision(false);
        auto* Root=NewObject<USceneComponent>(Layer);
        Layer->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->RegisterComponent();
        Layer->SetActorLocation(FVector(0,0,Height));
        auto Strip=[&](FVector Pos,FVector Size,UMaterialInterface* Material,double Yaw=0.)
        {
            auto* Mesh=NewObject<UStaticMeshComponent>(Layer);
            Mesh->SetupAttachment(Root);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->SetStaticMesh(Cube);
            Mesh->SetMaterial(0,Material);
            Mesh->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),Pos,Size/100.));
            Mesh->RegisterComponent();
        };
        Strip({0,0,-1},{55000,55000,2},Water);
        // Follow the four faces of the pontoon and break up its waterline.
        FRandomStream Stream(1717);
        for (double Side : {-1.,1.})
        {
            Strip({Side*984,150,1},{21,1640,2},Foam);
            Strip({0,150+Side*814,1},{1950,21,2},Foam);
            for (int32 I=-5; I<=5; ++I)
            {
                const double Offset=Stream.FRandRange(48.f,450.f);
                const double Length=Stream.FRandRange(60.f,185.f);
                Strip({Side*(975+Offset),150+160.*I,2},{8,Length,1},Foam,-9);
                Strip({177.*I,150+Side*(805+Offset),2},{Length,8,1},Foam,-9);
            }
        }
        return Layer;
    }

    bool Broadcast(UWorld* World,int32 Stage)
    {
        if (!World->AllowAudioPlayback() || !World->GetAudioDeviceRaw()) return false;
        // Two rising bells, a sustained ship horn, falling bells and the all-clear.
        struct FSignal { float First,Second,Length; };
        constexpr FSignal Signals[]={{659,0,.32f},{392,523,.29f},{147,0,1.12f},{523,392,.32f}};
        const auto& Signal=Signals[Stage];
        constexpr int32 Rate=24000;
        const float SecondAt=Signal.Length+.12f;
        const float Duration=Signal.Length+(Signal.Second>0 ? SecondAt : 0);
        TArray<int16> Pcm;
        Pcm.SetNumUninitialized(FMath::CeilToInt(Rate*Duration));
        for (int32 I=0; I<Pcm.Num(); ++I)
        {
            const float T=static_cast<float>(I)/Rate;
            const float Local=T<SecondAt ? T : T-SecondAt;
            const float Phase=UE_TWO_PI*Local*(T<SecondAt ? Signal.First : Signal.Second);
            const float Envelope=FMath::Clamp(FMath::Min(Local/.024f,(Signal.Length-Local)/.09f),0.f,1.f);
            const float Tone=FMath::Sin(Phase)+.36f*FMath::Sin(Phase*(Stage==2 ? 1.5f : 2.01f));
            Pcm[I]=static_cast<int16>(Envelope*Tone*14000.f);
        }
        auto* Wave=NewObject<USoundWaveProcedural>();
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=1;
        Wave->Duration=Duration;
        Wave->bLooping=false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()),Pcm.Num()*sizeof(int16));
        auto* Audio=UGameplayStatics::SpawnSound2D(World,Wave,.58f);
        if (!Audio) return false;
        // A procedural wave pads underflows with silence until explicitly stopped.
        Audio->StopDelayed(Duration+.08f);
        return true;
    }
}

void UYogHarborSubsystem::ClearDistrict()
{
    for (const auto& P : Places)
    {
        if (P.Actor.IsValid()) P.Actor->Destroy();
    }
    Places.Reset();
    for (const auto& Pair : StaffActors)
    {
        if (Pair.Value.IsValid()) Pair.Value->Destroy();
    }
    StaffActors.Reset();
    StaffGoals.Reset();
    Citizens.Reset();
    CitizenActions.Reset();
    Moving.Reset();
    if (MarkerLayer) MarkerLayer->ClearChildren();
    InteractionList.Reset();
    InteractionRows.Reset();
    if (TideSurface.IsValid()) TideSurface->Destroy();
    TideSurface.Reset();
    if (!bActive) LastWeather=-1;
    for (auto& Part : Preview) if (Part.IsValid()) Part->Destroy();
    Preview.Reset();
    Light.Reset();
}

void UYogHarborSubsystem::AddProp(FYogHarborPlace& P)
{
    FActorSpawnParameters Params;
    Params.ObjectFlags |= RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const bool bBed=P.Id==TEXT("bed");
    const bool bCounter=P.Id==TEXT("shop") || P.Id==TEXT("stall");
    const bool bCylinder=P.Id==TEXT("filter");
    const FVector Size=bBed ? FVector(1.25,.72,.42) : bCounter ? FVector(1.15,.62,.91)
        : bCylinder ? FVector(.6,.6,1.3) : FVector(.78,.73,.8);
    const FVector Pos=P.Center+FVector(0,0,Size.Z*50);
    AStaticMeshActor* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),Pos,FRotator::ZeroRotator,Params);
    if (!Actor) return;
    P.Actor=Actor;
    auto* Mesh=Actor->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,bCylinder ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder") : TEXT("/Engine/BasicShapes/Cube.Cube")));
    Mesh->SetWorldScale3D(Size);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    // Reuse the engine's primitive material. All pieces are transient and share the same
    // actor lifetime and interaction footprint. Decorative parts never block a path.
    const FLinearColor Iron(.055f,.105f,.13f), Timber(.34f,.17f,.07f), Brass(.9f,.48f,.11f);
    const FLinearColor Teal(.045f,.41f,.43f), Red(.73f,.15f,.055f), Linen(.9f,.79f,.55f);
    UMaterialInterface* Palette=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    const auto Tint=[Palette](UStaticMeshComponent* Part,FLinearColor Color)
    {
        if (auto* Material=Part->CreateDynamicMaterialInstance(0,Palette))
        {
            Material->SetVectorParameterValue(TEXT("Color"),Color);
        }
    };
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto Part=[&](FVector Offset,FVector Dimensions,FLinearColor Color,UStaticMesh* Shape=nullptr)
    {
        auto* Component=NewObject<UStaticMeshComponent>(Actor);
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetStaticMesh(Shape ? Shape : Cube);
        Component->SetupAttachment(Mesh);
        Component->RegisterComponent();
        Component->SetWorldLocation(P.Center+Offset);
        Component->SetWorldScale3D(Dimensions/100.);
        Tint(Component,Color);
        return Component;
    };
    Tint(Mesh,bBed || bCounter || P.Id==TEXT("store") ? Timber : Iron);
    if (bBed)
    {
        Part({0,0,46},{128,78,10},Linen);
        Part({16,0,55},{94,79,9},Teal);
        Part({-45,0,58},{29,58,14},Linen);
        Part({-64,0,42},{6,82,83},Timber);
    }
    else if (bCounter)
    {
        const auto Canvas=P.Id==TEXT("shop") ? Red : Teal;
        for (int Sign : {-1,1}) Part({Sign*54.,-24,121},{6,6,113},Brass);
        for (int I=-3; I<=3; ++I)
        {
            const auto Stripe=I%2==0 ? Linen : Canvas;
            Part({I*20.,0,174},{20,90,6},Stripe)->SetWorldRotation(FRotator(0,0,9));
            Part({I*20.,44,157},{20,4,18},Stripe);
        }
        Part({0,0,94},{125,72,8},Linen);
        Part({0,32,57},{90,5,32},Canvas);
        for (int I=-2; I<=2; ++I) Part({I*21.,0,110},{17,25,22},I%2 ? Brass : Teal,Cylinder);
    }
    else if (P.Id==TEXT("filter"))
    {
        for (double Z : {10.,65.,120.}) Part({0,0,Z},{65,65,10},Teal,Cylinder);
        Part({0,0,135},{49,49,14},Linen,Cylinder);
        Part({31,0,68},{7,7,70},Brass,Cylinder);
    }
    else if (P.Id==TEXT("hire"))
    {
        Tint(Mesh,Teal);
        Part({0,0,83},{106,82,8},Timber);
        Part({0,-24,130},{92,10,86},Iron);
        for (int I=-1; I<=1; ++I) Part({I*27.,-18,133},{22,3,36},Linen);
        Part({0,-24,175},{104,18,8},Brass);
    }
    else if (P.Id==TEXT("store") || P.Id==TEXT("dock") || P.Id==TEXT("crate"))
    {
        for (int Sign : {-1,1}) Part({Sign*28.,0,41},{8,78,83},Brass);
        Part({0,0,79},{83,78,7},Timber);
        Part({0,0,43},{82,77,6},Iron);
        if (P.Id==TEXT("dock")) Part({0,0,100},{70,30,37},Teal);
    }
    else
    {
        Part({0,0,82},{94,83,8},Linen);
        Part({0,37,49},{61,4,39},P.Id==TEXT("kitchen") ? Red : Teal);
        if (P.Id==TEXT("kitchen"))
        {
            Part({0,0,104},{54,54,37},Iron,Cylinder);
            Part({0,0,125},{60,60,6},Brass,Cylinder);
            Part({0,0,132},{13,13,11},Iron,Cylinder);
            for (int Sign : {-1,1}) Part({Sign*32.,0,114},{19,11,8},Iron);
        }
        else if (P.Id==TEXT("bench"))
        {
            Part({0,-22,104},{74,18,33},Iron);
            Part({-18,0,111},{42,42,11},Brass,Cylinder)->SetWorldRotation(FRotator(0,0,90));
        }
        else
        {
            Part({0,-22,118},{76,10,70},Teal);
            Part({0,-16,121},{44,5,13},Linen);
            Part({0,-16,121},{13,5,44},Linen);
        }
        const FVector Direction=(P.Spot-P.Center).GetSafeNormal();
        Part(Direction*67+FVector(0,0,1),{22,22,1},Brass,Cylinder);
    }
    if (P.Id==TEXT("bed"))
    {
        Light=NewObject<UPointLightComponent>(Actor);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensity(3200);
        Light->SetAttenuationRadius(820);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
        Light->SetWorldLocation(Pos+FVector(0,150,220));
    }
}

void UYogHarborSubsystem::UpdatePlaces(lua_State* L)
{
    lua_getfield(L,-1,"cell");
    const double Scale=lua_tonumber(L,-1);
    CellSize=FMath::RoundToInt(Scale);
    lua_pop(L,1);
    lua_getfield(L,-1,"places");
    TArray<FYogHarborPlace> Next;
    const int Count=static_cast<int>(lua_rawlen(L,-1));
    bool bChanged=Count!=Places.Num();
    for (int Index=1; Index<=Count; ++Index)
    {
        lua_rawgeti(L,-1,Index);
        auto& P=Next.AddDefaulted_GetRef();
        auto Read=[L](int N)
        {
            lua_rawgeti(L,-1,N);
            const FString Value=UTF8_TO_TCHAR(lua_tostring(L,-1));
            lua_pop(L,1);
            return Value;
        };
        P.Id=Read(1);
        P.Name=Read(2);
        P.Center=Origin+FVector(FCString::Atoi(*Read(3))*Scale,FCString::Atoi(*Read(4))*Scale,0);
        P.Spot=Origin+FVector(FCString::Atoi(*Read(5))*Scale,FCString::Atoi(*Read(6))*Scale,0);
        if (!bChanged)
        {
            const auto& Old=Places[Index-1];
            bChanged=Old.Id!=P.Id || !Old.Center.Equals(P.Center) || !Old.Spot.Equals(P.Spot);
        }
        lua_pop(L,1);
    }
    lua_pop(L,1);
    if (!bChanged) return;
    ClearDistrict();
    Places=MoveTemp(Next);
    Markers->SetVisibility(EVisibility::SelfHitTestInvisible);
    MarkerLayer=SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
    Markers->SetContent(MarkerLayer.ToSharedRef());
    for (auto& P : Places)
    {
        AddProp(P);
        MarkerLayer->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
        [
            SAssignNew(P.Icon,STextBlock)
            .Text(FText::FromString(TEXT("◆")))
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",18))
            .ShadowOffset(FVector2D(1,2)).ShadowColorAndOpacity(FLinearColor::Black)
            .Visibility(EVisibility::Hidden)
        ];
    }
    MarkerLayer->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,80,24,86)
    [
        SAssignNew(InteractionList,SBox).WidthOverride(224).MaxDesiredHeight(350)
        .Visibility(EVisibility::Collapsed)
    ];
    if (bDistrict && !PlayerVisual.IsValid())
    {
        PlayerVisual=SpawnPerson(0,PC->GetPawn()->GetActorLocation(),0);
        if (PlayerVisual.IsValid() && PC->GetCharacter() && PC->GetCharacter()->GetMesh())
        {
            PC->GetCharacter()->GetMesh()->SetVisibility(false,true);
            bPlayerHidden=true;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("[Harbor] %d places around %s"),Places.Num(),*Origin.ToString());
    RefreshFocus();
}

bool UYogHarborSubsystem::CanPlaceHarborCell(int32 X, int32 Y, bool bOperator) const
{
    if (!PC.IsValid() || !PC->GetPawn()) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HarborPlacement));
    // Lua checks other grid occupants, including the proposed rotation, as a group.
    for (const auto& P : Places) if (P.Actor.IsValid()) Query.AddIgnoredActor(P.Actor.Get());
    const APawn* Pawn=PC->GetPawn();
    if (bOperator) Query.AddIgnoredActor(Pawn);
    const FVector Ground=Origin+FVector(X*CellSize,Y*CellSize,0);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Ground+FVector(0,0,35),Ground-FVector(0,0,35),ECC_Visibility,Query)
        || Hit.ImpactNormal.Z<.7f) return false;
    const float Radius=bOperator ? Pawn->GetSimpleCollisionRadius() : 48.f;
    const float Half=bOperator ? Pawn->GetSimpleCollisionHalfHeight() : 72.f;
    return !GetWorld()->OverlapBlockingTestByChannel(Ground+FVector(0,0,Half+4),FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeBox(FVector(Radius,Radius,Half)),Query);
}

bool UYogHarborSubsystem::CanWalkHarborCell(int32 X, int32 Y, int32 ToX, int32 ToY) const
{
    if (!PC.IsValid() || !PC->GetPawn()) return false;
    const FVector Start=Origin+FVector(0,0,PC->GetPawn()->GetSimpleCollisionHalfHeight());
    return ClearPath(Start+FVector(X*CellSize,Y*CellSize,0),Start+FVector(ToX*CellSize,ToY*CellSize,0));
}

ASkeletalMeshActor* UYogHarborSubsystem::SpawnPerson(int32 Id,const FVector& Position,int32 Tint)
{
    auto* Model=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Character/Mesh/SK_Mannequin.SK_Mannequin"));
    if (!Idle) Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Animations/ThirdPersonIdle.ThirdPersonIdle"));
    if (!WalkAnim) WalkAnim=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/FluidNinjaLive/Tutorial/UE_Mannequin_UsageExamples/Animations/ThirdPersonWalk.ThirdPersonWalk"));
    if (!Model || !Idle || !WalkAnim)
    {
        UE_LOG(LogTemp,Error,TEXT("[Harbor] Missing mannequin or locomotion assets"));
        return nullptr;
    }
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Actor=GetWorld()->SpawnActor<ASkeletalMeshActor>(Position,FRotator(0,Id==0 ? -60 : 100,0),Params);
    if (!Actor) return nullptr;
    Actor->SetActorEnableCollision(false);
    auto* Mesh=Actor->GetSkeletalMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetSkeletalMesh(Model);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->PlayAnimation(Idle,true);
    const FLinearColor Colors[]={
        FLinearColor(.94f,.94f,.9f),FLinearColor(.95f,.36f,.1f),FLinearColor(.04f,.64f,.56f),
        FLinearColor(.45f,.31f,.81f),FLinearColor(.9f,.62f,.1f),FLinearColor(.25f,.5f,.85f),
        FLinearColor(.88f,.26f,.3f),FLinearColor(.41f,.7f,.31f)};
    if (auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Building/HarborKit/M_HarborCast.M_HarborCast")))
    {
        if (auto* M=Mesh->CreateDynamicMaterialInstance(0,Mat))
        {
            M->SetVectorParameterValue(TEXT("Color"),Id==0 ? Colors[0] : Colors[1+FMath::Abs(Tint-1)%7]);
            for (int i=1; i<Mesh->GetNumMaterials(); ++i) Mesh->SetMaterial(i,M);
        }
    }
    return Actor;
}

void UYogHarborSubsystem::UpdateStaff(lua_State* L)
{
    if (!MarkerLayer) return;
    StaffGoals.Reset();
    lua_getfield(L,-1,"workers");
    for (int32 I=1; I<=static_cast<int32>(lua_rawlen(L,-1)); ++I)
    {
        lua_rawgeti(L,-1,I);
        const auto Number=[L](int32 Index){
            lua_rawgeti(L,-1,Index);
            int32 N=static_cast<int32>(lua_tointeger(L,-1)); lua_pop(L,1); return N;
        };
        const auto Field=[L](int32 Index){
            lua_rawgeti(L,-1,Index);
            const char* Str=lua_tostring(L,-1);
            FString Result=Str ? UTF8_TO_TCHAR(Str) : TEXT("");
            lua_pop(L,1);
            return Result;
        };
        const int32 Id=Number(1);
        const FVector Pos=Origin+FVector(Number(2)*CellSize,Number(3)*CellSize,1);
        auto& Actor=StaffActors.FindOrAdd(Id);
        auto& Citizen=Citizens.FindOrAdd(Id);
        if (!Actor.IsValid())
        {
            Actor=SpawnPerson(Id,Pos,Number(7));
            Citizen.Actor=Actor;
            Citizen.Center=Pos;
            Citizen.Id=Field(6);
            Citizen.Name=Field(4);
            MarkerLayer->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
            [
                SAssignNew(Citizen.Icon,STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",12))
                .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(FLinearColor::Black)
                .Visibility(EVisibility::Hidden)
            ];
        }
        CitizenActions.Add(Id,Field(8));
        StaffGoals.Add(Id,Pos);
        lua_pop(L,1);
    }
    lua_pop(L,1);
    for (auto It=StaffActors.CreateIterator(); It; ++It)
    {
        if (!StaffGoals.Contains(It.Key()))
        {
            if (It.Value().IsValid()) It.Value()->Destroy();
            if (auto* Person=Citizens.Find(It.Key()))
                if (Person->Icon) MarkerLayer->RemoveSlot(Person->Icon.ToSharedRef());
            Moving.Remove(It.Key());
            Citizens.Remove(It.Key());
            CitizenActions.Remove(It.Key());
            It.RemoveCurrent();
        }
    }
}

bool UYogHarborSubsystem::IsHarborStreet() const
{
    return PC.IsValid() && PC->GetPawn() && PC->GetPawn()->GetActorLocation().Y>=Origin.Y+CellSize*.5;
}

void UYogHarborSubsystem::UpdatePeople(float Dt)
{
    auto Pose=[this,Dt](int32 Id,ASkeletalMeshActor* Person,FVector Pos,FVector Heading)
    {
        if (!Person) return;
        const bool bMoving=Heading.SizeSquared2D()>0.01;
        if (bMoving!=Moving.FindRef(Id))
        {
            Person->GetSkeletalMeshComponent()->PlayAnimation(bMoving ? WalkAnim : Idle,true);
            Moving.Add(Id,bMoving);
        }
        FRotator Yaw=Person->GetActorRotation();
        if (bMoving) Yaw=FMath::RInterpTo(Yaw,FRotator(0,Heading.Rotation().Yaw-90,0),Dt,16);
        Person->SetActorLocationAndRotation(Pos,Yaw);
    };
    const APawn* Pawn=PC->GetPawn();
    Pose(0,PlayerVisual.Get(),Pawn->GetActorLocation()-FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()),Pawn->GetVelocity());
    for (const auto& Pair : StaffGoals)
    {
        if (auto* Person=Cast<ASkeletalMeshActor>(StaffActors.FindRef(Pair.Key).Get()))
        {
            const FVector Before=Person->GetActorLocation();
            FVector Goal=Pair.Value;
            const FVector Player=Pawn->GetActorLocation();
            if (FVector::DistSquared2D(Goal,Player)<75*75)
            {
                const FVector Away=(Goal-Player).GetSafeNormal2D();
                const FVector Side=Away.IsNearlyZero() ? FVector::ForwardVector : Away;
                Goal=FVector(Player.X,Player.Y,Goal.Z)+Side*76;
            }
            const FVector Pos=Clock->IsClockPaused() ? Before : FMath::VInterpConstantTo(Before,Goal,Dt,
                FMath::Min(390.f,CellSize/FMath::Max(.01f,Clock->GetRealSecondsPerGameMinute())));
            Pose(Pair.Key,Person,Pos,Pos-Before);
            Citizens.FindChecked(Pair.Key).Center=Pos;
        }
    }
}

void UYogHarborSubsystem::UpdateConditions(lua_State* L)
{
    // Panel() resets the replay button registry. Rebuild the candidates on return.
    if (InteractionList && (!OpenPage.IsEmpty() || !GamePath.IsEmpty() || bTiming || Game))
    {
        InteractionList->SetVisibility(EVisibility::Collapsed);
        InteractionRows.Reset();
        Prompt->SetText(FText::GetEmpty());
    }
    lua_getfield(L,-1,"conditions");
    const char* Msg=lua_tostring(L,-1);
    const int32 Stage=FMath::Clamp(TidePhase,0,3);
    FString Conditions=Msg ? UTF8_TO_TCHAR(Msg) : TEXT("");
    if (bActive && bDistrict && Stage)
        Conditions=FString::Printf(TEXT("码头广播 · %s    水位距甲板 %.0f 厘米"),*Conditions,-HarborTide::SurfaceZ[Stage]);
    ConditionLabel->SetText(FText::FromString(Conditions));
    lua_pop(L,1);
    lua_getfield(L,-1,"stationStatus");
    StationStatus.Reset();
    if (lua_istable(L,-1))
    {
        lua_pushnil(L);
        while (lua_next(L,-2))
        {
            if (lua_isstring(L,-1)) StationStatus.Add(UTF8_TO_TCHAR(lua_tostring(L,-2)),UTF8_TO_TCHAR(lua_tostring(L,-1)));
            lua_pop(L,1);
        }
    }
    lua_pop(L,1);
    if (!bDistrict || !bActive) return;
    // A clock boundary can arrive after this frame's normal focus tick.
    // Keep the in-world labels and bottom prompt on the same minute as the HUD.
    if (OpenPage.IsEmpty() && GamePath.IsEmpty() && !Game && !bTiming && (bShowingDetail || !Selected.IsEmpty()))
        RefreshFocus();
    auto Flag=[L](const char* Name){lua_getfield(L,-1,Name);bool b=lua_toboolean(L,-1)!=0;lua_pop(L,1);return b;};
    bHasPower=Flag("power");
    lua_getfield(L,-1,"tide"); int32 Tide=static_cast<int32>(lua_tointeger(L,-1)); lua_pop(L,1);
    // Track the actual phase independently from demand severity (relief can
    // lower peak demand to the same value as ebb without changing water level).
    const int32 Weather=(bHasPower ? 0 : 1)+(Tide<<1)+(Flag("raid") ? 8 : 0)+(Flag("conflict") ? 16 : 0)+(Stage<<5);
    if (Weather==LastWeather && (!Stage || TideSurface.IsValid())) return;
    const int32 Previous=LastWeather<0 ? 0 : (LastWeather>>5);
    const double Height=HarborTide::SurfaceZ[Stage];
    if (!Stage)
    {
        if (TideSurface.IsValid()) TideSurface->Destroy();
        TideSurface.Reset();
    }
    else if (!TideSurface.IsValid()) TideSurface=HarborTide::SpawnLayer(GetWorld(),Height);
    else TideSurface->SetActorLocation(FVector(0,0,Height));
    if (Previous!=Stage)
    {
        const bool bPlayed=HarborTide::Broadcast(GetWorld(),Stage);
        UE_LOG(LogTemp,Display,TEXT("[Harbor] Tide phase=%d height=%.0f layer=%d audio=%d"),
            Stage,Height,TideSurface.IsValid() ? 1 : 0,bPlayed ? 1 : 0);
    }
    LastWeather=Weather;
    const FLinearColor Day(1.f,.88f,.72f), Night(.38f,.62f,1.f);
    const FLinearColor Color=(Weather&16) ? FLinearColor(1,.45f,.32f) : (Weather&8) ? FLinearColor(1,.69f,.27f) :
        Stage==2 ? FLinearColor(.25f,1,.73f) : Stage==3 ? FLinearColor(.57f,.9f,.92f) :
        Stage==1 ? FLinearColor(.88f,.74f,.53f) : (bHasPower ? Day : Night);
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        auto* Sun=It->GetLightComponent();
        Sun->SetLightColor(Color);
        Sun->SetIntensity(bHasPower ? 5.f : .72f);
    }
}

void UYogHarborSubsystem::UpdatePreview(lua_State* L)
{
    lua_getfield(L,-1,"preview");
    if (!lua_istable(L,-1))
    {
        for (auto& P : Preview) if (P.IsValid()) P->Destroy();
        Preview.Reset();
        lua_pop(L,1);
        return;
    }
    for (int32 I=0;I<2;++I)
    {
        lua_rawgeti(L,-1,2*I+1);
        lua_rawgeti(L,-2,2*I+2);
        const FVector Pos=Origin+FVector(CellSize*lua_tonumber(L,-2),CellSize*lua_tonumber(L,-1),5);
        lua_pop(L,2);
        if (!Preview.IsValidIndex(I)) Preview.AddDefaulted();
        if (!Preview[I].IsValid())
        {
            FActorSpawnParameters Params; Params.ObjectFlags|=RF_Transient;
            auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Pos,FRotator::ZeroRotator,Params);
            if (!A) continue;
            A->SetActorEnableCollision(false);
            auto* M=A->GetStaticMeshComponent();
            M->SetMobility(EComponentMobility::Movable);
            M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            const float Width=I ? .55f : 1.25f;
            M->SetWorldScale3D(FVector(Width,Width,.035f));
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            if (auto* MI=M->CreateDynamicMaterialInstance(0,Mat))
                MI->SetVectorParameterValue(TEXT("Color"),I ? FLinearColor::Yellow : FLinearColor(.1f,.89f,.86f));
            Preview[I]=A;
        }
        Preview[I]->SetActorLocation(Pos);
    }
    lua_pop(L,1);
}

void UYogHarborSubsystem::RefreshFocus()
{
    if (!PC.IsValid() || !PC->GetPawn()) return;
    const APawn* Pawn=PC->GetPawn();
    const FVector Pos=Pawn->GetActorLocation();
    const float DPI=FMath::Max(.1f,UWidgetLayoutLibrary::GetViewportScale(PC.Get()));
    TArray<FYogHarborPlace*> Near;
    Focus=TEXT("|");
    TArray<FYogHarborPlace*> Targets;
    for (auto& P : Places) Targets.Add(&P);
    for (auto& Pair : Citizens) Targets.Add(&Pair.Value);
    for (auto* TargetPtr : Targets)
    {
        auto& P=*TargetPtr;
        const bool bNpc=P.Id.StartsWith(TEXT("npc"));
        P.Icon->SetVisibility(EVisibility::Hidden);
        if (!P.Actor.IsValid() || P.Actor->IsHidden() || FMath::Abs(Pos.Z-P.Center.Z)>180) continue;
        const bool bClose=FVector::DistSquared2D(Pos,P.Center)<=Range*Range;
        if (!bClose && !bShowingDetail) continue;
        FVector2D Screen;
        const bool bProjected=PC->ProjectWorldLocationToScreen(P.Center+FVector(0,0,bNpc ? 210 : 193),Screen,true);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(HarborFocus),false,Pawn);
        Query.AddIgnoredActor(P.Actor.Get());
        if (GetWorld()->LineTraceTestByChannel(Pos,P.Center+FVector(0,0,70),ECC_Visibility,Query)) continue;
        if (bProjected)
        {
            FString S=StationStatus.FindRef(P.Id);
            if (bNpc && bShowingDetail)
                for (const auto& Citizen : Citizens)
                    if (&Citizen.Value==TargetPtr) { S=CitizenActions.FindRef(Citizen.Key); break; }
            const FString Info=bShowingDetail && !S.IsEmpty() ? TEXT(" · ")+S : TEXT("");
            const bool bOutage=S==TEXT("等待供电") || S==TEXT("停电");
            P.Icon->SetText(FText::FromString(bNpc || bShowingDetail ? TEXT("◆ ")+P.Name+Info :
                bOutage ? TEXT("◆ 断电") : TEXT("◆")));
            P.Icon->SetFont(FCoreStyle::GetDefaultFontStyle("Regular",bNpc || bShowingDetail || bOutage ? 11 : 17));
            P.Icon->SetColorAndOpacity(FLinearColor(.55f,.89f,.95f));
            P.Icon->SetRenderTransform(TOptional<FSlateRenderTransform>(
                FSlateRenderTransform(FVector2f(Screen/DPI-FVector2D(10,12)))));
            P.Icon->SetVisibility(EVisibility::HitTestInvisible);
        }
        if (!bClose) continue;
        Near.Add(&P);
        Focus+=P.Id+TEXT("|");
    }
    Near.StableSort([Pawn,Pos](const FYogHarborPlace& A,const FYogHarborPlace& B)
    {
        const FVector Forward=Pawn->GetActorForwardVector();
        const auto Rank=[&](const FYogHarborPlace& Place)
        {
            return FVector::Dist2D(Pos,Place.Center)-FVector::DotProduct(Forward,(Place.Center-Pos).GetSafeNormal2D())*45;
        };
        return Rank(A)<Rank(B);
    });
    const bool bCanInteract=bActive && OpenPage.IsEmpty() && !Game && GamePath.IsEmpty() && !bTiming
        && !PC->IsGameplayInputBlocked() && !PC->BuildPlacement->IsPlacing();
    if (InteractionList && (Near.Num()<2 || !bCanInteract))
    {
        InteractionList->SetVisibility(EVisibility::Collapsed);
        InteractionRows.Reset();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        Buttons.RemoveAll([](const auto& B){ return B.Key.StartsWith(TEXT("互动 · ")); });
#endif
    }
    if (Near.IsEmpty())
    {
        Selected.Reset();
        FocusLock.Reset();
        Prompt->SetText(FText::GetEmpty());
        return;
    }
    int32 Index=Near.IndexOfByPredicate([this](auto* P){return P->Id==FocusLock;});
    if (Index<0) FocusLock.Reset();
    Index=FMath::Max(0,Index);
    if (bCanInteract && !bBusy)
    {
        const int32 Wheel=(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) ? -1 : 0)
            + (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1 : 0);
        Index=(Index+Near.Num()+Wheel)%Near.Num();
        if (Wheel) FocusLock=Near[Index]->Id;
    }
    Selected=Near[Index]->Id;
    FString Line=TEXT("[E]  【")+Near[Index]->Name+TEXT("】");
    for (int32 I=0; I<Near.Num(); ++I)
    {
        auto& P=*Near[I];
        const FString* State=StationStatus.Find(P.Id);
        const bool bOutage=State && (*State==TEXT("等待供电") || *State==TEXT("停电"));
        P.Icon->SetColorAndOpacity(bOutage ? FLinearColor(1.f,.32f,.12f) :
            I==Index ? FLinearColor(1,.72f,.23f) : FLinearColor(.45f,.96f,1));
    }
    if (Near.Num()>1) Line+=TEXT("    滚轮切换 · 点击右侧互动");
    if (StationStatus.Contains(Selected)) Line+=TEXT("   · ")+StationStatus[Selected];
    Prompt->SetText(FText::FromString(bCanInteract ? Line : FString()));
    if (!InteractionList || Near.Num()<2 || !bCanInteract) return;

    // Keep the row under the pointer stable while the pawn turns, NPCs move
    // or the minute display ticks. Only a changed set of candidates needs new widgets.
    Near.Sort([](const FYogHarborPlace& A,const FYogHarborPlace& B){ return A.Id<B.Id; });
    FString Rows;
    for (const auto* P : Near) Rows+=P->Id+TEXT("|")+P->Name+TEXT("|");
    if (InteractionRows==Rows) return;
    InteractionRows=MoveTemp(Rows);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    Buttons.RemoveAll([](const auto& B){ return B.Key.StartsWith(TEXT("互动 · ")); });
#endif
    const auto Weak=TWeakObjectPtr<UYogHarborSubsystem>(this);
    const auto Choices=SNew(SScrollBox);
    for (const auto* P : Near)
    {
        const FString Id=P->Id;
        TSharedPtr<SButton> Button;
        Choices->AddSlot().Padding(0,2)
        [
            SAssignNew(Button,SButton).IsFocusable(false).ContentPadding(FMargin(10,6))
            .ButtonColorAndOpacity(FLinearColor(.11f,.25f,.3f))
            .OnClicked_Lambda([Weak,Id]()
            {
                if (!Weak.IsValid() || !Weak->PC.IsValid() || !Weak->PC->GetPawn()
                    || !Weak->bActive || Weak->bBusy || !Weak->OpenPage.IsEmpty() || Weak->Game
                    || Weak->bTiming || !Weak->GamePath.IsEmpty() || Weak->PC->IsGameplayInputBlocked()
                    || Weak->PC->BuildPlacement->IsPlacing()) return FReply::Handled();
                Weak->RefreshFocus();
                if (Weak->Focus.Contains(TEXT("|")+Id+TEXT("|")))
                {
                    Weak->FocusLock=Weak->Selected=Id;
                    Weak->Request(TEXT("open"),Id);
                }
                return FReply::Handled();
            })
            [
                SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",13))
                .Text(FText::FromString(TEXT("◆  ")+P->Name))
                .ColorAndOpacity_Lambda([Weak,Id]() -> FSlateColor
                {
                    return Weak.IsValid() && Weak->Selected==Id
                        ? FLinearColor(1.f,.72f,.23f) : FLinearColor(.63f,.95f,.96f);
                })
            ]
        ];
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
        Buttons.Emplace(TEXT("互动 · ")+P->Name,Button);
#endif
    }
    InteractionList->SetContent(
        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.012f,.029f,.041f,.94f)).Padding(8)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(6,3,6,6)
            [
                SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",12))
                .ColorAndOpacity(FLinearColor(.9f,.95f,.95f))
                .Text(FText::FromString(TEXT("附近互动    [E] 选中项")))
            ]
            + SVerticalBox::Slot().FillHeight(1)[Choices]
        ]);
    InteractionList->SetVisibility(EVisibility::SelfHitTestInvisible);
}

bool UYogHarborSubsystem::ClearPath(const FVector& From,const FVector& To) const
{
    const APawn* Pawn=PC->GetPawn();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HarborPath),false,Pawn);
    const float Half=Pawn->GetSimpleCollisionHalfHeight();
    const float Radius=Pawn->GetSimpleCollisionRadius();
    if (GetWorld()->SweepTestByChannel(From,To,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(Radius,FMath::Max(Radius,Half-4.f)),Query)) return false;
    const int Steps=FMath::Max(1,FMath::CeilToInt(FVector::Dist(From,To)/45.0));
    for (int I=1; I<=Steps; ++I)
    {
        const FVector At=FMath::Lerp(From,To,static_cast<double>(I)/Steps);
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,At,At-FVector(0,0,Half+42),ECC_Visibility,Query)
            || Hit.ImpactNormal.Z<.7f || Hit.Distance<Half-42.f) return false;
    }
    return true;
}

void UYogHarborSubsystem::Walk(float DeltaTime)
{
    const auto* Goal=Places.FindByPredicate([this](const auto& P){ return P.Id==Target; });
    APawn* Pawn=PC->GetPawn();
    const FVector From=Pawn->GetActorLocation();
    WalkSeconds+=DeltaTime;
    if (!Goal || !Goal->Actor.IsValid() || WalkSeconds>15)
    {
        Request(TEXT("blocked"));
        return;
    }
    const FVector Lift(0,0,Pawn->GetSimpleCollisionHalfHeight());
    const FVector To=Goal->Spot+Lift;
    auto Stop=[Pawn]()
    {
        if (auto* Character=Cast<ACharacter>(Pawn)) Character->GetCharacterMovement()->StopMovementImmediately();
    };
    if (FVector::Dist2D(From,To)<13 && ClearPath(From,To))
    {
        Stop();
        FocusLock=Target;
        RefreshFocus();
        Request(TEXT("arrived"));
        return;
    }
    // Recheck each leg from the actual capsule. Turning and braking can put the
    // pawn a few cm off the previous path, especially beside a shop awning.
    if (!Path.IsEmpty() && !ClearPath(From,Path[0]))
    {
        Stop();
        Path.Reset();
    }
    if (Path.IsEmpty())
    {
        if (ClearPath(From,To)) Path.Add(To);
        else
        {
            UNavigationPath* Nav=UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),From,To,Pawn);
            if (Nav && Nav->IsValid() && !Nav->IsPartial())
            {
                for (int I=1; I<Nav->PathPoints.Num(); ++I)
                {
                    const FVector Point=Nav->PathPoints[I]+Lift;
                    Path.Add(Point);
                }
                if (!Path.IsEmpty()) Path.Last()=To;
            }
            // BuildTest has no guaranteed navmesh. Flood only connected walkable cells.
            if (Path.IsEmpty())
            {
                constexpr double Step=55;
                const FIntPoint Directions[]={{0,1},{1,0},{0,-1},{-1,0}};
                TArray<FIntPoint> Frontier={FIntPoint::ZeroValue};
                TMap<FIntPoint,FIntPoint> Parent;
                Parent.Add(FIntPoint::ZeroValue,FIntPoint::ZeroValue);
                auto Point=[From](FIntPoint Cell){return From+FVector(Cell.X*Step,Cell.Y*Step,0);};
                for (int32 I=0; I<Frontier.Num() && I<768; ++I)
                {
                    FIntPoint Cell=Frontier[I];
                    if (ClearPath(Point(Cell),To))
                    {
                        Path.Add(To);
                        while (Cell!=FIntPoint::ZeroValue)
                        {
                            Path.Insert(Point(Cell),0);
                            Cell=Parent.FindChecked(Cell);
                        }
                        break;
                    }
                    for (auto Dir : Directions)
                    {
                        const auto Next=Cell+Dir;
                        if (!Parent.Contains(Next) && ClearPath(Point(Cell),Point(Next)))
                        {
                            Parent.Add(Next,Cell);
                            Frontier.Add(Next);
                        }
                    }
                }
            }
        }
    }
    if (Path.IsEmpty() || !ClearPath(From,Path[0]))
    {
        Request(TEXT("blocked"));
        return;
    }
    if (FVector::Dist2D(From,Path[0])<11)
    {
        Stop();
        Path.RemoveAt(0);
        return;
    }
    Pawn->AddMovementInput((Path[0]-From).GetSafeNormal2D());
}
