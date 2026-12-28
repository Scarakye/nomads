# MS4 T16: does a tribe without orders find water and food in time? 20 fresh regions, two game days each at 16x.
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run.ps1 t16_twenty -TimeoutSec 4500     (about 55 min)
#   Or two halves of 10 at once, one per project folder (about 28 min), in two shells:
#     $env:T16_SEEDS='201-210'; ... run.ps1 t16_twenty -Real -TimeoutSec 2400 -Tag _half1
#     $env:T16_SEEDS='211-220'; ... run.ps1 t16_twenty       -TimeoutSec 2400 -Tag _half2
#   Trial of one region first:  $env:T16_SEEDS='201'  then the same line with -TimeoutSec 600. Unset it afterwards.
# Each region is a fresh journey (new tribe, nothing remembered, fog on). "In time" = nobody collapses or dies.
# Two days, not one: a new tribe starts at 0-40 % need with own rates (FNomadsPace), so after one day only the
# thirstiest or hungriest could have collapsed. Day-one failures are listed separately.
# A stop loses nothing: <result>_partial.json is rewritten after every region (run.ps1 doesn't print it).
# This covers only the "20 generated regions" part of T16.
import gc
import json
import os
import sys
import time
import traceback
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

PHASE = ue.NomadsJourneyPhase
NEEDS = {"water": ue.NomadsStatusEffect.THIRSTY, "food": ue.NomadsStatusEffect.HUNGRY}
TYPES = {"water": ue.NomadsResourceType.WATER, "food": ue.NomadsResourceType.PLANTS}
# "201", "201,205" or "201-210"
SEEDS = [n for part in os.environ.get("T16_SEEDS", "201-220").split(",")
         for n in range(int(part.split("-")[0]), int(part.split("-")[-1]) + 1)]
SPEED, DAY_SECONDS, DAYS = 16.0, 1200.0, 2
RUN_SECONDS = DAY_SECONDS * DAYS
PARTIAL = os.environ["NOMADS_RESULT"][:-len(".json")] + "_partial.json"


def on_map(seed):
    if not D._find():  # the level was reopened: the old world and pawn are gone
        return False
    j = ue.NomadsJourneySubsystem.get(D.C["w"])
    return (j.get_world_seed() == seed and j.get_phase() == PHASE.ON_MAP
            and len(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit)) > 0)


def knows(u, kind, resources):
    memory = u.get_component_by_class(ue.NomadsMemoryComponent)
    # A used-up plant is destroyed: asking it anything would raise an error.
    return any(ue.SystemLibrary.is_valid(r) and r.get_resource_type() == TYPES[kind] and memory.remembers(r)
               for r in resources)


def travel(seed):
    """Opens a fresh world. Nothing here may still hold the old one, or Unreal stops with a "world leak" crash."""
    world = D.C["w"]
    for key in ("w", "pc", "pawn", "tw", "cam", "arm"):
        D.C[key] = None
    gc.collect()
    ue.NomadsJourneySubsystem.start_journey(world, seed)


async def region(seed):
    travel(seed)
    await D.sleep(2.0)
    if not await D.until(lambda: on_map(seed), 90.0, 0.5):
        D.R["errors"].append("seed %d: no map" % seed)
        return None
    w = D.C["w"]
    units = D.GS.get_all_actors_of_class(w, ue.NomadsUnit)
    resources = [r for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource) if not r.is_work_site()]
    out = {"nomads": len(units), "knows_at_start": {k: sum(knows(u, k, resources) for u in units) for k in NEEDS}}
    first_known = {k: None for k in NEEDS}
    first_used = {k: None for k in NEEDS}
    last = {(u, k): 0.0 for u in units for k in NEEDS}
    worst = {k: 0.0 for k in NEEDS}
    down = {}  # name -> what it looked like when it first collapsed or died
    D.GS.set_global_time_dilation(w, SPEED)
    start = D.GS.get_time_seconds(w)
    real_start = time.time()
    samples = 0
    now = 0.0
    while now < RUN_SECONDS:
        now = D.GS.get_time_seconds(w) - start
        samples += 1
        for u in units:
            name = str(u.get_nomad_name())
            if (u.is_collapsed() or u.is_dead()) and name not in down:
                down[name] = {"at_s": round(now), "dead": u.is_dead(),
                              "needs": {k: round(u.get_status().get_amount(e)) for k, e in NEEDS.items()},
                              "knows": {k: knows(u, k, resources) for k in NEEDS}}
            if u.is_dead():
                continue
            for k, effect in NEEDS.items():
                amount = u.get_status().get_amount(effect)
                worst[k] = max(worst[k], amount)
                if first_used[k] is None and amount < last[(u, k)] - 20.0:
                    first_used[k] = round(now)
                last[(u, k)] = amount
                if first_known[k] is None and knows(u, k, resources):
                    first_known[k] = round(now)
        if all(u.is_dead() for u in units):
            break
        if time.time() - real_start > 3 * RUN_SECONDS / SPEED:  # paused or crawling: don't wait for ever
            D.R["errors"].append("seed %d: game time stopped or too slow at %d s" % (seed, now))
            return None
        await D.sleep(0.25)
    D.GS.set_global_time_dilation(w, 1.0)
    out.update(first_known_s=first_known, first_used_s=first_used, worst_need={k: round(v) for k, v in worst.items()},
               collapsed_or_dead=down, dead=sum(u.is_dead() for u in units), simulated_s=round(now),
               real_s=round(time.time() - real_start), game_s_per_sample=round(now / samples, 1))
    return out


async def body():
    failed, failed_day_one, not_measured, measured = [], [], [], 0
    if os.path.exists(PARTIAL):
        os.remove(PARTIAL)
    for seed in SEEDS:
        try:
            r = await region(seed)
        except Exception:
            D.R["errors"].append("seed %d: %s" % (seed, traceback.format_exc()[-700:]))
            r = None
        if r is None:
            not_measured.append(seed)
        else:
            measured += 1
            D.R["numbers"]["seed_%d" % seed] = r
            if r["collapsed_or_dead"]:
                failed.append(seed)
            if any(d["at_s"] <= DAY_SECONDS for d in r["collapsed_or_dead"].values()):
                failed_day_one.append(seed)
        D.R["numbers"].update(failed_seeds=failed, failed_in_day_one=failed_day_one, not_measured=not_measured,
                              in_time="%d of %d measured regions" % (measured - len(failed), measured))
        with open(PARTIAL, "w") as f:
            json.dump(D.R, f, indent=1)
    D.ok("ran_all_regions", measured == len(SEEDS), "%d of %d" % (measured, len(SEEDS)))


D.start(body, os.environ["NOMADS_RESULT"])
