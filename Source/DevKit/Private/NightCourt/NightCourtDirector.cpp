#include "NightCourtDirector.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogNightCourt, Log, All);

#if WITH_EDITOR
// Only used with the local -NCProof switch. Check the data the renderer actually reads,
// after the FBX import and full precision build, once per master mesh.
static void AuditNightCourtMeshes(UWorld* World)
{
    TSet<const UStaticMesh*> Meshes;
    int32 Skipped=0, Invalid=0, Missing=0;
    int64 Vertices=0, Triangles=0;
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
    {
        const UStaticMesh* Mesh=It->GetStaticMeshComponent()->GetStaticMesh();
        if(!Mesh || !Mesh->GetName().StartsWith(TEXT("SM_NC_")) || Meshes.Contains(Mesh)) continue;
        Meshes.Add(Mesh);
        const auto* Data=Mesh->GetRenderData();
        if(!Data || Data->LODResources.IsEmpty()){++Missing; continue;}
        const auto& LOD=Data->LODResources[0];
        const auto& Stream=LOD.VertexBuffers.StaticMeshVertexBuffer;
        if(!Stream.GetTangentData() || !Stream.GetTexCoordData()){++Skipped; continue;}
        int32 BadFrames=0,BadUV=0;
        for(uint32 I=0;I<Stream.GetNumVertices();++I)
        {
            const FVector3f X=Stream.VertexTangentX(I), Y=Stream.VertexTangentY(I), Z=Stream.VertexTangentZ(I);
            if(X.IsNearlyZero(UE_KINDA_SMALL_NUMBER) || Y.IsNearlyZero(UE_KINDA_SMALL_NUMBER) ||
               Z.IsNearlyZero(UE_KINDA_SMALL_NUMBER) || X.ContainsNaN() || Y.ContainsNaN() || Z.ContainsNaN()) ++BadFrames;
            for(uint32 J=0;J<Stream.GetNumTexCoords();++J)
            {
                const FVector2f UV=Stream.GetVertexUV(I,J);
                if(!FMath::IsFinite(UV.X) || !FMath::IsFinite(UV.Y)) ++BadUV;
            }
        }
        Vertices+=Stream.GetNumVertices();
        Triangles+=LOD.GetNumTriangles();
        if(BadFrames || BadUV)
        {
            ++Invalid;
            UE_LOG(LogNightCourt,Display,TEXT("Check %s frames=%d invalidUV=%d vertices=%u"),
                *Mesh->GetName(),BadFrames,BadUV,Stream.GetNumVertices());
        }
    }
    UE_LOG(LogNightCourt,Display,TEXT("LOD0 masters=%d vertices=%lld triangles=%lld missing=%d skipped=%d invalid=%d"),
           Meshes.Num(),Vertices,Triangles,Missing,Skipped,Invalid);
}
#endif

ANightCourtLens::ANightCourtLens(const FObjectInitializer& Initializer)
    : Super(Initializer.SetDefaultSubobjectClass<UNightCourtLensComponent>(TEXT("CameraComponent")))
{
}

void UNightCourtLensComponent::GetCameraView(float DeltaTime, FMinimalViewInfo& Out)
{
    Super::GetCameraView(DeltaTime,Out);
    if(const auto* Lens=Cast<ANightCourtLens>(GetOwner())) Out.OffCenterProjectionOffset=Lens->FilmShift;
}

ANightCourtMode::ANightCourtMode()
{
    DefaultPawnClass=nullptr;
    HUDClass=ANightCourtGuide::StaticClass();
    bStartPlayersAsSpectators=false;
}

ANightCourtDirector::ANightCourtDirector()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Review")));
}

int32 ANightCourtDirector::Flags() const
{
    const int32 FinishLayers=(!bMetal && !bFabric && !bOther)?8:((bMetal?0:64)|(bFabric?0:128)|(bOther?0:256));
    return (bDetail?1:0)|(bEmpty?2:0)|(bShowScale?0:4)|FinishLayers|(bAccent?0:16)|(bGuide?32:0);
}

void ANightCourtDirector::BeginPlay()
{
    Super::BeginPlay();
    const TCHAR* Args=FCommandLine::Get();
    FParse::Value(Args,TEXT("NCRoom="),Room);
    Room=FMath::Clamp(Room,1,9);
    bDetail|=FParse::Param(Args,TEXT("NCDetail"));
    bEmpty|=FParse::Param(Args,TEXT("NCEmpty"));
    bShowScale&=!FParse::Param(Args,TEXT("NCNoFigure"));
    bGuide|=FParse::Param(Args,TEXT("NCGuide"));
    int32 Count=0;
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        AActor* A=*It;
        const auto& T=A->Tags;
        if(T.Num()<2) continue;
        const int32 Id=FCString::Atoi(*T[1].ToString());
        if(T[0]==TEXT("NC_Lens"))
        {
            auto* Lens=Cast<ANightCourtLens>(A);
            if(!Lens || Id<0 || Id>=18 || Lenses[Id].IsValid()) continue;
            Lenses[Id]=Lens;
            Start[Id]=Lens->GetActorTransform();
            const UCameraComponent* CC=Lens->GetCameraComponent();
            Angles[Id]=CC->FieldOfView;
            Chroma[Id]=CC->PostProcessSettings.ColorSaturation.W;
            ++Count;
        }
        if(T[0]==TEXT("NC_Part") && T.Num()>=5)
        {
            auto* S=Cast<AStaticMeshActor>(A);
            if(!S || !S->GetStaticMeshComponent()->GetStaticMesh()) continue;
            Parts.Add({S,Id,T[2]==TEXT("Figure"),T[2]==TEXT("Blocker"),
                       T[3]==TEXT("NoCollision"),T[4]==TEXT("Accent"),T[4]==TEXT("Hanging")});
        }
        if(T[0]==TEXT("NC_Light") && T.Num()>=3)
            Lights.Add({A,Id,T[2]==TEXT("Accent")});
    }
    UE_LOG(LogNightCourt,Display,TEXT("Loaded %d lenses, %d parts, %d fixtures"),Count,Parts.Num(),Lights.Num());
    const bool bComplete=Count==18 && !Parts.IsEmpty() && !Lights.IsEmpty() &&
       (Tags.Num()<3 || (Parts.Num()==FCString::Atoi(*Tags[1].ToString()) && Lights.Num()==FCString::Atoi(*Tags[2].ToString())));
#if !UE_BUILD_SHIPPING
    if(FParse::Param(Args,TEXT("NCProof")))
    {
        bReview=true;
#if WITH_EDITOR
        if(FParse::Param(Args,TEXT("NCAuditMeshes"))) AuditNightCourtMeshes(GetWorld());
#endif
        if(!bComplete || !Queue())
        {
            UE_LOG(LogNightCourt,Error,TEXT("Incomplete scene or invalid review list"));
            FPlatformMisc::RequestExitWithStatus(false,12);
            return;
        }
    }
#endif
    if(Count!=18)
    {
        UE_LOG(LogNightCourt,Error,TEXT("One or more Night Court lenses are missing"));
        return;
    }
    bReady=true;
    Apply();
}

void ANightCourtDirector::Restore()
{
    if(!bRestore) return;
    if(auto* V=GetWorld()->GetGameViewport()) V->SetViewMode(static_cast<EViewModeIndex>(OldView));
    if(auto* B=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget")))
        B->Set(*OldBuffer,ECVF_SetByConsole);
    bRestore=false;
}

void ANightCourtDirector::EndPlay(const EEndPlayReason::Type Reason)
{
    Restore();
    Super::EndPlay(Reason);
}

void ANightCourtDirector::Apply()
{
    const int32 Mask=1<<(Room-1+((Room>3 && bEmpty)?9:0));
    int32 MeshCount=0,LightCount=0;
    for(auto& Item:Parts)
    {
        auto* A=Item.Actor.Get();
        if(!A) continue;
        auto* C=A->GetStaticMeshComponent();
        const bool bActive=!!(Item.Views&Mask) && (!Item.bFigure || bShowScale) && (!Item.bLight || bAccent) && (!Item.bHanging || bFabric);
        C->SetVisibility(bActive);
        A->SetActorHiddenInGame(!bActive || Item.bOccluder);
        if(Item.bOccluder) C->SetCastHiddenShadow(bActive);
        A->SetActorEnableCollision(bActive && !Item.bNoCollision && !Item.bOccluder);
        C->SetCustomPrimitiveDataFloat(0,(Item.bHanging?bFabric:bMetal)?0.f:1.f);
        C->SetCustomPrimitiveDataFloat(2,bFabric?0.f:1.f);
        C->SetCustomPrimitiveDataFloat(3,bOther?0.f:1.f);
        C->SetCustomPrimitiveDataFloat(1,bAccent?0.f:1.f);
        if(bActive && !Item.bOccluder) ++MeshCount;
    }
    for(auto& Item:Lights)
    {
        auto* A=Item.Actor.Get();
        if(!A) continue;
        const bool bActive=!!(Item.Views&Mask) && (!Item.bAccent || bAccent);
        A->SetActorHiddenInGame(!bActive);
        if(auto* L=A->FindComponentByClass<ULightComponent>()) L->SetVisibility(bActive);
        if(bActive) ++LightCount;
    }
    auto* Camera=Lenses[LensId()].Get();
    if(!Camera) return;
    auto* CC=Camera->GetCameraComponent();
    Camera->SetActorTransform(Start[LensId()]);
    CC->SetFieldOfView(Angles[LensId()]);
    CC->PostProcessSettings.bOverride_ColorSaturation=true;
    CC->PostProcessSettings.ColorSaturation=FVector4(1.,1.,1.,Pass==1?0.:Chroma[LensId()]);
    if(auto* Player=GetWorld()->GetFirstPlayerController())
    {
        Player->SetViewTarget(Camera);
        if(Player->PlayerCameraManager) Player->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
#if !UE_BUILD_SHIPPING
    if(Pass==2)
    {
        auto* V=GetWorld()->GetGameViewport();
        auto* B=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
        if(B && V && !bRestore)
        {
            OldView=V->ViewModeIndex;
            OldBuffer=B->GetString();
            bRestore=true;
            B->Set(TEXT("BaseColor"),ECVF_SetByConsole);
            V->SetViewMode(VMI_VisualizeBuffer);
        }
    }
    else Restore();
#endif
    UE_LOG(LogNightCourt,Display,TEXT("View %d flags %d pass %d : %d meshes, %d lights"),Room,Flags(),Pass,MeshCount,LightCount);
}

FString ANightCourtDirector::Status() const
{
    static const TCHAR* Names[]={TEXT("王座之间"),TEXT("锁书阁"),TEXT("缚兽牢庭"),TEXT("直廊"),TEXT("穿堂"),
                                 TEXT("北门室"),TEXT("折廊"),TEXT("横厅"),TEXT("内厅")};
    const FString Fabric=(Room==1 || Room==2 || Room==4 || Room==6 || Room==8)?(bFabric?TEXT("  织物开"):TEXT("  织物关")):TEXT("");
    const FString FinishLayers=FString(bMetal?TEXT("铜铁开"):TEXT("铜铁关"))+Fabric+(bOther?TEXT("  皮木釉开"):TEXT("  皮木釉关"));
    return FString::Printf(TEXT("%02d   %s    /    %s   %s   %s   %s"),Room,Names[Room-1],
        bDetail?TEXT("近景"):TEXT("全景"),Pass==2?TEXT("底色"):Pass==1?TEXT("灰度"):TEXT("彩色"),
        *FinishLayers,Room<=3?TEXT(""):bEmpty?TEXT("撤防"):TEXT("布防"));
}
void ANightCourtGuide::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !GEngine) return;
    for(TActorIterator<ANightCourtDirector> It(GetWorld());It;++It)
    {
        if(!It->bGuide) return;
        const float S=FMath::Clamp(Canvas->ClipX/1400.f,.64f,1.5f);
        auto* Font=GEngine->GetMediumFont();
        const float H=Canvas->ClipY-122*S;
        DrawRect(FLinearColor(.007f,.013f,.024f,.91f),20*S,H,706*S,103*S);
        DrawText(It->Status(),FLinearColor(.75f,.98f,.93f),35*S,H+8*S,Font,S*1.32f);
        DrawText(TEXT("1–9 切房    C 近景    E 布防    F 人物    L 局部灯    G 灰度    U 底色    H 隐藏提示"),
                 FLinearColor::White,35*S,H+36*S,Font,1.16f*S);
        DrawText(TEXT("M 全部饰面    J 铜铁    K 织物    I 皮木与釉"),
                 FLinearColor(.88f,.79f,.59f),35*S,H+57*S,Font,1.16f*S);
        DrawText(TEXT("W A S D 平移    Q / R 环视    滚轮 变焦    空格 复位"),
                 FLinearColor(.64f,.74f,.87f),35*S,H+78*S,Font,1.16f*S);
        return;
    }
}

void ANightCourtDirector::Input(APlayerController* PC,float Dt)
{
    const auto Hit=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
                          EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    bool bRefresh=false;
    bool bKeepEye=true;
    for(int32 I=0;I<9;++I)
    {
        if(Hit(Numbers[I])) { Room=I+1; bRefresh=true; bKeepEye=false; }
    }
    if(Hit(EKeys::C)){bDetail=!bDetail;bRefresh=true;bKeepEye=false;}
    if(Hit(EKeys::H)) bGuide=!bGuide;
    if(Hit(EKeys::E) && Room>3){bEmpty=!bEmpty;bRefresh=true;}
    if(Hit(EKeys::F)){bShowScale=!bShowScale;bRefresh=true;}
    if(Hit(EKeys::L)){bAccent=!bAccent;bRefresh=true;}
    if(Hit(EKeys::M)){bMetal=bFabric=bOther=!(bMetal && bFabric && bOther);bRefresh=true;}
    if(Hit(EKeys::J)){bMetal=!bMetal;bRefresh=true;}
    if(Hit(EKeys::K)){bFabric=!bFabric;bRefresh=true;}
    if(Hit(EKeys::I)){bOther=!bOther;bRefresh=true;}
    if(Hit(EKeys::G)){Pass=Pass==1?0:1;bRefresh=true;}
    if(Hit(EKeys::U)){Pass=Pass==2?0:2;bRefresh=true;}
    if(Hit(EKeys::SpaceBar))
    {
        bDetail=false;bEmpty=false;bMetal=bFabric=bOther=true;bShowScale=true;bAccent=true;Pass=0;
        bRefresh=true;bKeepEye=false;
    }
    auto* Eye=Lenses[LensId()].Get();
    if(!Eye) return;
    auto* Cam=Eye->GetCameraComponent();
    if(bRefresh)
    {
        const FTransform Keep=Eye->GetActorTransform();
        const float Fov=Cam->FieldOfView;
        Apply();
        if(bKeepEye){ Eye->SetActorTransform(Keep); Cam->SetFieldOfView(Fov); }
    }
    const double Spin=double(PC->IsInputKeyDown(EKeys::R))-double(PC->IsInputKeyDown(EKeys::Q));
    const double X=double(PC->IsInputKeyDown(EKeys::D))-double(PC->IsInputKeyDown(EKeys::A));
    const double Y=double(PC->IsInputKeyDown(EKeys::W))-double(PC->IsInputKeyDown(EKeys::S));
    const double Zoom=double(Hit(EKeys::MouseScrollDown))-double(Hit(EKeys::MouseScrollUp));
    const double Step=FMath::Min(Dt,.08f);
    if(Spin!=0.)
    {
        const auto Pos=Eye->GetActorLocation();
        const FVector Ray=Eye->GetActorForwardVector();
        const FVector Pivot=Pos-Ray*(Pos.Z-55.)/Ray.Z;
        const double Angle=Spin*Step*20.;
        const auto Next=Pivot+(Pos-Pivot).RotateAngleAxis(Angle,FVector::UpVector);
        Eye->SetActorLocationAndRotation(Next,Eye->GetActorRotation()+FRotator(0,Angle,0));
    }
    if(X!=0. || Y!=0.)
        Eye->AddActorWorldOffset((Eye->GetActorRightVector()*X+Eye->GetActorForwardVector().GetSafeNormal2D()*Y)*
                                 (bDetail?170.:490.)*Step);
    if(Zoom!=0.) Cam->SetFieldOfView(FMath::Clamp(float(Cam->FieldOfView+Zoom*Angles[LensId()]*.09),3.f,65.f));
}

bool ANightCourtDirector::Queue()
{
    FString Folder;
    if(!FParse::Value(FCommandLine::Get(),TEXT("NCOutput="),Folder)) return false;
    Folder=FPaths::ConvertRelativePathToFull(Folder);
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*(Folder/TEXT("shots.txt")))) return false;
    for(auto& Row:Rows)
    {
        TArray<FString> Cells;
        if(Row.TrimStartAndEnd().IsEmpty())continue;
        Row.ParseIntoArray(Cells,TEXT(","),false);
        if(Cells.Num()!=6 || Cells[0].IsEmpty() || FPaths::MakeValidFileName(Cells[0])!=Cells[0]) return false;
        FShot P;
        P.File=Folder/(Cells[0]+TEXT(".png"));
        P.Room=FCString::Atoi(*Cells[1]);
        P.Mode=FCString::Atoi(*Cells[2]);
        P.Pass=FCString::Atoi(*Cells[3]);
        P.Frames=FCString::Atoi(*Cells[4]);
        P.Key=Cells[5];
        if(P.Room<1 || P.Room>9 || P.Pass<0 || P.Pass>2 || P.Frames<4 || P.Frames>1200) return false;
        Shots.Add(MoveTemp(P));
    }
    return !Shots.IsEmpty();
}

void ANightCourtDirector::Proof(APlayerController* PC,float Dt)
{
    if(++Watch>180000 || !Shots.IsValidIndex(Index))
    {
        FPlatformMisc::RequestExitWithStatus(false,21);
        return;
    }
    if(bPending)
    {
        if(FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Shots[Index].File)<128) return;
        UE_LOG(LogNightCourt,Display,TEXT("Saved %d  %s"),Index+1,*Shots[Index].File);
        bPending=false;
        if(++Index>=Shots.Num())
        {
            UE_LOG(LogNightCourt,Display,TEXT("NightCourt QA complete %d"),Index);
            bReady=false;
            FPlatformMisc::RequestExit(false);
            return;
        }
    }
    const FShot& P=Shots[Index];
    if(Wait==0)
    {
        if(P.Key.IsEmpty())
        {
            Room=P.Room; bDetail=(P.Mode&1)!=0; bEmpty=(P.Mode&2)!=0;
            bShowScale=(P.Mode&4)==0; bMetal=(P.Mode&72)==0;
            bFabric=(P.Mode&136)==0; bOther=(P.Mode&264)==0;
            bAccent=(P.Mode&16)==0; bGuide=(P.Mode&32)!=0;
            Pass=P.Pass;
            Apply();
        }
        else PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(FName(*P.Key)),IE_Pressed,1.f));
        Wait=P.Frames;
        return;
    }
    if(!P.Key.IsEmpty())
    {
        Input(PC,Dt);
        if(Wait==P.Frames) PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(FName(*P.Key)),IE_Released,0.f));
    }
    if(--Wait>0) return;
    if(Flags()!=P.Mode || Room!=P.Room || Pass!=P.Pass || PC->GetViewTarget()!=Lenses[LensId()].Get())
    {
        UE_LOG(LogNightCourt,Error,TEXT("Camera or input mismatch at %d : room %d pass %d flags %d"),Index,Room,Pass,Flags());
        FPlatformMisc::RequestExitWithStatus(false,22);
        return;
    }
    FScreenshotRequest::RequestScreenshot(P.File,false,false);
    bPending=true;
}

void ANightCourtDirector::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(!bReady) return;
    auto* P=GetWorld()->GetFirstPlayerController();
    if(!P || !GetWorld()->GetGameViewport()) return;
    if(P->GetViewTarget()!=Lenses[LensId()].Get()) P->SetViewTarget(Lenses[LensId()].Get());
    if(bReview) Proof(P,Seconds);
    else Input(P,Seconds);
}
