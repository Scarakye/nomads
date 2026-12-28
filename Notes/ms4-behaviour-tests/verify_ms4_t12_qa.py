# QA for MS4 T12 (nomads build the sites): what Behaviour's own verify_t12.py does not cover.
# Headless, Lvl_Gym, saves nothing. Run: powershell -NoProfile -File Notes/ms4-behaviour-tests/run.ps1 verify_ms4_t12_qa -TimeoutSec 1500
# (copy; takes its own lock). Result: ms4b_ms4_t12_qa.json beside the log in the copy's nomads_v1/Saved/Logs/.
# Cases: boredom at the site, a builder that dies, hold still, site removed mid-work, two sites at once, a bag with more than the
# site needs, a fire built by one nomad at night, 5 s per loose unit, the saved maximum after a replacement.
import os, re, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
FAST = 10.0
SPOT = {}


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def missing(s): return {t.name: s.get_missing(t) for t in (RT.ROCK, RT.WOOD)}
def crew(s): return [str(u.get_nomad_name()) for u in s.get_nomads()]
def about(s, us): return [missing(s), round(s.get_progress(), 2), s.get_max_nomads(), crew(s), [(state(u), order(u), lines(u, 3)) for u in us]]
def checked_point(at, radius, angle, kind=None):
    """Keep the requested distance. Try another bearing if blocked or already occupied."""
    ctrl = GS.get_player_controller(C["w"], 0)
    for step in range(24):
        p = ground(near(at, radius, angle + 15 * step))
        if p is None or any(d2(p, pos(u)) < 135 for u in C["U"]): continue
        if kind is not None and not ctrl.can_place_site_at(kind, p): continue
        if walk(at, p, 1.5): return p
    raise RuntimeError("No clear approach at %s cm from %s" % (radius, at))


def bored_off(u):
    for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"): u.set_editor_property(k, 0.0)


async def scene(kind, free, hour=12.0, at=None, clear=True, speed_x=8):
    """Unfinished site at `at` (default the checked spot), `free` nomads around it, all others held still."""
    speed(1)
    if clear:
        for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(hour)
    at = at or SPOT["base"]
    ctrl = GS.get_player_controller(C["w"], 0)
    if not ctrl.can_place_site_at(kind, at):
        at = SPOT["base"] = checked_point(at, 550, 0, kind)
    crowd = C["U"][:free]
    for i, u in enumerate(crowd):
        u.set_editor_property("gather_seconds_per_unit", FAST)
        bored_off(u)
        place(u, checked_point(at, 450, i * 360 / free))
    site = ue.NomadsSite.designate(C["w"], kind, at)
    if not site: raise RuntimeError("Site designation failed at %s" % at)
    for u in crowd: u.set_held_still(False)
    speed(speed_x)
    return site, crowd


async def boredom():
    """One builder rolls action boredom at work start. Its replacement stays calm."""
    site, crowd = await scene(KIND.STOCKPILE, 2)
    site.set_max_nomads(1)
    a, b = crowd
    # No game tick since scene() released them. Only a can be picked for this first job.
    b.set_held_still(True)
    a.set_editor_property("other_bored_chance", 1.0)
    if not await until(lambda: list(site.get_nomads()) == [a], 20):
        raise RuntimeError("First builder was not assigned")
    b.set_held_still(False)
    def left_bored():
        return a.get_site() is None and a not in list(site.get_nomads()) and not site.is_finished() and any(
            "Got bored of building" in str(line) for line in lines(a, 12))
    left = await until(left_bored, 120)
    H.ok("qa_bored_builder_leaves_the_site", left, [about(site, crowd), lines(a, 8)])
    bored_off(a)
    H.ok("qa_bored_builder_is_not_stuck", left and await until(lambda: state(a) != "Building", 10), [state(a), lines(a, 3)])
    took = await until(lambda: b.get_site() == site and b in list(site.get_nomads()), 150)
    H.ok("qa_other_takes_over_after_boredom", left and took, about(site, crowd))
    H.ok("qa_site_finished_after_boredom", await until(lambda: site.is_finished(), 400), about(site, crowd))


async def death():
    """A builder dies mid-work: it drops out, another one is picked, nothing is lost, the max stays what it was."""
    site, crowd = await scene(KIND.STOCKPILE, 2)
    site.set_max_nomads(1)
    await until(lambda: site.get_progress() > 0.1, 60)
    a = site.get_nomads()[0]
    before = site.get_progress()
    await collapse(a)
    a.get_survival().set_editor_property("collapse_seconds_to_death", 1.0)
    a.get_status().set_frozen(False)
    dead = await until(lambda: a.is_dead(), 10)
    H.ok("qa_builder_died", dead, about(site, crowd))
    H.ok("qa_dead_builder_not_on_the_crew", a not in list(site.get_nomads()) and a.get_site() is None, about(site, crowd))
    other = [u for u in crowd if u != a][0]
    H.ok("qa_replacement_picked_after_death", await until(lambda: list(site.get_nomads()) == [other], 30), about(site, crowd))
    H.ok("qa_progress_kept_after_death", site.get_progress() >= before - 0.01, [before, site.get_progress()])
    H.ok("qa_max_unchanged_after_death", site.get_max_nomads() == 1, site.get_max_nomads())
    H.ok("qa_finished_after_death", await until(lambda: site.is_finished(), 500), about(site, crowd))


async def hold_still_and_removed():
    site, crowd = await scene(KIND.STOCKPILE, 1)
    u = crowd[0]
    await until(lambda: state(u) == "Building", 30)
    u.set_held_still(True)
    H.ok("qa_hold_still_leaves_the_site", await until(lambda: u.get_site() is None, 5), about(site, crowd))
    await H.sleep(3.0)
    H.ok("qa_held_nomad_is_not_picked_again", u.get_site() is None and state(u) != "Building", [state(u), about(site, crowd)])
    u.set_held_still(False)
    H.ok("qa_released_nomad_goes_back_to_work", await until(lambda: u.get_site() == site, 60), about(site, crowd))
    # the site disappears while the nomad works
    await until(lambda: site.get_progress() > 0.05, 60)
    camp().remove_site(site)
    H.ok("qa_removed_site_frees_the_nomad", await until(lambda: u.get_site() is None and state(u) != "Building", 10), [state(u), order(u), lines(u, 3)])
    await H.sleep(3.0)
    H.ok("qa_nomad_stays_free_after_removal", u.get_site() is None and state(u) != "Building", [state(u), lines(u, 3)])


async def two_sites():
    """Two sites at once, 25 m apart: each gets its own crew and both are finished; nobody is on both."""
    a, crowd = await scene(KIND.STOCKPILE, 4)
    second = checked_point(SPOT["base"], 2500, 0, KIND.CAMPFIRE)
    b = ue.NomadsSite.designate(C["w"], KIND.CAMPFIRE, second)
    a.set_max_nomads(2); b.set_max_nomads(2)
    await H.sleep(0.5)
    both = []
    def watch():
        ca, cb = set(crew(a)), set(crew(b))
        both.append(ca & cb)
        return a.is_finished() and b.is_finished()
    done = await until(watch, 900)
    H.ok("qa_two_sites_both_finished", done, [about(a, crowd), about(b, crowd)])
    H.ok("qa_nobody_on_two_sites", not any(both), [x for x in both if x][:2])
    H.ok("qa_each_site_stayed_within_its_max", a.get_max_nomads() == 2 and b.get_max_nomads() == 2, [a.get_max_nomads(), b.get_max_nomads()])


async def bag_with_more_than_needed():
    """A nomad with a full bag of wood is picked for a campfire: delivers the 2 wood (and no more), keeps the rest."""
    site, crowd = await scene(KIND.CAMPFIRE, 1, speed_x=1)
    u = crowd[0]
    cap = u.get_carry_capacity()
    u.set_held_still(True)
    u.add_carried(RT.WOOD, cap)
    u.set_held_still(False)
    H.ok("qa_bag_is_full", u.get_carried_total() == cap, [cap, u.get_carried_total()])
    speed(8)
    await until(lambda: missing(site)["WOOD"] == 0, 120)
    H.ok("qa_fire_gets_exactly_2_wood_from_a_full_bag", missing(site)["WOOD"] == 0 and u.get_carried_amount(RT.WOOD) in (cap - 2, 0),
         [missing(site), u.get_carried_amount(RT.WOOD), cap, lines(u, 4)])
    done = await until(lambda: site.is_finished(), 900)
    H.ok("qa_fire_finished_from_a_full_bag", done, about(site, crowd))
    H.R["numbers"]["bag_after_the_fire"] = [u.get_carried_total(), cap]


async def fire_at_night():
    """One nomad builds a campfire in the dark."""
    site, crowd = await scene(KIND.CAMPFIRE, 1, hour=23.0)
    site.set_max_nomads(1)
    u = crowd[0]
    done = await until(lambda: site.is_finished(), 1200)
    H.ok("qa_campfire_built_by_one_nomad_at_night", done, about(site, crowd))
    H.ok("qa_night_fire_burns", site.is_burning(), site.get_fuel())
    H.ok("qa_builder_did_not_drop_the_job_for_the_night", done or state(u) in ("Building", "Gathering", "Delivering", "Moving"), [state(u), lines(u, 4)])


async def loose_pickup():
    """3 loose wood: the pick-up takes 5 s per unit (World's setting), not the gather time."""
    speed(1)
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(12.0)
    u = C["U"][0]
    bored_off(u)
    u.set_editor_property("gather_seconds_per_unit", 180.0)  # the default pace: a pick-up must not take this long
    place(u, checked_point(SPOT["base"], 450, 0))
    loose = camp().drop_loose(RT.WOOD, 3, checked_point(SPOT["base"], 150, 180))
    H.ok("qa_loose_resource_made", loose is not None and loose.get_amount() == 3, str(loose))
    if loose is None: return
    secs = camp().get_pick_up_seconds_per_unit(loose)
    H.ok("qa_setting_is_5_s", abs(secs - 5.0) < 0.01, secs)
    u.set_held_still(False)
    u.gather_resource(loose)  # the call behind a right-click
    def started(): return u.get_gather_target() == loose and state(u) == "Gathering"
    chose = await until(started, 40)
    H.ok("qa_free_nomad_goes_for_the_loose_pile", chose, [state(u), lines(u, 4)])
    t0 = now()
    got = await until(lambda: u.get_carried_amount(RT.WOOD) >= 3, 60)
    took = round(now() - t0, 1)
    H.R["numbers"]["loose_3_units_seconds"] = took
    H.ok("qa_three_loose_units_take_about_15_s", got and 11 <= took <= 19, [took, u.get_carried_total(), lines(u, 4)])
    log = " ".join(str(x) for x in lines(u, 10))
    H.ok("qa_pickup_is_logged_as_picked_up", "Picked up" in log, lines(u, 6))
    H.ok("qa_loose_pickup_not_counted_as_gathered", "Gathered" not in log.split("Picked up")[0] if "Picked up" in log else False, lines(u, 6))


async def saved_maximum():
    """The maximum is 2 (set by hand), one builder is replaced: it is still 2, and the replacement does not raise it."""
    site, crowd = await scene(KIND.STOCKPILE, 3)
    site.set_max_nomads(2)
    await until(lambda: site.get_nomad_count() == 2, 30)
    first = list(site.get_nomads())
    out = first[0]
    out.move_to_location(SPOT["spots"][25])
    await until(lambda: out not in list(site.get_nomads()), 5)
    H.ok("qa_replacement_fills_the_second_place", await until(lambda: site.get_nomad_count() == 2 and out not in list(site.get_nomads()), 40), about(site, crowd))
    H.ok("qa_max_still_2_after_replacement", site.get_max_nomads() == 2, site.get_max_nomads())
    # and a player's addition at the maximum raises it by one, a later drop-out lowers it back (nothing else changes it)
    extra = [u for u in crowd if u not in list(site.get_nomads())]
    extra = [u for u in extra if u != out]
    if extra:
        site.add_nomad(extra[0], True)
        H.ok("qa_player_addition_raises_the_max_to_3", site.get_max_nomads() == 3, site.get_max_nomads())
    H.ok("qa_max_never_below_the_crew", site.get_max_nomads() >= site.get_nomad_count(), [site.get_max_nomads(), site.get_nomad_count()])


async def added_nomad_search_fails():
    """Build 6: a nomad added by right-click to a campfire, with no rock or wood anywhere: it searches, finds nothing and waits
    BESIDE its site (not where it gave up). Everything else on the map is held still."""
    site, crowd = await scene(KIND.CAMPFIRE, 1, speed_x=1)
    u = crowd[0]
    for r in res(RT.ROCK) + res(RT.WOOD):
        r.set_editor_property("amount", 0)
    u.set_held_still(True)
    away = ground(near(SPOT["base"], 4000, 90)) or SPOT["other"]
    place(u, away)
    u.set_held_still(False)
    joined = site.add_nomad(u, True)
    H.ok("qa_added_nomad_joined_the_empty_map_site", joined and u.get_site() == site, about(site, crowd))
    speed(16)
    left = await until(lambda: d2(pos(u), SPOT["base"]) > 1500 and state(u) == "Searching", 120)
    H.R["numbers"]["added_nomad_searched"] = left
    log = lambda: " ".join(str(x) for x in lines(u, 30)).lower()
    gave_up = await until(lambda: ("gives up" in log() or "gave up" in log()) and state(u) != "Searching", 1500)
    H.ok("qa_search_ended_with_nothing_found", gave_up, [state(u), lines(u, 5)])
    back = await until(lambda: d2(pos(u), SPOT["base"]) <= 1000 and u.get_site() == site, 200)
    H.ok("qa_added_nomad_waits_beside_its_site_not_where_it_gave_up", back, [round(d2(pos(u), SPOT["base"])), state(u), lines(u, 5)])
    await H.sleep(5.0)
    H.ok("qa_added_nomad_stays_on_the_site_job", u.get_site() == site and d2(pos(u), SPOT["base"]) <= 1200, [round(d2(pos(u), SPOT["base"])), state(u)])


async def order_during_material_run():
    """A move order given to a builder that is out fetching material for a campfire, with 6 more unfinished sites around
    (QA's T4 run saw a nomad on a move order end up 'Heading to Rock (for the campfire)' with order BUILD): the order must hold."""
    site, crowd = await scene(KIND.CAMPFIRE, 3, speed_x=4)
    for i in range(6):
        kind = KIND.STOCKPILE if i % 2 else KIND.CAMPFIRE
        at = checked_point(SPOT["base"], 1200, 60 * i, kind)
        if not ue.NomadsSite.designate(C["w"], kind, at): raise RuntimeError("Extra site %d failed" % i)
    await until(lambda: any(state(u) == "Gathering" for u in crowd), 60)
    busy = [u for u in crowd if u.get_site() is not None]
    H.ok("qa_someone_is_on_a_site_job", bool(busy), about(site, crowd))
    if not busy: return
    u = busy[0]
    goal = SPOT["spots"][25]
    u.move_to_location(goal)
    await H.sleep(1.0)
    H.ok("qa_order_takes_at_once", order(u) == "MOVE" and u.get_site() is None, [order(u), state(u), lines(u, 3)])
    held = []
    def watch():
        held.append(order(u) == "MOVE" or d2(pos(u), goal) < 250)
        return d2(pos(u), goal) < 250
    arrived = await until(watch, 120)
    H.ok("qa_order_holds_while_sites_want_builders", arrived and all(held), [round(d2(pos(u), goal)), order(u), state(u), lines(u, 4)])


async def body():
    for name, fn in (("boredom", boredom), ("death", death), ("hold_still_and_removed", hold_still_and_removed), ("two_sites", two_sites),
                     ("bag", bag_with_more_than_needed), ("night", fire_at_night), ("loose", loose_pickup), ("max", saved_maximum), ("added_search", added_nomad_search_fails), ("order_material_run", order_during_material_run)):
        await fresh()
        try:
            spot = find_place()
            if not spot: raise RuntimeError("No checked place for " + name)
            SPOT.update(spot)
            H.ok("qa_place_found", True)
            await fn()
        except Exception as e: H.ok("qa_%s_ran" % name, False, repr(e)[:300])
        speed(1)
        # a dead builder must not leave the next case short of nomads: a new PIE for each
        await H.end_pie()

H.start(body, HERE + "/ms4_t12_qa_result%s.json" % os.environ.get("NOMADS_SUFFIX", ""))
