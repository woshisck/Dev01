// Copyright Epic Games, Inc. All Rights Reserved.

#include "SantiagoOceanSimulation.h"

#include "DataDrivenShaderPlatformInfo.h"
#include "GlobalShader.h"
#include "Misc/App.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "RenderTargetPool.h"
#include "RHIGPUReadback.h"
#include "RHIStaticStates.h"
#include "ShaderParameterStruct.h"

DEFINE_LOG_CATEGORY_STATIC(LogSantiagoOcean, Log, All);

namespace SantiagoOcean
{
	static constexpr int32 NumSpectra = 4;
}

// ================================================================ Shaders

class FSantiagoOceanShader : public FGlobalShader
{
public:
	FSantiagoOceanShader() = default;
	FSantiagoOceanShader(const ShaderMetaType::CompiledShaderInitializerType& Initializer) : FGlobalShader(Initializer) {}

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

class FSantiagoOceanSpectrumCS : public FSantiagoOceanShader
{
public:
	DECLARE_GLOBAL_SHADER(FSantiagoOceanSpectrumCS);
	SHADER_USE_PARAMETER_STRUCT(FSantiagoOceanSpectrumCS, FSantiagoOceanShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(uint32, MapSize)
		SHADER_PARAMETER(uint32, CascadeIndex)
		SHADER_PARAMETER(FIntPoint, Seed)
		SHADER_PARAMETER(float, TileLength)
		SHADER_PARAMETER(float, Alpha)
		SHADER_PARAMETER(float, PeakFrequency)
		SHADER_PARAMETER(float, WindSpeed)
		SHADER_PARAMETER(float, WindAngle)
		SHADER_PARAMETER(float, Depth)
		SHADER_PARAMETER(float, Swell)
		SHADER_PARAMETER(float, Detail)
		SHADER_PARAMETER(float, Spread)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>, RWSpectrum)
	END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSantiagoOceanSpectrumCS, "/SantiagoShaders/Ocean/SantiagoOcean.usf", "SpectrumCS", SF_Compute);

class FSantiagoOceanModulateCS : public FSantiagoOceanShader
{
public:
	DECLARE_GLOBAL_SHADER(FSantiagoOceanModulateCS);
	SHADER_USE_PARAMETER_STRUCT(FSantiagoOceanModulateCS, FSantiagoOceanShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(uint32, MapSize)
		SHADER_PARAMETER(uint32, CascadeIndex)
		SHADER_PARAMETER(float, TileLength)
		SHADER_PARAMETER(float, Depth)
		SHADER_PARAMETER(float, Time)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>, Spectrum)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float2>, RWFFTData)
	END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSantiagoOceanModulateCS, "/SantiagoShaders/Ocean/SantiagoOcean.usf", "ModulateCS", SF_Compute);

class FSantiagoOceanFFTCS : public FSantiagoOceanShader
{
public:
	DECLARE_GLOBAL_SHADER(FSantiagoOceanFFTCS);
	SHADER_USE_PARAMETER_STRUCT(FSantiagoOceanFFTCS, FSantiagoOceanShader);

	class FFFTSize : SHADER_PERMUTATION_SPARSE_INT("FFT_SIZE", 128, 256, 512, 1024);
	using FPermutationDomain = TShaderPermutationDomain<FFFTSize>;

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(uint32, MapSize)
		SHADER_PARAMETER(uint32, CascadeIndex)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float2>, RWFFTData)
	END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSantiagoOceanFFTCS, "/SantiagoShaders/Ocean/SantiagoOcean.usf", "FFTCS", SF_Compute);

class FSantiagoOceanTransposeCS : public FSantiagoOceanShader
{
public:
	DECLARE_GLOBAL_SHADER(FSantiagoOceanTransposeCS);
	SHADER_USE_PARAMETER_STRUCT(FSantiagoOceanTransposeCS, FSantiagoOceanShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(uint32, MapSize)
		SHADER_PARAMETER(uint32, CascadeIndex)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float2>, RWFFTData)
	END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSantiagoOceanTransposeCS, "/SantiagoShaders/Ocean/SantiagoOcean.usf", "TransposeCS", SF_Compute);

class FSantiagoOceanUnpackCS : public FSantiagoOceanShader
{
public:
	DECLARE_GLOBAL_SHADER(FSantiagoOceanUnpackCS);
	SHADER_USE_PARAMETER_STRUCT(FSantiagoOceanUnpackCS, FSantiagoOceanShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(uint32, MapSize)
		SHADER_PARAMETER(uint32, CascadeIndex)
		SHADER_PARAMETER(float, Whitecap)
		SHADER_PARAMETER(float, FoamGrowRate)
		SHADER_PARAMETER(float, FoamDecayRate)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float2>, FFTData)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, RWFoam)
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, RWDisplacement)
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, RWNormal)
	END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSantiagoOceanUnpackCS, "/SantiagoShaders/Ocean/SantiagoOcean.usf", "UnpackCS", SF_Compute);

class FSantiagoOceanBakeCS : public FSantiagoOceanShader
{
public:
	DECLARE_GLOBAL_SHADER(FSantiagoOceanBakeCS);
	SHADER_USE_PARAMETER_STRUCT(FSantiagoOceanBakeCS, FSantiagoOceanShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(FVector2f, BakeOrigin)
		SHADER_PARAMETER(FVector2f, BakeCellSize)
		SHADER_PARAMETER(uint32, BakeResolution)
		SHADER_PARAMETER_ARRAY(FVector4f, CascadeScales, [SantiagoOcean::NumCascades])
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, Displacement0)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, Displacement1)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, Displacement2)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, Normal0)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, Normal1)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, Normal2)
		SHADER_PARAMETER_SAMPLER(SamplerState, WrapSampler)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>, RWBake)
	END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSantiagoOceanBakeCS, "/SantiagoShaders/Ocean/SantiagoOcean.usf", "BakeCS", SF_Compute);

// ================================================================ Spectrum maths shared with the CPU

namespace SantiagoOcean
{
	bool FCascadeParams::HasSameSpectrum(const FCascadeParams& Other) const
	{
		return TileLength == Other.TileLength && WindSpeed == Other.WindSpeed && WindAngle == Other.WindAngle
			&& FetchLength == Other.FetchLength && Swell == Other.Swell && Spread == Other.Spread && Detail == Other.Detail
			&& Seed == Other.Seed;
	}

	float JonswapAlpha(float WindSpeed, float FetchMeters)
	{
		return 0.076f * FMath::Pow(FMath::Square(WindSpeed) / (FetchMeters * Gravity), 0.22f);
	}

	float JonswapPeakFrequency(float WindSpeed, float FetchMeters)
	{
		return 22.f * FMath::Pow(Gravity * Gravity / (WindSpeed * FetchMeters), 1.f / 3.f);
	}

	// Same as SpectrumAmplitude() in SantiagoOcean.usf, without the random factor: returns S(w) * D(theta) * dw.
	static double SpectrumEnergy(const FCascadeParams& C, double Depth, double Alpha, double WP, int32 GridSize, int32 IX, int32 IY)
	{
		const double DK = 2.0 * UE_DOUBLE_PI / C.TileLength;
		const double KX = (IX - GridSize * 0.5) * DK;
		const double KY = (IY - GridSize * 0.5) * DK;
		const double K = FMath::Sqrt(KX * KX + KY * KY) + 1e-6;
		const double Theta = FMath::Atan2(KX, KY);

		const double A = K * Depth;
		const double B = FMath::Tanh(FMath::Min(A, 20.0));
		const double W = FMath::Sqrt(Gravity * K * B);
		const double DW = 0.5 * Gravity * (B + A * (1.0 - B * B)) / W;
		const double WNorm = DW / K * DK * DK;

		const double Sigma = W <= WP ? 0.07 : 0.09;
		const double R = FMath::Exp(-(W - WP) * (W - WP) / (2.0 * Sigma * Sigma * WP * WP));
		const double Jonswap = Alpha * Gravity * Gravity / FMath::Pow(W, 5.0) * FMath::Exp(-1.25 * FMath::Pow(WP / W, 4.0)) * FMath::Pow(3.3, R);
		const double WH = FMath::Min(W * FMath::Sqrt(Depth / Gravity), 2.0);
		const double S = Jonswap * (WH <= 1.0 ? 0.5 * WH * WH : 1.0 - 0.5 * (2.0 - WH) * (2.0 - WH));

		const double P = W / WP;
		const double Shape = W <= WP ? 6.97 * FMath::Pow(P, 4.06) : 9.77 * FMath::Pow(P, -2.33 - 1.45 * (C.WindSpeed * WP / Gravity - 1.17));
		const double ShapeSwell = 16.0 * FMath::Tanh(FMath::Min(WP / W, 20.0)) * C.Swell * C.Swell;
		const double Spreading = Shape + ShapeSwell;
		const double SqrtS = FMath::Sqrt(Spreading);
		const double Normalization = Spreading < 0.4
			? (0.5 / UE_DOUBLE_PI) + Spreading * (0.220636 + Spreading * (-0.109 + Spreading * 0.090))
			: (1.0 / FMath::Sqrt(UE_DOUBLE_PI)) * (SqrtS * 0.5 + 0.0625 / FMath::Max(SqrtS, 1e-6));
		const double Hasselmann = Normalization * FMath::Pow(FMath::Max(FMath::Abs(FMath::Cos((Theta - C.WindAngle) * 0.5)), 1e-6), 2.0 * Spreading);
		const double D = FMath::Lerp(0.5 / UE_DOUBLE_PI, Hasselmann, 1.0 - C.Spread) * FMath::Exp(-FMath::Square(1.0 - C.Detail) * K * K);

		const double Energy = S * D * WNorm;
		return FMath::IsFinite(Energy) ? FMath::Max(Energy, 0.0) : 0.0;
	}

	// Same as OceanHash() + Gaussian() in SantiagoOcean.usf, but only |gaussian|^2 (the phase does not matter here).
	static double GaussianSquared(int32 IX, int32 IY, FIntPoint Seed)
	{
		const uint32 X = static_cast<uint32>(IX + Seed.X);
		const uint32 Y = static_cast<uint32>(IY + Seed.Y);
		uint32 H32 = Y + 374761393u + X * 3266489917u;
		H32 = 2246822519u * (H32 ^ (H32 >> 15));
		H32 = 3266489917u * (H32 ^ (H32 >> 13));
		const uint32 N = H32 ^ (H32 >> 16);
		const double U = static_cast<double>((N >> 1) & 0x7FFFFFFFu) / 2147483648.0;
		return -2.0 * FMath::Loge(FMath::Max(U, 1e-7));
	}

	float EstimateHeightStdDev(const FCascadeParams& Cascade, float Depth, int32 MapSize)
	{
		const double FetchMeters = FMath::Max(Cascade.FetchLength, 0.0001f) * 1000.0;
		const double Wind = FMath::Max(Cascade.WindSpeed, 0.0001f);
		const double Alpha = JonswapAlpha(Wind, FetchMeters);
		const double WP = JonswapPeakFrequency(Wind, FetchMeters);

		// A tile holds only a few long waves, so one random sea can be 1.5x rougher than the statistical average.
		// Use the GPU's own random numbers: the time-averaged variance of this exact sea is 2 * sum |h0(k)|^2, with
		// |h0|^2 = |gaussian|^2 * 2 * S * D * dw. The energy sits at low k, so the central 64 x 64 texels are enough.
		const int32 Window = FMath::Min(MapSize, 64);
		const int32 First = MapSize / 2 - Window / 2;
		FCascadeParams C = Cascade;
		C.WindSpeed = Wind;
		double Sum = 0.0;
		for (int32 IY = First; IY < First + Window; ++IY)
		{
			for (int32 IX = First; IX < First + Window; ++IX)
			{
				Sum += GaussianSquared(IX, IY, Cascade.Seed) * SpectrumEnergy(C, FMath::Max(Depth, 0.01f), Alpha, WP, MapSize, IX, IY);
			}
		}
		return static_cast<float>(FMath::Sqrt(4.0 * Sum));
	}
}

// ================================================================ Simulation

FSantiagoOceanSimulation::FSantiagoOceanSimulation() = default;
FSantiagoOceanSimulation::~FSantiagoOceanSimulation() = default;

bool FSantiagoOceanSimulation::IsSupported()
{
	return FApp::CanEverRender() && !GUsingNullRHI;
}

bool FSantiagoOceanSimulation::IsValidMapSize(int32 MapSize)
{
	return MapSize == 128 || MapSize == 256 || MapSize == 512 || MapSize == 1024;
}

void FSantiagoOceanSimulation::ReleaseOnRenderThread(TSharedPtr<FSantiagoOceanSimulation, ESPMode::ThreadSafe>&& Simulation)
{
	if (Simulation.IsValid())
	{
		ENQUEUE_RENDER_COMMAND(SantiagoOceanRelease)([Simulation = MoveTemp(Simulation)](FRHICommandListImmediate&) mutable
		{
			Simulation.Reset();
		});
	}
}

bool FSantiagoOceanSimulation::FetchHeightfield(FSantiagoOceanHeightfield& InOut) const
{
	FScopeLock Lock(&HeightfieldMutex);
	if (LatestHeightfield.Serial == InOut.Serial || !LatestHeightfield.IsValid())
	{
		return false;
	}
	InOut = LatestHeightfield;
	return true;
}

void FSantiagoOceanSimulation::PollReadbacks_RenderThread()
{
	// Readbacks complete in order; publish the newest ready one and free every ready slot.
	while (PendingOrder.Num() > 0)
	{
		FReadbackSlot& Slot = ReadbackSlots[PendingOrder[0]];
		if (!Slot.Readback->IsReady())
		{
			break;
		}

		const int32 NumSamples = Slot.Resolution * Slot.Resolution;
		const uint32 NumBytes = NumSamples * sizeof(FVector4f);
		if (const FVector4f* Data = static_cast<const FVector4f*>(Slot.Readback->Lock(NumBytes)))
		{
			FScopeLock Lock(&HeightfieldMutex);
			LatestHeightfield.Origin = Slot.Origin;
			LatestHeightfield.Size = Slot.Size;
			LatestHeightfield.Resolution = Slot.Resolution;
			LatestHeightfield.Samples.SetNumUninitialized(NumSamples);
			FMemory::Memcpy(LatestHeightfield.Samples.GetData(), Data, NumBytes);
			++LatestHeightfield.Serial;
		}
		Slot.Readback->Unlock();
		Slot.bPending = false;
		PendingOrder.RemoveAt(0);
	}
}

static FRDGTextureRef RegisterOceanTarget(FRDGBuilder& GraphBuilder, FRHITexture* Texture, const TCHAR* Name)
{
	return GraphBuilder.RegisterExternalTexture(CreateRenderTarget(Texture, Name));
}

void FSantiagoOceanSimulation::Render_RenderThread(FRDGBuilder& GraphBuilder, const FSantiagoOceanFrame& Frame,
	TConstArrayView<FRHITexture*> Displacement, TConstArrayView<FRHITexture*> Normal)
{
	using namespace SantiagoOcean;

	PollReadbacks_RenderThread();

	const int32 N = Frame.MapSize;
	if (!IsValidMapSize(N) || Displacement.Num() < NumCascades || Normal.Num() < NumCascades)
	{
		return;
	}

	// The targets must exist, match the map size and allow UAV writes, otherwise skip the frame.
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		for (FRHITexture* Texture : { Displacement[Index], Normal[Index] })
		{
			const bool bUsable = Texture && Texture->GetSizeXY() == FIntPoint(N, N) && EnumHasAnyFlags(Texture->GetFlags(), TexCreate_UAV);
			if (!bUsable)
			{
				if (!bWarnedAboutTargets)
				{
					UE_LOG(LogSantiagoOcean, Warning, TEXT("Ocean render target %d is missing, not %dx%d or has no UAV support; skipping the simulation."), Index, N, N);
					bWarnedAboutTargets = true;
				}
				return;
			}
		}
	}

	RDG_EVENT_SCOPE(GraphBuilder, "SantiagoOcean");
	FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
	const uint32 NumTexels = N * N;
	const FIntVector TexelGroups(N / 8, N / 8, 1);

	// Persistent spectrum and foam, recreated when the map size changes.
	FRDGBufferRef SpectrumRDG;
	FRDGBufferRef FoamRDG;
	if (!SpectrumBuffer.IsValid() || AllocatedMapSize != N)
	{
		SpectrumRDG = GraphBuilder.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f), NumTexels * NumCascades), TEXT("SantiagoOcean.Spectrum"));
		FoamRDG = GraphBuilder.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(float), NumTexels * NumCascades), TEXT("SantiagoOcean.Foam"));
		AddClearUAVPass(GraphBuilder, GraphBuilder.CreateUAV(FoamRDG), 0u);
		SpectrumBuffer = GraphBuilder.ConvertToExternalBuffer(SpectrumRDG);
		FoamBuffer = GraphBuilder.ConvertToExternalBuffer(FoamRDG);
		AllocatedMapSize = N;
		bSpectrumValid = false;
	}
	else
	{
		SpectrumRDG = GraphBuilder.RegisterExternalBuffer(SpectrumBuffer);
		FoamRDG = GraphBuilder.RegisterExternalBuffer(FoamBuffer);
	}

	FRDGBufferRef FFTRDG = GraphBuilder.CreateBuffer(
		FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector2f), NumTexels * NumSpectra * 2 * NumCascades), TEXT("SantiagoOcean.FFT"));
	FRDGBufferUAVRef SpectrumUAV = GraphBuilder.CreateUAV(SpectrumRDG);
	FRDGBufferSRVRef SpectrumSRV = GraphBuilder.CreateSRV(SpectrumRDG);
	FRDGBufferUAVRef FFTUAV = GraphBuilder.CreateUAV(FFTRDG);
	FRDGBufferSRVRef FFTSRV = GraphBuilder.CreateSRV(FFTRDG);
	FRDGBufferUAVRef FoamUAV = GraphBuilder.CreateUAV(FoamRDG);

	FSantiagoOceanFFTCS::FPermutationDomain FFTPermutation;
	FFTPermutation.Set<FSantiagoOceanFFTCS::FFFTSize>(N);
	TShaderMapRef<FSantiagoOceanSpectrumCS> SpectrumShader(ShaderMap);
	TShaderMapRef<FSantiagoOceanModulateCS> ModulateShader(ShaderMap);
	TShaderMapRef<FSantiagoOceanFFTCS> FFTShader(ShaderMap, FFTPermutation);
	TShaderMapRef<FSantiagoOceanTransposeCS> TransposeShader(ShaderMap);
	TShaderMapRef<FSantiagoOceanUnpackCS> UnpackShader(ShaderMap);
	TShaderMapRef<FSantiagoOceanBakeCS> BakeShader(ShaderMap);

	FRDGTextureRef DisplacementRDG[NumCascades];
	FRDGTextureRef NormalRDG[NumCascades];

	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		const FCascadeParams& C = Frame.Cascades[Index];
		DisplacementRDG[Index] = RegisterOceanTarget(GraphBuilder, Displacement[Index], TEXT("SantiagoOcean.Displacement"));
		NormalRDG[Index] = RegisterOceanTarget(GraphBuilder, Normal[Index], TEXT("SantiagoOcean.Normal"));

		// Initial spectrum: only when its inputs changed.
		if (!bSpectrumValid || SpectrumDepth != Frame.Depth || !SpectrumCascades[Index].HasSameSpectrum(C))
		{
			const float FetchMeters = FMath::Max(C.FetchLength, 0.0001f) * 1000.f;
			const float Wind = FMath::Max(C.WindSpeed, 0.0001f);
			auto* P = GraphBuilder.AllocParameters<FSantiagoOceanSpectrumCS::FParameters>();
			P->MapSize = N;
			P->CascadeIndex = Index;
			P->Seed = C.Seed;
			P->TileLength = C.TileLength;
			P->Alpha = JonswapAlpha(Wind, FetchMeters);
			P->PeakFrequency = JonswapPeakFrequency(Wind, FetchMeters);
			P->WindSpeed = Wind;
			P->WindAngle = C.WindAngle;
			P->Depth = Frame.Depth;
			P->Swell = C.Swell;
			P->Detail = C.Detail;
			P->Spread = C.Spread;
			P->RWSpectrum = SpectrumUAV;
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("Spectrum %d", Index), SpectrumShader, P, TexelGroups);
		}

		{
			auto* P = GraphBuilder.AllocParameters<FSantiagoOceanModulateCS::FParameters>();
			P->MapSize = N;
			P->CascadeIndex = Index;
			P->TileLength = C.TileLength;
			P->Depth = Frame.Depth;
			// Offset each cascade in time so their patterns don't line up (same as the original).
			P->Time = 120.f + UE_PI * Index + Frame.Time;
			P->Spectrum = SpectrumSRV;
			P->RWFFTData = FFTUAV;
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("Modulate %d", Index), ModulateShader, P, TexelGroups);
		}

		// 2D inverse FFT: rows, transpose, rows. The result stays transposed; ModulateCS accounts for that.
		auto AddFFTPass = [&](int32 Pass)
		{
			auto* P = GraphBuilder.AllocParameters<FSantiagoOceanFFTCS::FParameters>();
			P->MapSize = N;
			P->CascadeIndex = Index;
			P->RWFFTData = FFTUAV;
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("FFT %d.%d", Index, Pass), FFTShader, P, FIntVector(1, N, NumSpectra));
		};
		AddFFTPass(0);
		{
			auto* P = GraphBuilder.AllocParameters<FSantiagoOceanTransposeCS::FParameters>();
			P->MapSize = N;
			P->CascadeIndex = Index;
			P->RWFFTData = FFTUAV;
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("Transpose %d", Index), TransposeShader, P, FIntVector(N / 8, N / 8, NumSpectra));
		}
		AddFFTPass(1);

		{
			const float FoamAmount = FMath::Clamp(C.FoamAmount, 0.f, 10.f);
			auto* P = GraphBuilder.AllocParameters<FSantiagoOceanUnpackCS::FParameters>();
			P->MapSize = N;
			P->CascadeIndex = Index;
			P->Whitecap = C.Whitecap;
			// Constants from the original; they normalise FoamAmount to 0..10.
			P->FoamGrowRate = Frame.DeltaTime * FoamAmount * 7.5f;
			P->FoamDecayRate = Frame.DeltaTime * FMath::Max(0.5f, 10.f - FoamAmount) * 1.15f;
			P->FFTData = FFTSRV;
			P->RWFoam = FoamUAV;
			P->RWDisplacement = GraphBuilder.CreateUAV(DisplacementRDG[Index]);
			P->RWNormal = GraphBuilder.CreateUAV(NormalRDG[Index]);
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("Unpack %d", Index), UnpackShader, P, TexelGroups);
		}
	}

	SpectrumDepth = Frame.Depth;
	SpectrumCascades = Frame.Cascades;
	bSpectrumValid = true;

	// Gameplay heightfield + async readback (only if a readback slot is free).
	const int32 BakeResolution = FMath::Clamp(Frame.BakeResolution, 0, 512);
	int32 FreeSlot = INDEX_NONE;
	for (int32 SlotIndex = 0; SlotIndex < NumReadbackSlots; ++SlotIndex)
	{
		if (!ReadbackSlots[SlotIndex].bPending)
		{
			FreeSlot = SlotIndex;
			break;
		}
	}
	if (BakeResolution > 0 && FreeSlot != INDEX_NONE)
	{
		const uint32 NumSamples = BakeResolution * BakeResolution;
		FRDGBufferRef BakeRDG = GraphBuilder.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f), NumSamples), TEXT("SantiagoOcean.Bake"));

		auto* P = GraphBuilder.AllocParameters<FSantiagoOceanBakeCS::FParameters>();
		P->BakeOrigin = Frame.BakeOrigin;
		P->BakeCellSize = Frame.BakeSize / float(BakeResolution);
		P->BakeResolution = BakeResolution;
		for (int32 Index = 0; Index < NumCascades; ++Index)
		{
			P->CascadeScales[Index] = FVector4f(1.f / FMath::Max(Frame.Cascades[Index].TileLength, 0.01f), Frame.Cascades[Index].DisplacementScale, 0.f, 0.f);
		}
		P->Displacement0 = DisplacementRDG[0];
		P->Displacement1 = DisplacementRDG[1];
		P->Displacement2 = DisplacementRDG[2];
		P->Normal0 = NormalRDG[0];
		P->Normal1 = NormalRDG[1];
		P->Normal2 = NormalRDG[2];
		P->WrapSampler = TStaticSamplerState<SF_Bilinear, AM_Wrap, AM_Wrap, AM_Wrap>::GetRHI();
		P->RWBake = GraphBuilder.CreateUAV(BakeRDG);
		const int32 BakeGroups = FMath::DivideAndRoundUp(BakeResolution, 8);
		FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("Bake"), BakeShader, P, FIntVector(BakeGroups, BakeGroups, 1));

		FReadbackSlot& Slot = ReadbackSlots[FreeSlot];
		if (!Slot.Readback.IsValid())
		{
			Slot.Readback = MakeUnique<FRHIGPUBufferReadback>(TEXT("SantiagoOcean.BakeReadback"));
		}
		AddEnqueueCopyPass(GraphBuilder, Slot.Readback.Get(), BakeRDG, NumSamples * sizeof(FVector4f));
		Slot.Origin = Frame.BakeOrigin;
		Slot.Size = Frame.BakeSize;
		Slot.Resolution = BakeResolution;
		Slot.bPending = true;
		PendingOrder.Add(FreeSlot);
	}

	// Leave the maps readable by materials.
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		GraphBuilder.SetTextureAccessFinal(DisplacementRDG[Index], ERHIAccess::SRVMask);
		GraphBuilder.SetTextureAccessFinal(NormalRDG[Index], ERHIAccess::SRVMask);
	}
}
