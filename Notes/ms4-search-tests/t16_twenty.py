# MS4 T16: does a tribe without orders find water and food in time? 20 fresh regions, one game day each at 16x.
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run.ps1 t16_twenty -TimeoutSec 2400
# Each region is a fresh journey (new tribe, nothing remembered, fog on). "In time" = nobody collapses or dies that day.
# Result per region in numbers.seed_N; the checks say what was measured, the report quotes numbers.failed_seeds.
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

PHASE = ue.NomadsJourneyPhase
NEEDS = {"water": ue.NomadsStatusEffect.THIRSTY, "food": ue.NomadsStatusEffect.HUNGRY}
TYPES = {"water": ue.NomadsResourceType.WATER, "food": ue.NomadsResourceType.PLANTS}
SEEDS = [int(s) for s in os.environ.get("T16_SEEDS", ",".join(str(i) for i in range(201, 221))).split(",")]
SPEED, DAY_SECONDS = 16.0, 1200.0


def on_map():
    if not D._find():  # the level was reopened: the old world and pawn are gone
        return False
    j = ue.NomadsJourneySubsystem.get(D.C["w"])
    return j.get_phase() == PHASE.ON_MAP and len(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit)) > 0


def knows(u, kind, resources):
    memory = u.get_component_by_class(ue.NomadsMemoryComponent)
    return any(r.get_resource_type() == TYPES[kind] and memory.remembers(r) for r in resources)


async def region(seed):
    old = D.C["w"]
    ue.NomadsJourneySubsystem.start_journey(old, seed)
    D.C["w"] = D.C["pc"] = None
    await D.sleep(2.0)
    if not await D.until(on_map, 90.0, 0.5):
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
    down = set()
    D.GS.set_global_time_dilation(w, SPEED)
    start = D.GS.get_time_seconds(w)
    while True:
        now = D.GS.get_time_seconds(w) - start
        for u in units:
            if u.is_collapsed() or u.is_dead():
                down.add(u.get_name())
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
        if now >= DAY_SECONDS:
            break
        await D.sleep(0.25)
    D.GS.set_global_time_dilation(w, 1.0)
    out.update(first_known_s=first_known, first_used_s=first_used, worst_need={k: round(v) for k, v in worst.items()},
               collapsed_or_dead=len(down), dead=sum(u.is_dead() for u in units))
    return out


async def body():
    failed = []
    for seed in SEEDS:
        r = await region(seed)
        if r is None:
            failed.append(seed)
            continue
        D.R["numbers"]["seed_%d" % seed] = r
        if r["collapsed_or_dead"]:
            failed.append(seed)
    D.R["numbers"]["failed_seeds"] = failed
    D.R["numbers"]["in_time"] = "%d of %d regions" % (len(SEEDS) - len(failed), len(SEEDS))
    D.ok("ran_all_regions", sum(k.startswith("seed_") for k in D.R["numbers"]) == len(SEEDS))


D.start(body, os.environ["NOMADS_RESULT"])
