# MS4 T14: a build job whose rock and wood are not in the campsite. Lvl_Gym, keeps the fog, saves nothing.
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run.ps1 t14_build_search -Real -Level /Game/Maps/Lvl_Gym -TimeoutSec 900
# Behaviour's verify_t12.py builds with material that is simply there; this one is about where it comes from.
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
sys.path.insert(0, HERE + "/../qa-harness")
sys.path.insert(0, HERE + "/../ms2-behaviour-tests")
import ms2_common as M
from ms2_common import ue, H, RT, pos, d2, state, lines, ground, near, place, res, until

ZONE = 1500.0       # DA_NomadsCamp SiteRadius
UNSEEN = 3500.0    # farther from the fire than this = not seen from the campsite (sight is about 30 m)
MATERIAL = (RT.ROCK, RT.WOOD)
C = M.C


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def memory(u): return u.get_component_by_class(ue.NomadsMemoryComponent)
def material(): return [r for t in MATERIAL for r in res(t) if not r.is_depleted()]
def missing(s): return [s.get_missing(t) for t in MATERIAL]


async def scene(case):
    """A fresh play session: everyone held still, no needs, nothing carried or stored. Returns (spot for the fire, the builder)."""
    await H.end_pie()
    C["w"] = await H.start_pie(calm=True, reveal=False)
    C["U"] = list(M.GS.get_all_actors_of_class(C["w"], ue.NomadsUnit))
    C["sky"] = M.GS.get_all_actors_of_class(C["w"], ue.NomadsTimeWeather)[0]
    C["sky"].set_editor_property("hold_clock", True)
    C["sky"].set_hour(12.0)
    await M.reset()
    for p in M.patches():
        for t in MATERIAL:
            p.withdraw(t, p.get_stored_amount(t))
    spot = M.find_place()
    H.ok(case + "_place_found", bool(spot))
    u = C["U"][0]
    u.set_editor_property("gather_seconds_per_unit", 10.0)  # about the job, not the pace
    base = spot["base"]
    place(u, ground(near(base, 300, 0)) or spot["spots"][3])
    return base, u


def remove_within(base, radius):
    for r in material():
        if d2(pos(r), base) <= radius:
            r.destroy_actor()


def far_from_the_rocks(u):
    """A reachable spot with a rock and a tree as far off as the level allows: the Gym's rocks are close together."""
    spots = [ue.NavigationSystemV1.get_random_reachable_point_in_radius(C["w"], pos(u), 20000.0) for _ in range(300)]
    return max((p for p in spots if p), key=lambda p: min(max(d2(pos(r), p) for r in res(t)) for t in MATERIAL))


async def far_scene(case):
    """A scene whose fire has rock and wood only out of sight."""
    base, u = await scene(case)
    base = far_from_the_rocks(u)
    # Any free side of the spot will do (a teleport onto a blocked one ends up metres away).
    for p in (ground(near(base, r, a)) for r in (300, 500, 150) for a in range(0, 360, 45)):
        if p:
            M.put(u, p + ue.Vector(0, 0, 95))
            if d2(pos(u), p) <= 150:
                break
    remove_within(base, UNSEEN)
    left = [len([r for r in material() if r.get_resource_type() == t]) for t in MATERIAL]
    H.ok(case + "_rock_and_wood_exist_far_off", min(left) > 0, left)
    return base, u


async def build(case, base, u, timeout=900):
    """Designates the fire, adds the builder and watches it. Returns (site, states seen, things it went for, finished)."""
    site = ue.NomadsSite.designate(C["w"], ue.NomadsSiteKind.CAMPFIRE, base)
    added = bool(site) and site.add_nomad(u, True)
    H.ok(case + "_site_and_builder", added)
    states, targets, unknown = [], [], []

    def watch():
        if site.is_finished():
            return True  # what it does next is for tomorrow's wood, not for this build
        s = state(u)
        if not states or states[-1] != s:
            states.append(s)
        t = u.get_gather_target()
        if s == "Gathering" and t and t not in targets:
            targets.append(t)
            if not memory(u).remembers(t):
                unknown.append(t.get_name())
        return False

    u.set_held_still(False)
    speed(8)
    done = await until(watch, timeout)
    speed(1)
    H.ok(case + "_never_goes_for_the_undiscovered", not unknown, unknown)
    H.R["numbers"][case] = {"states": states[:40], "log": lines(u, 20), "gathered_at_m": [round(d2(pos(t), base) / 100.0, 1) for t in targets if t]}
    return site, states, targets, done


async def back_home(case, u):
    speed(8)
    back = await until(lambda: camp().is_inside(pos(u)), 180)
    speed(1)
    H.ok(case + "_back_in_the_zone", back)


async def explore():
    base, u = await far_scene("explore")
    memory(u).forget_everything()
    site, states, targets, done = await build("explore", base, u)
    H.ok("explore_searched", "Searching" in states, states[:12])
    H.ok("explore_fire_built", done, missing(site))
    H.ok("explore_went_outside_for_it", bool(targets) and all(d2(pos(t), base) > ZONE for t in targets if t))
    await back_home("explore", u)


async def remembered():
    base, u = await far_scene("remembered")
    memory(u).remember_everything()
    site, states, targets, done = await build("remembered", base, u)
    H.ok("remembered_no_exploring", "Searching" not in states, states[:12])
    H.ok("remembered_fire_built", done, missing(site))
    await back_home("remembered", u)


async def zone_first():
    base, u = await scene("zone_first")
    memory(u).remember_everything()
    inside = {t: [r for r in res(t) if d2(pos(r), base) <= ZONE - 100] for t in MATERIAL}
    H.ok("zone_first_has_rock_inside", bool(inside[RT.ROCK]))
    # Stand the builder beside a rock outside the zone: the nearest one is then the wrong one.
    for r in sorted((r for r in res(RT.ROCK) if d2(pos(r), base) > ZONE + 500), key=lambda r: d2(pos(r), base)):
        beside = [ground(near(pos(r), r.get_footprint_radius() + 80, a)) for a in range(0, 360, 45)]
        beside = [p for p in beside if p]
        if beside:
            place(u, beside[0])
            break
    site, states, targets, done = await build("zone_first", base, u)
    wrong = [t.get_name() for t in targets if t and inside[t.get_resource_type()] and d2(pos(t), base) > ZONE]
    H.ok("zone_first_takes_what_is_inside", bool(targets) and not wrong, wrong)
    H.ok("zone_first_fire_built", done, missing(site))


async def stockpile_first():
    base, u = await scene("stockpile_first")
    memory(u).remember_everything()
    pile = camp().cheat_place_site(ue.NomadsSiteKind.STOCKPILE, base + ue.Vector(600, 0, 0), True)
    patch = pile.get_finished_actor() if pile else None
    stored = [patch.deposit(RT.ROCK, 1), patch.deposit(RT.WOOD, 2)] if patch else []
    H.ok("stockpile_first_stocked", stored == [1, 2], stored)
    site, states, targets, done = await build("stockpile_first", base, u, 300)
    H.ok("stockpile_first_gathers_nothing", not targets, [t.get_name() for t in targets if t])
    H.ok("stockpile_first_fire_built", done, missing(site))


async def nothing():
    base, u = await scene("nothing")
    remove_within(base, 1.0e9)
    memory(u).forget_everything()
    settings = ue.load_asset("/Game/Nomads/Data/DA_NomadsCamp")
    before = settings.get_editor_property("search_give_up_seconds")
    settings.set_editor_property("search_give_up_seconds", 30.0)  # in memory only, put back below
    try:
        site = ue.NomadsSite.designate(C["w"], ue.NomadsSiteKind.CAMPFIRE, base)
        site.add_nomad(u, True)
        u.set_held_still(False)
        speed(8)
        seen = await until(lambda: state(u) == "Searching", 30)
        stopped = await until(lambda: state(u) != "Searching", 90)
        H.ok("nothing_searches_first", seen)
        H.ok("nothing_stops_after_a_while", seen and stopped, state(u))
        H.ok("nothing_log_says_so", any("Found no" in str(x) for x in lines(u, 20)), lines(u, 8))
        again = await until(lambda: state(u) == "Searching", 60)
        H.ok("nothing_no_new_search_at_once", not again, state(u))
        home = await until(lambda: camp().is_inside(pos(u)), 120)
        H.ok("nothing_waits_in_the_zone", home, "%.0f m from the fire" % (d2(pos(u), base) / 100.0))
    finally:
        speed(1)
        settings.set_editor_property("search_give_up_seconds", before)


async def body():
    only = os.environ.get("NOMADS_CASES", "")  # e.g. "remembered,stockpile_first"; empty = all
    for case in (explore, remembered, zone_first, stockpile_first, nothing):
        if only and case.__name__ not in only.split(","):
            continue
        try:
            await case()
        except Exception as e:  # one broken case must not hide the others
            import traceback
            H.R["errors"].append("%s: %r | %s" % (case.__name__, e, traceback.format_exc()[-400:]))


H.start(body, os.environ["NOMADS_RESULT"])
