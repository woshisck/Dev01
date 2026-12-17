#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Character/YogBuildPlayerController.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "YogHarborGameMode.generated.h"

UCLASS()
class UYogHarborLoadingScreen final : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
};

// Harbor owns its camera and controls. BuildTest keeps its Blueprint defaults.
UCLASS()
class AYogHarborGameMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AYogHarborGameMode();
    virtual void StartPlay() override;
};

UCLASS()
class AYogHarborCharacter final : public ACharacter
{
    GENERATED_BODY()
public:
    AYogHarborCharacter();
};

UCLASS()
class AYogHarborController final : public AYogBuildPlayerController
{
    GENERATED_BODY()
public:
    AYogHarborController();
    virtual void SetupInputComponent() override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PlayerTick(float DeltaSeconds) override;
};
