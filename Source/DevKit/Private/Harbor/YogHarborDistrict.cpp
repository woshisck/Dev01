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
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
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
    const FVector ToRoom(0,-6000,0);

    bool StreetPlace(const FString& Id)
    {
        return Id==TEXT("shop") || Id==TEXT("hire") || Id==TEXT("dock") ||
               Id==TEXT("neighbor") || Id==TEXT("returnDoor") || Id==TEXT("sideStall") || Id==TEXT("rod");
    }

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
        constexpr FSignal Signals[]={{659,0,.32f},{392,523,.29f},{147,0,1.12f},{523,392,.32f},
            {587,880,.24f},{294,220,.62f}};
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
            const float Tone=FMath::Sin(Phase)+.36f*FMath::Sin(Phase*(Stage==2 || Stage==5 ? 1.5f : 2.01f));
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

    UAudioComponent* Knock(UWorld* World,const FVector& At)
    {
        if (!World->AllowAudioPlayback() || !World->GetAudioDeviceRaw()) return nullptr;
        // A knuckle impact followed by the short, damped modes of the shutter board.
        // Both strikes share one buffer, so time dilation and frame rate cannot split them.
        constexpr int32 Rate=24000;
        constexpr float Duration=.86f;
        TArray<int16> Samples;
        Samples.SetNumZeroed(FMath::CeilToInt(Rate*Duration));
        FRandomStream Grain(4027);
        for (int32 Strike=0;Strike<2;++Strike)
        {
            const int32 Start=Strike==0 ? 1200 : 9480;
            const float Pitch=Strike==0 ? 1.f : .93f;
            for (int32 I=0;I<Rate/3;++I)
            {
                const float T=float(I)/Rate, Phase=UE_TWO_PI*T*Pitch;
                const float Attack=Grain.FRandRange(-.28f,.28f)*FMath::Exp(-340.f*T);
                const float Board=(.58f*FMath::Sin(188*Phase)+.24f*FMath::Sin(325*Phase))*FMath::Exp(-23.f*T)
                    +.22f*FMath::Sin(684*Phase)*FMath::Exp(-45.f*T);
                Samples[Start+I]=static_cast<int16>((Attack+Board)*(Strike==0 ? 21600.f : 24000.f));
            }
        }
        auto* Sound=NewObject<USoundWaveProcedural>();
        Sound->SetSampleRate(Rate);
        Sound->NumChannels=1;
        Sound->Duration=Duration;
        Sound->bLooping=false;
        Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        auto* Spatial=NewObject<USoundAttenuation>(Sound);
        Spatial->Attenuation.bSpatialize=true;
        Spatial->Attenuation.bAttenuate=true;
        // The overhead camera, and hence the listener, can be several metres above the deck.
        Spatial->Attenuation.AttenuationShapeExtents=FVector(2600.f,0,0);
        Spatial->Attenuation.FalloffDistance=1000.f;
        auto* Audio=UGameplayStatics::SpawnSoundAtLocation(World,Sound,At,FRotator::ZeroRotator,1.f,1.f,0.f,Spatial);
        if (Audio) Audio->StopDelayed(Duration+.06f);
        return Audio;
    }

    UAudioComponent* Morning(UWorld* World)
    {
        constexpr int32 Rate=22050;
        constexpr int32 BytesPerSecond=Rate*sizeof(int16);
        TArray<uint8> Speech;
        const FString File=FPaths::ProjectContentDir()/TEXT("Script/Harbor/Audio/Morning.pcm");
        if (!FFileHelper::LoadFileToArray(Speech,*File) || Speech.IsEmpty() || Speech.Num()%sizeof(int16))
        {
            UE_LOG(LogTemp,Warning,TEXT("[Harbor] Morning radio loaded=0 audio=0 invalid PCM %s"),*File);
            return nullptr;
        }
        if (!World->AllowAudioPlayback() || !World->GetAudioDeviceRaw())
        {
            UE_LOG(LogTemp,Display,TEXT("[Harbor] Morning radio loaded=1 audio=0 no audio device bytes=%d"),Speech.Num());
            return nullptr;
        }
        // A small lead-in leaves the two station bells clear. Both the silence
        // and speech live on the same stoppable component, without a timer.
        Speech.InsertZeroed(0,(Rate*7/10)*sizeof(int16));
        auto* Voice=NewObject<USoundWaveProcedural>();
        Voice->SetSampleRate(Rate);
        Voice->NumChannels=1;
        Voice->Duration=static_cast<float>(Speech.Num())/BytesPerSecond;
        Voice->bLooping=false;
        Voice->QueueAudio(Speech.GetData(),Speech.Num());
        auto* Audio=UGameplayStatics::SpawnSound2D(World,Voice,1.f);
        if (Audio) Audio->StopDelayed(Voice->Duration+.08f);
        UE_LOG(LogTemp,Display,TEXT("[Harbor] Morning radio loaded=1 audio=%d rate=%d duration=%.2fs"),
            Audio ? 1 : 0,Rate,Voice->Duration);
        return Audio;
    }
}

FVector UYogHarborSubsystem::DockOrigin() const
{
    return bOpeningScene ? Origin-HarborTide::ToRoom : Origin;
}

void UYogHarborSubsystem::ClearDistrict()
{
    if (MorningRadio.IsValid()) MorningRadio->Stop();
    MorningRadio.Reset();
    if (WindowKnocks.IsValid()) WindowKnocks->Stop();
    WindowKnocks.Reset();
    bKnockRequested=false;
    if (bOpeningScene) SetHoldMatte(false);
    OpeningHighlights.Reset();
    LayoutModels.Reset();
    WindowParcel.Reset();
    if (OpeningSet.IsValid()) OpeningSet->Destroy();
    if (WindowVisitor.IsValid()) WindowVisitor->Destroy();
    OpeningSet.Reset();
    WindowVisitor.Reset();
    WindowStock.Reset();
    if (!bActive)
    {
        // A return to the main menu removes the temporary cabin floor. Keep
        // the pawn over the persistent pier until a new session is chosen.
        if (bOpeningScene && PC.IsValid() && PC->GetPawn())
        {
            APawn* Pawn=PC->GetPawn();
            Pawn->SetActorLocation(DockOrigin()+FVector(0,0,Pawn->GetSimpleCollisionHalfHeight()+2),
                false,nullptr,ETeleportType::TeleportPhysics);
        }
        if (PC.IsValid() && PC->GetPawn())
            if (auto* Arm=PC->GetPawn()->FindComponentByClass<USpringArmComponent>())
            {
                Arm->TargetOffset=FVector::ZeroVector;
                Arm->TargetArmLength=1900.f;
                Arm->SetRelativeRotation(FRotator(-48,-45,0));
            }
        Origin=DockOrigin();
        OpeningSignal=0;
        bOnStreet=bOpeningScene=false;
    }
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
    const bool bCounter=P.Id==TEXT("shop") || P.Id==TEXT("stall") || P.Id==TEXT("sideStall");
    const bool bCylinder=P.Id==TEXT("filter");
    const bool bGate=P.Id==TEXT("door") || P.Id==TEXT("returnDoor") || P.Id==TEXT("neighbor");
    const FVector Size=bGate ? FVector(1.32,.44,2.1) :
        bOpeningScene && P.Id==TEXT("stall") ? FVector(.68,1.39,.98) :
        bOpeningScene && (P.Id==TEXT("kitchen") || P.Id==TEXT("repair")) ? FVector(1.36,.8,.9) :
        bOpeningScene && P.Id==TEXT("rod") ? FVector(1.18,.57,.91) :
        bBed ? FVector(1.25,.72,.42) : bCounter ? FVector(1.15,.62,.91)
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
    const bool bMovable=P.Id==TEXT("kitchen") || P.Id==TEXT("filter") || P.Id==TEXT("bench") || P.Id==TEXT("crate");
    if (bOpeningScene && bMovable)
        Actor->SetActorRotation(FRotator(0,(P.Spot-P.Center).Rotation().Yaw-90.,0));
    if (bOpeningScene && (bGate || bBed || P.Id==TEXT("store") || bMovable || P.Id==TEXT("rod") || P.Id==TEXT("shelf") || P.Id==TEXT("table") || P.Id==TEXT("repair") || P.Id==TEXT("stall")))
    {
        // Detailed furniture is on OpeningSet. Only this simple footprint participates in interaction sweeps.
        Mesh->SetVisibility(false);
        Mesh->SetCastShadow(false);
        if (bBed)
        {
            Light=NewObject<UPointLightComponent>(Actor);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetCastShadows(false);
            Light->SetSourceRadius(23.f);
            Light->RegisterComponent();
        }
        return;
    }
    // Reuse the engine's primitive material. All pieces are transient and share the same
    // actor lifetime and interaction footprint. Decorative parts never block a path.
    const FLinearColor Iron(.054f,.075f,.081f), Timber(.24f,.128f,.058f), Brass(.58f,.326f,.107f);
    const FLinearColor Teal(.064f,.212f,.202f), Red(.403f,.087f,.044f), Linen(.641f,.579f,.443f);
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
    lua_getfield(L,-1,"opening");
    const bool bOpening=lua_toboolean(L,-1)!=0;
    lua_pop(L,1);
    const FVector Pier=DockOrigin();
    const FVector Room=bOpening ? Pier+HarborTide::ToRoom : Pier;
    lua_getfield(L,-1,"cell");
    const double Scale=lua_tonumber(L,-1);
    CellSize=FMath::RoundToInt(Scale);
    lua_pop(L,1);
    lua_getfield(L,-1,"places");
    TArray<FYogHarborPlace> Next;
    const int Count=static_cast<int>(lua_rawlen(L,-1));
    bool bChanged=Count!=Places.Num() || bOpening!=bOpeningScene;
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
        const FVector Base=HarborTide::StreetPlace(P.Id) ? Pier : Room;
        P.Center=Base+FVector(FCString::Atoi(*Read(3))*Scale,FCString::Atoi(*Read(4))*Scale,0);
        P.Spot=Base+FVector(FCString::Atoi(*Read(5))*Scale,FCString::Atoi(*Read(6))*Scale,0);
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
    Origin=Room;
    bOpeningScene=bOpening;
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
    const FVector Ground=(Y>=2 ? DockOrigin() : Origin)+FVector(X*CellSize,Y*CellSize,0);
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
    if (bOpeningScene && (Y>=2)!=(ToY>=2)) return false;
    const FVector Start=(Y>=2 ? DockOrigin() : Origin)+FVector(0,0,PC->GetPawn()->GetSimpleCollisionHalfHeight());
    return ClearPath(Start+FVector(X*CellSize,Y*CellSize,0),Start+FVector(ToX*CellSize,ToY*CellSize,0));
}

namespace HarborWardrobe
{
    // Keep animation, sockets and the pose-copy source running without drawing
    // the rigid grey mannequin through the softer clothing at flexed joints.
    static void AnimateOnly(USkinnedMeshComponent* Rig)
    {
        Rig->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Rig->SetRenderInMainPass(false);
        Rig->SetRenderInDepthPass(false);
        Rig->SetCastShadow(false);
    }

    // Attach in the model's bind pose. The skeletal animation then carries each
    // garment, including when the seat or the window reach takes over the pose.
    void BindPose(AActor* Owner,USkinnedMeshComponent* Target)
    {
        TInlineComponentArray<UStaticMeshComponent*> Pieces(Owner);
        if (!Pieces.IsEmpty()) AnimateOnly(Target);
        for (auto* Piece : Pieces)
        {
            if (Piece->GetAttachParent()!=Target && !Piece->GetAttachSocketName().IsNone())
                Piece->AttachToComponent(Target,FAttachmentTransformRules::KeepRelativeTransform,Piece->GetAttachSocketName());
        }
    }

    static void Outfit(ASkeletalMeshActor* Person,USkeletalMesh* Model,int32 Id,int32 Tint)
    {
        auto* Body=Person->GetSkeletalMeshComponent();
        auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        if (!Cloth || !Ball || !Box || !Round) return;
        const FReferenceSkeleton& Skeleton=Model->GetRefSkeleton();
        // Retain the original mesh if a replacement skeleton lacks an essential joint.
        for (const TCHAR* Bone : {TEXT("head"),TEXT("neck_01"),TEXT("spine_03"),TEXT("spine_01"),TEXT("pelvis"),
             TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),
             TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r")})
            if (Skeleton.FindBoneIndex(FName(Bone))==INDEX_NONE) return;
        auto Bind=Skeleton.GetRefBonePose();
        for (int32 Index=1; Index<Bind.Num(); ++Index)
        {
            const int32 Parent=Skeleton.GetParentIndex(Index);
            if (Parent!=INDEX_NONE) Bind[Index]*=Bind[Parent];
        }
        auto Color=[Cloth,Person](FLinearColor Value)
        {
            auto* Instance=UMaterialInstanceDynamic::Create(Cloth,Person);
            Instance->SetVectorParameterValue(TEXT("Color"),Value);
            return Instance;
        };
        const bool bOwner=Id==0;
        const int32 Style=FMath::Abs(Tint)%6;
        const FLinearColor Oilskins[]={
            {.055f,.185f,.184f},{.365f,.127f,.042f},{.118f,.18f,.104f},
            {.095f,.139f,.215f},{.32f,.204f,.066f},{.216f,.073f,.059f}};
        auto* Coat=Color(bOwner ? FLinearColor(.075f,.128f,.162f) : Oilskins[Style]);
        auto* Trim=Color(bOwner ? FLinearColor(.41f,.29f,.168f) : FLinearColor(.51f,.393f,.228f));
        auto* Canvas=Color(bOwner ? FLinearColor(.227f,.199f,.158f) : FLinearColor(.089f,.125f,.128f));
        auto* Skin=Color(Style%2 ? FLinearColor(.421f,.204f,.106f) : FLinearColor(.63f,.334f,.199f));
        auto* Denim=Color(FLinearColor(.041f,.068f,.079f));
        auto* Hide=Color(FLinearColor(.12f,.056f,.03f));
        auto* Hair=Color(FLinearColor(.037f,.025f,.017f));
        auto Part=[&](FName Bone,UStaticMesh* Shape,UMaterialInterface* Material,FVector Offset,FVector Size,
                       FRotator Angle=FRotator::ZeroRotator)
        {
            const int32 Index=Skeleton.FindBoneIndex(Bone);
            if (Index==INDEX_NONE) return;
            const auto& Joint=Bind[Index];
            auto* Piece=NewObject<UStaticMeshComponent>(Person);
            Piece->SetupAttachment(Body,Bone);
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetStaticMesh(Shape);
            Piece->SetMaterial(0,Material);
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetCastShadow(Size.GetMin()>4.);
            Piece->SetRelativeTransform(FTransform(Angle,Joint.GetLocation()+Offset,Size/100.).GetRelativeTransform(Joint));
            Piece->RegisterComponent();
        };
        auto Link=[&](FName From,FName To,UMaterialInterface* Fabric,double Width,double Depth)
        {
            const FVector Delta=Bind[Skeleton.FindBoneIndex(To)].GetLocation()-Bind[Skeleton.FindBoneIndex(From)].GetLocation();
            const FRotator Axis=FRotationMatrix::MakeFromZ(Delta).Rotator();
            // A continuous centre and rounded seam at the pivot keep the limb
            // connected when the seated or serving pose bends it past 90 degrees.
            Part(From,Round,Fabric,Delta*.5,{Width*.86,Depth*.86,Delta.Size()+1.},Axis);
            Part(From,Ball,Fabric,Delta*.33,{Width,Depth,Delta.Size()+Width*.91},Axis);
        };
        const FName Head(TEXT("head")), Chest(TEXT("spine_03")), Waist(TEXT("spine_01"));
        Link(TEXT("neck_01"),Head,Skin,14,14);
        Part(TEXT("neck_01"),Ball,Coat,{0,0,-4},{27,25,21});
        Part(TEXT("pelvis"),Ball,Denim,{0,0,0},{38,31,30});
        // Wool watch cap or peaked work cap. The folded brim sits above the brows.
        Part(Head,Ball,Skin,{0,1.7,9.3},{20.6,23.8,25.5});
        Part(Head,Ball,Hair,{0,-3.4,11.3},{21.2,17.2,23.8});
        Part(Head,Ball,Skin,{0,13,7.8},{3.6,4.1,5.6});
        auto* Hat=bOwner ? Trim : Coat;
        Part(Head,Ball,Hat,{0,-.5,17.7},{23.3,26.6,16.8});
        Part(Head,Round,Hat,{0,0,15.3},{24.1,27.2,5.4},FRotator(0,0,6));
        if (!bOwner && Style%2) Part(Head,Ball,Hide,{0,10,14},{23,18,2.1});
        Part(Head,Ball,Hair,{-4.6,12.1,10.4},{2.4,1.6,1.4});
        Part(Head,Ball,Hair,{4.6,12.1,10.4},{2.4,1.6,1.4});

        // Overlapping jacket, belt, canvas bib, turned sleeves and sea boots.
        Part(Chest,Ball,Coat,{0,0,-1},{49,36,44});
        Part(Chest,Ball,Coat,{0,-2,7},{54,32,28});
        Part(Waist,Round,Coat,{0,0,3},{39,32,27});
        Part(Waist,Round,Hide,{0,.2,-5.5},{40.5,33.5,6.2});
        Part(Waist,Box,Trim,{0,17,-5.5},{7,2.3,5});
        Part(Chest,Round,bOwner ? Trim : Canvas,{0,0,13},{30,28,8},FRotator(0,0,9));
        if (bOwner)
        {
            Part(Chest,Box,Canvas,{0,17.8,-6},{25,3.7,29},FRotator(0,0,5));
            Part(Waist,Box,Canvas,{0,17,-4},{30,4,16},FRotator(0,0,4));
            Part(Waist,Box,Hide,{0,19,-4},{19,2,9});
        }
        for (double Sign : {-1.,1.})
        {
            const bool bLeft=Sign<0;
            const FName Arm(bLeft ? TEXT("upperarm_l") : TEXT("upperarm_r"));
            const FName Elbow(bLeft ? TEXT("lowerarm_l") : TEXT("lowerarm_r"));
            const FName Hand(bLeft ? TEXT("hand_l") : TEXT("hand_r"));
            Part(Head,Ball,Skin,{Sign*9.5,1,8},{4,5,7});
            Link(Arm,Elbow,Coat,17,17);
            Link(Elbow,Hand,Skin,12.6,12.6);
            const FVector ReachDirection=(Bind[Skeleton.FindBoneIndex(Hand)].GetLocation()
                -Bind[Skeleton.FindBoneIndex(Elbow)].GetLocation()).GetSafeNormal();
            const FRotator Palm=FRotationMatrix::MakeFromZ(ReachDirection).Rotator();
            Part(Hand,Ball,Hide,ReachDirection*6.,{10.2,11.,19.},Palm);
            Part(Hand,Round,Hide,ReachDirection*(-1.),{11.5,11.5,6.4},Palm);
            Part(Hand,Ball,Hide,ReachDirection*5.+FVector(0,4,0),{5,6,10},Palm);
            const int32 ShoulderIndex=Skeleton.FindBoneIndex(Arm),ElbowIndex=Skeleton.FindBoneIndex(Elbow);
            if (ShoulderIndex!=INDEX_NONE && ElbowIndex!=INDEX_NONE)
            {
                const FVector Delta=Bind[ElbowIndex].GetLocation()-Bind[ShoulderIndex].GetLocation();
                const FRotator Axis=FRotationMatrix::MakeFromZ(Delta).Rotator();
                Part(Arm,Round,Canvas,Delta*.86,{16.,16.,6.},Axis);
            }
            if (bOwner)
            {
                Part(Chest,Ball,Canvas,{Sign*11.,0,9},{4.6,37.,22.});
                Part(Chest,Box,Canvas,{Sign*8.,-17.,1.},{4,3,30},FRotator(21.*Sign,0,0));
            }
            Part(Waist,Box,Hide,{Sign*17.,-1,-5},{10,14,14});
            const FName Calf(bLeft ? TEXT("calf_l") : TEXT("calf_r"));
            const FName Foot(bLeft ? TEXT("foot_l") : TEXT("foot_r"));
            const FName Hip(bLeft ? TEXT("thigh_l") : TEXT("thigh_r"));
            Link(Hip,Calf,Denim,19.7,20.5);
            Link(Calf,Foot,Denim,15.1,15.3);
            Part(Calf,Ball,Denim,{0,0,0},{16.,17.,16.});
            const int32 Ankle=Skeleton.FindBoneIndex(Foot), Knee=Skeleton.FindBoneIndex(Calf);
            if (Ankle!=INDEX_NONE && Knee!=INDEX_NONE)
            {
                const FVector Delta=Bind[Ankle].GetLocation()-Bind[Knee].GetLocation();
                const FRotator Axis=FRotationMatrix::MakeFromZ(Delta).Rotator();
                Part(Calf,Round,Hide,Delta*.76,{15.,16.,Delta.Size()*.55},Axis);
                Part(Calf,Round,Hair,Delta*.5,{16.,17.,4},Axis);
                Part(Foot,Ball,Hide,{0,6.,-5.5},{16.,32.,16.});
                Part(Foot,Ball,Hair,{0,6.,-11.},{16.,32.,6.});
            }
        }
        AnimateOnly(Body);
    }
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
            M->SetVectorParameterValue(TEXT("Color"),bOpeningScene ? FLinearColor(.033f,.054f,.077f) : (Id==0 ? Colors[0] : Colors[1+FMath::Abs(Tint-1)%7]));
            for (int i=1; i<Mesh->GetNumMaterials(); ++i) Mesh->SetMaterial(i,M);
        }
    }
    if (bOpeningScene) HarborWardrobe::Outfit(Actor,Model,Id,Tint);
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
        const FVector Pos=(Id<0 ? DockOrigin() : Origin)+FVector(Number(2)*CellSize,Number(3)*CellSize,1);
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
        if (Actor.IsValid())
        {
            if (FVector::DistSquared2D(Actor->GetActorLocation(),Pos)>3000.*3000.)
            {
                Actor->SetActorLocation(Pos);
                Citizen.Center=Pos;
            }
            Actor->SetActorHiddenInGame(bOpeningScene && ((Id<0)!=bOnStreet));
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
    if (bOpeningScene) return bOnStreet;
    return PC.IsValid() && PC->GetPawn() && PC->GetPawn()->GetActorLocation().Y>=Origin.Y+CellSize*.5;
}

void UYogHarborSubsystem::UpdatePeople(float Dt)
{
    if (bOpeningScene && Shutter.IsValid())
    {
        ShutterAngle=FMath::FInterpConstantTo(ShutterAngle,bRaised ? 93.f : 0.f,Dt,196.f);
        Shutter->SetRelativeRotation(FRotator(ShutterAngle,0,0));
    }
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
    const FVector Feet=Pawn->GetActorLocation()-FVector(0,0,Pawn->GetSimpleCollisionHalfHeight());
    Pose(0,PlayerVisual.Get(),Feet,Pawn->GetVelocity());
    if (bOpeningScene && PlayerVisual.IsValid())
    {
        const bool Sitting=bSeated || OpenPage==TEXT("broadcast");
        SitAmount=Sitting ? 1.f : FMath::Max(0.f,SitAmount-Dt*2.8f);
        if (auto* Arm=Pawn->FindComponentByClass<USpringArmComponent>())
        {
            const bool bLayout=OpenPage==TEXT("layout");
            const bool bIntro=OpenPage==TEXT("broadcast");
            // Establish the living space from bunk height. Restore the overhead
            // view for grid picking and the original street camera outdoors.
            const bool bBunk=bSeated && !bIntro && !bOnStreet && !bLayout;
            const float Length=bOnStreet ? 1900.f : bLayout ? 2060.f : bIntro ? 2060.f : bBunk ? 1145.f : 1480.f;
            const float Pitch=bOnStreet ? -48.f : bLayout ? -42.f : bBunk ? -27.f : -37.f;
            const FRotator View(Pitch,-45,0);
            Arm->SetRelativeRotation(bLayout ? View : FMath::RInterpTo(Arm->GetComponentRotation(),View,Dt,5.f));
            const auto Center=Origin+FVector(-82.5,-82.5,95)-Pawn->GetActorLocation();
            const FVector Aim=bOnStreet ? FVector::ZeroVector : bLayout ? Center+FVector(143,143,0)
                : bBunk ? Center+FVector(-24,-132,0) : Center*.54;
            Arm->TargetArmLength=bLayout ? Length : FMath::FInterpTo(Arm->TargetArmLength,Length,Dt,4.f);
            Arm->TargetOffset=bLayout ? Aim : FMath::VInterpTo(Arm->TargetOffset,Aim,Dt,7.f);
        }
        auto* Base=PlayerVisual->GetSkeletalMeshComponent();
        const auto* Bed=Places.FindByPredicate([](const FYogHarborPlace& P){return P.Id==TEXT("bed");});
        if (SitAmount>0 && Bed)
        {
            if (!SeatBody.IsValid())
            {
                auto* Seat=NewObject<UPoseableMeshComponent>(PlayerVisual.Get());
                Seat->SetSkinnedAssetAndUpdate(Base->GetSkinnedAsset());
                Seat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                for (int32 MatIndex=0; MatIndex<Base->GetNumMaterials(); ++MatIndex) Seat->SetMaterial(MatIndex,Base->GetMaterial(MatIndex));
                Seat->RegisterComponent();
                SeatBody=Seat;
            }
            auto* Seat=SeatBody.Get();
            if (Base->IsVisible()) HarborWardrobe::BindPose(PlayerVisual.Get(),Seat);
            Base->SetVisibility(false);
            Seat->SetVisibility(true);
            const FVector Dir=(Bed->Spot-Bed->Center).GetSafeNormal2D();
            const FVector Position=Bed->Center+Dir*30.-FVector(0,0,31);
            Seat->SetWorldLocationAndRotation(FMath::Lerp(Feet,Position,SitAmount),FRotator(0,Dir.Rotation().Yaw-90.,0));
            Seat->CopyPoseFromSkeletalComponent(Base);
            for (const FName Bone : { FName("thigh_l"),FName("thigh_r"),FName("calf_l"),FName("calf_r") })
            {
                const bool Thigh=Bone==FName("thigh_l") || Bone==FName("thigh_r");
                auto T=Seat->GetBoneTransformByName(Bone,EBoneSpaces::ComponentSpace);
                T.SetRotation(FQuat(FVector::ForwardVector,FMath::DegreesToRadians((Thigh ? 83.f : -86.f)*SitAmount))*T.GetRotation());
                Seat->SetBoneTransformByName(Bone,T,EBoneSpaces::ComponentSpace);
            }
        }
        else if (SeatBody.IsValid())
        {
            if (SeatBody->IsVisible()) HarborWardrobe::BindPose(PlayerVisual.Get(),Base);
            SeatBody->SetVisibility(false);
            Base->SetVisibility(true);
        }
    }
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
    const int32 Cue=!bOpeningScene ? 0 : Flag("alarm") ? 5 : OpenPage==TEXT("broadcast") ? 4 : 0;
    if (Cue!=4 && MorningRadio.IsValid())
    {
        MorningRadio->Stop();
        MorningRadio.Reset();
        UE_LOG(LogTemp,Display,TEXT("[Harbor] Morning radio stopped on exit"));
    }
    if (Cue && Cue!=OpeningSignal) HarborTide::Broadcast(GetWorld(),Cue);
    if (Cue==4 && Cue!=OpeningSignal) MorningRadio=HarborTide::Morning(GetWorld());
    OpeningSignal=Cue;
    const bool bKnock=bOpeningScene && Flag("knock");
    if (bKnock && !bKnockRequested && Shutter.IsValid())
    {
        const FVector SoundAt=Shutter->GetComponentTransform().TransformPosition(FVector(-6,0,-65));
        const auto* Neighbor=bOnStreet ? Places.FindByPredicate([](const FYogHarborPlace& P){return P.Id==TEXT("neighbor");}) : nullptr;
        WindowKnocks=HarborTide::Knock(GetWorld(),Neighbor ? Neighbor->Center+FVector(0,0,104) : SoundAt);
        UE_LOG(LogTemp,Display,TEXT("[Harbor] Window knocks strikes=2 audio=%d location=%s"),
            WindowKnocks.IsValid() ? 1 : 0,*SoundAt.ToString());
    }
    bKnockRequested=bKnock;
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
    const FLinearColor Day=bOpeningScene ? FLinearColor(.72f,.82f,1.f) : FLinearColor(1.f,.88f,.72f), Night(.38f,.62f,1.f);
    const FLinearColor Color=(Weather&16) ? FLinearColor(1,.45f,.32f) : (Weather&8) ? FLinearColor(1,.69f,.27f) :
        Stage==2 ? FLinearColor(.25f,1,.73f) : Stage==3 ? FLinearColor(.57f,.9f,.92f) :
        Stage==1 ? FLinearColor(.88f,.74f,.53f) : (bHasPower ? Day : Night);
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        auto* Sun=It->GetLightComponent();
        Sun->SetLightColor(Color);
        Sun->SetIntensity(bHasPower ? (bOpeningScene ? 1.32f : 5.f) : (bOpeningScene ? .4f : .72f));
    }
}

void UYogHarborSubsystem::UpdatePreview(lua_State* L)
{
    lua_getfield(L,-1,"preview");
    const bool bLayout=OpenPage==TEXT("layout");
    const bool bHasPreview=bLayout && lua_istable(L,-1);
    const double D=CellSize;
    auto Number=[L](int32 I){lua_rawgeti(L,-1,I);const double V=lua_tonumber(L,-1);lua_pop(L,1);return V;};
    FVector A=FVector::ZeroVector,B=FVector::ZeroVector;
    bool bLegal=false;
    FString Candidate;
    if (bHasPreview)
    {
        A=FVector(Number(1)*D,Number(2)*D,6);
        B=FVector(Number(3)*D,Number(4)*D,6);
        lua_rawgeti(L,-1,5);
        bLegal=lua_isnil(L,-1) || lua_toboolean(L,-1)!=0;
        lua_rawgeti(L,-2,6);
        if (bLegal && lua_isstring(L,-1)) Candidate=UTF8_TO_TCHAR(lua_tostring(L,-1));
        lua_pop(L,2);
    }
    // The station actor and its interaction footprint stay put until Lua
    // commits the move. Cancel, blocked cells and closing B restore the mesh.
    for (const auto& Pair : LayoutModels)
    {
        auto* Model=Pair.Value.Get();
        if (!Model) continue;
        const auto* Placed=Places.FindByPredicate([&](const FYogHarborPlace& P){return P.Id==Pair.Key;});
        const bool bMove=Pair.Key==Candidate;
        if (!Placed && Model->IsVisible()!=bMove) Model->SetVisibility(bMove,true);
        if (!bMove && !Placed) continue;
        const FVector Local=bMove ? A : Placed->Center-Origin;
        const FVector Facing=bMove ? B-A : Placed->Spot-Placed->Center;
        Model->SetRelativeLocationAndRotation(Local,FRotator(0,Facing.Rotation().Yaw-90.,0));
    }
    if (!bLayout)
    {
        for (auto& P : Preview) if (P.IsValid()) P->Destroy();
        Preview.Reset();
        lua_pop(L,1);
        return;
    }
    int32 Used=0;
    auto Draw=[&](FVector Offset,FVector Size,FLinearColor Tint,double Angle=0)
    {
        const int32 Index=Used++;
        if (!Preview.IsValidIndex(Index)) Preview.AddDefaulted();
        if (!Preview[Index].IsValid())
        {
            FActorSpawnParameters Params; Params.ObjectFlags|=RF_Transient;
            auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Origin+Offset,FRotator::ZeroRotator,Params);
            if (!A) return;
            A->SetActorEnableCollision(false);
            auto* Mesh=A->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCastShadow(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
            Mesh->CreateDynamicMaterialInstance(0,Base);
            Preview[Index]=A;
        }
        auto* Actor=CastChecked<AStaticMeshActor>(Preview[Index].Get());
        Actor->SetActorHiddenInGame(false);
        Actor->SetActorTransform(FTransform(FRotator(0,Angle,0),Origin+Offset,Size/100.));
        if (auto* Mat=Cast<UMaterialInstanceDynamic>(Actor->GetStaticMeshComponent()->GetMaterial(0)))
            Mat->SetVectorParameterValue(TEXT("Color"),Tint);
    };
    const FLinearColor Line(.107f,.218f,.227f);
    for(int I=-3;I<=3;++I) Draw({(I-.5)*D,-.5*D,4},{1.6,D*4,1},Line);
    for(int I=-2;I<=2;++I) Draw({-.5*D,(I-.5)*D,4},{D*6,1.6,1},Line);
    if (bHasPreview)
    {
        const FLinearColor Accent=bLegal ? FLinearColor(.063f,.98f,.62f) : FLinearColor(1.7f,.066f,.034f);
        const FLinearColor Handle(.98f,.59f,.16f);
        const double Width=D*.455;
        Draw(A,{D*.89,D*.89,1},Accent*.25f);
        for(double S : {-1.,1.})
        {
            Draw(A+FVector(Width*S,0,1),{4,Width*2,3},Accent);
            Draw(A+FVector(0,Width*S,1),{Width*2,4,3},Accent);
            for(double T : {-1.,1.})
            {
                auto Corner=A+FVector(Width*S,Width*T,0);
                Draw(Corner+FVector(0,0,40),{2,2,80},Accent);
                Draw(Corner+FVector(-S*14,0,80),{30,2,2},Accent);
                Draw(Corner+FVector(0,-T*14,80),{2,30,2},Accent);
            }
        }
        const auto Yaw=(B-A).Rotation().Yaw;
        const auto Forward=(B-A).GetSafeNormal();
        Draw(B,{44,44,2},Handle*.4f,45);
        Draw(B-Forward*37,{76,5,2},Handle,Yaw);
        for(double S : {-1.,1.})
            Draw(B-Forward*10+FVector(-Forward.Y,Forward.X,0)*S*10+FVector(0,0,1),{30,5,3},Handle,Yaw-S*45);
    }
    for (;Used<Preview.Num();++Used) if(Preview[Used].IsValid()) Preview[Used]->SetActorHiddenInGame(true);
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
        if (bProjected && (!bOpeningHud || bShowingDetail || P.Id!=GuideTarget))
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
    if (Index<0 && bOpeningHud && !ActionTarget.IsEmpty())
        Index=Near.IndexOfByPredicate([this](auto* P){return P->Id==ActionTarget;});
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
        P.Icon->SetColorAndOpacity(bOpeningHud && !bShowingDetail && P.Id!=GuideTarget ? FLinearColor(.48f,.76f,.81f,.68f) :
            bOutage ? FLinearColor(1.f,.32f,.12f) :
            I==Index ? FLinearColor(1,.72f,.23f) : FLinearColor(.45f,.96f,1));
    }
    if (Near.Num()>1) Line+=TEXT("    滚轮切换 · 点击右侧互动");
    if (StationStatus.Contains(Selected)) Line+=TEXT("   · ")+StationStatus[Selected];
    Prompt->SetText(FText::FromString(bCanInteract && !bOpeningHud ? Line : FString()));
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
                .Text(FText::FromString(bOpeningHud ? TEXT("滚轮切换") : TEXT("附近互动    [E] 选中项")))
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
    const bool bPerson=Goal==nullptr;
    if (bPerson)
    {
        for (const auto& Pair : Citizens)
        {
            if (Pair.Value.Id==Target) { Goal=&Pair.Value; break; }
        }
    }
    APawn* Pawn=PC->GetPawn();
    const FVector From=Pawn->GetActorLocation();
    WalkSeconds+=DeltaTime;
    if (!Goal || !Goal->Actor.IsValid() || Goal->Actor->IsHidden() || WalkSeconds>15)
    {
        Request(TEXT("blocked"));
        return;
    }
    const FVector Lift(0,0,Pawn->GetSimpleCollisionHalfHeight());
    // Stop in talking range without placing the pawn on top of the resident.
    const FVector To=(bPerson ? Goal->Center + FVector(0,96,0) : Goal->Spot) + Lift;
    auto Stop=[Pawn]()
    {
        if (auto* Character=Cast<ACharacter>(Pawn)) Character->GetCharacterMovement()->StopMovementImmediately();
    };
    if (FVector::Dist2D(From,To)<13 && ClearPath(From,To))
    {
        Stop();
        if (bOpeningScene && PlayerVisual.IsValid())
        {
            const double Facing=(Goal->Center-From).Rotation().Yaw;
            Pawn->SetActorRotation(FRotator(0,Facing,0));
            PlayerVisual->SetActorRotation(FRotator(0,Facing-90,0));
        }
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
