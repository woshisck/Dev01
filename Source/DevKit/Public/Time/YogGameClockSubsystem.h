#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "YogGameClockSubsystem.generated.h"

DECLARE_DYNAMIC_DELEGATE(FYogGameTimerDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogDayStartedSignature, int32, Day);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FYogHourChangedSignature, int32, Day, int32, Hour);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogTimeScaleChangedSignature, int32, TimeScale);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FYogClockPausedSignature, bool, bPaused);

/**
 * In-game calendar. One game day (1440 game minutes) lasts DayLengthSeconds of real time at 1x
 * (Project Settings > Yog > Time, 300 s by default).
 *
 * Anything with a duration in game time (production, building behaviour, timed events) schedules
 * through SetGameTimer rather than the world timer manager, so it follows the player's fast-forward
 * choice. TimeScale only speeds up this clock: player movement, combat and animation keep running at
 * normal speed.
 *
 * The clock is idle until StartClock; AYogBuildGameMode starts it, so combat maps never count days.
 */
UCLASS()
class DEVKIT_API UYogGameClockSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static constexpr double MinutesPerHour = 60.0;
	static constexpr double MinutesPerDay = 1440.0;

	UFUNCTION(BlueprintPure, Category = "Time", meta = (WorldContext = "WorldContextObject"))
	static UYogGameClockSubsystem* GetGameClock(const UObject* WorldContextObject);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION(BlueprintCallable, Category = "Time")
	void StartClock();

	UFUNCTION(BlueprintPure, Category = "Time")
	bool IsClockRunning() const { return bRunning; }

	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetClockPaused(bool bInPaused);

	/** Each owner sets and clears only its own key. Repeated notifications are harmless. */
	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetPauseSource(FName Source, bool bActive);

	bool HasPauseSource(FName Source) const { return PauseSources.Contains(Source); }
	void RestoreCalendar(int32 AbsoluteMinute);
	void AdvanceMinutes(int32 Minutes);
	DECLARE_MULTICAST_DELEGATE_OneParam(FMinuteBoundary, int32);
	FMinuteBoundary OnMinuteBoundary;

	UFUNCTION(BlueprintPure, Category = "Time")
	bool IsClockPaused() const { return bPaused; }

	// ---- Fast-forward ----

	/** Clamped to 1 .. MaxTimeScale. */
	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetTimeScale(int32 NewTimeScale);

	/** +1 / -1 steps through 1x .. MaxTimeScale x without wrapping. */
	UFUNCTION(BlueprintCallable, Category = "Time")
	void StepTimeScale(int32 Direction);

	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetTimeScale() const { return TimeScale; }

	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetMaxTimeScale() const;

	// ---- Calendar ----

	/** Game minutes elapsed since 00:00 of day 1. */
	UFUNCTION(BlueprintPure, Category = "Time")
	double GetTotalMinutes() const { return NowMinutes; }

	/** 1-based day number. */
	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetCurrentDay() const;

	/** Whole days the player has lived through, i.e. midnights passed. */
	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetDaysSurvived() const { return GetCurrentDay() - 1; }

	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetHour() const;

	UFUNCTION(BlueprintPure, Category = "Time")
	int32 GetMinute() const;

	/** 0 at midnight, 0.5 at noon, approaching 1 at the end of the day. */
	UFUNCTION(BlueprintPure, Category = "Time")
	float GetDayProgress() const;

	/** "Day 3  07:45". */
	UFUNCTION(BlueprintPure, Category = "Time")
	FText GetClockText() const;

	/** Real seconds one game minute takes at the current time scale. */
	UFUNCTION(BlueprintPure, Category = "Time")
	float GetRealSecondsPerGameMinute() const;

	// ---- Game-time timers ----

	/**
	 * Calls Delegate after DelayMinutes of game time, repeating every DelayMinutes when bLoop.
	 * Returns a handle > 0. Lua: Clock:SetGameTimer({ self, self.Func }, 30, true).
	 */
	UFUNCTION(BlueprintCallable, Category = "Time")
	int32 SetGameTimer(FYogGameTimerDelegate Delegate, float DelayMinutes, bool bLoop = false);

	UFUNCTION(BlueprintCallable, Category = "Time")
	void ClearGameTimer(int32 Handle);

	UFUNCTION(BlueprintPure, Category = "Time")
	bool IsGameTimerActive(int32 Handle) const;

	/** -1 when the handle is not active. */
	UFUNCTION(BlueprintPure, Category = "Time")
	float GetGameTimerRemaining(int32 Handle) const;

	/** Debug: jumps the clock forward, firing every timer and hour / day event on the way, in order. */
	UFUNCTION(BlueprintCallable, Category = "Time|Debug")
	void DebugSkipMinutes(float Minutes);

	UPROPERTY(BlueprintAssignable, Category = "Time")
	FYogDayStartedSignature OnDayStarted;

	UPROPERTY(BlueprintAssignable, Category = "Time")
	FYogHourChangedSignature OnHourChanged;

	UPROPERTY(BlueprintAssignable, Category = "Time")
	FYogTimeScaleChangedSignature OnTimeScaleChanged;

	UPROPERTY(BlueprintAssignable, Category = "Time")
	FYogClockPausedSignature OnClockPaused;

private:
	struct FGameTimer
	{
		int32 Handle = 0;
		double FireAt = 0.0;
		double Interval = 0.0;
		bool bLoop = false;
		FYogGameTimerDelegate Delegate;
	};

	void AdvanceTo(double TargetMinutes);
	void DrawDebugInfo(float DeltaTime, double MinutesAdvanced);
	void FireDueTimers();
	int32 FindEarliestTimerIndex() const;
	const FGameTimer* FindTimer(int32 Handle) const;

	TArray<FGameTimer> Timers;
	double NowMinutes = 0.0;
	int32 NextHandle = 1;
	int32 TimeScale = 1;
	bool bRunning = false;
	bool bPaused = false;
	TSet<FName> PauseSources;

	// Smoothed game-minutes-per-real-second actually advanced, to verify the time scale on screen.
	double DebugMeasuredRate = 0.0;
};
