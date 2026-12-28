# MS4 T9 (warming up at the campfire by day). Headless, Lvl_Gym, saves nothing. Run it with run.ps1. Needs the build with t9.patch in it.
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
def chill(u, x):
    u.get_status().set_frozen(False)  # frozen, Cold doesn't move
    u.get_status().set_amount(COLD, x)
def about(u, n=4): return [state(u), round(cold(u), 1), lines(u, n)]


async def scene(at, start, fuel=3.0):
    """One nomad at `start`, by day, with a finished campfire at `at`."""
    speed(1)
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(10.0)
    site = camp().cheat_place_site(KIND.CAMPFIRE, at, True)
    site.set_fuel(fuel)
    u = C["U"][0]
    place(u, ground(start))
    return site, u


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot))
    if not spot: return
    SPOT.update(spot)
    base = SPOT["base"]

    # Beside the fire Cold falls three times faster. Both nomads are held still, so nobody walks.
    site, u = await scene(base, near(base, 300, 0))
    far = C["U"][1]
    place(far, ground(near(base, 1000, 180)))
    for x in (u, far): chill(x, 90.0)
    await H.sleep(5)
    fell = [90.0 - cold(u), 90.0 - cold(far)]
    H.ok("t9_cold_falls_3x_faster_at_the_fire", fell[1] > 5 and 2.6 <= fell[0] / fell[1] <= 3.4, [round(f, 1) for f in fell])

    # A cold nomad goes, gets warm, and goes back to its day.
    site, u = await scene(base, near(base, 1200, 0))
    chill(u, 90.0)
    u.set_held_still(False)
    H.ok("t9_cold_nomad_goes_to_the_fire", await until(lambda: state(u) == "AtFire", 5), about(u))
    H.ok("t9_it_sits_there_while_cold", await until(lambda: state(u) == "AtFire" and u.is_sitting_to_rest() and cold(u) > 1, 30), about(u))
    H.ok("t9_warm_again_back_to_the_day", await until(lambda: state(u) != "AtFire", 40) and cold(u) < 2, about(u))
    H.ok("t9_log_says_cold", any("Cold: going to the campfire" in str(x) for x in lines(u, 12)), lines(u, 12))

    # A little cold, or a fire that is out: no walk.
    site, u = await scene(base, near(base, 1200, 0))
    chill(u, 25.0)
    u.set_held_still(False)
    H.ok("t9_a_little_cold_is_no_reason", not await until(lambda: state(u) == "AtFire", 5), about(u))
    site.set_fuel(0.0)
    chill(u, 90.0)
    H.ok("t9_a_cold_fire_is_no_goal", not await until(lambda: state(u) == "AtFire", 5), about(u))

    # An order goes first.
    site, u = await scene(base, near(base, 1200, 0))
    goal = SPOT["spots"][20]
    chill(u, 100.0)
    u.set_held_still(False)
    u.move_to_location(goal)
    seen = []
    async def there():
        end = now() + 90
        while now() < end:
            seen.append(state(u))
            if d2(pos(u), goal) < 200: return True
            await H.sleep(0.1)
        return False
    H.ok("t9_order_goes_first", await there() and "AtFire" not in seen, [sorted(set(seen)), about(u)])

    # A fire inside a cold area beats the cold: else the nomad would sit there for good.
    areas = [a for a in ue.GameplayStatics.get_all_actors_of_class(C["w"], ue.NomadsStatusArea) if a.get_editor_property("effect") == COLD]
    H.ok("cold_area_found", bool(areas))
    if areas:
        at = ground(pos(areas[0]))
        site, u = await scene(at, near(at, 300, 0))
        chill(u, 80.0)
        await H.sleep(5)
        H.ok("t9_fire_beats_a_cold_area", cold(u) < 60, about(u))
        site.set_fuel(0.0)
        low = cold(u)
        await H.sleep(2)
        H.ok("t9_control_without_the_fire_it_builds", cold(u) > low, [round(low, 1), round(cold(u), 1)])
    speed(1)

H.start(body, HERE + "/t9_result.json")
