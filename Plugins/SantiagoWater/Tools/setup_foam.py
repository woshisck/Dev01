# Builds the PCG shore-foam generator: /SantiagoWater/PCG/PCG_ShoreFoam scatters foam patches (M_Foam) on the water around
# every actor tagged "FoamSource", then a "ShoreFoam" PCG volume in /Game/Maps/L_Lake runs it and the result is saved
# into the map. Safe to re-run. Run Plugins/SantiagoWater/Tools/setup_water.py first (it creates M_Foam).
#
# PCG generates over several editor ticks, so this needs the full editor, NOT -run=pythonscript. Editor closed, then:
#   UnrealEditor-Cmd.exe Santiago.uproject -ExecutePythonScript="D:/CodeDev/Santiago/Plugins/SantiagoWater/Tools/setup_foam.py" -unattended -nosplash -nullrhi
# The script saves the map and quits the editor by itself.
import traceback

import unreal

MAP = "/Game/Maps/L_Lake"
GRAPH_DIR = "/SantiagoWater/PCG"
GRAPH_NAME = "PCG_ShoreFoam"
FOAM_MATERIAL = "/SantiagoWater/Materials/M_Foam"
SOURCE_TAG = "FoamSource"
SOURCE_LABEL_PREFIXES = ("Shore_", "Dock", "Rock_")
VOLUME_LABEL = "ShoreFoam"

# Tuning
HALF_SIZE = 5000.0       # half width of the area that is searched for foam spots (uu)
CELL_SIZE = 150.0        # spacing of candidate spots (uu)
FOAM_REACH = 350.0       # how far from an obstacle foam appears (uu)
KEEP_RATIO = 0.55        # share of candidate spots that get a patch
PATCH_SCALE = (2.0, 4.0)  # patch size range, in 100 uu
FOAM_LIFT = 3.0          # height above the water surface (uu), so it is not hidden by the water plane

eal = unreal.EditorAssetLibrary


def log(msg):
    unreal.log_warning("SETUP_FOAM " + msg)


def build_graph():
    path = GRAPH_DIR + "/" + GRAPH_NAME
    if eal.does_asset_exist(path):
        graph = unreal.load_asset(path)
        for old in list(graph.get_editor_property("nodes")):
            graph.remove_node(old)
    else:
        graph = unreal.AssetToolsHelpers.get_asset_tools().create_asset(GRAPH_NAME, GRAPH_DIR, unreal.PCGGraph, None)
        if not graph:
            raise RuntimeError("could not create " + path)

    def add(settings_class):
        graph_node, settings = graph.add_node_of_type(settings_class)
        return graph_node, settings

    def edge(src, src_pin, dst, dst_pin):
        if not graph.add_edge(src, src_pin, dst, dst_pin):
            raise RuntimeError("edge failed: %s -> %s" % (src_pin, dst_pin))

    # 1. Candidate spots: a flat grid over the lake, in world space.
    grid_node, grid = add(unreal.PCGCreatePointsGridSettings)
    grid.set_editor_property("grid_extents", unreal.Vector(HALF_SIZE, HALF_SIZE, 50.0))
    grid.set_editor_property("cell_size", unreal.Vector(CELL_SIZE, CELL_SIZE, 100.0))
    grid.set_editor_property("coordinate_space", unreal.PCGCoordinateSpace.WORLD)
    grid.set_editor_property("cull_points_outside_volume", False)

    # 2. Obstacles: one point (with the actor's bounds) per actor tagged FoamSource.
    actors_node, actors = add(unreal.PCGDataFromActorSettings)
    selector = actors.get_editor_property("actor_selector")
    selector.set_editor_property("actor_filter", unreal.PCGActorFilter.ALL_WORLD_ACTORS)
    selector.set_editor_property("actor_selection", unreal.PCGActorSelection.BY_TAG)
    selector.set_editor_property("actor_selection_tag", SOURCE_TAG)
    selector.set_editor_property("select_multiple", True)
    actors.set_editor_property("actor_selector", selector)
    actors.set_editor_property("mode", unreal.PCGGetDataFromActorMode.GET_SINGLE_POINT)
    actors.set_editor_property("merge_single_point_data", True)

    # 3. Density = distance to the nearest obstacle / FOAM_REACH (0 at the obstacle, 1 at FOAM_REACH or further).
    dist_node, dist = add(unreal.PCGDistanceSettings)
    dist.set_editor_property("output_to_attribute", False)
    dist.set_editor_property("set_density", True)
    dist.set_editor_property("maximum_distance", FOAM_REACH)
    dist.set_editor_property("source_shape", unreal.PCGDistanceShape.CENTER)
    dist.set_editor_property("target_shape", unreal.PCGDistanceShape.BOX_BOUNDS)

    # 4. Keep the ring just outside each obstacle (drops spots inside it and spots too far away).
    ring_node, ring = add(unreal.PCGDensityFilterSettings)
    ring.set_editor_property("lower_bound", 0.03)
    ring.set_editor_property("upper_bound", 0.9)

    # 5. Thin out and break up the grid.
    pick_node, pick = add(unreal.PCGSelectPointsSettings)
    pick.set_editor_property("ratio", KEEP_RATIO)

    jitter_node, jitter = add(unreal.PCGTransformPointsSettings)
    half_cell = CELL_SIZE * 0.4
    jitter.set_editor_property("offset_min", unreal.Vector(-half_cell, -half_cell, FOAM_LIFT))
    jitter.set_editor_property("offset_max", unreal.Vector(half_cell, half_cell, FOAM_LIFT))
    jitter.set_editor_property("absolute_offset", True)
    jitter.set_editor_property("rotation_min", unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    jitter.set_editor_property("rotation_max", unreal.Rotator(roll=0.0, pitch=0.0, yaw=360.0))
    jitter.set_editor_property("scale_min", unreal.Vector(PATCH_SCALE[0], PATCH_SCALE[0], PATCH_SCALE[0]))
    jitter.set_editor_property("scale_max", unreal.Vector(PATCH_SCALE[1], PATCH_SCALE[1], PATCH_SCALE[1]))
    jitter.set_editor_property("uniform_scale", True)

    # 6. One foam quad per spot.
    spawn_node, spawn = add(unreal.PCGStaticMeshSpawnerSettings)
    spawn.set_mesh_selector_type(unreal.PCGMeshSelectorWeighted)
    mesh_selector = spawn.get_editor_property("mesh_selector_parameters")
    entry = unreal.PCGMeshSelectorWeightedEntry()
    descriptor = entry.get_editor_property("descriptor")
    descriptor.set_editor_property("static_mesh", unreal.load_asset("/Engine/BasicShapes/Plane"))
    descriptor.set_editor_property("override_materials", [unreal.load_asset(FOAM_MATERIAL)])
    descriptor.set_editor_property("cast_shadow", False)
    descriptor.set_editor_property("translucency_sort_priority", 1)
    entry.set_editor_property("descriptor", descriptor)
    entry.set_editor_property("weight", 1)
    mesh_selector.set_editor_property("mesh_entries", [entry])

    edge(grid_node, "Out", dist_node, "Source")
    edge(actors_node, "Out", dist_node, "Target")
    edge(dist_node, "Out", ring_node, "In")
    edge(ring_node, "Out", pick_node, "In")
    edge(pick_node, "Out", jitter_node, "In")
    edge(jitter_node, "Out", spawn_node, "In")

    eal.save_asset(path)
    log("graph saved: %s nodes=%d" % (path, len(graph.get_editor_property("nodes"))))
    return graph


def place_in_level(graph):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not les.load_level(MAP):
        raise RuntimeError("could not load " + MAP)

    tagged = 0
    for actor in eas.get_all_level_actors():
        label = actor.get_actor_label()
        if isinstance(actor, unreal.PCGVolume) and label == VOLUME_LABEL:
            eas.destroy_actor(actor)
        elif label.startswith(SOURCE_LABEL_PREFIXES):
            tags = list(actor.tags)
            if SOURCE_TAG not in [str(t) for t in tags]:
                tags.append(SOURCE_TAG)
                actor.set_editor_property("tags", tags)
            tagged += 1
    log("foam sources tagged: %d" % tagged)

    volume = eas.spawn_actor_from_class(unreal.PCGVolume, unreal.Vector(0.0, 0.0, 0.0))
    volume.set_actor_label(VOLUME_LABEL)
    volume.set_actor_scale3d(unreal.Vector(HALF_SIZE / 100.0, HALF_SIZE / 100.0, 5.0))
    component = volume.get_editor_property("pcg_component")
    component.set_graph(graph)
    # Saved already generated; GenerateOnLoad only kicks in at BeginPlay if the saved result is missing.
    component.set_editor_property("generation_trigger", unreal.PCGComponentGenerationTrigger.GENERATE_ON_LOAD)
    component.generate_local(True)
    return volume, component


def count_instances(volume):
    return sum(c.get_instance_count() for c in volume.get_components_by_class(unreal.InstancedStaticMeshComponent))


state = {"elapsed": 0.0, "handle": None, "volume": None, "component": None}


def finish(ok):
    if state["handle"] is not None:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        state["handle"] = None
    log("DONE ok=%s" % ok)
    unreal.SystemLibrary.quit_editor()


def on_tick(delta_seconds):
    try:
        state["elapsed"] += delta_seconds
        component = state["component"]
        if component.get_editor_property("generated"):
            instances = count_instances(state["volume"])
            log("generated after %.1fs: foam patches=%d" % (state["elapsed"], instances))
            unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
            log("map saved")
            finish(instances > 0)
        elif state["elapsed"] > 90.0:
            log("TIMEOUT waiting for PCG generation")
            finish(False)
    except Exception:
        log("ERROR in tick:\n" + traceback.format_exc())
        finish(False)


try:
    shore_foam_graph = build_graph()
    state["volume"], state["component"] = place_in_level(shore_foam_graph)
    state["handle"] = unreal.register_slate_post_tick_callback(on_tick)
except Exception:
    log("ERROR:\n" + traceback.format_exc())
    finish(False)
