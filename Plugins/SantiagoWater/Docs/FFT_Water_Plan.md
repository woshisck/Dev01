    # Plan: FFT ocean port (GodotOceanWaves -> Santiago)

    Status: **research done, nothing implemented yet**. Source: `D:\CodeDev\GodotOceanWaves`
    (2Retr0/GodotOceanWaves).

    ## Problem
    `M_Water` is Translucent + **Unlit** (`Tools/setup_water.py`, `begin_material()` sets `MSM_UNLIT`).
    Unlit materials only expose Emissive, Opacity and World Position Offset, so Normal, Roughness and
    Specular can't be connected.
    The fog colour is wired into Emissive, which is why the water looks emissive.

    ## How the Godot project works (Tessendorf FFT ocean)
    1. `spectrum_compute.glsl`: initial spectrum h0(k), built once per parameter change.
       JONSWAP + TMA depth attenuation + Hasselmann directional spread + Gaussian random seed per texel.
       Packs h0(k) and conj(h0(-k)).
    2. `spectrum_modulate.glsl`: each update, advances time with the dispersion relation
       `h = h0*e^(iwt) + conj(h0(-k))*e^(-iwt)`, then builds displacement + gradient spectra,
       packed as 4 complex FFTs (2 real signals each).
    3. `fft_butterfly` / `fft_compute` / `transpose`: 2D inverse FFT (Stockham, row in groupshared
    memory).
    4. `fft_unpack.glsl`: writes per cascade:
       - Displacement map RGBA16F: xyz displacement (horizontal xz = choppiness)
       - Normal map RGBA16F: xy = slope gradient, z = dhx/dx, w = **foam**
       - Foam: Jacobian `(1+dhx_dx)(1+dhz_dz) - dhz_dx^2`; below `whitecap` foam grows,
         and it decays exponentially each frame, persisting in alpha.
    5. Cascades: 3 tiles summed in the shader. Godot defaults:
       | Tile | Disp. scale | Normal scale | Wind | Dir | Fetch | Spread | Whitecap | Foam |
       |---|---|---|---|---|---|---|---|---|
       | 88 m | 1.0  | 1.0  | 10 | 20 | 150 km | 0.2 | 0.5  | 8 |
       | 57 m | 0.75 | 1.0  | 5  | 15 | 150 km | 0.4 | 0.5  | 0 |
       | 16 m | 0.0  | 0.25 | 20 | 20 | 550 km | 0.4 | 0.25 | 3 |
       One cascade updated per frame, ~50 Hz.
    6. `water.gdshader`: vertex displacement with distance falloff (clipmap mesh), normals blended to flat
       with distance, albedo = mix(water, foam), Fresnel, roughness = 0.4 + foam term,
       custom GGX specular + fake subsurface scattering in `light()`.

    ## UE 5.8 findings (verified in engine source)
    - No FFT ocean in the engine (only Gerstner in the experimental Water plugin) -> straight port.
    - `UTextureRenderTarget2DArray` supports `bSupportsUAV`, samples with wrap addressing (good for
    tiling).
    - Custom HLSL node accepts `Texture2DArray` inputs (from a Texture Object parameter).
    - **Single Layer Water** shading model is available with Substrate (`r.Substrate=True`):
      Opacity = top layer (use for foam), Scattering/Absorption coefficients in 1/m, PhaseG,
    ColorScaleBehindWater.
      Replaces Godot's custom `light()` and our depth-fog hack.
    - Global compute shaders must be registered in a module with `LoadingPhase: PostConfigInit`
      -> needs a **second module** (e.g. `SantiagoWater`) + `AddShaderSourceDirectoryMapping`.
