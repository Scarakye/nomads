# QA's own checks of lane A (MS3 T2, T3, T4, T14, T15, T22). Written from the "Done when" lines, not from lane A's scripts.
# Headless, saves nothing. Env QA_PART = orders (T2, T3) | work (T14, T15) | pace (T4) | travel (T22).
# Result: qa_lane_a_<part>.json next to this file.
import json, os, re, sys, traceback
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
sys.path.insert(0, HERE + "/../ms2-behaviour-tests")
from ms2_common import *
sys.path.insert(0, HERE + "/../ms4-world-tests")
import camp_cheat

CH = ue.NomadsCheat
PART = os.environ.get("QA_PART", "orders")


async def guard(name, coroutine):
    """One broken check must not take the others with it."""
    try:
        await coroutine
    except Exception as e:
        H.ok(name + "_script_error", False, repr(e)[:200] + " | " + traceback.format_exc()[-300:])
    # Keep what is known so far: a run stopped at its time limit leaves this behind.
    with open(HERE + "/qa_lane_a_%s_partial.json" % PART, "w") as f:
        json.dump(H.R, f, indent=1)


def log_has(u, text, n=40):
    return any(text in str(l) for l in lines(u, n))


def count_log(u, text):
    return sum(text in str(l) for l in lines(u, 40))


def amounts(t):
    return sum(r.get_amount() for r in res(t))


# --- T2 -------------------------------------------------------------------------------------------------------------

async def bored_order(name, u, give, want):
    """Bored (all boredom chances 1), then an order: it starts within 1.5 s, is not dropped, the nomad stays bored."""
    await reset()
    u.set_held_still(False)
    u.do_cheat(CH.BORED)
    for k in ("other_bored_chance", "wander_off_chance"):
        u.set_editor_property(k, 1.0)
    await H.sleep(0.5)
    give(u)
    started = await until(lambda: state(u) in want, 1.5)
    H.ok("t2_" + name + "_starts_at_once", started, (state(u), order(u), [str(l) for l in lines(u, 3)]))
    await H.sleep(5.0)
    since = []
    for l in lines(u, 40):  # newest first: everything since the boredom line
        if "Got bored (cheat)" in str(l):
            break
        since.append(str(l))
    H.ok("t2_" + name + "_not_dropped", not any("Got bored of" in l for l in since), since[:4])
    H.ok("t2_" + name + "_stays_bored", "bored" in str(u.get_task_text()), str(u.get_task_text()))
    for k in ("other_bored_chance", "wander_off_chance"):
        u.set_editor_property(k, 0.0)


async def t2():
    U = C["U"]
    u, other = U[0], U[1]
    patch = patches()[0]

    def rescue_order(n):
        other.get_status().set_frozen(True)
        put(other, near(pos(n), 2000, 0))
        setneed(other, SE.THIRSTY, 100.0)
        n.add_carried(RT.WATER, 1)
        n.rescue_nomad(other)

    async def rescue_case():
        await reset()
        u.set_held_still(False)
        put(other, near(pos(u), 2000, 0))
        await collapse(other)
        u.do_cheat(CH.BORED)
        await H.sleep(0.5)
        u.add_carried(RT.WATER, 1)
        u.rescue_nomad(other)
        H.ok("t2_rescue_starts_at_once", await until(lambda: state(u) == "Rescuing", 1.5), (state(u), order(u)))
        H.ok("t2_rescue_finishes", await until(lambda: not other.is_collapsed(), 60), [str(l) for l in lines(u, 4)])

    def walkable(n, cm=1200):
        """A point cm away with a straight walk to it (else the order would end at once and prove nothing)."""
        feet = ground(pos(n)) or pos(n)
        for deg in range(0, 360, 30):
            p = ground(near(feet, cm, deg))
            if p is not None and walk(feet, p):
                return p
        raise RuntimeError("no walkable target")

    await guard("t2_move", bored_order("move", u, lambda n: n.move_to_location(walkable(n)), ("Moving",)))
    await guard("t2_gather", bored_order("gather", u, lambda n: n.gather_resource(res(RT.WOOD)[0]), ("Gathering",)))
    await guard("t2_consume", bored_order("consume", u, lambda n: (patch.deposit(RT.WATER, 3), setneed(n, SE.THIRSTY, 80.0),
                                                                   put(n, near(pos(patch), 1500, 0)), n.consume_at_patch(patch)), ("Consuming",)))
    await guard("t2_meet", bored_order("meet", u, lambda n: (put(other, near(pos(n), 3000, 0)), n.meet_nomad(other)), ("Meeting",)))
    await guard("t2_deliver", bored_order("deliver", u, lambda n: (n.add_carried(RT.ROCK, 3), put(n, near(pos(patch), 1500, 0)),
                                                                   n.order_deliver_to_stockpile(patch)), ("Delivering",)))
    await guard("t2_rescue", rescue_case())

    # Boredom by itself (not the cheat), then the same order again.
    async def natural():
        await reset()
        n = U[3]
        n.set_held_still(False)
        rock = res(RT.ROCK)[0]
        n.set_editor_property("gather_seconds_per_unit", 4.0)
        n.set_editor_property("wander_off_chance", 1.0)
        n.gather_resource(rock)
        bored = await until(lambda: log_has(n, "Got bored of gathering"), 40)
        H.ok("t2_natural_boredom_breaks_an_old_order", bored, [str(l) for l in lines(n, 4)])
        if not bored:
            return
        n.gather_resource(rock)
        H.ok("t2_same_order_again_starts", await until(lambda: state(n) == "Gathering", 1.5), (state(n), order(n)))
        await H.sleep(20.0)
        H.ok("t2_same_order_again_kept", order(n) == "GATHER" and count_log(n, "Got bored of gathering") == 1,
             (order(n), state(n), [str(l) for l in lines(n, 6)]))
        n.set_editor_property("wander_off_chance", 0.0)
        n.set_editor_property("gather_seconds_per_unit", 180.0)

    await guard("t2_natural", natural())


# --- T3 -------------------------------------------------------------------------------------------------------------

async def scene(stock, eff=SE.THIRSTY, radius=350):
    """6 nomads around one, empty hands. The collapsed one's death timer runs (status not frozen)."""
    await reset()
    u, helpers = C["U"][0], C["U"][1:6]
    for i, h in enumerate(helpers):
        put(h, near(pos(u), radius, i * 72))
    if stock:
        for p in patches():
            p.deposit(RT.WATER, 5)
            p.deposit(RT.PLANTS, 5)
    for h in helpers:
        h.set_held_still(False)
        h.get_status().set_frozen(True)
    u.set_held_still(False)
    return u, helpers


async def down(u, eff):
    u.get_status().set_frozen(True)
    setneed(u, eff, 100.0)
    got = await until(u.is_collapsed, 2.0, 0.05)
    u.get_status().set_frozen(False)  # a frozen status also stops the death timer
    return got


async def watch_rescue(u, helpers, limit=120.0):
    """Samples the rescue: callers, rescuers, and whether the death timer stands still while someone hands over."""
    seen = dict(callers=0, rescuers=0, helping=0, moved_while_helping=0.0, ran=0.0, who=set(), gave=set())
    started, last = now(), None
    while u.is_collapsed() and now() - started < limit:
        helping = any(stage(h) == "HELPING" for h in helpers)
        left = u.get_seconds_until_death()
        seen["callers"] = max(seen["callers"], sum(stage(h) == "CALLING" for h in helpers))
        seen["rescuers"] = max(seen["rescuers"], sum(state(h) == "Rescuing" for h in helpers))
        for h in helpers:
            if state(h) == "Rescuing":
                seen["who"].add(str(h.get_nomad_name()))
            if stage(h) == "HELPING":
                seen["gave"].add(str(h.get_nomad_name()))
        if last and last[0] and helping:
            seen["helping"] += 1
            seen["moved_while_helping"] += last[1] - left
        elif last:
            seen["ran"] += max(0.0, last[1] - left)
        last = (helping, left)
        await H.sleep(0.2)
    seen["took"] = round(now() - started, 1)
    seen["who"], seen["gave"] = sorted(seen["who"]), sorted(seen["gave"])
    return seen


def saved(u):
    return not u.is_collapsed() and not u.is_dead()


async def t3():
    async def timer():
        u, helpers = await scene(False, radius=900)
        H.ok("t3_timer_down", await down(u, SE.THIRSTY))
        before = amounts(RT.WATER)
        s = await watch_rescue(u, helpers)
        H.ok("t3_no_stock_saved", saved(u), s)
        H.ok("t3_timer_runs_while_waiting", s["ran"] > 1.0, round(s["ran"], 1))
        H.ok("t3_timer_stops_during_hand_over", s["helping"] >= 10 and s["moved_while_helping"] < 0.3,
             (s["helping"], round(s["moved_while_helping"], 2)))
        H.ok("t3_one_caller", s["callers"] <= 1, s["callers"])
        H.ok("t3_quick_grab_one_unit", before - amounts(RT.WATER) <= 1, (before, amounts(RT.WATER), [str(l) for l in lines(u, 4)]))

    async def hunger():
        u, helpers = await scene(False)
        H.ok("t3_hunger_down", await down(u, SE.HUNGRY))
        s = await watch_rescue(u, helpers)
        H.ok("t3_hunger_no_stock_saved", saved(u), (s, [str(l) for l in lines(u, 4)]))
        H.ok("t3_hunger_one_caller_no_crowd", s["callers"] <= 1 and s["rescuers"] <= 2, (s["callers"], s["rescuers"]))

    async def in_hand():
        u, helpers = await scene(False)
        giver = helpers[4]
        put(giver, near(pos(u), 1600, 200))
        giver.add_carried(RT.WATER, 1)
        H.ok("t3_in_hand_down", await down(u, SE.THIRSTY))
        before = amounts(RT.WATER)
        s = await watch_rescue(u, helpers)
        name = str(giver.get_nomad_name())
        H.ok("t3_who_has_it_gives_it", saved(u) and s["gave"] == [name], (name, s, [str(l) for l in lines(u, 4)]))
        H.ok("t3_who_has_it_nothing_fetched", amounts(RT.WATER) >= before and giver.get_carried_amount(RT.WATER) == 0,
             (before, amounts(RT.WATER), giver.get_carried_amount(RT.WATER)))

    async def busy_others():
        u, helpers = await scene(True)
        workers = helpers[2:]
        for w, t in zip(workers, (RT.ROCK, RT.WOOD, RT.ROCK)):
            w.gather_resource(min(res(t), key=lambda r: dist(w, r)))
        H.ok("t3_busy_down", await down(u, SE.THIRSTY))
        s = await watch_rescue(u, helpers)
        away = [(str(w.get_nomad_name()), state(w), order(w)) for w in workers if str(w.get_nomad_name()) not in s["who"]]
        H.ok("t3_others_go_on_with_their_work", saved(u) and s["rescuers"] <= 2 and len(away) >= 1 and all(a[2] == "GATHER" for a in away), (s["rescuers"], s["who"], away))

    async def drop_out():
        u, helpers = await scene(False, radius=900)
        H.ok("t3_drop_down", await down(u, SE.THIRSTY))
        fetcher = None
        if await until(lambda: any(stage(h) == "ON_THE_WAY" for h in helpers), 20):
            fetcher = next(h for h in helpers if stage(h) == "ON_THE_WAY")
        H.ok("t3_drop_has_fetcher", fetcher is not None, [stage(h) for h in helpers])
        if not fetcher:
            return
        fetcher.set_held_still(True)
        s = await watch_rescue(u, [h for h in helpers if h != fetcher])
        H.ok("t3_drop_out_is_replaced", saved(u) and s["gave"], s)

    async def nearly_dead():
        """Everyone 20 m off and nothing in hand: still inside the 3 minutes."""
        u, helpers = await scene(False, radius=2000)
        H.ok("t3_far_down", await down(u, SE.THIRSTY))
        s = await watch_rescue(u, helpers, 200)
        H.ok("t3_far_helpers_saved", saved(u), s)

    for name, case in (("t3_timer", timer), ("t3_hunger", hunger), ("t3_in_hand", in_hand), ("t3_busy", busy_others),
                       ("t3_drop", drop_out), ("t3_far", nearly_dead)):
        await guard(name, case())
        u = C["U"][0]
        if u.is_collapsed() or u.is_dead():
            H.ok(name + "_left_down", False, "the scene ends here: later cases would not be true")
            break


# --- T4 -------------------------------------------------------------------------------------------------------------

async def t4():
    """One whole day (20 min), no meals (needs put back to 0 all day; freezing them would freeze stamina too), 4 ordered jobs of 4 kinds and 1 job of the nomad's own choice."""
    await reset()
    U = C["U"]
    jobs = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK, RT.ROCK)
    workers = U[:5]
    seen = [set() for _ in workers]
    units = [[] for _ in workers]
    phases = [[] for _ in workers]  # [state, seconds]
    used = [None for _ in workers]

    def job_for(i, u):
        choice = [r for r in res(jobs[i]) if r.get_amount() > 0 and r not in used]
        return min(choice or res(jobs[i]), key=lambda r: dist(u, r))

    for u in workers:
        u.set_pace_variation(0.0)
        full(u)
    for u in workers:
        u.get_status().set_frozen(False)
    sky = C["sky"]
    sky.set_hour(6.0)
    for i, u in enumerate(workers):
        u.set_held_still(False)
        used[i] = job_for(i, u)
        if i < 4:
            u.gather_resource(used[i])
        else:
            u.set_gather_target(used[i])
    GS.set_global_time_dilation(C["w"], 6.0)
    first, last = sky.get_days_elapsed(), now()
    started = now()
    while sky.get_days_elapsed() - first < 1.0 and now() - started < 1500:
        t = now()
        for i, u in enumerate(workers):
            for e in (SE.THIRSTY, SE.HUNGRY):
                setneed(u, e, 0.0)
            s = "Resting" if state(u) == "Resting" else "Other"
            if not phases[i] or phases[i][-1][0] != s:
                phases[i].append([s, 0.0])
            phases[i][-1][1] += t - last
            for line in lines(u, 20):
                text = str(line)
                if "Gathered 1 " in text and text not in seen[i]:
                    seen[i].add(text)
                    units[i].append(round(t - started))
            if not u.has_gather_target() and state(u) in ("Idle", "Wandering"):
                used[i] = job_for(i, u)
                u.gather_resource(used[i]) if i < 4 else u.set_gather_target(used[i])
        last = t
        await H.sleep(0.5)
    GS.set_global_time_dilation(C["w"], 1.0)
    days = round(sky.get_days_elapsed() - first, 2)
    names = ("ordered_water", "ordered_plants", "ordered_wood", "ordered_rock", "own_choice_rock")
    for i, u in enumerate(workers):
        rests = [round(p[1]) for p in phases[i] if p[0] == "Resting"]
        work = [round(p[1]) for p in phases[i] if p[0] == "Other"]
        H.R["numbers"]["t4_" + names[i]] = dict(units_at_second=units[i], work_stretches=work, rests=rests,
                                                log=[str(l) for l in lines(u, 12)])
    H.ok("t4_ran_one_day", days >= 0.99, days)
    for i in range(4):
        H.ok("t4_%s_5_units_a_day" % names[i], 4 <= len(units[i]) <= 6, len(units[i]))
    own = [round(p[1]) for p in phases[4] if p[0] == "Resting"][:-1]
    own_work = [round(p[1]) for p in phases[4] if p[0] == "Other"][1:-1]
    H.ok("t4_own_choice_rest_about_1_min", own and all(45 <= x <= 80 for x in own), own)
    H.ok("t4_own_choice_work_about_3_min", own_work and all(150 <= x <= 230 for x in own_work), own_work)


# --- T14 ------------------------------------------------------------------------------------------------------------

async def t14():
    U = C["U"]

    async def one(name, weights, expect_log, keeps_order):
        await reset()
        bush = min(res(RT.PLANTS), key=lambda r: r.get_footprint_radius())
        a, workers = U[0], U[1:6]
        for i, w in enumerate(workers):
            put(w, near(pos(bush), 250, i * 72))
            w.set_held_still(False)
            w.gather_resource(bush)
        H.ok("t14_%s_others_working" % name, await until(lambda: sum(state(w) == "Gathering" for w in workers) >= 4, 20),
             [state(w) for w in workers])
        await H.sleep(8.0)
        # A wider body needs more room between places: the small bush is then full for this one.
        capsule = a.capsule_component
        radius = capsule.get_unscaled_capsule_radius()
        capsule.set_capsule_radius(capsule.get_unscaled_capsule_half_height())
        for key, value in zip(("no_room_wait_weight", "no_room_watch_weight", "no_room_own_weight"), weights):
            a.set_editor_property(key, value)
        put(a, near(pos(bush), 1200, 36))
        a.set_held_still(False)
        a.gather_resource(bush)
        got = await until(lambda: log_has(a, expect_log, 8), 15)
        H.ok("t14_%s_chosen" % name, got, [str(l) for l in lines(a, 5)])
        await H.sleep(12.0)
        if keeps_order:
            H.ok("t14_%s_keeps_the_order" % name, order(a) == "GATHER" and a.has_gather_target(), (order(a), state(a)))
            for w in workers:
                w.clear_gather_target()
                w.set_held_still(True)
                put(w, near(pos(bush), 3000, 72 * U.index(w)))
            H.ok("t14_%s_goes_to_work_when_free" % name,
                 await until(lambda: log_has(a, "Gathered 1", 8) or a.get_working_resource() == bush if hasattr(a, "get_working_resource")
                             else a.is_in_gather_reach(bush) if hasattr(a, "is_in_gather_reach") else dist(a, bush) < 300, 30),
                 (state(a), round(dist(a, bush)), [str(l) for l in lines(a, 4)]))
        else:
            H.ok("t14_%s_does_something_else" % name, order(a) != "GATHER" and a.get_gather_target() != bush if hasattr(a, "get_gather_target")
                 else order(a) != "GATHER", (order(a), state(a), [str(l) for l in lines(a, 5)]))
        capsule.set_capsule_radius(radius)
        for key, value in (("no_room_wait_weight", 1.0), ("no_room_watch_weight", 2.0), ("no_room_own_weight", 1.0)):
            a.set_editor_property(key, value)

    d = [U[0].get_editor_property(k) for k in ("no_room_wait_weight", "no_room_watch_weight", "no_room_own_weight")]
    H.ok("t14_weights_are_settings", all(x > 0 for x in d), d)
    await guard("t14_wait", one("wait", (1.0, 0.0, 0.0), "waiting for one", True))
    await guard("t14_watch", one("watch", (0.0, 1.0, 0.0), ": watching ", True))
    await guard("t14_own", one("own", (0.0, 0.0, 1.0), "doing something else", False))


# --- T15 ------------------------------------------------------------------------------------------------------------

async def t15():
    U = C["U"]
    # A nomad sees 15 m by day. A second one stands 2 m from the rester: the sitter must still win.
    for metres, way in ((10, 0), (13, 140), (14, 250)):
        await reset()
        sitter, rester = U[0], U[1]
        for u in U[3:]:
            put(u, near(pos(sitter), 5000, 70 * U.index(u)))
        put(rester, near(pos(sitter), metres * 100, way))
        put(U[2], near(pos(rester), 200, way + 90))
        for u in (sitter, rester):
            u.set_held_still(False)
        sitter.set_editor_property("rest_near_chance", 0.0)
        sitter.set_editor_property("space_before_rest_chance", 0.0)
        rester.set_editor_property("space_before_rest_chance", 0.0)
        sitter.do_cheat(CH.REST)
        sat = await until(lambda: state(sitter) == "Resting", 15)
        await H.sleep(4.0)
        start = dist(rester, sitter)
        rester.set_editor_property("rest_near_chance", 1.0)
        rester.do_cheat(CH.REST)
        went = await until(lambda: state(rester) == "Resting" and dist(rester, sitter) < 300, 40)
        H.ok("t15_joins_from_%d_m_way_%d" % (metres, way), sat and went,
             (round(start), round(dist(rester, sitter)), [str(l) for l in lines(rester, 4)]))


# --- T22 ------------------------------------------------------------------------------------------------------------

def world():
    return H.UES.get_game_world()


def journey():
    return ue.NomadsJourneySubsystem.get(world()) if world() else None


def tribe():
    return list(GS.get_all_actors_of_class(world(), ue.NomadsUnit)) if world() else []


def alive():
    return [u for u in tribe() if not u.is_dead()]


def widget(cls):
    found = ue.WidgetLibrary.get_all_widgets_of_class(world(), cls, False) if world() else []
    return found[0] if found else None


def map_at():
    m = journey().get_current_map()
    return (m.x, m.y)


def arrived(here):
    return map_at() != here and journey().get_phase() == ue.NomadsJourneyPhase.ON_MAP


def rows():
    return [(str(u.get_nomad_name()), state(u), order(u), u.is_ready_to_leave(), [str(l) for l in lines(u, 3)]) for u in tribe()]


def calm_and_fed():
    H.calm_boredom(world())
    for u in alive():
        u.get_status().set_frozen(True)
        for e in (SE.THIRSTY, SE.HUNGRY):
            u.get_status().set_amount(e, 0.0)
        u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)
        for t in (RT.WATER, RT.PLANTS):
            while u.get_survival().get_supply(t) > 0:
                u.get_survival().consume_from_supply(t)
        for t in (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK):
            if u.get_carried_amount(t):
                u.add_carried(t, -u.get_carried_amount(t))


def set_stock(amounts_by_type):
    pile = camp_cheat.stockpile(journey())
    for t in (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK):
        pile.withdraw(t, pile.get_stored_amount(t))
        if amounts_by_type.get(t):
            pile.deposit(t, amounts_by_type[t])


async def go(there, label, watch=None):
    """Asks to travel and waits for the arrival. watch() runs on every step while still on the old map."""
    here = map_at()
    journey().request_travel(ue.IntPoint(there[0], there[1]))
    ue.SystemLibrary.execute_console_command(world(), "slomo 4")
    for _ in range(1200):  # about 4 real minutes
        if arrived(here):
            break
        if watch and journey().get_phase() != ue.NomadsJourneyPhase.CHANGING_MAP and map_at() == here:
            watch()
        await H.sleep(0.2)
    ue.SystemLibrary.execute_console_command(world(), "slomo 1")
    got = arrived(here)
    H.ok(label + "_arrives", got, "" if got else (journey().get_phase().name, rows()))
    await H.sleep(2.0)
    return got


async def t22():
    H.LES.load_level("/Game/Maps/Lvl_Menu")
    H.LES.editor_request_begin_play()
    await H.until(lambda: widget(ue.NomadsMenuWidget) is not None, 60.0)
    await H.sleep(2.0)
    widget(ue.NomadsMenuWidget).start_journey()
    ok = await H.until(lambda: journey() is not None and journey().get_phase() == ue.NomadsJourneyPhase.ON_MAP and len(tribe()) == 6, 60.0)
    H.ok("t22_journey_started", ok)
    if not ok:
        return
    C["w"] = world()
    await H.sleep(2.0)

    # 1: a full bag of wood, plenty of wood and some water and plants in the stockpile, one nomad bored.
    calm_and_fed()
    set_stock({RT.WATER: 30, RT.PLANTS: 30, RT.WOOD: 60})
    tribe()[0].add_carried(RT.WOOD, 3)
    tribe()[1].do_cheat(CH.BORED)
    await H.sleep(1.0)
    last = {}

    def note_packs():
        for u in tribe():
            sv = u.get_survival()
            last[str(u.get_nomad_name())] = [sv.get_supply(RT.WATER), sv.get_supply(RT.PLANTS)] + [
                u.get_carried_amount(t) for t in (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)]

    if not await go((0, 1), "t22_bored_and_loaded", note_packs):
        return
    C["w"] = world()
    H.ok("t22_all_six_arrive", len(alive()) == 6, len(alive()))
    H.ok("t22_supply_filled_water_and_food", all(v[0] > 0 and v[1] > 0 for v in last.values()), last)
    H.ok("t22_bag_takes_water_and_food_before_wood", all(v[2] + v[3] > 0 and v[4] < 3 for v in last.values()), last)

    # 2: one collapses just before the order. It is saved first, and nobody leaves while it is down.
    calm_and_fed()
    set_stock({RT.WATER: 10, RT.PLANTS: 10})
    u = tribe()[0]
    name = str(u.get_nomad_name())
    u.get_status().set_amount(SE.THIRSTY, 100.0)
    H.ok("t22_saved_case_down", await H.until(u.is_collapsed, 5.0), state(u))
    u.get_status().set_frozen(False)
    seen = dict(was_down=False, up=False)

    def note_down():
        for n in tribe():
            if str(n.get_nomad_name()) == name:
                if n.is_collapsed():
                    seen["was_down"] = True
                elif not n.is_dead():
                    seen["up"] = True
                    n.get_status().set_frozen(True)

    if not await go((1, 1), "t22_collapsed_saved", note_down):
        return
    C["w"] = world()
    names = [str(n.get_nomad_name()) for n in alive()]
    H.ok("t22_collapsed_one_comes_along", name in names and len(names) == 6 and seen["up"], (name, names, seen))

    # 3: the collapsed one dies (cheat). The other 5 still leave.
    calm_and_fed()
    set_stock({})
    u = tribe()[0]
    name = str(u.get_nomad_name())
    u.get_status().set_amount(SE.THIRSTY, 100.0)
    H.ok("t22_dead_case_down", await H.until(u.is_collapsed, 5.0), state(u))
    u.do_cheat(CH.KILL)
    if not await go((0, 1), "t22_one_died"):
        return
    C["w"] = world()
    names = [str(n.get_nomad_name()) for n in alive()]
    H.ok("t22_five_arrive", len(names) == 5 and name not in names, (name, names))


async def body():
    if PART == "travel":
        await guard("t22", t22())
        return
    await fresh()
    if PART == "orders":
        await guard("t2", t2())
        await guard("t3", t3())
    elif PART == "t15":
        await guard("t15", t15())
    elif PART == "pace":
        await guard("t4", t4())
    else:
        await guard("t15", t15())
        await guard("t14", t14())
    await H.end_pie()

H.start(body, HERE + "/qa_lane_a_%s.json" % PART)
