#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NightCourtDirector.generated.h"

class AStaticMeshActor;
class APlayerController;

/** Camera actors are read directly via their components by APlayerCameraManager. */
UCLASS()
class UNightCourtLensComponent final : public UCameraComponent
{
    GENERATED_BODY()
public:
    virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& Out) override;
};

/** Fitted film back. The detail lens uses the original eye point and an optical shift. */
UCLASS()
class ANightCourtLens final : public ACameraActor
{
    GENERATED_BODY()
public:
    ANightCourtLens(const FObjectInitializer& Initializer);
    UPROPERTY(EditAnywhere, Category="Night Court")
    FVector2D FilmShift = FVector2D::ZeroVector;
};

UCLASS()
class ANightCourtMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANightCourtMode();
};

UCLASS()
class ANightCourtGuide final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

/** All geometry, lights and lenses are actors in the level. No runtime file dependencies. */
UCLASS()
class ANightCourtDirector final : public AActor
{
    GENERATED_BODY()
public:
    ANightCourtDirector();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float Seconds) override;
    UPROPERTY(EditInstanceOnly, Category="Night Court", meta=(ClampMin="1",ClampMax="9"))
    int32 Room=1;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bDetail=false;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bEmpty=false;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bShowScale=true;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bMetal=true;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bFabric=true;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bOther=true;
    UPROPERTY(EditInstanceOnly, Category="Night Court")
    bool bGuide=false;
    FString Status() const;
private:
    struct FPart
    {
        TWeakObjectPtr<AStaticMeshActor> Actor;
        int32 Views=0;
        bool bFigure=false;
        bool bOccluder=false;
        bool bNoCollision=false;
        bool bLight=false;
        bool bHanging=false;
    };
    struct FEmitter
    {
        TWeakObjectPtr<AActor> Actor;
        int32 Views=0;
        bool bAccent=false;
    };
    struct FShot
    {
        FString File,Key;
        int32 Room=1,Mode=0,Pass=0,Frames=60;
    };
    TWeakObjectPtr<ANightCourtLens> Lenses[18];
    FTransform Start[18];
    float Angles[18]{};
    float Chroma[18]{};
    TArray<FPart> Parts;
    TArray<FEmitter> Lights;
    TArray<FShot> Shots;
    int32 Pass=0, Wait=0, Index=0, Watch=0, OldView=0;
    bool bReady=false, bPending=false, bReview=false, bRestore=false, bAccent=true;
    FString OldBuffer;
    void Apply();
    void Restore();
    void Input(APlayerController* PC,float Dt);
    bool Queue();
    void Proof(APlayerController* PC,float Dt);
    int32 LensId() const { return Room-1+(bDetail?9:0); }
    int32 Flags() const;
};
