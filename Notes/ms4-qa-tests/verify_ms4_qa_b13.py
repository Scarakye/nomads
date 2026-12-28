# MS4 QA, build 13: independent short checks of what Codex's build 13 changed. Lvl_Gym, test copy, saves nothing. About 8 minutes.
#   T16 night search (hungry and thirsty), T9 all warm places taken, T10 sleeper not picked, T13 leftover wood (gathering, resting, eating),
#   move orders (group, new order halfway, unreachable goal). T7 and T12 are run by the other QA scripts.
# Written by QA, not by the lane that wrote the fixes. NOMADS_CASES=t16,t9,t10,t13,moves picks cases.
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
def memory(u): return u.get_component_by_class(ue.NomadsMemoryComponent)
def wood_in_stores(): return sum(p.get_stored_amount(RT.WOOD) for p in patches())
def cold(u): return u.get_status().get_amount(COLD)
def said(u, text, n=60): return sum(text in str(x) for x in lines(u, n))
def clear_sites():
    for s in list(camp().get_sites()): camp().remove_site(s)
def chill(u, x):
    u.get_status().set_frozen(False)
    u.get_status().set_amount(COLD, x)
def seated(u): return state(u) == "AtFire" and u.is_sitting_to_rest()
def fire_at(at, fuel=3.0):
    s = camp().cheat_place_site(KIND.CAMPFIRE, at, True)
    if not s: raise RuntimeError("no campfire at %s" % at)
    s.set_fuel(fuel)
    return s
def store_at(at):
    s = camp().cheat_place_site(KIND.STOCKPILE, at, True)
    if not s: raise RuntimeError("no stockpile at %s" % at)
    return s.get_finished_actor()
def calm(u):
    for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"): u.set_editor_property(k, 0.0)


async def scene(hour, hold=False):
    speed(1)
    clear_sites()
    C["sky"].set_editor_property("hold_clock", False)
    await reset()
    C["sky"].set_hour(hour)
    if hold: C["sky"].set_editor_property("hold_clock", True)
    for u in C["U"]: calm(u)


def dark_spot(origin, kind=None, lo=3000, hi=6500):
    """A reachable spot that is dark at night, 30 m or more from the origin; with `kind`: the nearest such resource is lo..hi cm away."""
    best = None
    for _ in range(600):
        p = ue.NavigationSystemV1.get_random_reachable_point_in_radius(C["w"], origin, 15000.0)
        if p and d2(p, origin) > 3000 and not C["sky"].is_lit(p) and ground(p):
            best = best or ground(p)
            if kind is None: return best
            m = min((d2(pos(r), p) for r in res(kind)), default=1e9)
            if lo <= m <= hi: return ground(p)
    return best


# ---------------- T16: night, hungry or thirsty, nothing remembered ----------------
async def t16():
    for name, eff, what in (("hungry", SE.HUNGRY, "Plants"), ("thirsty", SE.THIRSTY, "Water")):
        await scene(23.0, hold=True)
        u = C["U"][0]
        spot = dark_spot(pos(u), RT.PLANTS if name == "hungry" else RT.WATER)
        H.ok("t16_%s_dark_start_found" % name, bool(spot))
        if not spot: continue
        memory(u).forget_everything()
        place(u, spot)
        u.get_status().set_frozen(False)
        setneed(u, eff, 90.0)
        base_light = said(u, "heading to the light"); base_search = said(u, "Searching for")
        u.set_held_still(False)
        states = []; start = pos(u); far = 0.0; seen = set(); t0 = now()
        speed(4)
        while now() - t0 < 200:
            await H.sleep(0.25)
            s = state(u); seen.add(s)
            if not states or states[-1] != s: states.append(s)
            far = max(far, d2(pos(u), start))
            if round(u.get_status().get_amount(eff), 1) < 60: break
        speed(1)
        log = [str(x) for x in lines(u, 60)]
        # Lines are newest first. A "heading to the light" line newer than the meal/drink is correct (the need is met, it goes home).
        meal = next((i for i, x in enumerate(log) if " ate " in x or " drank " in x), len(log))
        light = sum("heading to the light" in x for x in log[meal:]); search = said(u, "Searching for") - base_search
        flips = sum(1 for a, b in zip(states, states[1:]) if a == "Searching" and b != "Searching")
        H.R["numbers"]["t16_" + name] = dict(light=light, search=search, flips=flips, far_m=round(far / 100, 1), states=states[:20], log=log[:10])
        H.ok("t16_%s_never_turns_back_to_the_light" % name, light == 0, [light, log[:8]])
        H.ok("t16_%s_one_search_not_a_restart_loop" % name, 1 <= search <= 2 and flips <= 2, [search, flips, states[:20]])
        H.ok("t16_%s_it_explores_away_from_the_start" % name, far > 1500, round(far / 100, 1))
        H.ok("t16_%s_need_met_by_what_it_finds" % name, round(u.get_status().get_amount(eff), 1) < 60, [round(u.get_status().get_amount(eff), 1), sorted(seen), log[:4]])
    # Control: a free nomad with no need, in the dark, with a burning fire 30 m away: it must still go to the light (the rule is alive).
    await scene(23.0, hold=True)
    u = C["U"][0]
    spot = dark_spot(pos(u))
    if spot:
        near_fire = None
        for a in range(0, 360, 30):
            p = ground(near(spot, 3000, a))
            if p and walk(spot, p, 1.5): near_fire = p; break
        if near_fire:
            memory(u).forget_everything()
            fire = fire_at(near_fire)
            place(u, spot)
            base = said(u, "heading to the light")
            u.set_held_still(False)
            speed(4)
            went = await until(lambda: d2(pos(u), pos(fire)) < 1500, 90)
            speed(1)
            H.ok("t16_control_free_nomad_in_the_dark_still_goes_to_the_light", went and (said(u, "heading to the light") - base + said(u, "going to the campfire")) >= 1, [round(d2(pos(u), pos(fire))), lines(u, 4)])
        else: H.ok("t16_control_setup", False, "no fire spot")
    else: H.ok("t16_control_setup", False, "no dark spot")
    C["sky"].set_editor_property("hold_clock", False)


# ---------------- T9: every warm place taken ----------------
async def t9():
    base = SPOT["base"]
    await scene(12.0, hold=True)
    fire = fire_at(base)
    worker = C["U"][0]
    sitters = C["U"][1:9]
    place(worker, SPOT["spots"][3] if False else ground(near(pos(SPOT["rock"]), 300, 0)) or SPOT["spots"][3])
    for i, u in enumerate(sitters):
        place(u, ground(near(base, 450, i * 45)) or SPOT["spots"][3])
        chill(u, 85.0); u.set_held_still(False)
    speed(4)
    async def keep_cold():
        for u in sitters:
            if cold(u) < 80 and seated(u): chill(u, 85.0)
    ok = False; end = now() + 80
    while now() < end:
        await H.sleep(0.25); await keep_cold()
        if sum(seated(u) for u in sitters) == 8: ok = True; break
    H.ok("t9_setup_eight_sit_cold_at_the_fire", ok, [(state(u), round(cold(u))) for u in sitters])
    if not ok: speed(1); return
    for u in sitters: u.set_held_still(False)
    # The worker: no order, own-choice work at the rock, then cold.
    chill(worker, 85.0); worker.set_held_still(False)
    samples = []; end = now() + 40; t0 = now()
    while now() < end:
        await H.sleep(0.25); await keep_cold()
        samples.append(state(worker))
    n = len(samples)
    share = samples.count("Gathering") / max(1, n)
    H.R["numbers"]["t9_all_taken"] = dict(samples=n, gathering_share=round(share, 2), states=sorted(set(samples)), dist_fire_m=round(d2(pos(worker), pos(fire)) / 100, 1))
    H.ok("t9_cold_worker_keeps_working_when_every_place_is_taken", share >= 0.7 and "AtFire" not in samples and samples.count("Idle") < 8, [round(share, 2), sorted(set(samples)), lines(worker, 4)])
    H.ok("t9_log_has_no_cold_going_to_the_fire_line", said(worker, "Cold: going to the campfire") == 0, lines(worker, 6))
    # Control: one place is freed (the sitter is warm again): the worker takes it within the 30 s retry.
    free = sitters[0]
    chill(free, 0.0)
    sitters_rest = sitters[1:]
    async def keep2():
        for u in sitters_rest:
            if cold(u) < 80 and seated(u): chill(u, 85.0)
    end = now() + 90; took = False
    while now() < end:
        await H.sleep(0.25); await keep2()
        if cold(worker) < 80: chill(worker, 85.0)
        if state(worker) == "AtFire": took = True; break
    speed(1)
    H.ok("t9_control_worker_takes_the_freed_place", took, [state(worker), state(free), round(d2(pos(worker), pos(fire)) / 100, 1)])


# ---------------- T10: sleeper ----------------
async def t10():
    base = SPOT["base"]
    await scene(23.0, hold=True)
    fire = fire_at(base)
    sleeper, other = C["U"][0], C["U"][1]
    place(sleeper, ground(near(base, 1200, 0)) or SPOT["spots"][9])
    sleeper.add_stamina(15.0 - sleeper.get_stamina(), True)
    sleeper.set_held_still(False)
    speed(4)
    asleep = await until(lambda: state(sleeper) == "Sleeping", 60)
    H.ok("t10_setup_tired_nomad_sleeps", asleep, [state(sleeper), lines(sleeper, 4)])
    if not asleep: speed(1); return
    full(sleeper)  # rested, still asleep (it wakes in the morning)
    await H.sleep(1.0)
    still = state(sleeper) == "Sleeping"
    H.ok("t10_setup_rested_sleeper_still_asleep", still, state(sleeper))
    if not still: speed(1); return
    # A control that is awake and free next to the new site is picked, so the recruiting works.
    spot = SPOT["spots"][9]
    place(other, SPOT["spots"][6]); full(other); other.set_held_still(False)
    site = ue.NomadsSite.designate(C["w"], KIND.CAMPFIRE, spot)
    H.ok("t10_setup_site_designated", bool(site))
    if not site: speed(1); return
    picked = await until(lambda: other.get_site() == site, 40)
    # Sleeper is not picked, in that same time and a bit longer.
    await until(lambda: False, 20)
    H.ok("t10_control_awake_nomad_is_picked", picked, [state(other), lines(other, 4)])
    H.ok("t10_rested_sleeper_is_not_picked_for_site_work", sleeper.get_site() is None and state(sleeper) == "Sleeping", [state(sleeper), sleeper.get_site() is not None, lines(sleeper, 4)])
    added = site.add_nomad(sleeper, True)
    woke = await until(lambda: state(sleeper) != "Sleeping" and sleeper.get_site() == site, 10)
    speed(1)
    H.ok("t10_player_adds_the_sleeper_and_it_wakes", added and woke, [added, state(sleeper), lines(sleeper, 4)])


# ---------------- T13: leftover wood after the job ends ----------------
async def t13_case(kind):
    base = SPOT["base"]
    await scene(12.0, hold=True)
    store = store_at(ground(near(base, 700, 180)))
    for p in patches():
        for t in (RT.WOOD, RT.ROCK, RT.PLANTS): p.withdraw(t, p.get_stored_amount(t))
    site = ue.NomadsSite.designate(C["w"], KIND.CAMPFIRE, base)
    u = C["U"][0]
    place(u, ground(near(base, 450, 90)))
    cap = u.get_carry_capacity()
    u.add_carried(RT.WOOD, cap)
    if kind == "eat":
        store.deposit(RT.PLANTS, 3)
    u.set_held_still(False); speed(8)
    joined = site.add_nomad(u, True)
    delivered = await until(lambda: site.get_missing(RT.WOOD) == 0, 60)
    H.ok("t13_%s_setup_builder_delivered_the_wood" % kind, joined and delivered, [joined, site.get_missing(RT.WOOD), lines(u, 3)])
    if not (joined and delivered): speed(1); return
    left = u.get_carried_amount(RT.WOOD)
    stores0 = wood_in_stores()
    if kind in ("rest", "tired"): u.get_status().set_frozen(False)  # the harness freezes the status, and a frozen status never recovers stamina
    if kind == "rest":
        u.add_stamina(-u.get_stamina(), True)
        want = "Resting"
    elif kind == "tired":
        u.add_stamina(u.get_max_stamina() * 0.12 - u.get_stamina(), True)
        want = "Resting"
    elif kind == "eat":
        setneed(u, SE.HUNGRY, 88.0)
        want = "Consuming"
    else:
        want = "Gathering"
    reached = await until(lambda: state(u) == want, 40)
    H.R["numbers"]["t13_" + kind] = dict(left=left, stores0=stores0, state_at_release=state(u), reached=reached)
    H.ok("t13_%s_setup_builder_is_%s_when_the_job_ends" % (kind, want.lower()), reached and left >= 1, [state(u), left, lines(u, 4)])
    if not (reached and left >= 1): speed(1); return
    site.set_max_nomads(0)  # the job ends: the site lets the crew go
    await H.sleep(0.2)
    H.ok("t13_%s_builder_has_left_the_site" % kind, u.get_site() is None, state(u))
    t_rel = now()
    got = await until(lambda: wood_in_stores() - stores0 >= left, 900 if kind in ("rest", "tired") else 150)
    H.R["numbers"]["t13_" + kind + "_seconds_to_deliver"] = round(now() - t_rel)
    carried = u.get_carried_amount(RT.WOOD)
    speed(1)
    H.R["numbers"]["t13_" + kind].update(got=wood_in_stores() - stores0, carried=carried)
    H.ok("t13_%s_leftover_reaches_the_stockpile" % kind, got, [left, wood_in_stores() - stores0, carried, state(u), lines(u, 5)])
    H.ok("t13_%s_nothing_lost_or_doubled" % kind, got and wood_in_stores() - stores0 == left and site.get_missing(RT.WOOD) == 0, [left, wood_in_stores() - stores0, carried, site.get_missing(RT.WOOD)])


async def t13():
    for kind in os.environ.get("NOMADS_T13", "gather,rest,tired,eat").split(","):
        try: await t13_case(kind)
        except Exception as e:
            import traceback
            H.R["errors"].append("t13 %s: %r | %s" % (kind, e, traceback.format_exc()[-400:]))


# ---------------- move orders ----------------
async def moves():
    base = SPOT["base"]
    # M1: eight nomads, one goal, 25 m away.
    await scene(12.0)
    crowd = C["U"][:8]
    goal = SPOT["spots"][25]
    for i, u in enumerate(crowd):
        place(u, ground(near(base, 250, i * 45)) or SPOT["spots"][3]); u.set_held_still(False)
    for u in crowd: u.move_to_location(goal)
    speed(4)
    t0 = now(); arrived = {}; closest = {u: 1e9 for u in crowd}; worst_back = 0
    while now() - t0 < 90:
        await H.sleep(0.25)
        for u in crowd:
            if u not in arrived:
                closest[u] = min(closest[u], d2(pos(u), goal)); worst_back = max(worst_back, d2(pos(u), goal) - closest[u])
            if u not in arrived and state(u) != "Moving" and now() - t0 > 3: arrived[u] = (round(d2(pos(u), goal)), round(now() - t0, 1))
        if len(arrived) == len(crowd): break
    H.ok("moves_group_all_stop_moving", len(arrived) == len(crowd), [(state(u), round(d2(pos(u), goal))) for u in crowd])
    ends = [round(d2(pos(u), goal)) for u in crowd]
    H.R["numbers"]["moves_group_end_cm"] = ends
    H.ok("moves_group_nobody_ends_far_from_the_goal", max(ends) <= 800, ends)  # 8 bodies share one point: a ring of up to ~6 m is fine
    H.R["numbers"]["moves_group_worst_step_back_cm"] = round(worst_back)
    H.ok("moves_group_nobody_turns_back_during_the_walk", worst_back <= 400, round(worst_back))
    # M2: a new order halfway.
    await scene(12.0)
    u = C["U"][0]
    a, b = SPOT["spots"][25], SPOT["other"]
    place(u, base); u.set_held_still(False)
    u.move_to_location(a)
    speed(4)
    await until(lambda: d2(pos(u), base) > 600, 20)
    u.move_to_location(b)
    t0 = now(); closest = 1e9; back = 0
    while now() - t0 < 120:
        await H.sleep(0.25)
        closest = min(closest, d2(pos(u), b)); back = max(back, d2(pos(u), b) - closest)
        if state(u) != "Moving" and now() - t0 > 3: break
    H.R["numbers"]["moves_new_order"] = dict(end_to_b=round(d2(pos(u), b)), end_to_a=round(d2(pos(u), a)), state=state(u), step_back=round(back))
    H.ok("moves_new_order_halfway_ends_at_the_new_goal", d2(pos(u), b) <= 350, [round(d2(pos(u), b)), state(u), lines(u, 4)])
    H.ok("moves_new_order_halfway_no_turn_back_on_the_way", back <= 400, round(back))
    # M3: a goal nobody can reach.
    await scene(12.0)
    u = C["U"][0]
    place(u, base); u.set_held_still(False)
    bad = None
    for _ in range(300):
        p = ue.NavigationSystemV1.get_random_point_in_navigable_radius(C["w"], base, 40000.0)
        if p and d2(p, base) > 3000:
            path = ue.NavigationSystemV1.find_path_to_location_synchronously(C["w"], base, p, None, None)
            if (not path) or (not path.is_valid()) or path.is_partial(): bad = p; break
    H.R["numbers"]["moves_unreachable"] = dict(island_found=bool(bad))
    if not bad: bad = ue.Vector(base.x + 900000.0, base.y, base.z)  # far off the map
    start = pos(u)
    u.move_to_location(bad)
    speed(4)
    t0 = now(); trace = []; moving_runs = 0; last = None
    while now() - t0 < 60:
        await H.sleep(0.25)
        s = state(u)
        if s == "Moving" and last != "Moving": moving_runs += 1
        last = s
        if not trace or trace[-1] != s: trace.append(s)
    speed(1)
    H.R["numbers"]["moves_unreachable"].update(trace=trace[:12], moving_runs=moving_runs, end_from_start_m=round(d2(pos(u), start) / 100, 1))
    H.ok("moves_unreachable_goal_nobody_stuck_moving", state(u) != "Moving" and moving_runs <= 3, [trace[:12], moving_runs, state(u)])
    H.ok("moves_unreachable_goal_one_walk_only", moving_runs == 1, [moving_runs, trace[:8]])


async def group():
    """Eight nomads, one goal, three times; then twelve. Where does each end, and why."""
    base = SPOT["base"]; goal = SPOT["spots"][25]
    for rnd, n in enumerate((8, 8, 8, 12)):
        await scene(12.0)
        crowd = C["U"][:n]
        for i, u in enumerate(crowd):
            place(u, ground(near(base, 250 + 40 * (i // 8), (i % 8) * 45)) or SPOT["spots"][3]); u.set_held_still(False)
        starts = {u: pos(u) for u in crowd}
        for u in crowd: u.move_to_location(goal)
        speed(4)
        t0 = now(); end = {}; trace = {u: [] for u in crowd}
        while now() - t0 < 90 and len(end) < n:
            await H.sleep(0.25)
            for u in crowd:
                s = state(u)
                if not trace[u] or trace[u][-1] != s: trace[u].append(s)
                if u not in end and s != "Moving" and now() - t0 > 3: end[u] = (round(d2(pos(u), goal)), round(now() - t0, 1))
        speed(1)
        ends = [end[u][0] if u in end else -1 for u in crowd]
        bad = [u for u in crowd if u not in end or end[u][0] > 500]
        H.R["numbers"]["group_round%d" % rnd] = dict(n=n, ends=ends, times=[end[u][1] if u in end else -1 for u in crowd],
            bad=[(str(u.get_nomad_name()), trace[u], [str(x) for x in lines(u, 8)], dict(start_to_goal_cm=round(d2(starts[u], goal)), path_ok=walk(starts[u], goal, 3.0), start_on_floor=bool(ground(starts[u])))) for u in bad])
        H.ok("group_round%d_%d_nomads_all_end_within_5_m_of_the_goal" % (rnd, n), not bad, [ends, [(str(u.get_nomad_name()), trace[u]) for u in bad]])


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot) and bool(spot["far"]))
    if not spot: return
    SPOT.update(spot)
    only = os.environ.get("NOMADS_CASES", "")
    for case in (t16, t9, t10, t13, moves, group):
        if only and case.__name__ not in only.split(","): continue
        try:
            await case()
        except Exception as e:
            import traceback
            H.R["errors"].append("%s: %r | %s" % (case.__name__, e, traceback.format_exc()[-500:]))
    speed(1)

H.start(body, HERE + "/qa_b13_result%s.json" % os.environ.get("NOMADS_SUFFIX", ""))
