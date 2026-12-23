#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "InnBTutorialSubsystem.generated.h"

namespace InnB { struct FPlay; }

/** Opt-in, single-view castle and tavern trial on the existing TideLane set. */
UCLASS()
class UInnBTutorialSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

private:
    TSharedPtr<InnB::FPlay> Session;
};
