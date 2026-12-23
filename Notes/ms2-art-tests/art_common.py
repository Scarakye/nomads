# Shared helpers for the MS2 art tests (T8 fog, T15 fire, T16 markers, T17 pond). HEADLESS, QA 2026-12-23.
# Camera / screenshot / projection pattern copied from Codex's receipts (nomads_v1/Saved/MS2Fog/plane_trial.py).
# No checks in here. Pictures are only TAKEN in the Editor; they are judged after it has closed by the analyse_*.py scripts
# (Blender's Python has numpy, the Editor's does not): see Notes/qa-harness/run_ms2_art.sh.
import json, math, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = H.GS
V = ue.Vector
N = H.R["numbers"]
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-art"
C = {}  # w, pc, pawn, tw, folder


def nz(x):
    return None if x is None else round(float(x), 2)


def actors(cls):
    return list(GS.get_all_actors_of_class(C["w"], cls))


def by_label():
    return {a.get_actor_label(): a for a in actors(ue.Actor)}


async def pie(folder, reveal=True, hour=12.0):
    """PIE with boredom off, midday, clear sky, clock held. Pictures go to OUT/<folder>/."""
    import os
    C["folder"] = OUT + "/" + folder
    os.makedirs(C["folder"], exist_ok=True)
    C["w"] = await H.start_pie(3.0, reveal=reveal, calm=True)
    w = C["w"]
    C["pc"] = GS.get_player_controller(w, 0)
    C["pawn"] = C["pc"].get_controlled_pawn()
    C["tw"] = actors(ue.NomadsTimeWeather)[0]
    C["tw"].set_editor_property("hold_clock", True)
    C["tw"].set_hour(hour)
    C["tw"].set_weather_instant(ue.NomadsWeather.CLEAR, 1.0)
    return w


async def aim(p, arm):
    pawn = C["pawn"]
    pawn.focus_on_location(p, 0.0)
    step = pawn.get_editor_property("zoom_step")
    far = pawn.get_editor_property("max_arm_length")
    pawn.zoom(-far / step)
    pawn.zoom((far - arm) / step)
    await H.sleep(1.1)


def pixel(p):
    s = C["pc"].project_world_location_to_screen(p)
    if isinstance(s, tuple):
        s = s[-1]
    return [round(s.x), round(s.y)] if s else None


async def shot(tag):
    """Native 'Shot' picture; returns its path. Raises if it never appears."""
    import os
    png = C["folder"] + "/" + tag + ".png"
    if os.path.exists(png):
        os.remove(png)
    ue.SystemLibrary.execute_console_command(C["w"], 'Shot -NoSuffix filename="' + png + '"', C["pc"])
    got = await H.until(lambda: os.path.exists(png) and os.path.getsize(png) > 3000, 4.0, 0.05)
    if not got:
        raise RuntimeError("no picture: " + png)
    await H.sleep(0.05)
    return png


def hold_all_units(where=None):
    """Every nomad held still and frozen (no needs), optionally parked in a 4-wide block at `where`."""
    for i, u in enumerate(sorted(actors(ue.NomadsUnit), key=lambda x: x.get_name())):
        u.set_held_still(True)
        u.get_status().set_frozen(True)
        if where is not None:
            u.teleport(V(where.x + (i % 4) * 140, where.y + (i // 4) * 140, where.z + 100), u.get_actor_rotation())


def finish_note(name):
    N["result_hint"] = OUT + "/" + name + ".json"
