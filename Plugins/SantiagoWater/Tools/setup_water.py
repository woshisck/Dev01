# Creates the FFT ocean assets and puts a SantiagoWaterVolume plus depth-test spheres into /Game/Maps/L_Lake:
#   /SantiagoWater/Ocean/RT_OceanDisplacement0..2, RT_OceanNormal0..2  render targets the GPU simulation writes every frame
#   /SantiagoWater/Materials/MPC_Water   Cascade0..2 = (1/tile per uu, 1/tile per uu, displacement uu per metre, normal strength)
#   /SantiagoWater/Materials/M_Water     Single Layer Water: FFT displacement, normals and foam
#   /SantiagoWater/Materials/M_Foam      shore foam patch (PCG) that rides the same waves
# Safe to re-run. Run Plugins/SantiagoWater/Tools/setup_foam.py afterwards for the PCG shore foam.
#
# Headless:  UnrealEditor-Cmd.exe Santiago.uproject -run=pythonscript -script="D:/CodeDev/Santiago/Plugins/SantiagoWater/Tools/setup_water.py"
# Optional:  set SANTIAGO_ROUGHNESS=0.8 before running to change the roughness saved into the map (default 0.35).
#
# The map layout here must match the C++ (SantiagoOceanSimulation / ASantiagoWaterVolume::ApplyMaterialParameters):
#   displacement texel = (along world X, up, along world Y) in metres; uv = WorldXY * Cascade.rg
#   normal texel       = (dh/dX, dh/dY, unused, foam)
import os

import unreal

MAT_DIR = "/SantiagoWater/Materials"
OCEAN_DIR = "/SantiagoWater/Ocean"
MAP = "/Game/Maps/L_Lake"
ROUGHNESS = float(os.environ.get("SANTIAGO_ROUGHNESS", "0.35"))
NUM_CASCADES = 3
MAP_SIZE = 256

# Preview defaults only: the water volume overwrites them every time its settings change.
# (1 / (tile m * 100), same, displacement scale * 100, normal scale) for the Godot cascades 88 m / 57 m / 16 m.
CASCADE_DEFAULTS = [
    (1.0 / 8800.0, 1.0 / 8800.0, 40.0, 1.0),
    (1.0 / 5700.0, 1.0 / 5700.0, 30.0, 1.0),
    (1.0 / 1600.0, 1.0 / 1600.0, 0.0, 0.25),
]
WATER_FOAM_COLOR = (0.73, 0.67, 0.62)   # lit foam on the water (GodotOceanWaves default)
SHORE_FOAM_COLOR = (0.45, 0.55, 0.6)    # unlit shore foam patches

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

mat = None  # the material the helpers below add nodes to


def log(msg):
    unreal.log_warning("SETUP_WATER " + msg)


def try_set(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
    except Exception as e:  # property names differ slightly between engine versions; the C++ re-checks at runtime
        log("could not set %s.%s: %s" % (obj.get_name(), prop, e))


# ================================================================ render targets
def make_target(name):
    path = OCEAN_DIR + "/" + name
    if eal.does_asset_exist(path):
        rt = unreal.load_asset(path)
    else:
        rt = asset_tools.create_asset(name, OCEAN_DIR, unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
    try_set(rt, "size_x", MAP_SIZE)
    try_set(rt, "size_y", MAP_SIZE)
    try_set(rt, "render_target_format", unreal.TextureRenderTargetFormat.RTF_RGBA16F)
    try_set(rt, "supports_uav", True)
    try_set(rt, "auto_generate_mips", False)
    try_set(rt, "address_x", unreal.TextureAddress.TA_WRAP)
    try_set(rt, "address_y", unreal.TextureAddress.TA_WRAP)
    try_set(rt, "clear_color", unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
    try_set(rt, "srgb", False)
    try_set(rt, "filter", unreal.TextureFilter.TF_BILINEAR)  # render targets default to point sampling (blocky foam)
    eal.save_asset(path)
    return rt


displacement_targets = [make_target("RT_OceanDisplacement%d" % i) for i in range(NUM_CASCADES)]
normal_targets = [make_target("RT_OceanNormal%d" % i) for i in range(NUM_CASCADES)]
log("render targets ready in " + OCEAN_DIR)

# ================================================================ MPC_Water
mpc_path = MAT_DIR + "/MPC_Water"
if eal.does_asset_exist(mpc_path):
    mpc = unreal.load_asset(mpc_path)
else:
    mpc = asset_tools.create_asset("MPC_Water", MAT_DIR, unreal.MaterialParameterCollection,
                                   unreal.MaterialParameterCollectionFactoryNew())
cascade_params = []
for i, d in enumerate(CASCADE_DEFAULTS):
    p = unreal.CollectionVectorParameter()
    p.set_editor_property("parameter_name", "Cascade%d" % i)
    p.set_editor_property("default_value", unreal.LinearColor(d[0], d[1], d[2], d[3]))
    cascade_params.append(p)
mpc.set_editor_property("scalar_parameters", [])
mpc.set_editor_property("vector_parameters", cascade_params)
eal.save_asset(mpc_path)
log("collection ready: %s vectors=%d" % (mpc_path, len(mpc.get_editor_property("vector_parameters"))))


# ================================================================ material helpers
def begin_material(name, blend_mode, shading_model):
    global mat
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        # delete_all_material_expressions() removes from the list it iterates, so it skips every other node; loop instead.
        for _ in range(100):
            remaining = mel.get_material_expressions(mat)
            if not remaining:
                break
            for e in list(remaining):
                mel.delete_material_expression(mat, e)
    else:
        mat = asset_tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", blend_mode)
    mat.set_editor_property("shading_model", shading_model)
    return path


def end_material(path, outputs):
    for src, prop in outputs:
        if not mel.connect_material_property(src, "", prop):
            raise RuntimeError("%s: connect to %s failed" % (path, prop))
    mel.recompile_material(mat)
    eal.save_asset(path)
    log("material saved: " + path)
    return mat


def node(cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def scalar(name, value, x, y):
    n = node(unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def color(name, rgba, x, y):
    n = node(unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    a = rgba[3] if len(rgba) > 3 else 1.0
    n.set_editor_property("default_value", unreal.LinearColor(rgba[0], rgba[1], rgba[2], a))
    return n


def constant(value, x, y):
    n = node(unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", value)
    return n


def link(src, dst, dst_input, src_output=""):
    if not mel.connect_material_expressions(src, src_output, dst, dst_input):
        raise RuntimeError("connect failed: %s[%s] -> %s.%s" % (src.get_name(), src_output, dst.get_name(), dst_input))


def mask(src, channels, x, y, src_output=""):
    n = node(unreal.MaterialExpressionComponentMask, x, y)
    for c in "rgba":
        n.set_editor_property(c, c in channels)
    link(src, n, "", src_output)
    return n


def binary(cls, a, b, x, y):
    n = node(cls, x, y)
    link(a, n, "A")
    link(b, n, "B")
    return n


def unary(cls, src, x, y):
    n = node(cls, x, y)
    link(src, n, "")
    return n


def times(src, factor, x, y):
    n = node(unreal.MaterialExpressionMultiply, x, y)
    n.set_editor_property("const_b", factor)
    link(src, n, "A")
    return n


def channel(src, output_name, x, y):
    """A named output pin of src (e.g. "A" of a texture sample, whose default pin is RGB only)."""
    n = node(unreal.MaterialExpressionMultiply, x, y)
    n.set_editor_property("const_b", 1.0)
    link(src, n, "A", output_name)
    return n


def append(a, b, x, y):
    return binary(unreal.MaterialExpressionAppendVector, a, b, x, y)


def add_all(nodes, x, y):
    total = nodes[0]
    for i, n in enumerate(nodes[1:]):
        total = binary(unreal.MaterialExpressionAdd, total, n, x, y + i * 80)
    return total


def world_xy(x, y, exclude_offsets=True):
    """World XY of the vertex/pixel; excluding offsets = the undisplaced position the waves are looked up at."""
    wp = node(unreal.MaterialExpressionWorldPosition, x, y)
    if exclude_offsets:
        wp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    return mask(wp, "rg", x + 200, y)


def collection_param(name, x, y):
    n = node(unreal.MaterialExpressionCollectionParameter, x, y)
    n.set_editor_property("collection", mpc)
    n.set_editor_property("parameter_name", name)
    return n


def rt_sample(texture, uv, x, y):
    """Samples an ocean render target at mip 0 (valid in the vertex shader too) with the target's wrap sampler."""
    n = node(unreal.MaterialExpressionTextureSample, x, y)
    n.set_editor_property("texture", texture)
    n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    n.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
    link(uv, n, "UVs")
    return n


# Cubic B-spline filtering from 4 bilinear taps (GPU Gems 2, ch. 20), as in GodotOceanWaves' texture_bicubic(). From the
# game camera one texel of the 88 m cascade covers ~17 pixels, and plain bilinear turns the foam into visible squares.
BICUBIC_HLSL = """
float2 Dims;
Tex.GetDimensions(Dims.x, Dims.y);
float2 P = UV * Dims + 0.5;
float2 F = frac(P);
float2 F2 = F * F;
float2 F3 = F2 * F;
float2 W0 = (-F3 + 3.0 * F2 - 3.0 * F + 1.0) / 6.0;
float2 W1 = (3.0 * F3 - 6.0 * F2 + 4.0) / 6.0;
float2 W2 = (-3.0 * F3 + 3.0 * F2 + 3.0 * F + 1.0) / 6.0;
float2 W3 = F3 / 6.0;
float2 G0 = W0 + W1;
float2 G1 = W2 + W3;
float2 H0 = (W1 / G0 - 1.5 + floor(P)) / Dims;
float2 H1 = (W3 / G1 + 0.5 + floor(P)) / Dims;
float4 Row0 = lerp(Tex.SampleLevel(TexSampler, float2(H1.x, H1.y), 0), Tex.SampleLevel(TexSampler, float2(H0.x, H1.y), 0), G0.x);
float4 Row1 = lerp(Tex.SampleLevel(TexSampler, float2(H1.x, H0.y), 0), Tex.SampleLevel(TexSampler, float2(H0.x, H0.y), 0), G0.x);
return lerp(Row0, Row1, G0.y);
"""


def rt_sample_bicubic(texture, uv, x, y):
    """Bicubic sample of an ocean render target (pixel shader only)."""
    tex = node(unreal.MaterialExpressionTextureObject, x - 200, y)
    tex.set_editor_property("texture", texture)
    tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    n = node(unreal.MaterialExpressionCustom, x, y)
    n.set_editor_property("description", "Bicubic")
    n.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    n.set_editor_property("code", BICUBIC_HLSL)
    inputs = []
    for name in ("Tex", "UV"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", name)
        inputs.append(ci)
    n.set_editor_property("inputs", inputs)
    link(tex, n, "Tex")
    link(uv, n, "UV")
    return n


def cascade_uvs(x, y):
    """Per cascade: (MPC Cascade<i> node, uv node)."""
    xy = world_xy(x - 600, y)
    out = []
    for i in range(NUM_CASCADES):
        c = collection_param("Cascade%d" % i, x - 600, y + 150 + i * 250)
        uv = binary(unreal.MaterialExpressionMultiply, xy, mask(c, "rg", x - 350, y + 150 + i * 250), x - 150, y + 150 + i * 250)
        out.append((c, uv))
    return out


def displacement_offset(x, y):
    """World position offset in uu: sum over cascades of displacement * Cascade.b, swizzled (X, up, Y) -> (X, Y, up)."""
    parts = []
    for i, (c, uv) in enumerate(cascade_uvs(x - 600, y)):
        row = y + i * 250
        s = rt_sample(displacement_targets[i], uv, x - 500, row)
        parts.append(binary(unreal.MaterialExpressionMultiply, s, mask(c, "b", x - 300, row + 120), x - 250, row))
    d = add_all(parts, x - 50, y)
    return append(append(mask(d, "r", x + 150, y), mask(d, "b", x + 150, y + 100), x + 300, y),
                  mask(d, "g", x + 150, y + 200), x + 450, y)


# ================================================================ M_Water (Single Layer Water)
water_path = begin_material("M_Water", unreal.BlendMode.BLEND_OPAQUE, unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
mat.set_editor_property("tangent_space_normal", False)  # the normal below is built in world space

offset = displacement_offset(-1200, 1600)

# Normal and foam: sum the per-cascade gradients (scaled by Cascade.a) and foam.
grads, foams = [], []
for i, (c, uv) in enumerate(cascade_uvs(-2400, -200)):
    row = -200 + i * 300
    s = rt_sample_bicubic(normal_targets[i], uv, -2100, row)
    grads.append(binary(unreal.MaterialExpressionMultiply, mask(s, "rg", -1900, row), mask(c, "a", -1900, row + 100), -1750, row))
    foams.append(mask(s, "a", -1900, row + 180))
grad = add_all(grads, -1550, -200)
foam_sum = add_all(foams, -1550, 200)

# Height field normal: (-dh/dX, -dh/dY, 1).
normal = unary(unreal.MaterialExpressionNormalize,
               append(times(grad, -1.0, -1350, -200), constant(1.0, -1350, -100), -1200, -200), -1050, -200)

# Foam coverage = smoothstep(0, 1, foam * 0.75) * FoamStrength (the original's curve).
smooth = node(unreal.MaterialExpressionSmoothStep, -1300, 200)
link(times(foam_sum, 0.75, -1400, 200), smooth, "Value")
foam = unary(unreal.MaterialExpressionSaturate,
             binary(unreal.MaterialExpressionMultiply, smooth, scalar("FoamStrength", 1.0, -1300, 350), -1150, 250), -1000, 250)

rough = node(unreal.MaterialExpressionLinearInterpolate, -800, 400)
link(scalar("WaterRoughness", 0.06, -1000, 400), rough, "A")
link(scalar("FoamRoughness", 0.6, -1000, 500), rough, "B")
link(foam, rough, "Alpha")

# Crest glow: CrestColor * saturate(height above calm / CrestHeight)^2, height from the displaced pixel position.
pixel_z = mask(node(unreal.MaterialExpressionWorldPosition, -1400, 700), "b", -1200, 700)
object_z = mask(node(unreal.MaterialExpressionObjectPositionWS, -1400, 800), "b", -1200, 800)
height = binary(unreal.MaterialExpressionSubtract, pixel_z, object_z, -1050, 750)
crest = unary(unreal.MaterialExpressionSaturate,
              binary(unreal.MaterialExpressionDivide, height, scalar("CrestHeight", 50.0, -1050, 900), -900, 750), -750, 750)
crest_sq = binary(unreal.MaterialExpressionMultiply, crest, crest, -600, 750)
emissive = binary(unreal.MaterialExpressionMultiply, color("CrestColor", (0.004, 0.018, 0.016), -600, 850), crest_sq, -400, 750)

# Water body: Single Layer Water output node. The coefficients are PER CENTIMETRE (per uu), not per metre. These are
# only preview defaults: ASantiagoWaterVolume::GetWaterCoefficients overwrites them from VisibilityDepth/AbsorptionTint/WaterColor.
slw = node(unreal.MaterialExpressionSingleLayerWaterMaterialOutput, 300, 900)
link(color("ScatteringCoefficients", (0.000051, 0.000117, 0.000148), 0, 850), slw, "ScatteringCoefficients")
link(color("AbsorptionCoefficients", (0.005566, 0.002317, 0.001724), 0, 1000), slw, "AbsorptionCoefficients")
link(scalar("PhaseG", 0.2, 0, 1150), slw, "PhaseG")
link(constant(1.0, 0, 1250), slw, "ColorScaleBehindWater")

water_mat = end_material(water_path, (
    (color("FoamColor", WATER_FOAM_COLOR, -400, 0), unreal.MaterialProperty.MP_BASE_COLOR),
    (foam, unreal.MaterialProperty.MP_OPACITY),  # Single Layer Water: opacity of the foam layer on top of the water
    (rough, unreal.MaterialProperty.MP_ROUGHNESS),
    (scalar("Specular", 0.35, -400, 550), unreal.MaterialProperty.MP_SPECULAR),
    (normal, unreal.MaterialProperty.MP_NORMAL),
    (emissive, unreal.MaterialProperty.MP_EMISSIVE_COLOR),
    (offset, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)))


# ================================================================ M_Foam (shore foam patch, used by the PCG graph)
def noise01(scale, x, y):
    """Smooth world-space blotches in 0..1 (two crossed sine products; no texture or noise node needed)."""
    xy = world_xy(x - 900, y, exclude_offsets=False)

    def blotch(dir_a, dir_b, freq, row):
        def wave(direction, col):
            d = node(unreal.MaterialExpressionConstant2Vector, x - 750, y + row + col)
            d.set_editor_property("r", direction[0] * freq)
            d.set_editor_property("g", direction[1] * freq)
            return unary(unreal.MaterialExpressionSine,
                         binary(unreal.MaterialExpressionDotProduct, xy, d, x - 550, y + row + col), x - 400, y + row + col)
        return binary(unreal.MaterialExpressionMultiply, wave(dir_a, 0), wave(dir_b, 80), x - 250, y + row)

    # Two layers at unrelated angles and scales so the pattern does not look like a grid.
    total = binary(unreal.MaterialExpressionAdd,
                   blotch((1.0, 0.31), (-0.42, 1.0), scale, 150),
                   blotch((0.73, -0.68), (0.59, 0.81), scale * 2.3, 350), x - 100, y + 250)
    n = node(unreal.MaterialExpressionAdd, x, y)  # -2..2 -> 0..1
    n.set_editor_property("const_b", 0.5)
    link(times(total, 0.25, x - 50, y + 250), n, "A")
    return n


foam_path = begin_material("M_Foam", unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("used_with_instanced_static_meshes", True)

foam_offset = displacement_offset(-1200, 1600)

# Soft round patch (fades to the quad edge) broken up by world-space noise.
centre = node(unreal.MaterialExpressionConstant2Vector, -1400, 150)
centre.set_editor_property("r", 0.5)
centre.set_editor_property("g", 0.5)
dist = binary(unreal.MaterialExpressionDistance, node(unreal.MaterialExpressionTextureCoordinate, -1400, 0), centre, -1200, 50)
radial = unary(unreal.MaterialExpressionSaturate,
               unary(unreal.MaterialExpressionOneMinus, times(dist, 2.0, -1050, 50), -900, 50), -750, 50)
patchy = binary(unreal.MaterialExpressionMultiply, radial, noise01(0.004, -900, 250), -550, 100)
foam_opacity = unary(unreal.MaterialExpressionSaturate,
                     binary(unreal.MaterialExpressionMultiply, patchy, scalar("FoamOpacity", 1.6, -550, 300), -350, 150),
                     -200, 150)

end_material(foam_path, (
    (color("FoamColor", SHORE_FOAM_COLOR, -350, -100), unreal.MaterialProperty.MP_EMISSIVE_COLOR),
    (foam_opacity, unreal.MaterialProperty.MP_OPACITY),
    (foam_offset, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)))

# ================================================================ map
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not les.load_level(MAP):
    raise RuntimeError("could not load " + MAP)

for a in eas.get_all_level_actors():
    label = a.get_actor_label()
    if label == "Water_Placeholder" or label.startswith("DepthTest_") or isinstance(a, unreal.SantiagoWaterVolume):
        eas.destroy_actor(a)

water = eas.spawn_actor_from_class(unreal.SantiagoWaterVolume, unreal.Vector(0, 0, 0))
water.set_actor_label("WaterVolume")
water.set_editor_property("water_material", water_mat)
water.set_editor_property("wave_collection", mpc)
water.set_editor_property("roughness", ROUGHNESS)
water.refresh_water()
log("water volume: roughness=%.2f amplitude=%.1f uu" % (ROUGHNESS, water.get_wave_amplitude()))

# White spheres (radius 100) at increasing depth, in a row just ahead of the boat. One floats above the surface.
sphere = unreal.load_asset("/Engine/BasicShapes/Sphere")
tests = [("Above", 250), ("150", -150), ("350", -350), ("550", -550), ("750", -750), ("1000", -1000)]
for i, (name, z) in enumerate(tests):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(900, -1250 + i * 500, z))
    a.set_actor_label("DepthTest_" + name)
    a.set_actor_scale3d(unreal.Vector(2, 2, 2))
    c = a.static_mesh_component
    c.set_static_mesh(sphere)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)

les.save_current_level()
log("map saved, actors=%d" % len(eas.get_all_level_actors()))
