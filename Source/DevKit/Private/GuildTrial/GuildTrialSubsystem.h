#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GuildTrialSubsystem.generated.h"

namespace GuildTrial { struct FPlay; }
namespace GuildFlow01 { struct FGame; }

/** Opt-in, single-view castle and tavern trial on the existing TideLane set. */
UCLASS()
class UGuildTrialSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

private:
    TSharedPtr<GuildTrial::FPlay> Session;
    TSharedPtr<GuildFlow01::FGame> Story;
};
