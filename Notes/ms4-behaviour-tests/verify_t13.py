# MS4 T13: the fire needs wood. Headless, Lvl_Gym, saves nothing. Run it with run.ps1 (set MS4_SOAK=1 only for a requested soak).
import os, re, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
SPOT = {}


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def about(us): return [(str(u.get_nomad_name()), state(u), u.get_hauled_text(), [str(x) for x in lines(u, 5)]) for u in us]
def said(us, text): return sum(text in str(x) for u in us for x in lines(u, 40))


def delivery_pair(spot):
    # Start with the build-8 player-legal pair, then try other orientations in this Gym.
    ctrl = GS.get_player_controller(C["w"], 0)
    for at in (ground(ue.Vector(-4515.646842, 544.075617, 10)), spot["base"], spot["other"]):
        if not at or not ctrl.can_place_site_at(KIND.CAMPFIRE, at): continue
        for angle in range(0, 360, 30):
            start, store = ground(near(at, 450, angle)), ground(near(at, 700, angle + 180))
            if start and store and ctrl.can_place_site_at(KIND.STOCKPILE, store) and walk(start, at) and walk(at, store):
                if at == spot["other"]: spot["other"] = spot["base"]
                spot.update(base=at, start=start, store=store)
                H.R["numbers"]["placement"] = [str(x) for x in (at, start, store)]
                return True
    return False


def stock():
    return {p.get_name(): p.get_stored_amount(RT.WOOD) for p in patches()}


async def scene(free, fires=1, hour=12.0):
    speed(1)
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(hour)
    crowd = C["U"][:free]
    for i, u in enumerate(crowd):
        place(u, SPOT["start"] if free == 1 else ground(near(SPOT["base"], 450, i * 360 / free)))
    sites = [camp().cheat_place_site(KIND.CAMPFIRE, at, True) for at in [SPOT["base"], SPOT["other"], SPOT["far"]][:fires]]
    for s in sites: s.set_fuel(2.0)  # full: nothing to bring yet
    return sites, crowd


async def details():
    # A nomad that carries wood brings the fire what it lacks, before any stockpile, and no more than that.
    (fire,), (u,) = await scene(1)
    store = camp().cheat_place_site(KIND.STOCKPILE, SPOT["store"], True).get_finished_actor()
    n = u.add_carried(RT.WOOD, 99)
    fire.set_fuel(1.0)
    H.ok("t13_lacks_one_wood_for_tomorrow", fire.get_missing(RT.WOOD) == 1, fire.get_missing(RT.WOOD))
    u.set_held_still(False); speed(4)
    H.ok("t13_carrier_feeds_the_fire", await until(lambda: fire.get_missing(RT.WOOD) == 0, 60), about([u]))
    H.ok("t13_fire_before_the_stockpile", store.get_stored_amount(RT.WOOD) == 0, store.get_stored_amount(RT.WOOD))
    H.ok("t13_takes_only_what_it_needs", u.get_carried_amount(RT.WOOD) == n - 1, [n, u.get_carried_amount(RT.WOOD)])

    # Wood in stock is fetched, not gathered.
    (fire,), (u,) = await scene(1)
    store = camp().cheat_place_site(KIND.STOCKPILE, SPOT["store"], True).get_finished_actor()
    # reset() only withdraws food and water. Remove any wood from the preceding delivery.
    for p in patches(): p.withdraw(RT.WOOD, p.get_stored_amount(RT.WOOD))
    store.deposit(RT.WOOD, 3)
    before = stock()
    source = store.get_name()
    fire.set_fuel(1.0)
    u.set_held_still(False); speed(4)
    fed = await until(lambda: fire.get_missing(RT.WOOD) == 0, 90)
    after = stock()
    H.R["numbers"]["fetch"] = dict(source=source, before=before, after=after)
    H.ok("t13_fetches_from_the_stockpile", fed and before.get(source) == 3 and sum(before.values()) == 3
         and after.get(source) == 2 and sum(after.values()) == 2, [H.R["numbers"]["fetch"], about([u])])

    # Out: no light. Somebody brings wood: it burns again.
    (fire,), (u,) = await scene(1, hour=23.0)
    H.ok("t13_burning_fire_gives_light", C["sky"].is_lit(SPOT["base"]))
    fire.set_fuel(0.0)
    await H.sleep(0.5)
    H.ok("t13_out_gives_no_light", not fire.is_burning() and not C["sky"].is_lit(SPOT["base"]))
    u.add_carried(RT.WOOD, 2)
    u.set_held_still(False); speed(4)
    H.ok("t13_burns_again_with_new_wood", await until(fire.is_burning, 60), about([u]))
    await H.sleep(0.5)
    H.ok("t13_light_is_back", C["sky"].is_lit(SPOT["base"]))


async def rules():
    # Added by MS4 Menu from T13's "Done when": burn rate, each fire for itself, rock to a marked fire.
    # One day of burning uses one day of fuel (= 1 wood), and each fire counts for itself. Nobody is free.
    (a, b), _ = await scene(0, 2)
    a.set_fuel(1.0); b.set_fuel(2.0)
    H.ok("t13_each_fire_counts_its_own_need", a.get_missing(RT.WOOD) == 1 and b.get_missing(RT.WOOD) == 0,
         [a.get_missing(RT.WOOD), b.get_missing(RT.WOOD)])
    first, fa, fb = C["sky"].get_days_elapsed(), a.get_fuel(), b.get_fuel()
    speed(16)
    await until(lambda: C["sky"].get_days_elapsed() - first >= 0.5, 700)  # timeouts count GAME seconds: 1 day = 1200
    speed(1)
    days = C["sky"].get_days_elapsed() - first
    used = [fa - a.get_fuel(), fb - b.get_fuel()]
    H.ok("t13_burns_one_wood_per_day", all(abs(x - days) < 0.05 for x in used), [days, used])
    # Without wood it goes out by itself, the other keeps burning.
    a.set_fuel(0.1); speed(16)
    went = await until(lambda: not a.is_burning(), 250)
    speed(1)
    H.ok("t13_goes_out_by_itself", went and b.is_burning(), [a.get_fuel(), b.get_fuel()])

    # Rock for a marked campfire goes there before the stockpile.
    _, (u,) = await scene(1, 0)
    store = camp().cheat_place_site(KIND.STOCKPILE, SPOT["store"], True).get_finished_actor()
    marked = camp().cheat_place_site(KIND.CAMPFIRE, SPOT["base"], False)
    need = marked.get_missing(RT.ROCK)
    u.add_carried(RT.ROCK, 99)
    u.set_held_still(False); speed(4)
    H.ok("t13_rock_goes_to_the_marked_fire", need > 0 and await until(lambda: marked.get_missing(RT.ROCK) == 0, 90)
         and store.get_stored_amount(RT.ROCK) == 0, [need, marked.get_missing(RT.ROCK), store.get_stored_amount(RT.ROCK), about([u])])
    speed(1)


async def three_days(fires):
    """Nobody is told anything. The whole tribe is free, without needs. Fires start with one day of wood."""
    sites, crowd = await scene(len(C["U"]), fires)
    for s in sites: s.set_fuel(1.0)
    for u in crowd: u.set_held_still(False)
    first = C["sky"].get_days_elapsed()
    out, samples, low = [0] * fires, 0, [9.0] * fires
    speed(16)
    real = 0
    while C["sky"].get_days_elapsed() - first < 3.0 and real < 420:
        await H.sleep(0.5); real += 0.5
        samples += 1
        for i, s in enumerate(sites):
            out[i] += not s.is_burning()
            low[i] = min(low[i], round(s.get_fuel(), 2))
    speed(1)
    days = round(C["sky"].get_days_elapsed() - first, 2)
    H.R["numbers"]["%d_fires" % fires] = dict(days=days, share_out=[round(o / samples, 3) for o in out], lowest_fuel=low, real_seconds=real)
    H.ok("t13_%d_fires_3_days_passed" % fires, days >= 3.0, days)
    H.ok("t13_%d_fires_never_out" % fires, not any(out), [out, samples, low, about(crowd[:4])])


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot) and bool(spot["far"]))
    if not spot: return
    if not delivery_pair(spot): raise RuntimeError("No legal campfire and stockpile pair")
    SPOT.update(spot)
    await details()
    await rules()
    if os.environ.get("MS4_SOAK") == "1":
        await three_days(1)
        await three_days(3)

H.start(body, HERE + "/t13_result.json")
