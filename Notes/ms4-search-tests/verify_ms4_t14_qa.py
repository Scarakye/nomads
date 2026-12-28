# QA, MS4 T12-T14: a build job with no rock or wood in the campsite, undiscovered ground, player orders on top.
# User's words: "only if there is no rock and wood within the campsite, and they do not know where rock and wood exists in fog
# of war. First they must move there to explore and discover the resources, then they can gather and use them.
# Build orders from the player have player order priority, so they override nomads' own decisions."
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-search-tests/run_qa.ps1 verify_ms4_t14_qa -Level /Game/Maps/Lvl_Gym -TimeoutSec 900
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
sys.path.insert(0, HERE + "/../qa-harness")
sys.path.insert(0, HERE + "/../ms2-behaviour-tests")
import ms2_common as M
from ms2_common import ue, H, RT, pos, d2, state, lines, ground, near, place, res, until

ZONE = 1500.0
UNSEEN = 4000.0
MATERIAL = (RT.ROCK, RT.WOOD)
C = M.C


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def memory(u): return u.get_component_by_class(ue.NomadsMemoryComponent)
def material(): return [r for t in MATERIAL for r in res(t) if not r.is_depleted()]
def missing(s): return [s.get_missing(t) for t in MATERIAL]


async def scene(case, far=True):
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
    base = spot["base"]
    if far:  # nothing of rock or wood in or near the campsite; the rest of the map keeps its material
        for r in material():
            if d2(pos(r), base) <= UNSEEN:
                r.destroy_actor()
    left = {t.name: sum(1 for r in res(t) if not r.is_depleted()) for t in MATERIAL}
    H.R["numbers"][case + "_material_left_on_the_map"] = left
    H.ok(case + "_map_still_has_rock_and_wood_to_find", all(left.values()), left)  # else a fire cannot be finished: a setup limit, not the game
    for u in C["U"]:
        u.set_editor_property("gather_seconds_per_unit", 10.0)
        memory(u).forget_everything()
    u = C["U"][0]
    for deg in (0, 60, 120, 180, 240, 300):  # a teleport can miss on ground the nav mesh doesn't hold
        try:
            place(u, ground(near(base, 300, deg)) or spot["spots"][3]); break
        except RuntimeError:
            continue
    return spot, base, u


def start_build(case, base, builders):
    site = ue.NomadsSite.designate(C["w"], ue.NomadsSiteKind.CAMPFIRE, base)
    ok = bool(site) and all(site.add_nomad(b, True) for b in builders)
    H.ok(case + "_site_and_builders", ok)
    for b in builders:
        b.set_held_still(False)
    return site


async def exploring_then_building():
    """Expected: the nomad explores, discovers, THEN gathers what it discovered, builds, goes home. 16x also."""
    spot, base, u = await scene("a")
    right_before = [memory(u).remembers(r) for r in material()]
    H.ok("a_knows_no_rock_or_wood_at_start", not any(right_before), sum(right_before))
    inzone = [r for r in material() if d2(pos(r), base) <= ZONE]
    H.ok("a_none_inside_the_campsite", not inzone, len(inzone))
    site = start_build("a", base, [u])
    states, goals, unknown, first_gather = [], [], [], [None]

    def watch():
        s = state(u)
        if not states or states[-1] != s:
            states.append(s)
        t = u.get_gather_target()
        if s == "Gathering" and t:
            if first_gather[0] is None:
                first_gather[0] = "Searching" in states
            if t not in goals:
                goals.append(t)
                if not memory(u).remembers(t):
                    unknown.append(t.get_name())
        return site.is_finished()

    speed(16)
    done = await until(watch, 900)
    speed(1)
    H.ok("a_searches_before_it_gathers", first_gather[0] is True, states[:12])
    H.ok("a_gathers_only_what_it_discovered", not unknown and bool(goals), unknown)
    H.ok("a_gathered_outside_the_campsite", bool(goals) and all(d2(pos(t), base) > ZONE for t in goals if t))
    H.ok("a_fire_finished", done, missing(site))
    H.R["numbers"]["a"] = {"states": states[:40], "log": lines(u, 20)}
    back = await until(lambda: camp().is_inside(pos(u)), 300)
    H.ok("a_walks_back_into_the_zone", back)


async def move_order_mid_search():
    """A player's move order halfway through a search wins: it goes there, is not turned back, and (question) what then."""
    spot, base, u = await scene("b")
    site = start_build("b", base, [u])
    speed(4)
    seen = await until(lambda: state(u) == "Searching", 60)
    H.ok("b_searching_before_the_order", seen)
    await H.sleep(2.0)
    target = ground(near(base, 700, 180))
    u.move_to_location(target)
    await until(lambda: state(u) != "Searching", 5)
    H.ok("b_order_stops_the_search", state(u) != "Searching", state(u))
    arrived = await until(lambda: d2(pos(u), target) < 200, 90)
    speed(1)
    H.ok("b_order_is_not_turned_back_halfway", arrived, [state(u), lines(u, 4)])
    H.R["numbers"]["b_after_order"] = {"state": state(u), "log": lines(u, 8)}


async def resource_removed_mid_search():
    """The thing it walks to is removed (used up by someone else): it carries on and still builds."""
    spot, base, u = await scene("c")
    site = start_build("c", base, [u])
    speed(8)
    gathering = await until(lambda: state(u) == "Gathering" and u.get_gather_target(), 400)
    H.ok("c_reached_a_find", bool(gathering))
    t = u.get_gather_target()
    if t:
        t.destroy_actor()
    done = await until(lambda: site.is_finished(), 900)
    speed(1)
    H.ok("c_still_finishes_the_fire", done, [missing(site), state(u), lines(u, 4)])


async def crowd_and_pause():
    """All 12 are builders at once: none goes for the undiscovered. Pause and resume during the search."""
    spot, base, u = await scene("d")
    site = start_build("d", base, list(C["U"]))
    H.ok("d_site_took_the_whole_tribe_or_its_maximum", site.get_nomad_count() >= 1, site.get_nomad_count())
    unknown = []

    def watch():
        for n in C["U"]:
            t = n.get_gather_target()
            if state(n) == "Gathering" and t and not memory(n).remembers(t):
                unknown.append((n.get_name(), t.get_name()))
        return False

    speed(4)
    await until(watch, 60)
    searching = [n for n in C["U"] if state(n) == "Searching"]
    H.ok("d_someone_is_searching", bool(searching), [state(n) for n in C["U"]])
    ue.GameplayStatics.set_game_paused(C["w"], True)
    before = [pos(n) for n in searching]
    await H.sleep(2.0)
    after = [pos(n) for n in searching]
    H.ok("d_paused_search_stands_still", all(d2(a, b) < 5 for a, b in zip(before, after)))
    ue.GameplayStatics.set_game_paused(C["w"], False)
    await until(watch, 120)
    speed(1)
    H.ok("d_nobody_went_for_the_undiscovered", not unknown, unknown[:5])
    H.R["numbers"]["d_states"] = [state(n) for n in C["U"]]


async def night():
    """Not asked for: what a build job does at night. Recorded, not judged."""
    spot, base, u = await scene("e")
    C["sky"].set_hour(23.5)
    start_build("e", base, [u])
    speed(4)
    await H.sleep(20.0)
    speed(1)
    H.R["numbers"]["night_build_state"] = {"state": state(u), "log": lines(u, 8)}
    H.ok("e_night_recorded", True)


async def body():
    for case in (exploring_then_building, move_order_mid_search, resource_removed_mid_search, crowd_and_pause, night):
        try:
            await case()
        except Exception as e:
            import traceback
            H.R["errors"].append("%s: %r | %s" % (case.__name__, e, traceback.format_exc()[-400:]))
        finally:
            try:
                speed(1)
                ue.GameplayStatics.set_game_paused(C["w"], False)
            except Exception:
                pass


H.start(body, os.environ["NOMADS_RESULT"])
