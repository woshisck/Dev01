#include "Time/YogGameClockSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "System/YogSettings.h"

#define LOCTEXT_NAMESPACE "YogGameClock"

DEFINE_LOG_CATEGORY_STATIC(LogYogClock, Log, All);

static int32 GYogClockDebug = 0;
static FAutoConsoleVariableRef CVarYogClockDebug(
	TEXT("yog.Clock.Debug"),
	GYogClockDebug,
	TEXT("1 = on-screen game clock readout (day, speed, measured rate, timers) plus hourly log lines."));

static UYogGameClockSubsystem* YogClock_FromWorld(UWorld* World)
{
	UYogGameClockSubsystem* Clock = World ? World->GetSubsystem<UYogGameClockSubsystem>() : nullptr;
	if (!Clock)
	{
		UE_LOG(LogYogClock, Warning, TEXT("No game clock in this world (only game worlds have one)."));
	}
	return Clock;
}

static void YogClock_CmdScale(const TArray<FString>& Args, UWorld* World)
{
	UYogGameClockSubsystem* Clock = YogClock_FromWorld(World);
	if (!Clock || Args.IsEmpty())
	{
		return;
	}
	Clock->SetTimeScale(FCString::Atoi(*Args[0]));
}

static void YogClock_CmdPause(const TArray<FString>& Args, UWorld* World)
{
	UYogGameClockSubsystem* Clock = YogClock_FromWorld(World);
	if (!Clock)
	{
		return;
	}
	const bool bPause = Args.IsEmpty() ? !Clock->HasPauseSource(TEXT("Manual")) : FCString::Atoi(*Args[0]) != 0;
	Clock->SetClockPaused(bPause);
}

static void YogClock_CmdSkip(const TArray<FString>& Args, UWorld* World)
{
	UYogGameClockSubsystem* Clock = YogClock_FromWorld(World);
	if (!Clock || Args.IsEmpty())
	{
		return;
	}
	Clock->DebugSkipMinutes(FCString::Atof(*Args[0]));
}

static void YogClock_CmdStatus(const TArray<FString>& Args, UWorld* World)
{
	const UYogGameClockSubsystem* Clock = YogClock_FromWorld(World);
	if (!Clock)
	{
		return;
	}
	const TCHAR* State = !Clock->IsClockRunning() ? TEXT("IDLE") : (Clock->IsClockPaused() ? TEXT("PAUSED") : TEXT("RUNNING"));
	UE_LOG(LogYogClock, Display, TEXT("%s | %s | speed %dx (max %dx) | 1 game min = %.3f s real"),
		*Clock->GetClockText().ToString(), State,
		Clock->GetTimeScale(), Clock->GetMaxTimeScale(), Clock->GetRealSecondsPerGameMinute());
}

static FAutoConsoleCommandWithWorldAndArgs CmdYogClockScale(
	TEXT("yog.Clock.Scale"),
	TEXT("yog.Clock.Scale <1..MaxTimeScale>  Set the fast-forward multiplier."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&YogClock_CmdScale));

static FAutoConsoleCommandWithWorldAndArgs CmdYogClockPause(
	TEXT("yog.Clock.Pause"),
	TEXT("yog.Clock.Pause [0|1]  Pause / resume the game clock; no argument toggles."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&YogClock_CmdPause));

static FAutoConsoleCommandWithWorldAndArgs CmdYogClockSkip(
	TEXT("yog.Clock.Skip"),
	TEXT("yog.Clock.Skip <game minutes>  Jump the clock forward (60 = one hour, 1440 = one day)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&YogClock_CmdSkip));

static FAutoConsoleCommandWithWorldAndArgs CmdYogClockStatus(
	TEXT("yog.Clock.Status"),
	TEXT("yog.Clock.Status  Print the clock state to the log once."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&YogClock_CmdStatus));

// Shortest loop interval. A zero-interval looping timer would fire forever inside one tick.
static constexpr double YogClock_MinLoopMinutes = 0.01;

// Upper bound on clock steps per frame, so a runaway timer chain cannot hang the game thread.
static constexpr int32 YogClock_MaxStepsPerTick = 10000;

UYogGameClockSubsystem* UYogGameClockSubsystem::GetGameClock(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UYogGameClockSubsystem>() : nullptr;
}

bool UYogGameClockSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UYogGameClockSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UYogSettings* Settings = UYogSettings::Get();
	const int32 StartHour = Settings ? FMath::Clamp(Settings->StartHour, 0, 23) : 6;
	NowMinutes = StartHour * MinutesPerHour;
}

TStatId UYogGameClockSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UYogGameClockSubsystem, STATGROUP_Tickables);
}

void UYogGameClockSubsystem::StartClock()
{
	if (bRunning)
	{
		return;
	}
	bRunning = true;
	UE_LOG(LogYogClock, Log, TEXT("Clock started at %s, speed %dx."), *GetClockText().ToString(), TimeScale);

	OnDayStarted.Broadcast(GetCurrentDay());
	OnHourChanged.Broadcast(GetCurrentDay(), GetHour());
}

void UYogGameClockSubsystem::SetClockPaused(bool bInPaused)
{
	SetPauseSource(TEXT("Manual"), bInPaused);
}

void UYogGameClockSubsystem::RestoreCalendar(int32 AbsoluteMinute)
{
	// Wake snapshots own their production deadlines. Keep unrelated timers' remaining durations.
	const double Restored = FMath::Max(0, AbsoluteMinute);
	for (FGameTimer& Timer : Timers)
	{
		Timer.FireAt += Restored - NowMinutes;
	}
	NowMinutes = Restored;
}

void UYogGameClockSubsystem::AdvanceMinutes(int32 Minutes)
{
	if (bRunning && !bPaused && Minutes > 0)
	{
		AdvanceTo(NowMinutes + Minutes);
	}
}

void UYogGameClockSubsystem::SetPauseSource(FName Source, bool bActive)
{
	if (Source.IsNone())
	{
		return;
	}
	if (bActive)
	{
		PauseSources.Add(Source);
	}
	else
	{
		PauseSources.Remove(Source);
	}
	const bool bInPaused = !PauseSources.IsEmpty();
	if (bPaused == bInPaused)
	{
		return;
	}
	bPaused = bInPaused;
	UE_LOG(LogYogClock, Log, TEXT("Clock %s at %s."), bPaused ? TEXT("paused") : TEXT("resumed"), *GetClockText().ToString());
	OnClockPaused.Broadcast(bPaused);
}

int32 UYogGameClockSubsystem::GetMaxTimeScale() const
{
	const UYogSettings* Settings = UYogSettings::Get();
	return Settings ? FMath::Max(1, Settings->MaxTimeScale) : 5;
}

void UYogGameClockSubsystem::SetTimeScale(int32 NewTimeScale)
{
	NewTimeScale = FMath::Clamp(NewTimeScale, 1, GetMaxTimeScale());
	if (NewTimeScale == TimeScale)
	{
		return;
	}
	TimeScale = NewTimeScale;
	UE_LOG(LogYogClock, Log, TEXT("Speed %dx: 1 game min = %.3f s real, 1 game day = %.1f s real."),
		TimeScale, GetRealSecondsPerGameMinute(), GetRealSecondsPerGameMinute() * MinutesPerDay);
	OnTimeScaleChanged.Broadcast(TimeScale);
}

void UYogGameClockSubsystem::StepTimeScale(int32 Direction)
{
	if (Direction == 0)
	{
		return;
	}
	SetTimeScale(TimeScale + (Direction > 0 ? 1 : -1));
}

int32 UYogGameClockSubsystem::GetCurrentDay() const
{
	return FMath::FloorToInt32(NowMinutes / MinutesPerDay) + 1;
}

int32 UYogGameClockSubsystem::GetHour() const
{
	return FMath::FloorToInt32(FMath::Fmod(NowMinutes, MinutesPerDay) / MinutesPerHour);
}

int32 UYogGameClockSubsystem::GetMinute() const
{
	return FMath::FloorToInt32(FMath::Fmod(NowMinutes, MinutesPerHour));
}

float UYogGameClockSubsystem::GetDayProgress() const
{
	return static_cast<float>(FMath::Fmod(NowMinutes, MinutesPerDay) / MinutesPerDay);
}

FText UYogGameClockSubsystem::GetClockText() const
{
	FNumberFormattingOptions TwoDigits;
	TwoDigits.MinimumIntegralDigits = 2;
	return FText::Format(LOCTEXT("ClockFormat", "Day {0}  {1}:{2}"),
		FText::AsNumber(GetCurrentDay()),
		FText::AsNumber(GetHour(), &TwoDigits),
		FText::AsNumber(GetMinute(), &TwoDigits));
}

float UYogGameClockSubsystem::GetRealSecondsPerGameMinute() const
{
	const UYogSettings* Settings = UYogSettings::Get();
	const double DayLength = Settings ? FMath::Max(10.0, static_cast<double>(Settings->DayLengthSeconds)) : 300.0;
	return static_cast<float>(DayLength / MinutesPerDay / TimeScale);
}

void UYogGameClockSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const double Before = NowMinutes;
	const float SecondsPerMinute = GetRealSecondsPerGameMinute();
	if (bRunning && !bPaused && SecondsPerMinute > KINDA_SMALL_NUMBER)
	{
		AdvanceTo(NowMinutes + DeltaTime / SecondsPerMinute);
	}

	if (GYogClockDebug > 0)
	{
		DrawDebugInfo(DeltaTime, NowMinutes - Before);
	}
}

void UYogGameClockSubsystem::DebugSkipMinutes(float Minutes)
{
	if (Minutes <= 0.f)
	{
		return;
	}
	const FString From = GetClockText().ToString();
	AdvanceTo(NowMinutes + Minutes);
	UE_LOG(LogYogClock, Log, TEXT("Skipped %.1f game min: %s -> %s."), Minutes, *From, *GetClockText().ToString());
}

void UYogGameClockSubsystem::DrawDebugInfo(float DeltaTime, double MinutesAdvanced)
{
#if !UE_BUILD_SHIPPING
	if (!GEngine || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// Smoothed over roughly half a second so the readout is steady but still reacts to a speed change.
	const double InstantRate = MinutesAdvanced / DeltaTime;
	const double Blend = FMath::Clamp(DeltaTime * 2.0, 0.0, 1.0);
	DebugMeasuredRate = FMath::Lerp(DebugMeasuredRate, InstantRate, Blend);

	const float SecondsPerMinute = GetRealSecondsPerGameMinute();
	const bool bAdvancing = bRunning && !bPaused && SecondsPerMinute > KINDA_SMALL_NUMBER;
	const double ExpectedRate = bAdvancing ? 1.0 / SecondsPerMinute : 0.0;
	const TCHAR* State = !bRunning ? TEXT("IDLE (clock not started - not a build map?)") : (bPaused ? TEXT("PAUSED") : TEXT("RUNNING"));

	FString NextTimer = TEXT("none");
	const int32 NextIndex = FindEarliestTimerIndex();
	if (NextIndex != INDEX_NONE)
	{
		const double Remaining = FMath::Max(0.0, Timers[NextIndex].FireAt - NowMinutes);
		NextTimer = FString::Printf(TEXT("#%d in %.1f game min (%.1f s real)"),
			Timers[NextIndex].Handle, Remaining, Remaining * SecondsPerMinute);
	}

	// Fixed keys so each line updates in place instead of scrolling; the newest key draws on top.
	const FColor Color = bAdvancing ? FColor::Cyan : FColor::Orange;
	const uint64 KeyBase = 0x59C10C00;
	GEngine->AddOnScreenDebugMessage(KeyBase + 3, 0.f, Color,
		FString::Printf(TEXT("[GameClock] Timers: %d active, next %s"), Timers.Num(), *NextTimer));
	GEngine->AddOnScreenDebugMessage(KeyBase + 2, 0.f, Color,
		FString::Printf(TEXT("[GameClock] Measured %.2f game min/s (expected %.2f)"), DebugMeasuredRate, ExpectedRate));
	GEngine->AddOnScreenDebugMessage(KeyBase + 1, 0.f, Color,
		FString::Printf(TEXT("[GameClock] Speed %dx / max %dx | 1 game min = %.3f s | 1 game day = %.1f s real"),
			TimeScale, GetMaxTimeScale(), SecondsPerMinute, SecondsPerMinute * MinutesPerDay));
	GEngine->AddOnScreenDebugMessage(KeyBase + 0, 0.f, Color,
		FString::Printf(TEXT("[GameClock] %s (survived %d) | %s"), *GetClockText().ToString(), GetDaysSurvived(), State));
#endif
}

void UYogGameClockSubsystem::AdvanceTo(double TargetMinutes)
{
	const bool bStartedPaused = bPaused; // Only explicit debug skips may start paused.
	// Walk the frame's time span stop by stop (hour boundaries and timer deadlines in order), so at
	// 5x a production that finishes at 23:50 still completes before the 00:00 day event fires, and a
	// callback reading the clock sees its own fire time rather than the end of the frame.
	for (int32 Step = 0; Step < YogClock_MaxStepsPerTick; ++Step)
	{
		const double NextHourAt = (FMath::FloorToDouble(NowMinutes / MinutesPerHour) + 1.0) * MinutesPerHour;

		const double NextMinute = FMath::FloorToDouble(NowMinutes) + 1.0;
		double StopAt = OnMinuteBoundary.IsBound() ? FMath::Min(TargetMinutes, NextMinute) : TargetMinutes;
		bool bHourBoundary = false;
		if (NextHourAt <= StopAt)
		{
			StopAt = NextHourAt;
			bHourBoundary = true;
		}

		const int32 EarliestIndex = FindEarliestTimerIndex();
		if (EarliestIndex != INDEX_NONE && Timers[EarliestIndex].FireAt < StopAt)
		{
			StopAt = Timers[EarliestIndex].FireAt;
			bHourBoundary = false;
		}

		NowMinutes = FMath::Max(NowMinutes, StopAt);
		FireDueTimers();

		if (bHourBoundary)
		{
			const int32 Day = GetCurrentDay();
			const int32 Hour = GetHour();
			if (Hour == 0)
			{
				UE_LOG(LogYogClock, Log, TEXT("Day %d started (%d survived)."), Day, Day - 1);
				OnDayStarted.Broadcast(Day);
			}
			else if (GYogClockDebug > 0)
			{
				UE_LOG(LogYogClock, Log, TEXT("%s"), *GetClockText().ToString());
			}
			OnHourChanged.Broadcast(Day, Hour);
		}

		if (NowMinutes == NextMinute)
		{
			OnMinuteBoundary.Broadcast(FMath::FloorToInt32(NowMinutes));
		}
		if (NowMinutes >= TargetMinutes || (bPaused && !bStartedPaused))
		{
			return;
		}
	}

	UE_LOG(LogYogClock, Warning, TEXT("Step limit hit; stopping at the last processed boundary."));
}

void UYogGameClockSubsystem::FireDueTimers()
{
	for (int32 Guard = 0; Guard < YogClock_MaxStepsPerTick; ++Guard)
	{
		const int32 Index = FindEarliestTimerIndex();
		if (Index == INDEX_NONE || Timers[Index].FireAt > NowMinutes)
		{
			return;
		}

		// Copy out before executing: the callback may set or clear timers and reallocate the array.
		const FYogGameTimerDelegate Delegate = Timers[Index].Delegate;
		const int32 Handle = Timers[Index].Handle;
		if (Timers[Index].bLoop)
		{
			Timers[Index].FireAt += Timers[Index].Interval;
		}
		else
		{
			Timers.RemoveAtSwap(Index);
		}

		if (!Delegate.IsBound())
		{
			// The owner was destroyed without clearing its timer; drop the dead loop.
			ClearGameTimer(Handle);
			continue;
		}
		Delegate.Execute();
	}
}

int32 UYogGameClockSubsystem::FindEarliestTimerIndex() const
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Timers.Num(); ++Index)
	{
		if (Best == INDEX_NONE || Timers[Index].FireAt < Timers[Best].FireAt ||
			(Timers[Index].FireAt == Timers[Best].FireAt && Timers[Index].Handle < Timers[Best].Handle))
		{
			Best = Index;
		}
	}
	return Best;
}

const UYogGameClockSubsystem::FGameTimer* UYogGameClockSubsystem::FindTimer(int32 Handle) const
{
	return Timers.FindByPredicate([Handle](const FGameTimer& Timer)
	{
		return Timer.Handle == Handle;
	});
}

int32 UYogGameClockSubsystem::SetGameTimer(FYogGameTimerDelegate Delegate, float DelayMinutes, bool bLoop)
{
	if (!Delegate.IsBound())
	{
		return 0;
	}

	FGameTimer& Timer = Timers.AddDefaulted_GetRef();
	Timer.Handle = NextHandle++;
	Timer.bLoop = bLoop;
	Timer.Interval = FMath::Max(static_cast<double>(DelayMinutes), bLoop ? YogClock_MinLoopMinutes : 0.0);
	Timer.FireAt = NowMinutes + Timer.Interval;
	Timer.Delegate = MoveTemp(Delegate);
	return Timer.Handle;
}

void UYogGameClockSubsystem::ClearGameTimer(int32 Handle)
{
	if (Handle <= 0)
	{
		return;
	}
	Timers.RemoveAll([Handle](const FGameTimer& Timer)
	{
		return Timer.Handle == Handle;
	});
}

bool UYogGameClockSubsystem::IsGameTimerActive(int32 Handle) const
{
	return FindTimer(Handle) != nullptr;
}

float UYogGameClockSubsystem::GetGameTimerRemaining(int32 Handle) const
{
	const FGameTimer* Timer = FindTimer(Handle);
	return Timer ? static_cast<float>(FMath::Max(0.0, Timer->FireAt - NowMinutes)) : -1.f;
}

#undef LOCTEXT_NAMESPACE
