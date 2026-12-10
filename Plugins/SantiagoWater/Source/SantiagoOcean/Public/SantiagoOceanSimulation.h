// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/StaticArray.h"
#include "HAL/CriticalSection.h"
#include "RenderGraphResources.h"

class FRDGBuilder;
class FRHIGPUBufferReadback;
class FRHITexture;

/**
 * FFT ocean (Tessendorf), ported from GodotOceanWaves. Units are metres and seconds.
 *
 * The simulation writes, per cascade, a displacement map (xyz = along world X, up, along world Y) and a normal map
 * (xy = height gradient along world X / Y, z = dDx/dx, w = foam). Texture u maps to world X / TileLength.
 */
namespace SantiagoOcean
{
	/** Number of wave cascades (tiles of different size that are summed). The material samples exactly this many. */
	static constexpr int32 NumCascades = 3;

	static constexpr float Gravity = 9.81f;

	/** One cascade, already resolved for the current frame. */
	struct FCascadeParams
	{
		/** Size of the square tile this cascade repeats over (m). */
		float TileLength = 88.f;
		/** Scale applied to the geometry (and to the gameplay height/slope). Not used by the simulation itself. */
		float DisplacementScale = 1.f;
		/** Wind speed (m/s). Higher = taller, longer waves. */
		float WindSpeed = 10.f;
		/** Spectrum wind angle (radians). Waves travel OPPOSITE to it, i.e. along WindAngle + PI. */
		float WindAngle = 0.f;
		/** Distance from shore (km). Longer = steeper but less choppy. */
		float FetchLength = 150.f;
		float Swell = 0.8f;
		float Spread = 0.2f;
		float Detail = 1.f;
		/** How far the surface must fold (Jacobian) before foam appears. */
		float Whitecap = 0.5f;
		/** 0..10: how quickly foam builds up versus decays. */
		float FoamAmount = 5.f;
		/** Random seed of the spectrum. */
		FIntPoint Seed = FIntPoint::ZeroValue;

		/** True if the spectrum (everything except DisplacementScale and foam settings) is the same. */
		bool HasSameSpectrum(const FCascadeParams& Other) const;
	};

	SANTIAGOOCEAN_API float JonswapAlpha(float WindSpeed, float FetchMeters);
	SANTIAGOOCEAN_API float JonswapPeakFrequency(float WindSpeed, float FetchMeters);

	/**
	 * Standard deviation (m, time-averaged) of the surface height the simulation produces for this cascade at
	 * DisplacementScale 1, using the same random numbers as the GPU (so it matches this exact sea, not just the
	 * statistical average). Typical crest height above calm water is about twice this.
	 */
	SANTIAGOOCEAN_API float EstimateHeightStdDev(const FCascadeParams& Cascade, float Depth, int32 MapSize);
}

/** Everything one simulation step needs. Copied to the render thread. */
struct FSantiagoOceanFrame
{
	/** Texels per side of every map: 128, 256, 512 or 1024. */
	int32 MapSize = 256;
	/** Water depth (m) for the dispersion relation and the shallow-water spectrum attenuation. */
	float Depth = 10.f;
	/** Simulation time (s). */
	float Time = 0.f;
	/** Time since the last step (s), for foam growth/decay. */
	float DeltaTime = 0.f;
	TStaticArray<SantiagoOcean::FCascadeParams, SantiagoOcean::NumCascades> Cascades;

	/** Gameplay heightfield: world XY (m) of the min corner, size (m) and samples per side. Resolution 0 = skip. */
	FVector2f BakeOrigin = FVector2f::ZeroVector;
	FVector2f BakeSize = FVector2f(100.f, 100.f);
	int32 BakeResolution = 128;
};

/** CPU copy of the gameplay heightfield. Samples are (height m, slope along X, slope along Y, foam 0..1), row-major, Y rows. */
struct FSantiagoOceanHeightfield
{
	FVector2f Origin = FVector2f::ZeroVector;
	FVector2f Size = FVector2f::ZeroVector;
	int32 Resolution = 0;
	TArray<FVector4f> Samples;
	/** Increases with every new readback. */
	uint32 Serial = 0;

	bool IsValid() const { return Resolution > 0 && Samples.Num() == Resolution * Resolution; }
};

/**
 * Owns the persistent GPU state (spectrum, foam, readbacks). Create on the game thread, call Render_RenderThread from a
 * render command each frame, and release it on the render thread (ReleaseOnRenderThread).
 */
class SANTIAGOOCEAN_API FSantiagoOceanSimulation : public TSharedFromThis<FSantiagoOceanSimulation, ESPMode::ThreadSafe>
{
public:
	FSantiagoOceanSimulation();
	~FSantiagoOceanSimulation();

	/** False when nothing can be rendered (-nullrhi, dedicated server, commandlets). */
	static bool IsSupported();

	/** Whether MapSize is one of the compiled FFT sizes. */
	static bool IsValidMapSize(int32 MapSize);

	/**
	 * Adds the simulation passes. Displacement/Normal are NumCascades render targets of MapSize x MapSize, created with
	 * UAV support and a float RGBA format. Does nothing if any of them is missing or the wrong size.
	 */
	void Render_RenderThread(FRDGBuilder& GraphBuilder, const FSantiagoOceanFrame& Frame,
		TConstArrayView<FRHITexture*> Displacement, TConstArrayView<FRHITexture*> Normal);

	/** Copies the newest gameplay heightfield into InOut if it is newer than InOut.Serial. Any thread. */
	bool FetchHeightfield(FSantiagoOceanHeightfield& InOut) const;

	/** Drops the reference on the render thread, after any pending render commands that still use it. */
	static void ReleaseOnRenderThread(TSharedPtr<FSantiagoOceanSimulation, ESPMode::ThreadSafe>&& Simulation);

private:
	struct FReadbackSlot
	{
		TUniquePtr<FRHIGPUBufferReadback> Readback;
		FVector2f Origin = FVector2f::ZeroVector;
		FVector2f Size = FVector2f::ZeroVector;
		int32 Resolution = 0;
		bool bPending = false;
	};

	void PollReadbacks_RenderThread();

	TRefCountPtr<FRDGPooledBuffer> SpectrumBuffer;
	TRefCountPtr<FRDGPooledBuffer> FoamBuffer;
	int32 AllocatedMapSize = 0;
	bool bSpectrumValid = false;
	float SpectrumDepth = 0.f;
	TStaticArray<SantiagoOcean::FCascadeParams, SantiagoOcean::NumCascades> SpectrumCascades;

	static constexpr int32 NumReadbackSlots = 4;
	TStaticArray<FReadbackSlot, NumReadbackSlots> ReadbackSlots;
	/** Slot index of each pending readback, oldest first. */
	TArray<int32> PendingOrder;

	mutable FCriticalSection HeightfieldMutex;
	FSantiagoOceanHeightfield LatestHeightfield;

	bool bWarnedAboutTargets = false;
};
