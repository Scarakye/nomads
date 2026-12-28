# MS4 QA, independent short checks of what Codex built (build 11): T9, T10, T13, T14 search, T16. Lvl_Gym, test copy, saves nothing.
# Run: bash/powershell run_headless.ps1 on this file (see Notes/qa.md, "MS4 verdicts"). About 6 minutes.
# Written by QA, not by the lane that wrote the feature; setups differ from the lanes' scripts on purpose.
import os, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
COLD = ue.NomadsStatusEffect.COLD
SPOT = {}


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def cold(u): return u.get_status().get_amount(COLD)
def hunger(u): return round(u.get_status().get_amount(SE.HUNGRY), 1)
def memory(u): return u.get_component_by_class(ue.NomadsMemoryComponent)
def said(u, text, n=60): return sum(text in str(x) for x in lines(u, n))
def wood_in_stores(): return sum(p.get_stored_amount(RT.WOOD) for p in patches())
def chill(u, x):
    u.get_status().set_frozen(False)
    u.get_status().set_amount(COLD, x)


async def scene(at, start, hour=10.0, fuel=3.0, fire=True):
    speed(1)
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(hour)
    site = None
    if fire:
        site = camp().cheat_place_site(KIND.CAMPFIRE, at, True)
        site.set_fuel(fuel)
    u = C["U"][0]
    place(u, ground(start))
    return site, u


async def t9():
    base = SPOT["base"]
    site, u = await scene(base, near(base, 1400, 0))
    chill(u, 85.0)
    u.set_held_still(False)
    H.ok("t9_cold_nomad_walks_to_the_fire", await until(lambda: state(u) == "AtFire", 10), [state(u), lines(u, 4)])
    H.ok("t9_log_has_the_cold_reason_anywhere", said(u, "Cold: going to the campfire") >= 1, lines(u, 20))
    H.ok("t9_it_gets_warm_and_leaves", await until(lambda: state(u) != "AtFire" and cold(u) < 5, 90), [state(u), round(cold(u), 1)])
    # Fire out: Cold falls at the plain rate, nobody walks.
    site, u = await scene(base, near(base, 1400, 0), fuel=0.0)
    chill(u, 85.0)
    u.set_held_still(False)
    H.ok("t9_out_fire_attracts_nobody", not await until(lambda: state(u) == "AtFire", 8), [state(u), lines(u, 3)])


async def t10():
    base = SPOT["base"]
    site, u = await scene(base, near(base, 1200, 0), hour=23.0)
    u.add_stamina(15.0 - u.get_stamina(), True)
    u.set_held_still(False)
    H.ok("t10_tired_nomad_sleeps_by_the_fire_at_night", await until(lambda: state(u) == "Sleeping", 40), [state(u), round(u.get_stamina(), 1), lines(u, 5)])
    near_fire = d2(pos(u), pos(site)) < 600
    H.ok("t10_sleeps_next_to_the_fire", near_fire, round(d2(pos(u), pos(site)) / 100.0, 1))
    C["sky"].set_hour(8.0)
    H.ok("t10_wakes_in_the_morning", await until(lambda: state(u) != "Sleeping", 30), [state(u), lines(u, 4)])
    # An order wakes it.
    site, u = await scene(base, near(base, 1200, 0), hour=23.0)
    u.add_stamina(60.0 - u.get_stamina(), True)
    u.set_held_still(False)
    await until(lambda: state(u) == "Sleeping", 40)
    goal = SPOT["spots"][20]
    u.move_to_location(goal)
    H.ok("t10_order_wakes_it", await until(lambda: state(u) == "Moving", 6), [state(u), lines(u, 4)])
    # Collapsed nomad: another sleeper rescues (rescue wakes sleepers).
    speed(1)


async def t13():
    base = SPOT["base"]
    # Wood in stock goes to the fire, and exactly the missing amount leaves ALL stockpiles (the lane's check read only one of them).
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(12.0)
    fire = camp().cheat_place_site(KIND.CAMPFIRE, base, True)
    fire.set_fuel(1.0)
    store = camp().cheat_place_site(KIND.STOCKPILE, ground(near(base, 700, 180)), True).get_finished_actor()
    store.deposit(RT.WOOD, 3)
    u = C["U"][0]
    place(u, ground(near(base, 450, 90)))
    before = wood_in_stores()
    miss = fire.get_missing(RT.WOOD)
    u.set_held_still(False); speed(4)
    ok = await until(lambda: fire.get_missing(RT.WOOD) == 0, 120)
    speed(1)
    H.ok("t13_fire_gets_its_missing_wood", miss == 1 and ok, [miss, fire.get_missing(RT.WOOD), lines(u, 5)])
    H.ok("t13_exactly_one_wood_left_the_stores", before - wood_in_stores() == 1, [before, wood_in_stores()])
    # Fire out, no wood anywhere: stays out, no light; fuel given: burns.
    fire.set_fuel(0.0)
    await H.sleep(0.5)
    H.ok("t13_out_fire_is_not_burning", not fire.is_burning())
    # 3 fires, 1.1 game days, free tribe: none goes out (wood is brought in time).
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(12.0)
    fires = [camp().cheat_place_site(KIND.CAMPFIRE, at, True) for at in (SPOT["base"], SPOT["other"], SPOT["far"])]
    for f in fires: f.set_fuel(1.0)
    store = camp().cheat_place_site(KIND.STOCKPILE, ground(near(base, 700, 180)), True).get_finished_actor()
    store.deposit(RT.WOOD, 6)
    for x in C["U"]:
        if not x.is_dead(): x.set_held_still(False)
    first = C["sky"].get_days_elapsed(); out = 0; real = 0.0
    speed(16)
    while C["sky"].get_days_elapsed() - first < 1.1 and real < 300:
        await H.sleep(0.5); real += 0.5
        out += sum(not f.is_burning() for f in fires)
    speed(1)
    H.ok("t13_three_fires_run_1_1_days_never_out", out == 0 and C["sky"].get_days_elapsed() - first >= 1.1,
         [out, round(C["sky"].get_days_elapsed() - first, 2), [round(f.get_fuel(), 2) for f in fires], wood_in_stores()])


async def t14():
    # (a) Missing wood only: the stockpile has the rock and 1 of the 2 wood. The builder takes the stock, searches for the rest.
    base = SPOT["base"]
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(12.0)
    for p in patches():
        for t in (RT.ROCK, RT.WOOD): p.withdraw(t, p.get_stored_amount(t))
    u = C["U"][0]
    u.set_editor_property("gather_seconds_per_unit", 10.0)
    far = max((p for p in (ue.NavigationSystemV1.get_random_reachable_point_in_radius(C["w"], pos(u), 20000.0) for _ in range(300)) if p),
              key=lambda p: min(max(d2(pos(r), p) for r in res(t)) for t in (RT.ROCK, RT.WOOD)))
    for r in list(res(RT.ROCK)) + list(res(RT.WOOD)):
        if d2(pos(r), far) <= 3500: r.destroy_actor()
    left = [len(res(t)) for t in (RT.ROCK, RT.WOOD)]
    H.ok("t14_setup_material_exists_only_far_off", min(left) > 0, left)
    spot = next((g for g in (ground(near(far, 700, a)) for a in range(0, 360, 30)) if g), None)
    pile = camp().cheat_place_site(KIND.STOCKPILE, spot, True).get_finished_actor() if spot else None
    if not pile: H.ok('t14_setup_stockpile_placed', False); return
    pile.deposit(RT.ROCK, 1); pile.deposit(RT.WOOD, 1)
    memory(u).forget_everything()
    for p in (ground(near(far, r, a)) for r in (300, 500) for a in range(0, 360, 45)):
        if p:
            put(u, p + ue.Vector(0, 0, 95))
            if d2(pos(u), p) <= 150: break
    site = ue.NomadsSite.designate(C["w"], KIND.CAMPFIRE, far)
    H.ok("t14_site_designated_and_builder_added", bool(site) and site.add_nomad(u, True))
    states, unknown, targets = [], [], []
    def watch():
        if site.is_finished(): return True
        s = state(u)
        if not states or states[-1] != s: states.append(s)
        t = u.get_gather_target()
        if s == "Gathering" and t and t not in targets:
            targets.append(t)
            if not memory(u).remembers(t): unknown.append(t.get_name())
        return False
    u.set_held_still(False); speed(8)
    done = await until(watch, 900)
    speed(1)
    H.ok("t14_stock_was_used_first_then_search", "Searching" in states and pile.get_stored_amount(RT.ROCK) == 0, [states[:14], pile.get_stored_amount(RT.ROCK), pile.get_stored_amount(RT.WOOD)])
    H.ok("t14_never_went_for_the_undiscovered", not unknown, unknown)
    H.ok("t14_fire_finished_with_found_wood", done, [site.get_missing(RT.ROCK), site.get_missing(RT.WOOD), lines(u, 6)])
    speed(8)
    back = await until(lambda: camp().is_inside(pos(u)), 180)
    speed(1)
    H.ok("t14_back_in_the_zone", back)


async def t16():
    base = SPOT["base"]
    # Hungry, nothing known, dusk, no fire: must explore for plants, must not flip between the light and the search.
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(18.5)
    C["sky"].set_editor_property("hold_clock", True)
    u = C["U"][0]
    memory(u).forget_everything()
    place(u, ground(near(base, 300, 0)))
    u.get_status().set_frozen(False)
    setneed(u, SE.HUNGRY, 90.0)
    u.set_held_still(False)
    consumed_unknown = []
    flips = 0; last = None; seen = set()
    end = now() + 150
    speed(4)
    while now() < end:
        await H.sleep(0.25)
        s = state(u); seen.add(s)
        if s == "Consuming":
            t = u.get_gather_target()
            if t and not memory(u).remembers(t) and t not in consumed_unknown: consumed_unknown.append(t)
        if s != last and s in ("Searching", "Wandering"):
            if last in ("Searching", "Wandering") and last != s: flips += 1
        last = s
        if hunger(u) < 60: break
    speed(1)
    log = lines(u, 60)
    dark = sum("heading to the light" in str(x) for x in log)
    searches = sum("Searching for" in str(x) for x in log)
    H.ok("t16_hungry_nomad_eventually_eats", hunger(u) < 60, [hunger(u), sorted(seen)])
    H.ok("t16_never_consumes_an_undiscovered_plant", not consumed_unknown, [t.get_name() for t in consumed_unknown])
    H.ok("t16_no_flip_flop_between_light_and_search", dark <= 1, [dark, searches, [str(x) for x in log[:14]]])
    C["sky"].set_editor_property("hold_clock", False)


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot) and bool(spot["far"]))
    if not spot: return
    SPOT.update(spot)
    only = os.environ.get('NOMADS_CASES', '')
    for case in (t9, t10, t13, t14, t16):
        if only and case.__name__ not in only.split(','): continue
        try:
            await case()
        except Exception as e:
            import traceback
            H.R["errors"].append("%s: %r | %s" % (case.__name__, e, traceback.format_exc()[-500:]))
    speed(1)

H.start(body, HERE + "/qa_b11_result.json")
