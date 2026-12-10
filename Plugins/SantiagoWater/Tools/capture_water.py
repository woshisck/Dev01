# Visual check of the water: starts Play-In-Editor on L_Lake, lets the waves run, takes screenshots from the game camera
# and from a low grazing angle, then quits. Screenshots land in Saved/Screenshots/WindowsEditor/.
#
# Editor closed, then:
#   UnrealEditor.exe Santiago.uproject -ExecCmds="py D:/CodeDev/Santiago/Plugins/SantiagoWater/Tools/capture_water.py" -unattended
# (-ExecutePythonScript would quit the editor as soon as the script returns, before the tick callback runs.)
# Optional: set SANTIAGO_ROUGHNESS=0.8 to capture at another roughness (the map itself is not changed).
import os

import unreal

ROUGHNESS = os.environ.get("SANTIAGO_ROUGHNESS")
WARMUP = 12.0  # seconds of play before the first shot (shader compiles + waves settle)

ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

state = {"t": 0.0, "step": 0, "handle": None}


def log(msg):
    unreal.log_warning("CAPTURE_WATER " + msg)


def game_world():
    return ues.get_game_world()


def console(cmd):
    world = game_world()
    unreal.SystemLibrary.execute_console_command(world, cmd)
    log("exec " + cmd)


def set_roughness():
    if ROUGHNESS is None:
        return
    for a in unreal.GameplayStatics.get_all_actors_of_class(game_world(), unreal.SantiagoWaterVolume):
        a.set_roughness(float(ROUGHNESS))
        log("roughness %s, amplitude %.1f" % (ROUGHNESS, a.get_wave_amplitude()))


def spawn_capture_camera():
    """Low camera looking across the lake (towards the sun side), to show normals and specular. Spawned in the editor
    world before Play so PIE gets a copy; the map is not saved."""
    cam = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(-3200, -2600, 700), unreal.Rotator(0, -10, 40))
    cam.camera_component.set_editor_property("field_of_view", 60.0)
    cam.camera_component.set_editor_property("constrain_aspect_ratio", False)


def use_capture_camera():
    cams = unreal.GameplayStatics.get_all_actors_of_class(game_world(), unreal.CameraActor)
    if not cams:
        raise RuntimeError("capture camera not found in the PIE world")
    unreal.GameplayStatics.get_player_controller(game_world(), 0).set_view_target_with_blend(cams[0], 0.0)


def tick(delta):
    state["t"] += delta
    t, step = state["t"], state["step"]
    try:
        if step == 0 and t > 3.0:
            spawn_capture_camera()
            les.editor_request_begin_play()
            state["step"], state["t"] = 1, 0.0
        elif step == 1 and t > 2.0 and game_world():
            set_roughness()
            state["step"] = 2
        elif step == 2 and t > WARMUP:
            console("HighResShot 1600x900")
            state["step"] = 3
        elif step == 3 and t > WARMUP + 3.0:
            use_capture_camera()
            state["step"] = 4
        elif step == 4 and t > WARMUP + 6.0:
            console("HighResShot 1600x900")
            state["step"] = 5
        elif step == 5 and t > WARMUP + 10.0:
            les.editor_request_end_play()
            state["step"] = 6
        elif step == 6 and t > WARMUP + 12.0:
            unreal.unregister_slate_post_tick_callback(state["handle"])
            log("done")
            unreal.SystemLibrary.quit_editor()
    except Exception as e:  # never leave the editor hanging
        log("failed at step %d: %s" % (step, e))
        unreal.unregister_slate_post_tick_callback(state["handle"])
        unreal.SystemLibrary.quit_editor()


state["handle"] = unreal.register_slate_post_tick_callback(tick)
log("waiting for the editor to settle")
