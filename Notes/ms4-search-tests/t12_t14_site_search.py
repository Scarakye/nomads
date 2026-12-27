# MS4: a site's own logic (T12, T13) and "only what was discovered" (T14, T16).
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run.ps1 t12_t14_site_search -TimeoutSec 500
# The site checks call the site's functions with every nomad held still. The search check lets one nomad act.
import os
import re
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

WATER, WOOD, ROCK = ue.NomadsResourceType.WATER, ue.NomadsResourceType.WOOD, ue.NomadsResourceType.ROCK
THIRSTY, HUNGRY = ue.NomadsStatusEffect.THIRSTY, ue.NomadsStatusEffect.HUNGRY
CAMPFIRE, STOCKPILE = ue.NomadsSiteKind.CAMPFIRE, ue.NomadsSiteKind.STOCKPILE


def missing(site):
    return (site.get_missing(ROCK), site.get_missing(WOOD))


def lights_on(site):
    fire = site.get_finished_actor()
    return sum(c.is_visible() for c in fire.get_components_by_class(ue.LocalLightComponent))


async def sites(w, units):
    campsite = ue.NomadsCampsite.get(w)
    at = units[0].get_actor_location()
    fire = campsite.cheat_place_site(CAMPFIRE, at + ue.Vector(600, 0, 0), False)
    D.ok("fire_site_placed", fire is not None)
    if not fire:
        return
    D.ok("fire_needs_1_rock_2_wood", missing(fire) == (1, 2), missing(fire))
    fire.add_work(100.0)
    D.ok("no_work_before_material", not fire.is_finished() and fire.get_progress() == 0.0)
    D.ok("takes_only_what_is_missing", fire.deliver(WOOD, 5) == 2 and fire.deliver(ROCK, 3) == 1, missing(fire))
    fire.add_work(15.0)
    D.ok("half_built", abs(fire.get_progress() - 0.5) < 0.01 and not fire.is_finished(), fire.get_progress())
    C = D.C["tw"]
    C.set_editor_property("hold_clock", True)
    fire.add_work(16.0)
    await D.sleep(2.0)
    D.ok("finished_and_burning_for_one_day", fire.is_finished() and fire.is_burning() and abs(fire.get_fuel() - 1.0) < 0.05,
         fire.get_fuel())
    D.ok("wants_tomorrows_wood", missing(fire) == (0, 1), missing(fire))
    D.ok("then_has_two_days_and_wants_no_more", fire.deliver(WOOD, 3) == 1 and missing(fire) == (0, 0), fire.get_fuel())
    D.ok("has_a_light", lights_on(fire) > 0)
    fire.set_fuel(0.0)
    await D.sleep(1.5)
    D.ok("out_no_light", not fire.is_burning() and lights_on(fire) == 0)
    D.ok("burns_again_with_wood", fire.deliver(WOOD, 1) == 1 and fire.is_burning())
    # The clock burns it: a 10 s day, one day of fuel, so it is out after about 10 s.
    day = C.get_editor_property("day_seconds")
    C.set_editor_property("day_seconds", 10.0)
    C.set_editor_property("hold_clock", False)
    out = await D.until(lambda: not fire.is_burning(), 20.0)
    D.ok("the_day_clock_burns_the_wood", out, fire.get_fuel())
    C.set_editor_property("day_seconds", day)

    pile = campsite.cheat_place_site(STOCKPILE, at + ue.Vector(-600, 0, 0), False)
    D.ok("stockpile_site_placed", pile is not None)
    if pile:
        D.ok("stockpile_needs_no_material", missing(pile) == (0, 0))
        pile.add_work(60.0)
        D.ok("stockpile_half_after_60s", not pile.is_finished() and abs(pile.get_progress() - 0.5) < 0.01, pile.get_progress())
        pile.add_work(61.0)
        D.ok("stockpile_finished_after_120s", pile.is_finished())


async def search(w, nomad):
    """A thirsty nomad that knows nothing: it may only drink after it has discovered water."""
    C = D.C["tw"]
    C.set_editor_property("hold_clock", True)
    C.set_hour(12.0)
    memory = nomad.get_component_by_class(ue.NomadsMemoryComponent)
    survival = nomad.get_component_by_class(ue.NomadsSurvivalComponent)
    water = [r for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource) if r.get_resource_type() == WATER]
    nomad.set_held_still(False)
    # A nomad with water on it, or water in sight, has nothing to search for. So: drink the supply up first...
    for _ in range(survival.get_max_supply()):
        if survival.get_supply(WATER) == 0:
            break
        held = survival.get_supply(WATER)
        nomad.get_status().set_amount(THIRSTY, 85.0)
        await D.until(lambda: survival.get_supply(WATER) < held, 30.0, 0.25)
    nomad.get_status().set_amount(THIRSTY, 0.0)
    # ...then stand it on the reachable spot farthest from all water.
    nomad.set_held_still(True)
    start = nomad.get_actor_location()
    spots = [ue.NavigationSystemV1.get_random_reachable_point_in_radius(w, start, 20000.0) for _ in range(300)]

    def gap(p):
        return min((p - r.get_actor_location()).length() for r in water)

    far = max((p for p in spots if p), key=gap)
    nomad.set_actor_location(far + ue.Vector(0, 0, 100), False, True)
    await D.sleep(1.0)
    memory.forget_everything()
    D.R["numbers"]["metres_to_water"] = round(gap(far) / 100.0, 1)
    D.ok("starts_knowing_no_water", survival.get_supply(WATER) == 0 and not any(memory.remembers(r) for r in water))
    nomad.set_held_still(False)
    nomad.get_status().set_amount(THIRSTY, 85.0)
    states, early = [], []

    def drank():
        state = "".join(re.findall(r'TagName="[^"]*\.([^".]*)"', nomad.get_unit_state().export_text()))
        if not states or states[-1] != state:
            states.append(state)
        if state == "Consuming" and not any(memory.remembers(r) for r in water) and survival.get_supply(WATER) == 0:
            early.append(state)
        return nomad.get_status().get_amount(THIRSTY) < 40.0

    done = await D.until(drank, 240.0, 0.25)
    D.R["numbers"]["search_states"] = states[:30]
    D.ok("found_water_and_drank", done, states[:12])
    D.ok("it_searched_first", "Searching" in states, states[:12])
    D.ok("never_drank_from_unknown_water", not early)


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    await D.until(lambda: j.get_phase() == ue.NomadsJourneyPhase.ON_MAP, 60.0)
    units = D.GS.get_all_actors_of_class(w, ue.NomadsUnit)
    for u in units:
        u.get_status().set_frozen(True)
        u.get_status().set_amount(THIRSTY, 0.0)
        u.get_status().set_amount(HUNGRY, 0.0)
        u.set_held_still(True)
    await sites(w, units)
    await search(w, units[1])


D.start(body, os.environ["NOMADS_RESULT"])
