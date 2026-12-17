// Copyright Epic Games, Inc. All Rights Reserved.

#include "SantiagoWaterVolume.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Math/RandomStream.h"
#include "Misc/Crc.h"
#include "PhysicsEngine/BodySetup.h"
#include "RenderGraphBuilder.h"
#include "RenderingThread.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "TextureResource.h"

DEFINE_LOG_CATEGORY_STATIC(LogSantiagoWater, Log, All);

namespace
{
	const FName CascadeParameterNames[SantiagoOcean::NumCascades] = { TEXT("Cascade0"), TEXT("Cascade1"), TEXT("Cascade2") };
	const FName SurfaceSlotName(TEXT("Water"));
	constexpr float UnitsPerMeter = 100.f;

	FSantiagoOceanCascade MakeCascade(float TileLength, float DisplacementScale, float NormalScale, float WindSpeed, float WindDirectionOffset,
		float FetchLength, float Spread, float Whitecap, float FoamAmount)
	{
		FSantiagoOceanCascade Cascade;
		Cascade.TileLength = TileLength;
		Cascade.DisplacementScale = DisplacementScale;
		Cascade.NormalScale = NormalScale;
		Cascade.WindSpeed = WindSpeed;
		Cascade.WindDirectionOffset = WindDirectionOffset;
		Cascade.FetchLength = FetchLength;
		Cascade.Spread = Spread;
		Cascade.Whitecap = Whitecap;
		Cascade.FoamAmount = FoamAmount;
		return Cascade;
	}

	/** Makes the render target a MapSize x MapSize RGBA16F UAV target with wrapping, as the simulation needs. */
	void ConfigureTarget(UTextureRenderTarget2D* Target, int32 MapSize)
	{
		if (Target->SizeX == MapSize && Target->SizeY == MapSize && Target->bSupportsUAV && Target->RenderTargetFormat == RTF_RGBA16f
			&& Target->AddressX == TA_Wrap && Target->AddressY == TA_Wrap && Target->Filter == TF_Bilinear && Target->GetResource())
		{
			return;
		}
		// Render targets default to point sampling, which makes the foam blocky and the displacement faceted.
		Target->Filter = TF_Bilinear;
		Target->bSupportsUAV = true;
		Target->bAutoGenerateMips = false;
		Target->RenderTargetFormat = RTF_RGBA16f;
		Target->AddressX = TA_Wrap;
		Target->AddressY = TA_Wrap;
		Target->ClearColor = FLinearColor::Black;
		Target->InitAutoFormat(MapSize, MapSize);
		Target->UpdateResourceImmediate(true);
	}
}

ASantiagoWaterVolume::ASantiagoWaterVolume()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	// Step the simulation before the boat reads the waves.
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	SurfaceRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SurfaceRoot"));
	SurfaceRoot->SetMobility(EComponentMobility::Static);
	RootComponent = SurfaceRoot;

	// Overlap-only: the boat and creatures must never be blocked by the water itself.
	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	Volume->SetupAttachment(SurfaceRoot);
	Volume->SetMobility(EComponentMobility::Static);
	Volume->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Volume->SetCanEverAffectNavigation(false);

	// Movable so the generated (transient) grid mesh can be assigned at runtime too.
	SurfaceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurfaceMesh"));
	SurfaceMesh->SetupAttachment(SurfaceRoot);
	SurfaceMesh->SetMobility(EComponentMobility::Movable);
	SurfaceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SurfaceMesh->SetCanEverAffectNavigation(false);
	SurfaceMesh->SetCastShadow(false);
	SurfaceMesh->bAffectDistanceFieldLighting = false;

	WaterMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/SantiagoWater/Materials/M_Water.M_Water")));
	WaveCollection = TSoftObjectPtr<UMaterialParameterCollection>(FSoftObjectPath(TEXT("/SantiagoWater/Materials/MPC_Water.MPC_Water")));
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		DisplacementTargets.Emplace(FSoftObjectPath(FString::Printf(TEXT("/SantiagoWater/Ocean/RT_OceanDisplacement%d.RT_OceanDisplacement%d"), Index, Index)));
		NormalTargets.Emplace(FSoftObjectPath(FString::Printf(TEXT("/SantiagoWater/Ocean/RT_OceanNormal%d.RT_OceanNormal%d"), Index, Index)));
	}

	// The three cascades of the GodotOceanWaves demo: a long swell, a medium wave and a normal-only ripple layer.
	Cascades.Add(MakeCascade(88.f, 1.f, 1.f, 10.f, 0.f, 150.f, 0.2f, 0.5f, 8.f));
	Cascades.Add(MakeCascade(57.f, 0.75f, 1.f, 5.f, -5.f, 150.f, 0.4f, 0.5f, 0.f));
	Cascades.Add(MakeCascade(16.f, 0.f, 0.25f, 20.f, 0.f, 550.f, 0.4f, 0.25f, 3.f));
}

void ASantiagoWaterVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshWater();
}

void ASantiagoWaterVolume::BeginPlay()
{
	Super::BeginPlay();
	// The grid mesh and the material instance are transient, so they are rebuilt here (cooked games and PIE copies).
	// The box is static and was sized in the editor, so it is left alone.
	WaveStateHash = 0;
	UpdateWaveState();
	RebuildSurface();
	ApplyMaterialParameters();
	EnsureSimulation();
}

void ASantiagoWaterVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FSantiagoOceanSimulation::ReleaseOnRenderThread(MoveTemp(Simulation));
	Super::EndPlay(EndPlayReason);
}

void ASantiagoWaterVolume::BeginDestroy()
{
	FSantiagoOceanSimulation::ReleaseOnRenderThread(MoveTemp(Simulation));
	Super::BeginDestroy();
}

void ASantiagoWaterVolume::RefreshWater()
{
	const FVector HalfExtent(SurfaceSize.X * 0.5, SurfaceSize.Y * 0.5, WaterDepth * 0.5);
	Volume->SetBoxExtent(HalfExtent);
	Volume->SetRelativeLocation(FVector(0.0, 0.0, -HalfExtent.Z));

	WaveStateHash = 0; // force a recompute
	UpdateWaveState();
	RebuildSurface();
	ApplyMaterialParameters();
}

void ASantiagoWaterVolume::RebuildSurface()
{
	const int32 Resolution = FMath::Clamp(SurfaceResolution, 2, 512);
	if (SurfaceGridMesh && BuiltSurfaceSize == SurfaceSize && BuiltSurfaceResolution == Resolution)
	{
		if (SurfaceMesh->GetStaticMesh() != SurfaceGridMesh)
		{
			SurfaceMesh->SetStaticMesh(SurfaceGridMesh);
		}
		return;
	}

	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();

	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
	TVertexInstanceAttributesRef<float> BinormalSigns = Attributes.GetVertexInstanceBinormalSigns();
	TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();

	const FPolygonGroupID Group = Description.CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames()[Group] = SurfaceSlotName;

	const int32 NumVertices = Resolution * Resolution;
	const int32 NumTriangles = 2 * (Resolution - 1) * (Resolution - 1);
	Description.ReserveNewVertices(NumVertices);
	Description.ReserveNewVertexInstances(NumVertices);
	Description.ReserveNewTriangles(NumTriangles);
	Description.ReserveNewPolygons(NumTriangles);

	// Local space, centred on the actor (= the calm surface centre), one shared vertex instance per vertex.
	TArray<FVertexInstanceID> Instances;
	Instances.SetNumUninitialized(NumVertices);
	for (int32 Y = 0; Y < Resolution; ++Y)
	{
		for (int32 X = 0; X < Resolution; ++X)
		{
			const float U = static_cast<float>(X) / (Resolution - 1);
			const float V = static_cast<float>(Y) / (Resolution - 1);
			const FVertexID Vertex = Description.CreateVertex();
			Positions[Vertex] = FVector3f((U - 0.5f) * SurfaceSize.X, (V - 0.5f) * SurfaceSize.Y, 0.f);

			const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
			Normals[Instance] = FVector3f::UnitZ();
			Tangents[Instance] = FVector3f::UnitX();
			BinormalSigns[Instance] = 1.f;
			UVs.Set(Instance, 0, FVector2f(U, V));
			Instances[Y * Resolution + X] = Instance;
		}
	}

	// Winding chosen so the triangles face up (+Z).
	for (int32 Y = 0; Y < Resolution - 1; ++Y)
	{
		for (int32 X = 0; X < Resolution - 1; ++X)
		{
			const FVertexInstanceID A = Instances[Y * Resolution + X];
			const FVertexInstanceID B = Instances[(Y + 1) * Resolution + X];
			const FVertexInstanceID C = Instances[Y * Resolution + X + 1];
			const FVertexInstanceID D = Instances[(Y + 1) * Resolution + X + 1];
			Description.CreateTriangle(Group, { A, B, C });
			Description.CreateTriangle(Group, { C, B, D });
		}
	}

	// Not saved and not duplicated (PIE copies rebuild their own in BeginPlay).
	UStaticMesh* Mesh = NewObject<UStaticMesh>(this, NAME_None, RF_Transient | RF_DuplicateTransient);
#if WITH_EDITORONLY_DATA
	Mesh->GetStaticMaterials().Add(FStaticMaterial(nullptr, SurfaceSlotName, SurfaceSlotName));
#else
	Mesh->GetStaticMaterials().Add(FStaticMaterial(nullptr, SurfaceSlotName));
#endif
	// The material moves vertices up to a few metres in every direction; keep the bounds large enough not to be culled.
	const float Reach = FMath::Max(MaxWaveHeight * MaxHeightScale * 2.f, 1000.f);
	Mesh->SetPositiveBoundsExtension(FVector(Reach));
	Mesh->SetNegativeBoundsExtension(FVector(Reach));

	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bCommitMeshDescription = false;
	Params.bMarkPackageDirty = false;
	Params.bBuildSimpleCollision = false;
	Mesh->BuildFromMeshDescriptions({ &Description }, Params);
	Mesh->CalculateExtendedBounds();
	// Visual only: no collision data (the box component handles overlaps). Simple-as-complex with no simple shapes means
	// nothing is ever cooked from the triangles (which are not kept on the CPU).
	if (UBodySetup* BodySetup = Mesh->GetBodySetup())
	{
		BodySetup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	}
	if (FStaticMeshRenderData* RenderData = Mesh->GetRenderData())
	{
		for (FStaticMeshLODResources& LOD : RenderData->LODResources)
		{
			for (FStaticMeshSection& Section : LOD.Sections)
			{
				Section.bEnableCollision = false;
			}
		}
	}

	SurfaceGridMesh = Mesh;
	BuiltSurfaceSize = SurfaceSize;
	BuiltSurfaceResolution = Resolution;
	SurfaceMesh->SetStaticMesh(Mesh);
	if (SurfaceMID)
	{
		SurfaceMesh->SetMaterial(0, SurfaceMID);
	}
}

void ASantiagoWaterVolume::UpdateWaveState()
{
	// Cheap change detection over every input of the derived state.
	TArray<float, TInlineAllocator<64>> Key = { Roughness, MaxWaveHeight, MaxHeightScale, WindDirection, WaterDepth, static_cast<float>(MapSize) };
	for (const FSantiagoOceanCascade& C : Cascades)
	{
		Key.Append({ C.TileLength, C.DisplacementScale, C.WindSpeed, C.WindDirectionOffset, C.FetchLength, C.Swell, C.Spread, C.Detail, C.Whitecap, C.FoamAmount });
	}
	const uint32 Hash = FCrc::MemCrc32(Key.GetData(), Key.Num() * sizeof(float)) | 1u;
	if (Hash == WaveStateHash)
	{
		return;
	}
	WaveStateHash = Hash;

	const float ClampedRoughness = FMath::Clamp(Roughness, 0.f, 1.f);
	const float DepthMeters = FMath::Max(WaterDepth / UnitsPerMeter, 0.1f);
	const int32 SimMapSize = FSantiagoOceanSimulation::IsValidMapSize(MapSize) ? MapSize : 256;
	FRandomStream Seeds(1234);

	double RawVariance = 0.0;
	TStaticArray<float, NumCascades> BaseScales;
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		const FSantiagoOceanCascade Source = Cascades.IsValidIndex(Index) ? Cascades[Index] : FSantiagoOceanCascade();
		SantiagoOcean::FCascadeParams& P = ResolvedCascades[Index];
		P.TileLength = FMath::Max(Source.TileLength, 1.f);
		P.WindSpeed = FMath::Max(Source.WindSpeed * ClampedRoughness, 0.1f);
		// The spectrum's waves travel against its wind angle, so flip it: WindDirection is where the waves go.
		P.WindAngle = FMath::DegreesToRadians(WindDirection + Source.WindDirectionOffset + 180.f);
		P.FetchLength = FMath::Max(Source.FetchLength, 0.001f);
		P.Swell = Source.Swell;
		P.Spread = Source.Spread;
		P.Detail = Source.Detail;
		P.Whitecap = Source.Whitecap;
		P.FoamAmount = Source.FoamAmount;
		P.Seed.X = Seeds.RandRange(-10000, 10000);
		P.Seed.Y = Seeds.RandRange(-10000, 10000);

		BaseScales[Index] = Source.DisplacementScale;
		if (Source.DisplacementScale > 0.f)
		{
			RawVariance += FMath::Square(Source.DisplacementScale * SantiagoOcean::EstimateHeightStdDev(P, DepthMeters, SimMapSize));
		}
	}

	// Scale the geometry so the typical crest (2 standard deviations) is Roughness * MaxWaveHeight.
	const double RawCrest = 2.0 * FMath::Sqrt(RawVariance) * UnitsPerMeter;
	const float Target = ClampedRoughness * MaxWaveHeight;
	const float HeightScale = RawCrest > UE_KINDA_SMALL_NUMBER ? FMath::Min(static_cast<float>(Target / RawCrest), MaxHeightScale) : 0.f;
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		ResolvedCascades[Index].DisplacementScale = BaseScales[Index] * HeightScale;
	}
	WaveAmplitude = static_cast<float>(RawCrest * HeightScale);

	UE_LOG(LogSantiagoWater, Verbose, TEXT("%s: roughness %.2f -> raw crest %.1f uu, height scale %.3f, amplitude %.1f uu"),
		*GetName(), ClampedRoughness, RawCrest, HeightScale, WaveAmplitude);
}

void ASantiagoWaterVolume::ApplyMaterialParameters()
{
	// Cascade<i>: RG = 1 / tile length (per uu), B = displacement scale (uu per simulated metre), A = normal strength.
	FLinearColor PackedCascades[NumCascades];
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		const SantiagoOcean::FCascadeParams& P = ResolvedCascades[Index];
		const float NormalScale = Cascades.IsValidIndex(Index) ? Cascades[Index].NormalScale : 0.f;
		const float UVScale = 1.f / (P.TileLength * UnitsPerMeter);
		PackedCascades[Index] = FLinearColor(UVScale, UVScale, P.DisplacementScale * UnitsPerMeter, NormalScale * NormalStrength);
	}

	if (UMaterialParameterCollection* Collection = WaveCollection.LoadSynchronous())
	{
		if (UWorld* World = GetWorld())
		{
			if (UMaterialParameterCollectionInstance* Instance = World->GetParameterCollectionInstance(Collection))
			{
				for (int32 Index = 0; Index < NumCascades; ++Index)
				{
					Instance->SetVectorParameterValue(CascadeParameterNames[Index], PackedCascades[Index]);
				}
			}
		}
	}

	UMaterialInterface* BaseMaterial = WaterMaterial.LoadSynchronous();
	if (!BaseMaterial)
	{
		return;
	}

	if (!SurfaceMID || SurfaceMID->Parent != BaseMaterial)
	{
		SurfaceMID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		SurfaceMID->SetFlags(RF_Transient);
	}
	if (SurfaceMesh->GetMaterial(0) != SurfaceMID)
	{
		SurfaceMesh->SetMaterial(0, SurfaceMID);
	}

	SurfaceMID->SetVectorParameterValue(TEXT("FoamColor"), FoamColor);
	SurfaceMID->SetScalarParameterValue(TEXT("FoamStrength"), FoamStrength);
	FLinearColor Absorption, Scattering;
	GetWaterCoefficients(Absorption, Scattering);
	SurfaceMID->SetVectorParameterValue(TEXT("AbsorptionCoefficients"), Absorption);
	SurfaceMID->SetVectorParameterValue(TEXT("ScatteringCoefficients"), Scattering);
	SurfaceMID->SetScalarParameterValue(TEXT("PhaseG"), PhaseG);
	SurfaceMID->SetScalarParameterValue(TEXT("WaterRoughness"), WaterRoughness);
	SurfaceMID->SetScalarParameterValue(TEXT("FoamRoughness"), FoamRoughness);
	SurfaceMID->SetScalarParameterValue(TEXT("Specular"), Specular);
	SurfaceMID->SetVectorParameterValue(TEXT("CrestColor"), CrestColor);
	SurfaceMID->SetScalarParameterValue(TEXT("CrestHeight"), FMath::Max(WaveAmplitude, 1.f));
}

void ASantiagoWaterVolume::GetWaterCoefficients(FLinearColor& OutAbsorption, FLinearColor& OutScattering) const
{
	// Extinction = absorption + scattering, per uu. The shader applies the transmittance twice to anything under the
	// water (light going down to it, then the view ray coming back up), so the optical depth is 2 * extinction * depth.
	// The clearest colour channel (smallest tint) is set to be at VisibilityFade at VisibilityDepth; the others follow
	// the tint ratios, and the water colour splits each channel's extinction into scattering and absorption.
	const float ClearestExtinction = -FMath::Loge(VisibilityFade) / (2.f * FMath::Max(VisibilityDepth, 1.f));
	const float MinTint = FMath::Max(FMath::Min3(AbsorptionTint.R, AbsorptionTint.G, AbsorptionTint.B), 1e-3f);

	auto Split = [&](float Tint, float Albedo, float& OutA, float& OutS)
	{
		const float Extinction = ClearestExtinction * FMath::Max(Tint, 0.f) / MinTint;
		const float Scatter = FMath::Clamp(Albedo, 0.f, 0.95f);
		OutS = Extinction * Scatter;
		OutA = Extinction * (1.f - Scatter);
	};
	Split(AbsorptionTint.R, WaterColor.R, OutAbsorption.R, OutScattering.R);
	Split(AbsorptionTint.G, WaterColor.G, OutAbsorption.G, OutScattering.G);
	Split(AbsorptionTint.B, WaterColor.B, OutAbsorption.B, OutScattering.B);
	OutAbsorption.A = OutScattering.A = 1.f;
}

bool ASantiagoWaterVolume::IsShadowedByPlayWorld() const
{
#if WITH_EDITOR
	const UWorld* World = GetWorld();
	if (World && World->WorldType == EWorldType::Editor && GEngine)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::PIE && Context.World())
			{
				return true;
			}
		}
	}
#endif
	return false;
}

void ASantiagoWaterVolume::EnsureSimulation()
{
	const UWorld* World = GetWorld();
	if (Simulation.IsValid() || !World || !FSantiagoOceanSimulation::IsSupported())
	{
		return;
	}
	// Only the level being edited or played drives the shared render targets (not thumbnails or preview scenes).
	if (World->WorldType != EWorldType::Game && World->WorldType != EWorldType::PIE && World->WorldType != EWorldType::Editor)
	{
		return;
	}
	if (!FSantiagoOceanSimulation::IsValidMapSize(MapSize))
	{
		MapSize = FMath::Clamp(static_cast<int32>(FMath::RoundUpToPowerOfTwo(FMath::Max(MapSize, 1))), 128, 1024);
	}

	LoadedDisplacementTargets.Reset();
	LoadedNormalTargets.Reset();
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		UTextureRenderTarget2D* DisplacementTarget = DisplacementTargets.IsValidIndex(Index) ? DisplacementTargets[Index].LoadSynchronous() : nullptr;
		UTextureRenderTarget2D* NormalTarget = NormalTargets.IsValidIndex(Index) ? NormalTargets[Index].LoadSynchronous() : nullptr;
		if (!DisplacementTarget || !NormalTarget)
		{
			UE_LOG(LogSantiagoWater, Warning, TEXT("%s: ocean render targets for cascade %d are missing (run Tools/setup_water.py); waves disabled."), *GetName(), Index);
			LoadedDisplacementTargets.Reset();
			LoadedNormalTargets.Reset();
			return;
		}
		ConfigureTarget(DisplacementTarget, MapSize);
		ConfigureTarget(NormalTarget, MapSize);
		LoadedDisplacementTargets.Add(DisplacementTarget);
		LoadedNormalTargets.Add(NormalTarget);
	}

	Simulation = MakeShared<FSantiagoOceanSimulation, ESPMode::ThreadSafe>();
	UE_LOG(LogSantiagoWater, Log, TEXT("%s: FFT ocean started (%d cascades, %dx%d maps)."), *GetName(), NumCascades, MapSize, MapSize);
}

void ASantiagoWaterVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const uint32 OldHash = WaveStateHash;
	UpdateWaveState();
	if (WaveStateHash != OldHash)
	{
		ApplyMaterialParameters();
	}

	if (IsShadowedByPlayWorld())
	{
		return;
	}
	EnsureSimulation();
	if (!Simulation.IsValid() || LoadedDisplacementTargets.Num() != NumCascades || LoadedNormalTargets.Num() != NumCascades)
	{
		return;
	}

	if (!FSantiagoOceanSimulation::IsValidMapSize(MapSize))
	{
		MapSize = FMath::Clamp(static_cast<int32>(FMath::RoundUpToPowerOfTwo(FMath::Max(MapSize, 1))), 128, 1024);
	}
	TStaticArray<FTextureRenderTargetResource*, NumCascades> DisplacementResources;
	TStaticArray<FTextureRenderTargetResource*, NumCascades> NormalResources;
	for (int32 Index = 0; Index < NumCascades; ++Index)
	{
		ConfigureTarget(LoadedDisplacementTargets[Index], MapSize);
		ConfigureTarget(LoadedNormalTargets[Index], MapSize);
		DisplacementResources[Index] = LoadedDisplacementTargets[Index]->GameThread_GetRenderTargetResource();
		NormalResources[Index] = LoadedNormalTargets[Index]->GameThread_GetRenderTargetResource();
	}

	const float StepSeconds = DeltaSeconds * FMath::Max(TimeScale, 0.f);
	SimulationTime += StepSeconds;

	FSantiagoOceanFrame Frame;
	Frame.MapSize = MapSize;
	Frame.Depth = FMath::Max(WaterDepth / UnitsPerMeter, 0.1f);
	// Wrap so float precision on the GPU holds up in long sessions (the pattern just restarts).
	Frame.Time = static_cast<float>(FMath::Fmod(SimulationTime, 3600.0));
	Frame.DeltaTime = StepSeconds;
	Frame.Cascades = ResolvedCascades;
	const FVector Location = GetActorLocation();
	Frame.BakeOrigin = FVector2f((Location.X - SurfaceSize.X * 0.5) / UnitsPerMeter, (Location.Y - SurfaceSize.Y * 0.5) / UnitsPerMeter);
	Frame.BakeSize = FVector2f(SurfaceSize.X / UnitsPerMeter, SurfaceSize.Y / UnitsPerMeter);
	Frame.BakeResolution = FMath::Clamp(GameplayResolution, 8, 512);

	ENQUEUE_RENDER_COMMAND(SantiagoOceanStep)(
		[Sim = Simulation, Frame, DisplacementResources, NormalResources](FRHICommandListImmediate& RHICmdList)
		{
			TStaticArray<FRHITexture*, NumCascades> DisplacementTextures;
			TStaticArray<FRHITexture*, NumCascades> NormalTextures;
			for (int32 Index = 0; Index < NumCascades; ++Index)
			{
				DisplacementTextures[Index] = DisplacementResources[Index] ? DisplacementResources[Index]->GetRenderTargetTexture().GetReference() : nullptr;
				NormalTextures[Index] = NormalResources[Index] ? NormalResources[Index]->GetRenderTargetTexture().GetReference() : nullptr;
			}
			FRDGBuilder GraphBuilder(RHICmdList, RDG_EVENT_NAME("SantiagoOcean"));
			Sim->Render_RenderThread(GraphBuilder, Frame, MakeArrayView(DisplacementTextures.GetData(), NumCascades), MakeArrayView(NormalTextures.GetData(), NumCascades));
			GraphBuilder.Execute();
		});

	if (Simulation->FetchHeightfield(Heightfield) && UE_LOG_ACTIVE(LogSantiagoWater, Verbose) && SimulationTime - LastStatsLogTime > 2.0)
	{
		// Diagnostics (-LogCmds="LogSantiagoWater Verbose"): the std of the height should be about half the amplitude.
		LastStatsLogTime = SimulationTime;
		double Sum = 0.0, SumSq = 0.0;
		float MinHeight = TNumericLimits<float>::Max(), MaxHeight = TNumericLimits<float>::Lowest(), MaxFoam = 0.f;
		int32 FoamySamples = 0;
		for (const FVector4f& Sample : Heightfield.Samples)
		{
			FoamySamples += Sample.W > 0.25f ? 1 : 0;
			Sum += Sample.X;
			SumSq += FMath::Square(Sample.X);
			MinHeight = FMath::Min(MinHeight, Sample.X);
			MaxHeight = FMath::Max(MaxHeight, Sample.X);
			MaxFoam = FMath::Max(MaxFoam, Sample.W);
		}
		const double Count = FMath::Max(Heightfield.Samples.Num(), 1);
		const double Mean = Sum / Count;
		UE_LOG(LogSantiagoWater, Verbose, TEXT("heightfield #%u: height mean %.1f std %.1f min %.1f max %.1f uu (amplitude %.1f), max foam %.2f, foam cover %.0f%%"),
			Heightfield.Serial, Mean * UnitsPerMeter, FMath::Sqrt(FMath::Max(SumSq / Count - Mean * Mean, 0.0)) * UnitsPerMeter,
			MinHeight * UnitsPerMeter, MaxHeight * UnitsPerMeter, WaveAmplitude, MaxFoam, 100.0 * FoamySamples / Count);
	}
}

void ASantiagoWaterVolume::SetRoughness(float NewRoughness)
{
	Roughness = FMath::Clamp(NewRoughness, 0.f, 1.f);
	UpdateWaveState();
	ApplyMaterialParameters();
}

float ASantiagoWaterVolume::GetSurfaceZ() const
{
	return GetActorLocation().Z;
}

float ASantiagoWaterVolume::GetDepthAt(const FVector& WorldLocation) const
{
	return GetSurfaceZ() - WorldLocation.Z;
}

bool ASantiagoWaterVolume::ContainsXY(const FVector& WorldLocation) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(WorldLocation);
	return FMath::Abs(Local.X) <= SurfaceSize.X * 0.5 && FMath::Abs(Local.Y) <= SurfaceSize.Y * 0.5;
}

bool ASantiagoWaterVolume::IsInWater(const FVector& WorldLocation) const
{
	const double LocalZ = WorldLocation.Z - GetSurfaceZ();
	return ContainsXY(WorldLocation) && LocalZ <= 0.0 && LocalZ >= -WaterDepth;
}

float ASantiagoWaterVolume::GetVisibilityAt(const FVector& WorldLocation) const
{
	// The clearest colour channel is VisibilityFade at VisibilityDepth; see GetWaterCoefficients().
	return FMath::Pow(VisibilityFade, FMath::Max(GetDepthAt(WorldLocation), 0.f) / FMath::Max(VisibilityDepth, 1.f));
}

float ASantiagoWaterVolume::GetWaveAmplitude() const
{
	return WaveAmplitude;
}

bool ASantiagoWaterVolume::SampleHeightfield(const FVector& WorldLocation, FVector4f& OutSample) const
{
	if (!Heightfield.IsValid())
	{
		return false;
	}

	const int32 Resolution = Heightfield.Resolution;
	const FVector2f CellSize = Heightfield.Size / static_cast<float>(Resolution);
	// Sample centres sit at (i + 0.5) * CellSize from the origin.
	const float GridX = FMath::Clamp((static_cast<float>(WorldLocation.X) / UnitsPerMeter - Heightfield.Origin.X) / CellSize.X - 0.5f, 0.f, Resolution - 1.f);
	const float GridY = FMath::Clamp((static_cast<float>(WorldLocation.Y) / UnitsPerMeter - Heightfield.Origin.Y) / CellSize.Y - 0.5f, 0.f, Resolution - 1.f);
	const int32 X0 = FMath::FloorToInt32(GridX);
	const int32 Y0 = FMath::FloorToInt32(GridY);
	const int32 X1 = FMath::Min(X0 + 1, Resolution - 1);
	const int32 Y1 = FMath::Min(Y0 + 1, Resolution - 1);
	const float FX = GridX - X0;
	const float FY = GridY - Y0;

	const TArray<FVector4f>& S = Heightfield.Samples;
	const FVector4f Bottom = S[Y0 * Resolution + X0] * (1.f - FX) + S[Y0 * Resolution + X1] * FX;
	const FVector4f Top = S[Y1 * Resolution + X0] * (1.f - FX) + S[Y1 * Resolution + X1] * FX;
	OutSample = Bottom * (1.f - FY) + Top * FY;
	return true;
}

float ASantiagoWaterVolume::GetWaveHeightAt(const FVector& WorldLocation) const
{
	FVector4f Sample;
	return SampleHeightfield(WorldLocation, Sample) ? Sample.X * UnitsPerMeter : 0.f;
}

FVector2D ASantiagoWaterVolume::GetWaveSlopeAt(const FVector& WorldLocation) const
{
	FVector4f Sample;
	return SampleHeightfield(WorldLocation, Sample) ? FVector2D(Sample.Y, Sample.Z) : FVector2D::ZeroVector;
}

float ASantiagoWaterVolume::GetFoamAt(const FVector& WorldLocation) const
{
	FVector4f Sample;
	return SampleHeightfield(WorldLocation, Sample) ? Sample.W : 0.f;
}

FVector2D ASantiagoWaterVolume::GetPrimaryWaveDirection() const
{
	const float Radians = FMath::DegreesToRadians(WindDirection);
	return FVector2D(FMath::Cos(Radians), FMath::Sin(Radians));
}
