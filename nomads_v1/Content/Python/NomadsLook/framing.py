"""Repeatable camera framings for Gym look tests (env-import-1, 2026-12-21). See Notes/env-import.md.

    import NomadsLook.framing as f
    f.editor("tree")            # editor viewport to the same pose the game camera would have (no PIE needed)
    await f.pie("gameplay")     # running Lvl_Gym PIE: drives the real camera pawn (rotate, zoom, focus)
    f.names()                   # list of framings

A framing = focus point (or an actor label) + arm length (cm) + pitch (deg); yaw 0 = looking along +X
(screen-right = +Y), the game's default. "gameplay" is the standard 55 deg / 2500 cm view.
Importing this module changes nothing.
"""
import asyncio
import math
import re
import unreal as ue

GAMEPLAY_ARM, GAMEPLAY_PITCH = 2500, -55
# name: (focus (x, y, z) or actor label, arm cm, pitch deg). Focus z lifts the aim point for tall objects.
FRAMES = {
    "gameplay": ((-1200, -2000, 0), GAMEPLAY_ARM, GAMEPLAY_PITCH),  # display area A at the standard view
    "gameplay_pond": ((-5200, 1800, 0), GAMEPLAY_ARM, GAMEPLAY_PITCH),
    "rock": ("Res_Rock_2", 1100, -40),            # new rock mesh (live)
    "rock_baseline": ("Res_Rock_4", 1100, -40),   # original sphere rock (live)
    "grass": ((-1450, -850, 0), 900, -40),        # ENVLIVE grass cluster: old / small / large rows
    "grass_display": ((-900, -1690, 0), 800, -40),
    "tree": ((-900, -3400, 300), 2300, -35),      # old/new tree pairs, small to large
    "water": ((-5200, 1800, 0), 2300, -55),       # pond with ENVDISPLAY_Water_Basin over the live water
    "water_bend": ((2500, -1000, 0), 2300, -55),  # bend display, area B
    "stockpile": ((-1450, -2300, 0), 1500, -50),  # old disc vs dirt patch
    "campfire": ((-1450, -3875, 50), 1300, -40),
}


def names():
    return sorted(FRAMES)


def _focus(spec):
    if isinstance(spec, str):
        eas = ue.get_editor_subsystem(ue.EditorActorSubsystem)
        world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world()
        actors = ue.GameplayStatics.get_all_actors_of_class(world, ue.Actor) if world else eas.get_all_level_actors()
        hit = next((a for a in actors if a.get_actor_label() == spec), None)
        if not hit:
            raise KeyError("No actor labelled " + spec)
        loc = hit.get_actor_location()
        return ue.Vector(loc.x, loc.y, 0.0)
    return ue.Vector(*spec)


def pose(name, yaw=0.0):
    """Camera location/rotation of a spring arm pivoting on the focus point (game camera maths)."""
    spec, arm, pitch = FRAMES[name]
    focus = _focus(spec)
    p, y = math.radians(pitch), math.radians(yaw)
    fwd = ue.Vector(math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p))
    return focus - fwd * arm, ue.Rotator(roll=0.0, pitch=pitch, yaw=yaw), focus


def editor(name, yaw=0.0):
    loc, rot, focus = pose(name, yaw)
    ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(loc, rot)
    return {"frame": name, "camera": [round(loc.x), round(loc.y), round(loc.z)], "pitch": rot.pitch, "yaw": rot.yaw}


async def pie(name, yaw=0.0, settle=1.0):
    """Drive the PIE camera pawn: reset rotation, set pitch/yaw, zoom to the arm, focus. Returns a readback."""
    w = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world()
    if not w or not re.search(r"/UEDPIE_\d+_Lvl_Gym\.", w.get_path_name()):
        raise RuntimeError("Requires a running in-editor Lvl_Gym PIE session")
    pawn = ue.GameplayStatics.get_player_pawn(w, 0)
    if not pawn or not hasattr(pawn, "zoom"):
        raise RuntimeError("No local Nomads camera pawn")
    spec, arm, pitch = FRAMES[name]
    pawn.reset_rotation()  # CurrentPitch = Pitch property (default -55)
    pawn.rotate(yaw, pitch - pawn.get_editor_property("pitch"))
    step, far = pawn.get_editor_property("zoom_step"), pawn.get_editor_property("max_arm_length")
    pawn.zoom(-far / step)          # clamp to far, then step in to the exact arm (as NomadsLook.zoom)
    pawn.zoom((far - arm) / step)
    await asyncio.sleep(settle)     # arm length interpolates (ZoomInterpSpeed)
    pawn.focus_on_location(_focus(spec), 0.0)
    await asyncio.sleep(settle)
    arm_c = pawn.get_component_by_class(ue.SpringArmComponent)
    r = arm_c.get_world_rotation() if arm_c else None
    return {"frame": name, "arm": round(arm_c.get_editor_property("target_arm_length")) if arm_c else None,
            "pitch": round(r.pitch, 1) if r else None, "yaw": round(r.yaw, 1) if r else None}
