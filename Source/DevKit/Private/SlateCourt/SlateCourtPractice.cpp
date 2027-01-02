#include "SlateCourtPractice.h"

#include "Components/RectLightComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

// Only called for the explicitly selected Vesper practice set. Distances
// are centimetres. The board's camera has its own (brighter) exposure.
// Keep the ratios of the hood and the service lights on the stone layer.
namespace GuildFlow01::Art
{
    void SlateCourtFixture(USceneComponent* Parent, const FVector& Source, const FVector& Aim,
                           const FLinearColor& Colour, float Lumens, float Width, float Height,
                           float Reach, bool bHood)
    {
        if (!Parent) return;
        URectLightComponent* Light = NewObject<URectLightComponent>(Parent->GetOwner());
        Light->SetupAttachment(Parent);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocationAndRotation(Source,(Aim-Source).Rotation());
        Light->SetLightingChannels(false,false,true);
        Light->SetLightColor(Colour);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(Lumens);
        Light->SetAttenuationRadius(Reach);
        Light->SetSourceWidth(Width);
        Light->SetSourceHeight(Height);
        Light->SetBarnDoorAngle(bHood ? 12.f : 36.f);
        Light->SetBarnDoorLength(bHood ? 42.f : 26.f);
        Light->SetCastShadows(true);
        Light->SetIndirectLightingIntensity(1.2f);
        Light->SetVolumetricScatteringIntensity(0.f);
        Light->RegisterComponent();
    }
}
