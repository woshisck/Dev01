#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GuildTrialSubsystem.generated.h"

namespace GuildTrial { struct FPlay; }
namespace GuildFlow01 { struct FGame; }

/** Original story on TideLane by default, with separate opt-in playtests. */
UCLASS()
class UGuildTrialSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    bool UsesStoryCamera() const { return Story.IsValid(); }
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

private:
    TSharedPtr<GuildTrial::FPlay> Session;
    TSharedPtr<GuildFlow01::FGame> Story;
};
