#include "DungeonRTS/DungeonCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

ADungeonCameraPawn::ADungeonCameraPawn()
{
	PrimaryActorTick.bCanEverTick = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->SetUsingAbsoluteRotation(true);
	Camera->bUsePawnControlRotation = false;
	Camera->FieldOfView = CameraFOV;

	StartDistance = FMath::Max(StartDistance, 1.f);
	Distance = FMath::Clamp(StartDistance, MinDistance, MaxDistance);
	UpdateCameraTransform();
}

void ADungeonCameraPawn::UpdateCameraTransform()
{
	const FRotator Rotation(CameraPitch, CameraYaw, 0.f);
	Camera->SetWorldRotation(Rotation);
	Camera->SetRelativeLocation(Root->GetComponentQuat().UnrotateVector(-Rotation.Vector() * Distance));
}

void ADungeonCameraPawn::ApplyPan(const FVector2D& Direction, float DeltaSeconds)
{
	if (Direction.IsNearlyZero())
	{
		return;
	}

	const FRotationMatrix Basis(FRotator(0.f, CameraYaw, 0.f));
	const FVector Forward = Basis.GetUnitAxis(EAxis::X);
	const FVector Right = Basis.GetUnitAxis(EAxis::Y);

	// Pan faster when zoomed out so crossing the map takes the same time at any zoom.
	const double SpeedScale = FMath::Clamp(Distance / StartDistance, 0.4f, 10.f);
	const FVector Delta = (Forward * Direction.Y + Right * Direction.X) * (PanSpeed * SpeedScale * DeltaSeconds);

	FVector Location = GetActorLocation() + Delta;
	Location.X = FMath::Clamp(Location.X, Bounds.Min.X, Bounds.Max.X);
	Location.Y = FMath::Clamp(Location.Y, Bounds.Min.Y, Bounds.Max.Y);
	SetActorLocation(Location);
}

void ADungeonCameraPawn::ApplyZoom(float Steps)
{
	if (FMath::IsNearlyZero(Steps))
	{
		return;
	}

	Distance = FMath::Clamp(Distance * FMath::Pow(ZoomFactor, -Steps), MinDistance, MaxDistance);
	UpdateCameraTransform();
}

void ADungeonCameraPawn::SetFocus(const FVector& Location)
{
	FVector Clamped = Location;
	Clamped.X = FMath::Clamp(Clamped.X, Bounds.Min.X, Bounds.Max.X);
	Clamped.Y = FMath::Clamp(Clamped.Y, Bounds.Min.Y, Bounds.Max.Y);
	SetActorLocation(Clamped);
}

void ADungeonCameraPawn::FrameKeep(const FVector& Focus, float Span, bool bExterior)
{
	CameraPitch = bExterior ? -24.f : -45.f;
	if (!bExterior) CameraYaw = 75.f;
	Distance = bExterior ? FMath::Max(Span * 2.65f, 11600.f) : StartDistance;
	SetFocus(Focus);
	UpdateCameraTransform();
}

void ADungeonCameraPawn::SetBounds(const FBox2D& InBounds)
{
	Bounds = InBounds;
}
