# The Gym still works as before (MS3 D request): no journey there, spawning and resources unchanged, the world API refuses politely. Level /Game/Maps/Lvl_Gym.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wq import *


async def body():
    w = D.C["w"]
    await D.sleep(2.0)
    j = ue.NomadsJourneySubsystem.get(w)
    ok("gym_no_journey_here", j is None or not j.is_journey(), j and j.is_journey())
    if j is not None:
        ok("gym_phase_not_in_a_trip", phase() not in (PHASE.PACKING, PHASE.WALKING, PHASE.CHANGING_MAP, PHASE.OVER), pname(phase()))
        r = j.request_travel(ue.IntPoint(1, 1))
        ok("gym_travel_refused_with_a_reason", not (r[0] if isinstance(r, tuple) else r) and (not isinstance(r, tuple) or len(str(r[1])) > 3), r)
        ok("gym_cheat_go_to_map_refused", j.cheat_go_to_map(ue.IntPoint(1, 1)) is False)
        ok("gym_stockpile_call_does_not_crash", True, str(j.get_stockpile()))
    u = nomads()
    ok("gym_12_nomads_spawn", len(u) == 12, len(u))
    ok("gym_all_alive_and_on_the_ground", all(not x.is_dead() and 20 < x.get_actor_location().z < 400 for x in u), [round(x.get_actor_location().z) for x in u])
    counts = {}
    for r in things():
        counts[str(r.get_resource_type())] = counts.get(str(r.get_resource_type()), 0) + 1
    N["gym_resource_counts"] = counts
    N["gym_resources_total"] = sum(counts.values())
    ok("gym_every_resource_type_present", len(counts) == 4 and all(v > 0 for v in counts.values()), counts)
    ok("gym_resources_full_and_not_depleted_at_the_start", all(r.get_amount() == r.get_full_amount() for r in things()), [(r.get_actor_label(), r.get_amount(), r.get_full_amount()) for r in things() if r.get_amount() != r.get_full_amount()][:3])
    ok("gym_one_stockpile_and_fires", len(D.GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)) >= 1)
    # the old behaviour still runs: a nomad gathers from a tree by order, drinks, the clock runs
    setup_calm()
    tr = sorted([r for r in things() if r.get_resource_type() == RT.WOOD], key=lambda r: d2(r.get_actor_location(), u[0].get_actor_location()))[0]
    full = tr.get_amount()
    slomo(4)
    u[0].set_held_still(False)
    u[0].gather_resource(tr)
    got = await D.until(lambda: tr.get_amount() < full, 100)
    N["gym_gather_probe"] = {"state": state(u[0]), "gap_cm": round(u[0].get_gap_to(tr)), "tree": tr.get_class().get_name(), "working": str(u[0].get_working_resource()) if hasattr(u[0], "get_working_resource") else None, "full": full, "now": tr.get_amount(), "held": u[0].is_held_still()}
    ok("gym_a_gather_order_still_works", got, N["gym_gather_probe"])
    t0 = D.C["tw"].get_days_elapsed()
    await D.sleep(3.0)
    ok("gym_the_clock_runs", D.C["tw"].get_days_elapsed() > t0, [t0, D.C["tw"].get_days_elapsed()])
    ok("gym_no_map_actor_no_remains", not D.GS.get_all_actors_of_class(w, ue.NomadsMap), len(D.GS.get_all_actors_of_class(w, ue.NomadsMap)))


D.start(body, os.environ["NOMADS_RESULT"])
