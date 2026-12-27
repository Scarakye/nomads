# MS3 T20: a thirsty nomad on a plateau walks down to a pond and drinks by itself, no order.  run.ps1 thirst_tier -TimeoutSec 200
# Nobody carries water and the stockpile has none, so a pond is the only source. Thirst is 78 %: above "acts by itself" (75), below "urgent" (80).
import math
import os
import re
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ms4-world-tests"))
import camp_cheat

PHASE = ue.NomadsJourneyPhase
WATER, THIRSTY, HUNGRY = ue.NomadsResourceType.WATER, ue.NomadsStatusEffect.THIRSTY, ue.NomadsStatusEffect.HUNGRY


def on_nav(p):
    return ue.NavigationSystemV1.project_point_to_navigation(D.C["w"], p, None, None, ue.Vector(100, 100, 60)) is not None


def survival(u):
    return u.get_component_by_class(ue.NomadsSurvivalComponent)


def state(u):
    return "".join(re.findall(r'TagName="[^"]*\.([^".]*)"', u.get_unit_state().export_text()))


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    ready = lambda: j.get_phase() == PHASE.ON_MAP
    await D.until(ready, 40)
    await D.state(12.0)  # by day: at night a nomad only goes to lit places
    units = D.GS.get_all_actors_of_class(w, ue.NomadsUnit)
    nomad = units[0]
    resources = lambda: [r for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource) if not r.is_work_site()]
    tier = lambda r: round(r.get_actor_location().z / 400) * 400

    # A map with a medium rock on a plateau: the nomad starts next to it.
    size, rock = j.get_world_size(), None
    for seed in range(101, 107):
        for i in range(size.x * size.y):
            j.cheat_new_world(seed) if i == 0 else j.cheat_go_to_map(ue.IntPoint(i // size.y, i % size.y))
            await D.until(ready, 40)
            rock = next((r for r in resources() if "Rock_Medium" in r.get_class().get_name() and tier(r) >= 400), None)
            if rock:
                break
        if rock:
            D.R["numbers"]["map"] = [seed, i // size.y, i % size.y]
            break
    D.ok("found_a_plateau", rock is not None)
    if not rock:
        return

    for u in units:
        u.get_status().set_frozen(True)
        u.get_status().set_amount(HUNGRY, 0.0)
        for _ in range(10):
            if not survival(u).consume_from_supply(WATER):
                break
        u.get_status().set_amount(THIRSTY, 0.0)
        if u != nomad:
            u.set_held_still(True)
    stock = camp_cheat.stockpile(j)
    stock.withdraw(WATER, 1000)
    nomad.add_stamina(1000.0, True)
    for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
        nomad.set_editor_property(k, 0.0)
    at, high = rock.get_actor_location(), tier(rock)
    for i in range(12):
        p = ue.Vector(at.x + 350 * math.cos(i * math.pi / 6), at.y + 350 * math.sin(i * math.pi / 6), high)
        if on_nav(p):
            nomad.set_actor_location(p + ue.Vector(0, 0, 95), False, True)
            break
    await D.sleep(1.0)
    ponds = [r for r in resources() if r.get_resource_type() == WATER]
    before = {p: p.get_amount() for p in ponds}
    z0 = nomad.get_actor_location().z
    D.ok("starts_on_the_plateau_with_no_other_water", z0 > 400 and stock.get_stored_amount(WATER) == 0
         and all(survival(u).get_supply(WATER) == 0 for u in units), "z %d, plateau %d" % (z0, high))

    # MS4 T16: a nomad goes only to water it has seen or remembers; this check is about the walk, so it knows the map.
    nomad.get_component_by_class(ue.NomadsMemoryComponent).remember_everything()
    nomad.get_status().set_amount(THIRSTY, 78.0)
    seen = []

    def drank():
        now = "%s / %s" % (state(nomad), survival(nomad).get_activity_text())
        if not seen or seen[-1] != now:
            seen.append(now)
        return nomad.get_status().get_amount(THIRSTY) < 30.0

    done = await D.until(drank, 90)
    pond = min(ponds, key=lambda p: nomad.get_gap_to(p))
    D.R["numbers"]["what_it_did"] = seen[:20]
    D.ok("goes_down_and_drinks_by_itself", done and nomad.get_actor_location().z < 200, "thirst %d, z %d to %d, gap to the pond %d cm"
         % (nomad.get_status().get_amount(THIRSTY), z0, nomad.get_actor_location().z, nomad.get_gap_to(pond)))
    D.ok("the_water_came_from_that_pond", pond.get_amount() < before[pond], "%d to %d" % (before[pond], pond.get_amount()))


D.start(body, os.environ["NOMADS_RESULT"])
