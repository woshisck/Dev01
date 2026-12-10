# SantiagoWater plugin

GPU FFT ocean for Unreal Engine 5.8, ported from [GodotOceanWaves](https://github.com/2Retr0/GodotOceanWaves). Three FFT cascades are simulated in
compute shaders and drawn with a Single Layer Water material. A GPU-baked heightfield, read back to the CPU, gives gameplay (boats, floaters) the wave
height and slope. Full reference: [`Docs/Water_System.md`](Docs/Water_System.md).

## Contents

```
SantiagoWater.uplugin
Source/
  SantiagoOcean/           Runtime, loads at PostConfigInit (global shaders must register before engine init)
    Public/SantiagoOceanSimulation.h        FSantiagoOceanSimulation, SantiagoOcean::FCascadeParams, height-std estimate
    Private/SantiagoOceanSimulation.cpp     6 global compute shaders + render-graph passes (spectrum, modulate, FFT, transpose, unpack, bake)
    Private/SantiagoOceanModule.cpp         maps <Plugin>/Shaders to /SantiagoShaders
  SantiagoWater/           Runtime, loads at Default
    Public/SantiagoWaterVolume.h            ASantiagoWaterVolume + FSantiagoOceanCascade
    Private/SantiagoWaterVolume.cpp         surface mesh, material params, simulation driver, wave queries, roughness normalisation
Shaders/Ocean/SantiagoOcean.usf             SpectrumCS, ModulateCS, FFTCS, TransposeCS, UnpackCS, BakeCS
Content/                                    mounts as /SantiagoWater/
  Ocean/RT_OceanDisplacement0..2            xyz displacement (m) per cascade, written every frame
  Ocean/RT_OceanNormal0..2                  dh/dX, dh/dY, -, foam per cascade
  Materials/M_Water                         Single Layer Water: displacement, bicubic normals, foam, crest glow
  Materials/M_Foam                          unlit shore foam patch that rides the same waves
  Materials/MPC_Water                       Cascade0..2 tile scales shared by both materials
  PCG/PCG_ShoreFoam                         PCG graph that scatters M_Foam around actors tagged "FoamSource"
Tools/
  setup_water.py                            (re)generates RTs, MPC, M_Water, M_Foam and drops a volume into a map
  setup_foam.py                             (re)generates PCG_ShoreFoam and the ShoreFoam PCG volume
  capture_water.py                          plays the map in PIE and saves screenshots
Docs/
  Water_System.md                           reference: pipeline, every property, boat flooding/sinking, verification status
  FFT_Water_Plan.md                         original port plan
```

## Dependencies

- Engine plugin: `PCG` (shore foam only).
- `SantiagoOcean` depends on Core, RenderCore, RHI, Projects. `SantiagoWater` depends on Core, CoreUObject, Engine, SantiagoOcean (public), plus RenderCore, RHI, MeshDescription, StaticMeshDescription.
- Not included, stays in the game: the boat (`USantiagoBoatMovementComponent`, `ASantiagoBoatPawn`) and the `L_Lake` demo map. The boat only calls the public API of `ASantiagoWaterVolume`.

## Using it

1. Enable the plugin and add `"SantiagoWater"` to your module's `PublicDependencyModuleNames`.
2. Place an `ASantiagoWaterVolume` (unrotated). Its default material, parameter collection and render targets point at `/SantiagoWater/...`.
3. Tune `Roughness`, `Wind Direction`, `Water Depth`, cascades, shading (see `Docs/Water_System.md`).
4. Query waves: `GetWaveHeightAt`, `GetWaveSlopeAt`, `GetFoamAt`, `GetWaveAmplitude`, `GetDepthAt`, `IsInWater`.

## Regenerating the assets (editor closed)

```
UnrealEditor-Cmd.exe <abs>/Project.uproject -run=pythonscript -script=<abs>/Plugins/SantiagoWater/Tools/setup_water.py
UnrealEditor-Cmd.exe <abs>/Project.uproject -ExecCmds="py <abs>/Plugins/SantiagoWater/Tools/setup_foam.py" -unattended -nosplash -nullrhi
```

`setup_water.py` and `setup_foam.py` still target the map `/Game/Maps/L_Lake` (the `MAP` constant) and tags/labels used by this project's lake map; edit those for another project.

## Known limits

- Only runs with a GPU; under `-nullrhi`, dedicated server or commandlets the surface reads flat (roughness, amplitude and wave direction still work).
- Global shaders compile at startup: shader edits need an editor restart.
- One uniform depth per volume; no shore calming; no spray particles.
