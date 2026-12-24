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

	/** World-space XY limits for the focus point. */
	void SetBounds(const FBox2D& InBounds);

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm/s"))
	float PanSpeed = 2200.f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MinDistance = 900.f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MaxDistance = 5200.f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float ZoomStep = 250.f;

	/** Degrees. The yaw puts +Y (the dungeon's far end) at the top of the screen. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraPitch = -58.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraYaw = 90.f;

private:
	void UpdateCameraTransform();

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	float Distance = 2800.f;
	FBox2D Bounds = FBox2D(FVector2D(-1.0e9, -1.0e9), FVector2D(1.0e9, 1.0e9));
};
