#pragma once

#include "CoreMinimal.h"
#include "YogFishingTypes.generated.h"

UENUM(BlueprintType)
enum class EYogFishingState : uint8
{
	Idle,
	/** The player is holding the mouse button over valid water; casting when the hold completes. */
	Holding,
	/** Line is going out; input is locked. */
	Casting,
	/** Line is in the water, waiting for a bite. */
	Waiting,
	/** A fish is on; the player has BiteWindow seconds to react. */
	Bite
};

UENUM(BlueprintType)
enum class EYogFishingResult : uint8
{
	/** The player reacted inside the bite window. */
	Caught,
	/** The bite window ran out. */
	Escaped,
	/** The player reeled in before a bite. */
	Cancelled,
	/** Death, stun, being pushed away, or the water going away. */
	Interrupted
};

/** Per-water tuning for one fishing session. */
USTRUCT(BlueprintType)
struct FYogFishingSettings
{
	GENERATED_BODY()

	/** How long (s) the left mouse button must be held over valid water before the line is cast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float CastHoldTime = 0.5f;

	/** Time (s) the line takes to go out; the player cannot act and presses are ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float CastDuration = 0.6f;

	/** Shortest wait (s) between the line landing and a bite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float BiteDelayMin = 3.f;

	/** Longest wait (s) between the line landing and a bite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0", Units = "s"))
	float BiteDelayMax = 8.f;

	/** How long (s) the player has to press the interact key after a bite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fishing", meta = (ClampMin = "0.1", Units = "s"))
	float BiteWindow = 1.f;
};
