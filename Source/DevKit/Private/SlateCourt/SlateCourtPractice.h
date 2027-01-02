#pragma once

#include "CoreMinimal.h"

class USceneComponent;

namespace GuildFlow01::Art
{
    void SlateCourtFixture(USceneComponent* Parent, const FVector& Source, const FVector& Aim,
                           const FLinearColor& Colour, float Lumens, float Width, float Height,
                           float Reach, bool bHood);
}
