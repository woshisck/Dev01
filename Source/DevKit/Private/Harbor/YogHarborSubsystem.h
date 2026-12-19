#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "YogHarborSubsystem.generated.h"

class AYogBuildPlayerController;
class UYogGameClockSubsystem;
class UYogMinigameWidget;
class FReply;
class STextBlock;
class SBox;
class SScrollBox;
class UPointLightComponent;
class SButton;
class SProgressBar;
class SOverlay;
class ASkeletalMeshActor;
struct FInputKeyEventArgs;
struct lua_State;

struct FYogHarborPlace
{
    FString Id;
    FString Name;
    FVector Center = FVector::ZeroVector;
    FVector Spot = FVector::ZeroVector;
    TWeakObjectPtr<AActor> Actor;
    TSharedPtr<STextBlock> Icon;
};

/** World-local UE adapter. All economic decisions live in Content/Script/Harbor. */
UCLASS()
class UYogHarborSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    bool HandleKey(const FInputKeyEventArgs& Event);

    UFUNCTION(BlueprintPure, Category="Harbor")
    bool CanWalkHarborCell(int32 X, int32 Y, int32 ToX, int32 ToY) const;

    UFUNCTION(BlueprintPure, Category="Harbor")
    bool CanPlaceHarborCell(int32 X, int32 Y, bool bOperator) const;

    UFUNCTION(BlueprintPure, Category="Harbor")
    bool IsHarborStreet() const;

private:
    void UpdateOpeningScene(lua_State* L, bool bRestoring);
    void BuildOpeningScene();
    FVector DockOrigin() const;
    bool bOpeningScene = false;
    bool bOnStreet = false;
    TWeakObjectPtr<AActor> OpeningSet;
    TWeakObjectPtr<ASkeletalMeshActor> WindowVisitor;
    TWeakObjectPtr<class USceneComponent> Shutter, SaleLamp, FoodSign, RepairSign, LunchBox, Lock, WarningLamp;
    TArray<TWeakObjectPtr<class USceneComponent>> WindowStock;
    float ShutterAngle = 0.f;
    bool bRaised = false;
    int32 OpeningSignal = 0;
    TWeakObjectPtr<class UAudioComponent> MorningRadio;

    bool Start(AYogBuildPlayerController* Player);
    void Interact();
    void Minute(int32 Now);
    void Request(const FString& Command, const FString& Arg = FString(), int32 Number = -1);
    void ReadView(lua_State* L);
    void MakeHud();
    float LayoutWidth=380.f;
    bool bLayoutKeys=false;
    bool LayoutCellAt(const FVector2f& At,FIntPoint& Cell) const;
    FReply BeginLayoutDrag(const FString& Id,const FString& Label);
    void Panel(lua_State* L, const FString& Page, const FString& Title, bool bWide);
    void UpdatePlaces(lua_State* L);
    void UpdateStaff(lua_State* L);
    void UpdateConditions(lua_State* L);
    void UpdatePeople(float DeltaTime);
    void UpdatePreview(lua_State* L);
    void SetHoldMatte(bool bEnable);
    ASkeletalMeshActor* SpawnPerson(int32 Id, const FVector& Position, int32 Tint);
    void Timing(float DeltaTime);
    void Strike(bool bCancel);
    void BeginTiming();
    bool IsCraft() const;
    void BeginCraft();
    void TickCraft(float Delta);
    void CraftInput(int32 Mode, float X=0, float Y=0);
    void CompleteCraft(int32 Score);
    TSharedPtr<SWidget> CraftSurface;
    int32 CraftStage=0;
    bool bCraftHeld=false, bReverseSweep=false;
    float CraftFill=0, CraftClock=0, CraftStroke=0;
    bool bTiming = false;
    int32 Hits = 0, Points = 0, Rounds = 3;
    float RoundSeconds = 3.6f, Phase = 0.f;
    int32 PassScore = 55;
    TSharedPtr<SBox> TimingBody;
    TSharedPtr<STextBlock> TimingLabel;
    TSharedPtr<SProgressBar> TimingBar;
    TSharedPtr<STextBlock> ConditionLabel;
    bool bDistrict = false;
    bool bDeveloper = false;
    int32 DevWriteResult = -1;
    FString FocusLock;
    FString RouteTarget;
    TMap<int32,FYogHarborPlace> Citizens;
    TMap<int32,FString> CitizenActions;
    TMap<FString,FString> StationStatus;
    TMap<int32,bool> Moving;
    TWeakObjectPtr<ASkeletalMeshActor> PlayerVisual;
    TSharedPtr<SOverlay> MarkerLayer;
    TArray<TWeakObjectPtr<AActor>> Preview;
    bool bShowingDetail = false;
    bool bPlayerHidden = false;
    int32 LastWeather = -1;
    int32 TidePhase = 0;
    TSharedPtr<SBox> InteractionList;
    FString InteractionRows;
    TWeakObjectPtr<AActor> TideSurface;
    bool bHasPower = true;
    UPROPERTY()
    TObjectPtr<class UAnimSequence> Idle;
    UPROPERTY()
    TObjectPtr<class UAnimSequence> WalkAnim;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    void DriveScenario(float DeltaTime);
    TArray<TPair<FString,TWeakPtr<SButton>>> Buttons;
    TMap<FString,TWeakPtr<class SEditableTextBox>> ReplayEdits;
    TWeakObjectPtr<AActor> ReplayObstacle;
    FString PanelText;
    FString RunName;
    TArray<FString> Instructions;
    int32 Instruction = 0;
    float StepTime = 0;
    float SavedOffset = 0;
    float StepWait = 0;
    FKey Held;
    bool bAutoplay = false;
    bool bDevStep = false;
    int32 ScenarioErrors = 0;
#endif
    void RefreshFocus();
    void Walk(float DeltaTime);
    void StartGame();
    void FinishGame(bool bSuccess, float Score);
    bool Save(const FString& Data);
    FString Slot() const;
    void ClearDistrict();
    void AddProp(FYogHarborPlace& Place);
    bool ClearPath(const FVector& From, const FVector& To) const;
    TWeakObjectPtr<AYogBuildPlayerController> PC;
    TWeakObjectPtr<UYogGameClockSubsystem> Clock;
    UPROPERTY()
    TObjectPtr<UYogMinigameWidget> Game;
    int32 Session = -2;
    bool bDisabled = false;
    bool bActive = false;
    bool bWorking = false;
    bool bSaving = false;
    bool bValidSlot = false;
    bool bBusy = false;
    int32 AdvanceUntil = 0;
    float Range = 200;
    FString OpenPage, Focus, Target, Selected, GamePath, SaveData;
    FVector Origin = FVector::ZeroVector;
    TArray<FYogHarborPlace> Places;
    TMap<int32,TWeakObjectPtr<AActor>> StaffActors;
    TMap<int32,FVector> StaffGoals;
    int32 CellSize = 165;
    TArray<FVector> Path;
    float WalkSeconds = 0;
    TWeakObjectPtr<UPointLightComponent> Light;
    TSharedPtr<SWidget> Root;
    TSharedPtr<SBox> Body;
    TSharedPtr<SBox> Markers;
    TSharedPtr<SScrollBox> List;
    TSharedPtr<STextBlock> Status, Notice, Prompt;
    FString HudSummary;
    void RefreshStatus();
    FString GuideStage, GuideTitle, GuideHint, GuideTarget;
    TSharedPtr<SBox> GuideCard, GuidePin;
    TSharedPtr<STextBlock> GuideStageLabel, GuideTitleLabel, GuideHintLabel, GuidePinLabel;
    void RefreshGuide();
    TMap<FString,float> Offsets;
    TMap<FString,TSharedPtr<SScrollBox>> Columns;
    TMap<FString,TSharedPtr<struct FSlateDynamicImageBrush>> GoodsIcons;
    TArray<TSharedPtr<STextBlock>> Feed;
    TArray<double> FeedUntil;
    FString LastNotice;
    FString WorkKind;
    FString WorkTitle;
    FString GameToken, ActiveGameToken;
    float TimingTarget() const;
    int32 LastStrike = -1;
    void UpdateFeed(const FString& Line, bool bReset);

    // TideLane's story HUD is independent of the modal panel and of the game clock.
    void UpdateOpeningHud(lua_State* L);
    TSharedRef<SWidget> GoodsIcon(const FString& Id, int32 Size);
    void AnswerOpeningOffer(bool bAccept, const FString& OfferId);
    bool bOpeningHud = false;
    bool bSeated = false;
    bool bRoomLit = true;
    float BroadcastSeconds = 0.f;
    float SitAmount = 0.f;
    TWeakObjectPtr<class UPoseableMeshComponent> SeatBody;
    TWeakObjectPtr<class USceneComponent> StreetFood, StreetTools, StreetOpen, CookedPlate, ManualBook;
    TSharedPtr<class STextBlock> PinnedTask;
    FString OpeningOfferId;
    TSharedPtr<SBox> OpeningOffer, HungerBadge, ThirstBadge, AlarmBadge, FeedBox;
    TSharedPtr<STextBlock> OfferLabel;
    TSharedPtr<SWidget> BroadcastBackdrop, StatusButton;
    FString ActionTarget;
    TSharedPtr<SBox> ActionBanner, ActionKey;
    TSharedPtr<STextBlock> ActionLabel;
    TWeakObjectPtr<class USceneComponent> WindowParcel;
    TMap<FString,TWeakObjectPtr<class USceneComponent>> OpeningHighlights;
    TMap<FString,TWeakObjectPtr<class USceneComponent>> LayoutModels;
    TWeakObjectPtr<class UAudioComponent> WindowKnocks;
    bool bKnockRequested = false;
};
