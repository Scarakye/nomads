# MS4 T14/T16: a search must not say "found no ..." while there is still ground to explore (builds up to 6 did).
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run.ps1 t14_gives_up -TimeoutSec 900
# Add -Level /Game/Maps/Lvl_Gym for the Gym: four tries there, each with another nomad (no new regions).
# Per new region, at night: one thirsty nomad that knows nothing, stood where most spots around it have no way there.
# Pass: it finds water, or searches the whole time limit. Fail: "Found no Water" before that.
import gc
import math
import os
import sys
import time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

WATER, THIRSTY, HUNGRY = ue.NomadsResourceType.WATER, ue.NomadsStatusEffect.THIRSTY, ue.NomadsStatusEffect.HUNGRY
SEEDS = [int(s) for s in os.environ.get("T14_SEEDS", "301,302,303,304").split(",")]
SPEED, LIMIT = 8.0, 290.0  # SearchGiveUpSeconds is 300


def on_map(seed):
    if not D._find():
        return False
    j = ue.NomadsJourneySubsystem.get(D.C["w"])
    return (j.get_world_seed() == seed and j.get_phase() == ue.NomadsJourneyPhase.ON_MAP
            and len(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit)) > 0)


def travel(seed):
    """Opens a fresh world. Nothing may still hold the old one (see t16_twenty.py)."""
    world = D.C["w"]
    for key in ("w", "pc", "pawn", "tw", "cam", "arm"):
        D.C[key] = None
    gc.collect()
    ue.NomadsJourneySubsystem.start_journey(world, seed)


def no_way_around(w, p):
    """How many of 24 spots 35 to 45 m around p cannot be walked to: about where unseen ground starts."""
    count = 0
    for i in range(24):
        a, r = math.radians(i * 15), 3500.0 + 500.0 * (i % 3)
        path = ue.NavigationSystemV1.find_path_to_location_synchronously(
            w, p, ue.Vector(p.x + r * math.cos(a), p.y + r * math.sin(a), p.z))
        count += not (path and path.is_valid() and not path.is_partial())
    return count


async def region(seed, gym_nomad=None):
    if gym_nomad is None:
        travel(seed)
        await D.sleep(2.0)
        if not await D.until(lambda: on_map(seed), 90.0, 0.5):
            D.R["errors"].append("seed %d: no map" % seed)
            return
    w = D.C["w"]
    units = D.GS.get_all_actors_of_class(w, ue.NomadsUnit)
    for u in units:
        u.get_status().set_frozen(True)
        for e in (THIRSTY, HUNGRY):
            u.get_status().set_amount(e, 0.0)
        u.set_held_still(True)
    nomad = units[gym_nomad or 0]
    water = [r for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource) if r.get_resource_type() == WATER]
    survival = nomad.get_component_by_class(ue.NomadsSurvivalComponent)
    while survival.get_supply(WATER) > 0:
        survival.consume_from_supply(WATER)
    sky = D.C["tw"]
    sky.set_editor_property("hold_clock", True)
    sky.set_hour(0.0)

    # The most hemmed-in spot with no water in sight.
    home = nomad.get_actor_location()
    spots = [ue.NavigationSystemV1.get_random_reachable_point_in_radius(w, home, 20000.0) for _ in range(120)]
    dry = [p for p in spots if p and min((p - r.get_actor_location()).length() for r in water) > 4500.0]
    if not dry:
        D.R["errors"].append("seed %d: water everywhere" % seed)
        return
    if gym_nomad is None:
        around, spot = max(((no_way_around(w, p), p) for p in dry[:50]), key=lambda t: t[0])
    else:  # as Behaviour's rescue test: as far from water as this level allows
        spot = max(dry, key=lambda p: min((p - r.get_actor_location()).length() for r in water))
        around = no_way_around(w, spot)
    nomad.set_actor_location(spot + ue.Vector(0, 0, 100), False, True)
    await D.sleep(1.0)
    memory = nomad.get_component_by_class(ue.NomadsMemoryComponent)
    memory.forget_everything()
    num = {"no_way_of_24": around, "metres_to_water": round(min((spot - r.get_actor_location()).length() for r in water) / 100.0)}
    D.R["numbers"]["seed_%d" % seed] = num

    nomad.get_status().set_amount(THIRSTY, 90.0)
    nomad.set_held_still(False)
    D.GS.set_global_time_dilation(w, SPEED)
    start, last, worst = D.GS.get_time_seconds(w), time.time(), 0.0
    found = gave_up = False
    while not found and not gave_up and D.GS.get_time_seconds(w) - start < LIMIT:
        await D.sleep(0.0)  # every frame: also measures the longest one
        worst, last = max(worst, time.time() - last), time.time()
        found = any(memory.remembers(r) for r in water)
        gave_up = any("Found no Water" in str(line) for line in nomad.get_activity_log().get_lines())
    D.GS.set_global_time_dilation(w, 1.0)
    num.update(found=found, gave_up=gave_up, after_s=round(D.GS.get_time_seconds(w) - start), worst_frame_ms=round(worst * 1000),
               log=[str(line) for line in nomad.get_activity_log().get_lines()][:8])
    D.ok("seed_%d_no_early_give_up" % seed, not gave_up, "after %d s, water %s m" % (num["after_s"], num["metres_to_water"]))


async def body():
    gym = not ue.NomadsJourneySubsystem.get(D.C["w"]).is_journey()
    for i, seed in enumerate(SEEDS):
        await region(seed, i if gym else None)
        for u in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit):
            u.set_held_still(True)
    D.ok("ran_all_regions", sum(k.startswith("seed_") for k in D.R["numbers"]) == len(SEEDS))


D.start(body, os.environ["NOMADS_RESULT"])
