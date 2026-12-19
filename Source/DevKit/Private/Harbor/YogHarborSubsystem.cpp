#include "Harbor/YogHarborSubsystem.h"

#include "Building/YogBuildPlacementComponent.h"
#include "Character/PlayerCharacterBase.h"
#include "Character/YogBuildPlayerController.h"
#include "Components/PointLightComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "InputKeyEventArgs.h"
#include "HAL/FileManager.h"
#include "Inventory/YogItemBackpackComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Time/YogGameClockSubsystem.h"
#include "UI/YogMinigameWidget.h"
#include "UnLua.h"
#include "UnLuaModule.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogYogHarbor, Log, All);

namespace YogHarbor
{
    static lua_State* State(UObject* Context)
    {
        UnLua::FLuaEnv* Env = IUnLuaModule::Get().GetEnv(Context);
        return Env ? Env->GetMainState() : nullptr;
    }

    static FString String(lua_State* L, const char* Key)
    {
        lua_getfield(L, -1, Key);
        const char* Value = lua_tostring(L, -1);
        FString Result = Value ? UTF8_TO_TCHAR(Value) : TEXT("");
        lua_pop(L, 1);
        return Result;
    }

    static int32 Integer(lua_State* L, const char* Key)
    {
        lua_getfield(L, -1, Key);
        const int32 Result = static_cast<int32>(lua_tointeger(L, -1));
        lua_pop(L, 1);
        return Result;
    }

    static bool Flag(lua_State* L, const char* Key)
    {
        lua_getfield(L, -1, Key);
        const bool Result = lua_toboolean(L, -1) != 0;
        lua_pop(L, 1);
        return Result;
    }
}

bool UYogHarborSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld() && !World->IsNetMode(NM_DedicatedServer) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UYogHarborSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UYogHarborSubsystem, STATGROUP_Tickables);
}

FString UYogHarborSubsystem::Slot() const
{
    return FPaths::ProjectSavedDir() / (GetWorld()->GetMapName().EndsWith(TEXT("TideLane"))
        ? TEXT("SaveGames/TideLaneWake.v1") : TEXT("SaveGames/HarborWake.v1"));
}

bool UYogHarborSubsystem::Save(const FString& Data)
{
    IFileManager& Files = IFileManager::Get();
    const FString File = Slot();
    const FString Temp = File + TEXT(".tmp");
    const FString Prev = File + TEXT(".previous");
    Files.MakeDirectory(*FPaths::GetPath(File), true);
    FString Verify;
    if (!FFileHelper::SaveStringToFile(Data, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        || !FFileHelper::LoadFileToString(Verify, *Temp) || Verify != Data)
    {
        return false;
    }
    if (bValidSlot && Files.FileExists(*File) && Files.Copy(*Prev, *File, true) != COPY_OK)
    {
        return false;
    }
    if (!Files.Move(*File, *Temp, true)) return false;
    bValidSlot = true;
    return true;
}

bool UYogHarborSubsystem::Start(AYogBuildPlayerController* Player)
{
    PC = Player;
    Clock = GetWorld()->GetSubsystem<UYogGameClockSubsystem>();
    lua_State* L = YogHarbor::State(Player);
    if (!Clock.IsValid() || !L)
    {
        return false;
    }
    const int32 Top = lua_gettop(L);
    ON_SCOPE_EXIT { lua_settop(L, Top); };
    lua_getglobal(L, "require");
    lua_pushliteral(L, "Harbor.Port");
    if (lua_pcall(L, 1, 1, 0) != LUA_OK || !lua_isfunction(L, -1))
    {
        UE_LOG(LogYogHarbor, Error, TEXT("Harbor.Port load failed: %s"), UTF8_TO_TCHAR(lua_tostring(L, -1)));
        return false;
    }
    const bool bLane = GetWorld()->GetMapName().EndsWith(TEXT("TideLane"));
    lua_pushboolean(L, bLane);
    bool bOpening = bLane;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    bOpening &= !FParse::Param(FCommandLine::Get(),TEXT("TideClassic"));
#endif
    lua_pushboolean(L, bOpening);
    if (lua_pcall(L, 2, 1, 0) != LUA_OK || !lua_isfunction(L, -1))
    {
        UE_LOG(LogYogHarbor, Error, TEXT("Harbor.Port session failed: %s"), UTF8_TO_TCHAR(lua_tostring(L, -1)));
        return false;
    }
    Session = luaL_ref(L, LUA_REGISTRYINDEX);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    bDeveloper=(GIsEditor || FParse::Param(FCommandLine::Get(),TEXT("HarborGM")))
        && !FParse::Param(FCommandLine::Get(),TEXT("HarborPlayer"));
#endif
    Origin = Player->GetPawn()->GetActorLocation() - FVector(0,0,Player->GetPawn()->GetSimpleCollisionHalfHeight());
    MakeHud();
    Player->OnInteractPressedRaw.AddUObject(this, &ThisClass::Interact);
    FString Snapshot;
    FFileHelper::LoadFileToString(Snapshot, *Slot());
    if (bOpening)
    {
        FString Preferences;
        FFileHelper::LoadFileToString(Preferences, *(FPaths::GetPath(Slot()) / TEXT("TideProfile.v1")));
        Request(TEXT("preferences"), Preferences);
    }
    Request(TEXT("init"), Snapshot);
    if (!bValidSlot && FFileHelper::LoadFileToString(Snapshot, *(Slot() + TEXT(".previous"))))
    {
        Request(TEXT("backup"), Snapshot);
    }
    if (bDistrict)
    {
        Request(TEXT("front"));
    }
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (FParse::Value(FCommandLine::Get(),TEXT("HarborRun="),RunName)
        && !RunName.IsEmpty() && !RunName.Contains(TEXT(".")) && !RunName.Contains(TEXT(":"))
        && !RunName.Contains(TEXT("/")) && !RunName.Contains(TEXT("\\")))
    {
        const FString ScenarioFile = FPaths::ProjectSavedDir() / TEXT("HarborQA") / (RunName+TEXT(".txt"));
        bAutoplay=FFileHelper::LoadFileToStringArray(Instructions,*ScenarioFile);
        UE_LOG(LogYogHarbor, Display, TEXT("Playback %s · %d steps"),*ScenarioFile, Instructions.Num());
    }
#endif
    UE_LOG(LogYogHarbor, Display, TEXT("Harbor ready: %s / %s, backpack %s"), *Player->GetName(),
        *Player->GetPawn()->GetActorLocation().ToString(), *GetNameSafe(Player->GetActiveItemBackpack()));
    return !bDisabled;
}

void UYogHarborSubsystem::Deinitialize()
{
    if (PlayerVisual.IsValid()) PlayerVisual->Destroy();
    if (bPlayerHidden && PC.IsValid() && PC->GetCharacter() && PC->GetCharacter()->GetMesh())
        PC->GetCharacter()->GetMesh()->SetVisibility(true,true);
    if (Clock.IsValid())
    {
        Clock->OnMinuteBoundary.RemoveAll(this);
        Clock->SetPauseSource(TEXT("Harbor"), false);
        Clock->SetPauseSource(TEXT("OpeningRead"), false);
        Clock->SetPauseSource(TEXT("OpeningLesson"), false);
    }
    if (Game)
    {
        Game->OnFinishedNative.RemoveAll(this);
        Game->RemoveFromParent();
        Game = nullptr;
    }
    if (PC.IsValid())
    {
        PC->OnInteractPressedRaw.RemoveAll(this);
        if (!OpenPage.IsEmpty()) PC->SetBlockGameInput(false);
        if (Session >= 0 && FModuleManager::Get().IsModuleLoaded(TEXT("UnLua")))
        {
            if (lua_State* L = YogHarbor::State(PC.Get())) luaL_unref(L, LUA_REGISTRYINDEX, Session);
        }
    }
    if (Root && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Root.ToSharedRef());
    }
    ClearDistrict();
    Root.Reset();
    Session = -2;
    Super::Deinitialize();
}

void UYogHarborSubsystem::Request(const FString& Command, const FString& Arg, int32 Number)
{
    if (bBusy || bDisabled || Session < 0 || !PC.IsValid() || !Clock.IsValid()) return;
    lua_State* L = YogHarbor::State(PC.Get());
    if (!L) return;
    TGuardValue<bool> Guard(bBusy, true);
    const int32 Top = lua_gettop(L);
    ON_SCOPE_EXIT { lua_settop(L, Top); };
    lua_rawgeti(L, LUA_REGISTRYINDEX, Session);
    lua_pushstring(L, TCHAR_TO_UTF8(*Command));
    if (Number >= 0) lua_pushinteger(L, Number);
    else lua_pushstring(L, TCHAR_TO_UTF8(*Arg));
    lua_pushstring(L, TCHAR_TO_UTF8(*Focus));
    UnLua::PushUObject(L, PC->GetActiveItemBackpack());
    UnLua::PushUObject(L, this);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    lua_pushboolean(L, bDeveloper);
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("HarborQA");
    FString Test, Profile;
    if (bDeveloper && Command==TEXT("init")) FFileHelper::LoadFileToString(Test,*(Dir/TEXT("Test.v1")));
    if (bDeveloper && (Command==TEXT("init") || Command==TEXT("gm") || Command==TEXT("dev:menu")))
        FFileHelper::LoadFileToString(Profile,*(Dir/TEXT("Profile.csv")));
    lua_pushstring(L,TCHAR_TO_UTF8(*Test));
    lua_pushstring(L,TCHAR_TO_UTF8(*Profile));
#else
    lua_pushboolean(L, false);
    lua_pushnil(L);
    lua_pushnil(L);
#endif
    lua_pushboolean(L, Clock->HasPauseSource(TEXT("Manual")));
    if (lua_pcall(L, 9, 1, 0) != LUA_OK || !lua_istable(L, -1))
    {
        UE_LOG(LogYogHarbor, Error, TEXT("%s: %s"), *Command, UTF8_TO_TCHAR(lua_tostring(L, -1)));
        bDisabled = true;
        Clock->SetPauseSource(TEXT("Harbor"), false);
        Clock->SetPauseSource(TEXT("OpeningRead"), false);
        Clock->SetPauseSource(TEXT("OpeningLesson"), false);
        PC->SetBlockGameInput(false);
        Body->SetVisibility(EVisibility::Collapsed);
        Notice->SetText(FText::FromString(TEXT("经营脚本异常，已停止本局。请查看日志。")));
        return;
    }
    if (Command == TEXT("init")) bValidSlot = YogHarbor::Flag(L, "validSave");
    ReadView(L);
}

void UYogHarborSubsystem::ReadView(lua_State* L)
{
    using namespace YogHarbor;
    if (Flag(L, "quit"))
    {
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    bActive = Flag(L, "active");
    if (!bActive && !Places.IsEmpty())
    {
        ClearDistrict();
        Clock->OnMinuteBoundary.RemoveAll(this);
    }
    bWorking = Flag(L, "working");
    const int32 Restore = Integer(L, "restore");
    if (Flag(L, "restore"))
    {
        if (bDistrict && PC->GetPawn() && !Flag(L,"opening"))
        {
            // A new session returns to the same walkable doorway. Dispatch never teleports.
            const FVector Start=DockOrigin()+FVector(0,CellSize,PC->GetPawn()->GetSimpleCollisionHalfHeight()+2);
            PC->GetPawn()->TeleportTo(Start,PC->GetPawn()->GetActorRotation());
        }
        Offsets.Reset();
        Clock->OnMinuteBoundary.RemoveAll(this);
        Clock->RestoreCalendar(Restore);
        Clock->OnMinuteBoundary.AddUObject(this, &ThisClass::Minute);
        UE_LOG(LogYogHarbor, Display, TEXT("Session started at %d"), Restore);
    }
    const int32 Speed = Integer(L, "rate");
    if (Speed > 0) Clock->SetTimeScale(Speed);
    const FString Page = String(L, "page");
    GamePath = String(L, "game");
    GameToken = String(L, "gameToken");
    WorkKind = String(L,"workKind");
    WorkTitle = String(L,"workTitle");
    if (!GamePath.IsEmpty())
    {
        Rounds=FMath::Clamp(Integer(L,"rounds"),1,20);
        RoundSeconds=FMath::Clamp(Integer(L,"roundMs")*.001f,1.f,15.f);
        PassScore=FMath::Clamp(Integer(L,"passScore"),1,100);
    }
    AdvanceUntil = Integer(L, "skip");
    Range = Integer(L, "range");
    const bool bBook = Page == TEXT("openBook");
    bSeated=Flag(L,"seated");
    if (Page!=TEXT("broadcast")) BroadcastSeconds=0.f;
    const bool bLesson = Page == TEXT("openTip") || Page == TEXT("broadcast") || bSeated;
    Clock->SetPauseSource(TEXT("OpeningRead"), bBook);
    Clock->SetPauseSource(TEXT("OpeningLesson"), bLesson);
    Clock->SetPauseSource(TEXT("Harbor"), (!bBook && !bLesson && !Page.IsEmpty() && !Flag(L,"liveBag")) || !GamePath.IsEmpty());
    const FString Prefs = String(L,"profileWrite");
    if (!Prefs.IsEmpty())
    {
        const FString File = FPaths::GetPath(Slot()) / TEXT("TideProfile.v1");
        const FString Temp = File + TEXT(".tmp");
        IFileManager& Files = IFileManager::Get();
        Files.MakeDirectory(*FPaths::GetPath(File), true);
        if (!FFileHelper::SaveStringToFile(Prefs,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
            || !Files.Move(*File,*Temp,true))
        {
            UE_LOG(LogYogHarbor, Warning, TEXT("Could not persist tutorial preferences"));
        }
    }
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    const FString ManualRestore=String(L,"manualRestore");
    if (bDeveloper && !ManualRestore.IsEmpty()) Clock->SetClockPaused(ManualRestore==TEXT("paused"));
#endif
    HudSummary=String(L, "hud");
    GuideStage=String(L,"guideStage");
    GuideTitle=String(L,"guideTitle");
    GuideHint=String(L,"guideHint");
    GuideTarget=String(L,"guideTarget");
    UpdateOpeningHud(L);
    RefreshStatus();
    UpdateFeed(String(L,"feed"), Restore>0 || Page==TEXT("menu"));
    Notice->SetText(FText::FromString(Flag(L,"working") ? String(L,"notice") : FString()));
    if (!Flag(L,"keepPanel") && (!Page.IsEmpty() || !OpenPage.IsEmpty())) Panel(L, Page, String(L, "title"), Flag(L, "wide"));
    if (Flag(L, "places")) UpdatePlaces(L);
    UpdateOpeningScene(L,Flag(L,"restore"));
    if (Flag(L, "workers")) UpdateStaff(L);
    TidePhase=Integer(L,"tidePhase");
    UpdateConditions(L);
    UpdatePreview(L);
    if (Light.IsValid())
    {
        Light->SetVisibility(Flag(L, "lit"));
        const bool bDay=Flag(L,"power");
        const int32 Radius=Integer(L,"radius");
        Light->SetWorldLocation(Origin+(bDay || Radius<=0 ? FVector(0,-190,300) :
            FVector(Integer(L,"lampX")*CellSize,Integer(L,"lampY")*CellSize,175)));
        Light->SetAttenuationRadius(bDay ? 920.f : FMath::Max(1,Radius)*CellSize+85.f);
        Light->SetIntensity(bDay ? (bOpeningScene ? 780.f : 3000.f) : (bOpeningScene ? 740.f : 1850.f));
        Light->SetLightColor(Flag(L, "power") ? FLinearColor(.61f,.83f,1.f) : FLinearColor(1.f,.55f,.16f));
    }
    const FString NextTarget = String(L, "walk");
    if (NextTarget != Target)
    {
        Target = NextTarget;
        Path.Reset();
        WalkSeconds = 0;
    }
    if (!bSaving && Flag(L, "save"))
    {
        SaveData = String(L, "save");
        bSaving = true;
    }
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    bDevStep=Flag(L,"devStep");
    if (Flag(L,"devSave") || Flag(L,"devLog"))
    {
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("HarborQA");
        IFileManager::Get().MakeDirectory(*Dir,true);
        bool bOk=true;
        const FString Test=String(L,"devSave"), Log=String(L,"devLog");
        if (!Test.IsEmpty())
        {
            const FString TestFile=Dir/TEXT("Test.v1");
            bOk=FFileHelper::SaveStringToFile(Test,*(TestFile+TEXT(".tmp")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
                && IFileManager::Get().Move(*TestFile,*(TestFile+TEXT(".tmp")),true);
        }
        if (!Log.IsEmpty()) bOk=FFileHelper::SaveStringToFile(Log,*(Dir/(TEXT("Scene-")+FGuid::NewGuid().ToString()+TEXT(".csv"))),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && bOk;
        DevWriteResult=bOk ? 1 : 0;
    }
#endif
    RefreshGuide();
}

void UYogHarborSubsystem::Minute(int32 Now)
{
    Request(TEXT("tick"), FString(), Now);
    if (bSaving)
    {
        const bool bOK = Save(SaveData);
        SaveData.Reset();
        Request(TEXT("saved"), FString(), bOK ? 1 : 0);
        bSaving = false;
        UE_LOG(LogYogHarbor, Display, TEXT("Wake %d save=%d"), Now, bOK);
    }
}

void UYogHarborSubsystem::Interact()
{
    if (bActive && !Game && !bTiming && PC.IsValid() && OpenPage.IsEmpty() && !PC->IsGameplayInputBlocked()
        && !PC->BuildPlacement->IsPlacing())
    {
        RefreshFocus();
        if (!Selected.IsEmpty()) Request(TEXT("open"), Selected);
    }
}

void UYogHarborSubsystem::StartGame()
{
    ActiveGameToken=GameToken;
    if (GamePath==TEXT("timing") || IsCraft()) { BeginTiming(); return; }
    UClass* WidgetClass = LoadClass<UYogMinigameWidget>(nullptr, *GamePath);
    Game = WidgetClass ? CreateWidget<UYogMinigameWidget>(PC.Get(), WidgetClass) : nullptr;
    if (!Game)
    {
        Request(TEXT("score"), TEXT("cancel:0:")+ActiveGameToken);
        return;
    }
    PC->EnterConversationMode();
    Game->OnFinishedNative.AddUObject(this, &ThisClass::FinishGame);
    Game->SetAnchorsInViewport(FAnchors(.5f,.5f));
    Game->SetAlignmentInViewport(FVector2D(.5f,.5f));
    Game->AddToViewport(60);
    Game->SetUserFocus(PC.Get());
    Game->BeginMinigame(nullptr, Cast<APlayerCharacterBase>(PC->GetPawn()));
}

void UYogHarborSubsystem::FinishGame(bool bSuccess, float Score)
{
    if (!Game || !PC.IsValid()) return;
    const FString Outcome = Game->WasCancelled() ? TEXT("cancel") : bSuccess ? TEXT("win") : TEXT("fail");
    Game->OnFinishedNative.RemoveAll(this);
    Game->RemoveFromParent();
    Game = nullptr;
    PC->ExitConversationMode();
    Request(TEXT("score"), FString::Printf(TEXT("%s:%.2f:%s"), *Outcome, Score, *ActiveGameToken));
}

void UYogHarborSubsystem::Tick(float DeltaTime)
{
    for (int32 I=0;I<Feed.Num();++I)
        Feed[I]->SetRenderOpacity(OpenPage.IsEmpty() ? float(FMath::Clamp(FeedUntil[I]-FPlatformTime::Seconds(),0.,1.)) : 0.f);
    Super::Tick(DeltaTime);
    if (bDisabled) return;
    if (Session < 0)
    {
        if (!GetWorld()->HasBegunPlay() || !GetWorld()->GetGameViewport()) return;
        bDistrict=GetWorld()->GetMapName().EndsWith(TEXT("Harbor")) || GetWorld()->GetMapName().EndsWith(TEXT("TideLane"));
        if (!bDistrict && !GetWorld()->GetMapName().EndsWith(TEXT("BuildTest")))
        {
            bDisabled = true;
            return;
        }
        AYogBuildPlayerController* Player = Cast<AYogBuildPlayerController>(GetWorld()->GetFirstPlayerController());
        if (!Player || !Player->IsLocalController() || !Player->GetPawn()) return;
        bDisabled = !Start(Player);
        return;
    }
    if (!PC.IsValid() || !PC->GetPawn() || !Clock.IsValid()) return;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (DevWriteResult>=0)
    {
        const int32 Result=DevWriteResult;
        DevWriteResult=-1;
        Request(TEXT("gmSaved"),FString(),Result);
    }
    if (bAutoplay) DriveScenario(DeltaTime);
    if (bDevStep) { Request(TEXT("gmStep")); return; }
#endif
    if (bTiming) { Timing(DeltaTime); return; }
    if (Game) return;
    if (!GamePath.IsEmpty())
    {
        StartGame();
        return;
    }
    if (bActive)
    {
        if (OpenPage==TEXT("broadcast") && (BroadcastSeconds+=DeltaTime)>=2.f)
            Request(TEXT("ready"));
        UpdatePeople(DeltaTime);
        RefreshFocus();
        RefreshGuide();
    }
    if (!bDistrict && PC->WasInputKeyJustPressed(EKeys::H) && (!OpenPage.IsEmpty() ||
        (!PC->IsGameplayInputBlocked() && !PC->BuildPlacement->IsPlacing())))
    {
        Request(TEXT("open"), TEXT("home"));
        return;
    }
    if (!bActive || !OpenPage.IsEmpty() || Clock->IsClockPaused()) return;
    if (AdvanceUntil > 0)
    {
        const int32 Minutes = AdvanceUntil - FMath::FloorToInt32(Clock->GetTotalMinutes());
        if (bOpeningScene)
        {
            // Lua can end a wait without pausing, e.g. at a new offer or a power cut.
            for (int32 Minute = 0; Minute < Minutes && AdvanceUntil > 0 && !Clock->IsClockPaused(); ++Minute)
            {
                Clock->AdvanceMinutes(1);
            }
        }
        else Clock->AdvanceMinutes(Minutes);
        return;
    }
    if (PC->IsGameplayInputBlocked()) return;
    if (!Target.IsEmpty() || bWorking)
    {
        if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::A)
            || PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::D))
        {
            Request(TEXT("cancel"));
        }
        else if (!Target.IsEmpty()) Walk(DeltaTime);
    }
}
