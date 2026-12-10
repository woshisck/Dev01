# Water system: FFT ocean, Single Layer Water shading and sinking

Status: **FFT ocean implemented 2026-12-02**, replacing the unlit three-sine version from 2026-11-30. It is a port of [GodotOceanWaves](https://github.com/2Retr0/GodotOceanWaves), with a local copy at `D:/CodeDev/GodotOceanWaves`.

Checked so far:
- It compiles.
- It was checked on screen from the game camera and from a grazing camera, at roughness 0.35 and 0.9, using PIE screenshots taken with `Tools/capture_water.py`.
- The GPU heightfield matches the computed amplitude: height standard deviation is half the amplitude.

## Files

| File | Role |
|---|---|
| `Plugins/SantiagoWater/Shaders/Ocean/SantiagoOcean.usf` | Compute shaders: spectrum, time modulation, FFT, transpose, unpack, gameplay bake |
| `Plugins/SantiagoWater/Source/SantiagoOcean/` | Module that registers the shaders (loads at `PostConfigInit`) and runs them (`FSantiagoOceanSimulation`) |
| `Plugins/SantiagoWater/Source/SantiagoWater/` (`SantiagoWaterVolume.h/.cpp`) | The water actor: settings, surface mesh, simulation driver, gameplay queries |
| `Source/Santiago/Boat/SantiagoBoatMovementComponent.h/.cpp` | Boat handling in waves, flooding, sinking, respawn |
| `Source/Santiago/Boat/SantiagoBoatPawn.h/.cpp` | Visual bob and tilt of the hull (`VisualRoot`) |
| `Plugins/SantiagoWater/Content/Ocean/RT_OceanDisplacement0..2`, `RT_OceanNormal0..2` | Render targets the simulation writes every frame |
| `Plugins/SantiagoWater/Content/Materials/M_Water` | Single Layer Water material: displacement, bicubic normals, foam |
| `Plugins/SantiagoWater/Content/Materials/M_Foam` | Shore foam patches (placed by PCG) that ride the same waves |
| `Plugins/SantiagoWater/Content/Materials/MPC_Water` | `Cascade0..2`, shared by both materials |
| `Plugins/SantiagoWater/Tools/setup_water.py` | Generates the render targets, `MPC_Water`, `M_Water` and `M_Foam`, and places the volume in `L_Lake` |
| `Plugins/SantiagoWater/Tools/capture_water.py` | Plays `L_Lake` in the editor and saves two screenshots |

## 1. How the ocean works

The ocean is built from three cascades: tiles of 88 m, 57 m and 16 m, summed so the repetition is not visible. For each cascade, every frame:

1. **Spectrum** (only when a setting changes). A JONSWAP wave spectrum, with shallow-water (TMA) attenuation and Hasselmann directional spreading, is multiplied by Gaussian random numbers from a fixed seed.
2. **Modulate.** Every wave is advanced in time using the dispersion relation, and the spectra of the displacement and its derivatives are built.
3. **Inverse FFT.** Rows, then a transpose, then rows again turn the spectra into maps.
4. **Unpack.** This writes two maps:
   - The **displacement map**: x, up, y, in metres. The sideways part is what makes crests sharp.
   - The **normal map**: height gradient plus foam. Foam builds up where the surface folds (Jacobian below `Whitecap`) and decays over time, so it leaves trails.
5. **Bake.** All cascades are sampled on a 128 × 128 grid over the lake, with the sideways shift undone. The grid is copied back to the CPU for gameplay and arrives 1–3 frames late.

The simulation runs in metres and seconds, like the original. Texture u follows world X and v follows world Y.

**Height normalisation.**
- Wind speed scales with `Roughness`, and so do wave shape, steepness and foam.
- The geometry is then scaled so the typical crest (2 standard deviations) is `Roughness * Max Wave Height`. That is the same meaning the old sine waves had, so boat handling and sinking are tuned the same way.
- The standard deviation is computed on the CPU from the GPU's own random numbers. One tile holds only a few long waves, so a particular sea can be 1.5× rougher than the statistical average.
- The scale is capped at `Max Height Scale`.

**Without a GPU** (`-nullrhi`, dedicated server, commandlets), the simulation does not run and the surface reads as flat. `Roughness`, `GetWaveAmplitude` and `GetPrimaryWaveDirection` still work, so drift and sinking behave the same.

**Editor viewport.** The volume also simulates in the editor world while the viewport is realtime. It pauses during a Play-In-Editor session, because both would write to the same render targets.

## 2. Water volume (`ASantiagoWaterVolume`)

The actor's location is the centre of the calm water **surface**, and the box extends downward by `Water Depth`. The surface is a generated grid mesh that the material displaces. The mesh is transient and rebuilt on load.

Keep the actor unrotated: the waves and the gameplay grid are laid out in world X/Y.

### Shape

| Property | Default | Effect |
|---|---|---|
| `Surface Size` | 10000 × 10000 | Width and length of the surface (uu) |
| `Water Depth` | 1000 | Depth of the box (uu). Also the simulated depth: shallow water damps long waves |
| `Surface Resolution` | 256 | Vertices per side of the surface grid |

### Waves

| Property | Default | Effect |
|---|---|---|
| `Roughness` | 0.35 | 0 = flat calm, 1 = storm. Scales wind speed and wave height |
| `Max Wave Height` | 150 | Typical crest height above calm water at roughness 1 (uu). Raise to about 280 for the Godot demo's full wave size |
| `Max Height Scale` | 2 | Cap on the height scale, so light wind is not blown up into steep, folding waves |
| `Wind Direction` | 20 | World yaw the waves travel towards (0 = +X, 90 = +Y) |
| `Time Scale` | 1 | Simulation speed |
| `Cascades` (3 entries) | Godot demo values | See below |

Per cascade (`Cascades`):

| Property | 0 | 1 | 2 | Effect |
|---|---|---|---|---|
| `Tile Length` (m) | 88 | 57 | 16 | Size of the repeating tile |
| `Displacement Scale` | 1 | 0.75 | 0 | Share of the geometry (0 = normals only) |
| `Normal Scale` | 1 | 1 | 0.25 | Share of the shading normal |
| `Wind Speed` (m/s at roughness 1) | 10 | 5 | 20 | Higher = steeper, longer waves |
| `Wind Direction Offset` (deg) | 0 | -5 | 0 | Added to `Wind Direction` |
| `Fetch Length` (km) | 150 | 150 | 550 | Longer = steeper, less choppy |
| `Swell` | 0.8 | 0.8 | 0.8 | Long, regular swell; narrows the range of directions |
| `Spread` | 0.2 | 0.4 | 0.4 | 1 = waves from every direction |
| `Detail` | 1 | 1 | 1 | Keeps small waves |
| `Whitecap` | 0.5 | 0.5 | 0.25 | Lower = more foam |
| `Foam Amount` | 8 | 0 | 3 | 0..10: foam build-up versus decay |

### Simulation

| Property | Default | Effect |
|---|---|---|
| `Map Size` | 256 | Texels per side of every map: 128, 256, 512 or 1024 |
| `Gameplay Resolution` | 128 | Samples per side of the height grid read back for gameplay |
| `Displacement Targets` / `Normal Targets` | `/SantiagoWater/Ocean/RT_*` | Must be the same targets that `M_Water` and `M_Foam` sample |

### Shading (Single Layer Water)

The water is lit. Unreal's Single Layer Water shading provides:
- sun glints and sky reflections
- refraction
- light absorption with depth, so anything under the surface fades out with no per-actor setup

| Property | Default | Effect |
|---|---|---|
| `Visibility Depth` | 800 | Depth (uu) at which something seen from straight above has faded to 5% in the clearest colour. Smaller = murkier |
| `Absorption Tint` | (3, 1.3, 1) | Which colours are absorbed faster, relative to each other. Red fastest = things turn blue with depth |
| `Water Color` | (0.009, 0.048, 0.079) | Colour of the water body: share of light scattered back per channel. This is what deep water looks like |
| `Phase G` | 0.2 | Scattering direction (0 = even) |
| `Water Roughness` | 0.06 | Surface roughness of clear water (low = sharp glints) |
| `Foam Roughness` | 0.6 | Surface roughness under foam |
| `Specular` | 0.35 | Reflectance (0.255 is physically exact for water) |
| `Normal Strength` | 1 | Scales the small-wave normals |
| `Foam Color` | (0.73, 0.67, 0.62) | Foam colour (Godot default) |
| `Foam Strength` | 1 | Scales the visible foam |
| `Crest Color` | dim teal | Glow on wave tops, standing in for light passing through them |

**Seeing through the water.** The volume turns `Visibility Depth`, `Absorption Tint` and `Water Color` into the Single Layer Water absorption and scattering coefficients (`GetWaterCoefficients`) and writes them to the material. Three things to know if you ever set those coefficients by hand:
- The engine takes them **per centimetre** (per uu), not per metre. Values 100× too large make the water opaque within about 1 m, which is exactly the bug the first FFT version had.
- The shader applies the transmittance twice to anything under the surface: once for the light going down to it, once for the view ray coming back up. Visibility from straight above is therefore `exp(-2 × extinction × depth)`.
- For oblique views the path through the water is longer, so things fade sooner than the straight-down figure.

With the defaults, an object seen from above keeps roughly this much of its colour in the clearest channel: 57% at 150 uu, 27% at 350, 13% at 550, 5% at 800 and 2% at 1000.

`M_Water` samples the normal/foam maps with bicubic (B-spline) filtering, as the original does. With plain bilinear filtering, the foam turns into squares from the top-down camera. The render targets themselves must use bilinear filtering; the C++ enforces this.

### Functions

| Function | Returns |
|---|---|
| `GetSurfaceZ` | World Z of the calm surface |
| `GetDepthAt(Location)` | Depth below the calm surface (negative = above water) |
| `IsInWater(Location)` / `ContainsXY(Location)` | Inside the box / over the surface, ignoring height |
| `GetVisibilityAt(Location)` | 1 = fully visible, 0 = hidden; falls to 5% at `Visibility Depth`, like the shader |
| `GetWaveAmplitude` | Typical crest height right now (uu) |
| `GetWaveHeightAt(Location)` / `GetWaveSlopeAt(Location)` | Surface offset and slope at a point (0 until the first readback) |
| `GetFoamAt(Location)` | Foam at a point (0..1) |
| `GetPrimaryWaveDirection` | Direction the waves travel (`Wind Direction`) |
| `SetRoughness(Value)` | Changes roughness at runtime, for example from a weather system |
| `RefreshWater` | Rebuilds the surface and pushes all parameters after properties change |

### Diagnostics

Run with `-LogCmds="LogSantiagoWater Verbose"` to log:
- the height normalisation, every time a setting changes
- heightfield stats every 2 seconds: mean, standard deviation, min/max height, and foam cover

The height standard deviation should be about half the amplitude.

## 3. Boat in waves

### Handling (movement component, `Boat|Waves`)

| Property | Default | Effect |
|---|---|---|
| `Wave Drift Speed` | 150 | Speed the waves carry the boat along `Wind Direction` at roughness 1 (uu/s) |
| `Wave Slide Acceleration` | 500 | How hard the boat slides down a wave face |
| `Wave Yaw Strength` | 40 | How hard a wave hitting the side twists the heading |

### Visuals (pawn, `Boat|Visual`)

The hull and bow marker hang off `VisualRoot`, which rises, pitches and rolls with the wave under the boat. The wave is read from the GPU heightfield, so it matches the visible FFT waves. The collision box stays level at calm water height.

| Property | Default | Effect |
|---|---|---|
| `Flooded Draft` | 30 | How far the hull settles when fully flooded (uu) |
| `Wave Follow Speed` | 6 | How quickly the hull follows the surface |
| `Wave Tilt Scale` | 1 | Scales pitch and roll from wave slope |

### Flooding and sinking (movement component, `Boat|Sinking`)

1. When the wave amplitude exceeds `Safe Wave Height`, the boat's flooding (0 to 1) rises.
2. The rate per second is `Flood Rate * (amplitude - safe) / safe * exposure`. Exposure is 1 with waves hitting the side, and `Bow On Flood Factor` when the boat points straight into or away from them.
3. A flooded boat sits lower, and its top speed drops toward `Flooded Speed Factor`.
4. At flooding 1 the boat sinks. Input is ignored, it drops at `Sink Speed`, and it fades out as the water absorbs the light.
5. After `Sink Respawn Delay` seconds it is put back at its start transform, dry.
6. When the waves are below the safe height, flooding drains at `Bail Rate`.

| Property | Default | Effect |
|---|---|---|
| `Can Sink` | true | Turns flooding off entirely |
| `Safe Wave Height` | 60 | Wave height the boat rides without taking on water |
| `Flood Rate` | 0.08 | Flooding per second at twice the safe height, side-on |
| `Bow On Flood Factor` | 0.35 | Share of flooding taken when bow-on |
| `Bail Rate` | 0.05 | Flooding lost per second in safe water |
| `Flooded Speed Factor` | 0.4 | Speed multiplier when fully flooded |
| `Sink Speed` | 60 | Drop speed once sunk (uu/s) |
| `Sink Respawn Delay` | 4 | Seconds before respawn; 0 or less means never (call `ResetBoat`) |

With the defaults, flooding starts above roughness 0.4 (60 / 150).

Events and queries for gameplay and HUD: `OnSunk`, `OnRespawned`, `GetFlooding`, `IsSunk`, `GetSinkOffset`, `ResetBoat`, `GetWaterVolume`. Sinking and respawning are logged under `LogSantiagoBoat`.

## 4. Test setup in `L_Lake`

- `WaterVolume` sits at the origin, saved with roughness 0.35.
- Six white spheres sit in a row ahead of the boat: one 250 uu above the surface, the others at depths 150, 350, 550, 750 and 1000. Expected result: the first is clean and the deeper ones fade out. In rough water, passing troughs reveal them briefly.

To regenerate the assets and this setup (editor closed):

```
UnrealEditor-Cmd.exe Santiago.uproject -run=pythonscript -script="D:/CodeDev/Santiago/Plugins/SantiagoWater/Tools/setup_water.py"
```

Set `SANTIAGO_ROUGHNESS` (for example `0.8`) before running to save a different roughness into the map.

To take screenshots from the game camera and a grazing camera (editor closed):

```
UnrealEditor.exe Santiago.uproject -ExecCmds="py D:/CodeDev/Santiago/Plugins/SantiagoWater/Tools/capture_water.py" -unattended
```

Here `SANTIAGO_ROUGHNESS` changes the roughness for the capture only; the map is not modified.

## 5. Verified

- **2026-12-02, GPU (DX12, SM6).** The simulation, materials and readback run with no errors.
  - Roughness 0.35 (amplitude 52.5 uu): heightfield standard deviation 25–26 uu, foam on about 10% of the surface.
  - Roughness 0.9 (amplitude 135 uu): standard deviation 65–69 uu, foam on about 20% of the surface.
- **2026-12-02, headless `-nullrhi`.** No simulation, amplitude still computed, no errors.
- **2026-11-30, sine version (same sinking logic).** At roughness 1.0 the waves carried the boat about 32 m. It sank after 23 seconds and respawned 4 seconds later.

Not yet checked:
- Waves animating in a focused editor viewport. The scripted runs never have window focus, and the background CPU throttle turns realtime off.
- Hull bob and tilt, and WASD handling, by feel.
- Sinking end-to-end with the GPU heightfield.

## 6. Not built

- Godot's sea spray particles (could be Niagara reading the same maps).
- Waves calming near the shore or in shallow parts; the whole lake has one depth.
- A per-actor override so a caught creature below the surface can be drawn clean.
- A flooding meter in the HUD.
- Weather that changes roughness over time (`SetRoughness` is ready for it).
