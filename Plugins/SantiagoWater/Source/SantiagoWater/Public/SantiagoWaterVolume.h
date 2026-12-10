// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SantiagoOceanSimulation.h"
#include "SantiagoWaterVolume.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/**
 * One FFT wave cascade: a square tile of simulated ocean that repeats across the surface. Several cascades of different
 * sizes are summed so the tiling is not visible. Defaults are the three cascades of the GodotOceanWaves demo.
 */
USTRUCT(BlueprintType)
struct FSantiagoOceanCascade
{
	GENERATED_BODY()

	/** Size of the square tile (metres). Larger tiles hold longer waves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "1", Units = "m"))
	float TileLength = 88.f;

	/** How much this cascade moves the surface (0 = normals only, no geometry). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "2"))
	float DisplacementScale = 1.f;

	/** How much this cascade bends the shading normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "2"))
	float NormalScale = 1.f;

	/** Wind speed at Roughness 1 (m/s). Roughness scales it down. Higher = steeper, more chaotic waves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0.1"))
	float WindSpeed = 10.f;

	/** Added to the volume's WindDirection for this cascade (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "-360", ClampMax = "360", Units = "deg"))
	float WindDirectionOffset = 0.f;

	/** Distance from the shore the wind has blown over (km). Longer = steeper but less choppy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0.001", Units = "km"))
	float FetchLength = 150.f;

	/** 0..2: how much long, regular swell is mixed in (narrows the spread of directions). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "2"))
	float Swell = 0.8f;

	/** 0..1: how much the wind direction is ignored (1 = waves from every direction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "1"))
	float Spread = 0.2f;

	/** 0..1: how much small, high-frequency detail is kept. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "1"))
	float Detail = 1.f;

	/** How steep a wave must get before foam builds up. Lower = more foam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "2"))
	float Whitecap = 0.5f;

	/** 0..10: foam build-up versus decay. 0 = no foam from this cascade. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cascade", meta = (ClampMin = "0", ClampMax = "10"))
	float FoamAmount = 5.f;
};

/**
 * A box of water with an FFT-simulated surface (port of GodotOceanWaves). The actor's location is the centre of the calm
 * water SURFACE; the box extends downward by WaterDepth.
 *
 * GPU: every frame the compute simulation writes a displacement and a normal/foam render target per cascade; M_Water (a
 * Single Layer Water material) and M_Foam sample them, with the cascade tile sizes in MPC_Water.
 *
 * Gameplay: the GPU also bakes a small height/slope grid over the surface, read back asynchronously (1-3 frames late).
 * GetWaveHeightAt / GetWaveSlopeAt sample it. Without a GPU (-nullrhi) the surface reads as flat, but Roughness,
 * GetWaveAmplitude and GetPrimaryWaveDirection still work, so drift and sinking behave the same.
 */
UCLASS()
class SANTIAGOWATER_API ASantiagoWaterVolume : public AActor
{
	GENERATED_BODY()

public:
	static constexpr int32 NumCascades = SantiagoOcean::NumCascades;

	ASantiagoWaterVolume();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

	/** Rebuilds the surface mesh if needed and pushes all parameters to the materials. Call after changing properties. */
	UFUNCTION(BlueprintCallable, Category = "Water")
	void RefreshWater();

	/** Changes how rough the water is at runtime (0 = calm, 1 = storm), e.g. from a weather system. */
	UFUNCTION(BlueprintCallable, Category = "Water|Waves")
	void SetRoughness(float NewRoughness);

	/** World Z of the calm water surface. */
	UFUNCTION(BlueprintPure, Category = "Water")
	float GetSurfaceZ() const;

	/** Depth below the calm surface in uu (negative = above the water). */
	UFUNCTION(BlueprintPure, Category = "Water")
	float GetDepthAt(const FVector& WorldLocation) const;

	/** True if the location is inside the water box. */
	UFUNCTION(BlueprintPure, Category = "Water")
	bool IsInWater(const FVector& WorldLocation) const;

	/** True if the location is over/under the water surface, ignoring height. */
	UFUNCTION(BlueprintPure, Category = "Water")
	bool ContainsXY(const FVector& WorldLocation) const;

	/** 1 = fully visible (at/above the surface) .. 0 = hidden. Falls to VisibilityFade (5%) at VisibilityDepth, like the shader. */
	UFUNCTION(BlueprintPure, Category = "Water")
	float GetVisibilityAt(const FVector& WorldLocation) const;

	/** Typical crest height above calm level right now (uu) = Roughness * MaxWaveHeight (unless capped, see MaxWaveHeight). */
	UFUNCTION(BlueprintPure, Category = "Water|Waves")
	float GetWaveAmplitude() const;

	/** Current wave offset of the surface from calm level at this XY (uu, + = up). 0 until the first GPU readback. */
	UFUNCTION(BlueprintPure, Category = "Water|Waves")
	float GetWaveHeightAt(const FVector& WorldLocation) const;

	/** Current surface slope at this XY: (dHeight/dX, dHeight/dY), unitless. */
	UFUNCTION(BlueprintPure, Category = "Water|Waves")
	FVector2D GetWaveSlopeAt(const FVector& WorldLocation) const;

	/** Foam on the surface at this XY (0..1). */
	UFUNCTION(BlueprintPure, Category = "Water|Waves")
	float GetFoamAt(const FVector& WorldLocation) const;

	/** Direction the main waves travel in (world XY, normalised) = WindDirection. */
	UFUNCTION(BlueprintPure, Category = "Water|Waves")
	FVector2D GetPrimaryWaveDirection() const;

	/** Width (X) and length (Y) of the water surface in uu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shape", meta = (ClampMin = "1"))
	FVector2D SurfaceSize = FVector2D(10000.0, 10000.0);

	/** How deep the water box is, in uu. Also the depth the waves are simulated for (shallow water damps long waves). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shape", meta = (ClampMin = "1"))
	float WaterDepth = 1000.f;

	/** Vertices per side of the generated surface mesh. More = finer wave shapes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shape", meta = (ClampMin = "2", ClampMax = "512"))
	int32 SurfaceResolution = 256;

	/** How unstable the surface is: 0 = flat calm, 1 = storm. Scales the wind (wave shape, foam) and the wave height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Waves", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Roughness = 0.35f;

	/**
	 * Crest height above calm level at Roughness 1, in uu. The simulated waves are scaled so the typical crest is
	 * Roughness * MaxWaveHeight (boat handling and sinking are tuned against it). The scale is capped at MaxHeightScale.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Waves", meta = (ClampMin = "0"))
	float MaxWaveHeight = 150.f;

	/** Upper limit for the height scale above, so very light wind is not blown up into steep, folding waves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Waves", meta = (ClampMin = "0.1", ClampMax = "4"))
	float MaxHeightScale = 2.f;

	/** Direction the waves travel towards, as a world yaw (0 = +X, 90 = +Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Waves", meta = (Units = "deg"))
	float WindDirection = 20.f;

	/** Multiplies simulation time (1 = real time). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Waves", meta = (ClampMin = "0"))
	float TimeScale = 1.f;

	/** The FFT cascades, largest first. Exactly three are used. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, EditFixedSize, Category = "Water|Waves")
	TArray<FSantiagoOceanCascade> Cascades;

	/** Texels per side of each simulated map: 128, 256, 512 or 1024. Resizes the render targets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Simulation", meta = (ClampMin = "128", ClampMax = "1024"))
	int32 MapSize = 256;

	/** Samples per side of the gameplay height grid read back from the GPU (covers SurfaceSize). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Simulation", meta = (ClampMin = "8", ClampMax = "512"))
	int32 GameplayResolution = 128;

	/** Displacement render targets (one per cascade). Must match M_Water / M_Foam, which sample them directly. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, EditFixedSize, Category = "Water|Simulation")
	TArray<TSoftObjectPtr<UTextureRenderTarget2D>> DisplacementTargets;

	/** Normal/foam render targets (one per cascade). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, EditFixedSize, Category = "Water|Simulation")
	TArray<TSoftObjectPtr<UTextureRenderTarget2D>> NormalTargets;

	/** Colour of the foam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Foam")
	FLinearColor FoamColor = FLinearColor(0.73f, 0.67f, 0.62f);

	/** Scales how much of the simulated foam is shown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Foam", meta = (ClampMin = "0", ClampMax = "4"))
	float FoamStrength = 1.f;

	/**
	 * How deep (uu) something can be and still show through the water when seen from straight above. Here the clearest
	 * colour channel has faded to 5% (see VisibilityFade), so deeper things are effectively hidden. Light has to travel
	 * down to the object and back up, which is why this is shorter than the depth a single pass would give.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading", meta = (ClampMin = "10", Units = "cm"))
	float VisibilityDepth = 800.f;

	/**
	 * Which colours the water absorbs faster, relative to each other (only the ratios matter; VisibilityDepth sets the
	 * overall strength). Red absorbed fastest = blue-green water that turns blue with depth.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading")
	FLinearColor AbsorptionTint = FLinearColor(3.f, 1.3f, 1.f);

	/**
	 * The colour of the water body: the share of the light that is scattered back per colour channel (0..1, normally very
	 * small). This is what you see looking into deep water; clear shallow water shows the bottom instead.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading")
	FLinearColor WaterColor = FLinearColor(0.009f, 0.048f, 0.079f);

	/** Share of the clearest colour channel that is left at VisibilityDepth (the object looks hidden at this level). */
	static constexpr float VisibilityFade = 0.05f;

	/** Scattering direction: 0 = even, > 0 = mostly forward. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading", meta = (ClampMin = "-1", ClampMax = "1"))
	float PhaseG = 0.2f;

	/** Surface roughness of clear water (low = sharp sun glints). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading", meta = (ClampMin = "0", ClampMax = "1"))
	float WaterRoughness = 0.06f;

	/** Surface roughness where there is foam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading", meta = (ClampMin = "0", ClampMax = "1"))
	float FoamRoughness = 0.6f;

	/** Specular reflectance (0.255 = physically correct water, higher = shinier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading", meta = (ClampMin = "0", ClampMax = "1"))
	float Specular = 0.35f;

	/** Scales the small-wave normals. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading", meta = (ClampMin = "0", ClampMax = "4"))
	float NormalStrength = 1.f;

	/** Glow added on wave crests (stands in for light passing through the wave tops); scaled by crest height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading")
	FLinearColor CrestColor = FLinearColor(0.004f, 0.018f, 0.016f);

	/** Receives Cascade0..2 (tile scale and strengths) so every water material samples the maps the same way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading")
	TSoftObjectPtr<UMaterialParameterCollection> WaveCollection;

	/** Single Layer Water material (expects the parameters above by name). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Shading")
	TSoftObjectPtr<UMaterialInterface> WaterMaterial;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void BeginDestroy() override;

	/** Builds the surface grid mesh when it is missing or its size/resolution changed. */
	void RebuildSurface();

	/** Creates the dynamic material if needed and pushes every shading and wave parameter to it and to WaveCollection. */
	void ApplyMaterialParameters();

	/**
	 * The Single Layer Water absorption/scattering coefficients for VisibilityDepth, AbsorptionTint and WaterColor.
	 * The engine takes them per centimetre (= per uu), not per metre.
	 */
	void GetWaterCoefficients(FLinearColor& OutAbsorption, FLinearColor& OutScattering) const;

	/** Recomputes the per-cascade simulation settings and the height normalisation when an input changed. */
	void UpdateWaveState();

	/** Starts the GPU simulation if possible (render targets loaded and sized). */
	void EnsureSimulation();

	/** True in the editor world while a Play-In-Editor session is running (both would write the same render targets). */
	bool IsShadowedByPlayWorld() const;

	/** Bilinear sample of the gameplay heightfield. Returns false if there is none yet. */
	bool SampleHeightfield(const FVector& WorldLocation, FVector4f& OutSample) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SurfaceRoot;

	/** The water box (editor visualisation + overlap queries). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Volume;

	/** The visible water surface: a generated grid the material displaces. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SurfaceMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> SurfaceGridMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SurfaceMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextureRenderTarget2D>> LoadedDisplacementTargets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextureRenderTarget2D>> LoadedNormalTargets;

private:
	/** Simulation settings derived from the properties (see UpdateWaveState). */
	TStaticArray<SantiagoOcean::FCascadeParams, SantiagoOcean::NumCascades> ResolvedCascades;
	float WaveAmplitude = 0.f;
	uint32 WaveStateHash = 0;

	FVector2D BuiltSurfaceSize = FVector2D::ZeroVector;
	int32 BuiltSurfaceResolution = 0;

	TSharedPtr<FSantiagoOceanSimulation, ESPMode::ThreadSafe> Simulation;
	FSantiagoOceanHeightfield Heightfield;
	double SimulationTime = 0.0;
	double LastStatsLogTime = -1000.0;
};
