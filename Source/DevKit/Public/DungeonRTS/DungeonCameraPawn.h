#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "DungeonCameraPawn.generated.h"

class UCameraComponent;
class USceneComponent;

/**
 * Top-down RTS camera. The pawn's location is the point on the floor the camera looks at; the camera
 * hangs behind it at a fixed pitch. The player controller feeds it pan and zoom each frame.
 */
UCLASS(NotPlaceable)
class DEVKIT_API ADungeonCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ADungeonCameraPawn();

	/** Direction on screen: X right, Y up, each in -1..1. */
	void ApplyPan(const FVector2D& Direction, float DeltaSeconds);

	/** Positive zooms in. */
	void ApplyZoom(float Steps);

	void SetFocus(const FVector& Location);
	void FrameKeep(const FVector& Focus, float Span, bool bExterior);

	/** World-space XY limits for the focus point. */
	void SetBounds(const FBox2D& InBounds);

	// Warcraft III style defaults: close, steep-ish pitch, narrow FOV so units keep their proportions.
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm/s"))
	float PanSpeed = 2000.f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MinDistance = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MaxDistance = 32000.f;

	/** Distance multiplier per wheel notch, so zooming feels the same near and far. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "1.01"))
	float ZoomFactor = 1.15f;

	/** Distance the camera starts at, clamped to the min and max above. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float StartDistance = 6200.f;

	/** Horizontal field of view in degrees. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "20", ClampMax = "90", Units = "deg"))
	float CameraFOV = 40.f;

	/** World-space pitch and heading. Look slightly across the +Y processional axis. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraPitch = -45.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraYaw = 75.f;

private:
	void UpdateCameraTransform();

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	float Distance = 6200.f;
	FBox2D Bounds = FBox2D(FVector2D(-1.0e9, -1.0e9), FVector2D(1.0e9, 1.0e9));
};
