# MS1 T5 (night light) + T6 (boredom and personal space) checks. HEADLESS, written by QA 2026-12-23.
# Rules under test: Notes/nomad-behaviour.md "MS1 T5" / "MS1 T6"; the user's words (request + Notes/design-briefs.md "Action tags and boredom"):
#  T5 "after dark, every nomad without an order goes to the nearest light and rests, wanders and chooses work only inside it; at dawn it is
#      free again; a move or gather order into the dark is carried out. No light on the map: as today."
#  T6 "walk 5-10 m away from others before resting - stop gathering before the bag is full and wander off - deliver a partly filled bag.
#      Every nomad gets its own hidden level of patience and need for space. The log says why. An order to gather can get boring too, unless
#      it directly addresses a need. A nomad can only become bored if its action is enrichment or forced." (the user's LATER rule wins over the
#      early draft that lists move/meet/deliver as never boring: Notes/milestones/M1-first-milestone.md T6)
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script <this> -Result <json> -Log <log>
# (hold Notes/producer/locks/editor.lock first). Env QA_CASE=night_small,night_large,orders,needs,nolight,roll,space,jobs,spacerest,other = only those parts.
# PIE only, nothing saved. Level layout is read from the world (fires by class name, resources by type): no fixed numbers.
# Result: nomads_v1/Saved/QA/ms1-t5-t6/result.json (overwritten by each run)
import math, os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = ue.GameplayStatics
ok = H.ok
RT = ue.NomadsResourceType
SE = ue.NomadsStatusEffect
W, P, ROCK, WOOD = RT.WATER, RT.PLANTS, RT.ROCK, RT.WOOD
TH, HU = SE.THIRSTY, SE.HUNGRY
RESULT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t5-t6/result.json"
CTX = {}
BORED = ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance")
DIL = 4.0


# ------------------------------------------------------------------ helpers
def state(u): return H.tname(u.get_unit_state()).split(".")[-1]
def need(u, t): return round(u.get_survival().get_need_amount(t), 1)   # t = RESOURCE type (W / P), not the status effect
def setneed(u, e, v): u.get_status().set_amount(e, v)
def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)
def near(base, dist, deg=0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return ue.Vector(base.x + c * dist, base.y + s * dist, base.z + 40.0)
def ground(p):
    """The spot with its z on the floor (+95 for the capsule), or None where the map has no floor (a nomad put there falls and is destroyed)."""
    try:
        h = ue.SystemLibrary.line_trace_single(CTX["w"], ue.Vector(p.x, p.y, p.z + 3000), ue.Vector(p.x, p.y, p.z - 3000),
                                               ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    except Exception as e:
        H.R["numbers"].setdefault("ground_error", repr(e)[:120]); return ue.Vector(p.x, p.y, p.z)
    if h is None: return None
    try: ip = h.get_editor_property("impact_point")
    except Exception: ip = h.to_tuple()[5]
    g = ue.Vector(p.x, p.y, ip.z + 95.0)
    # also on the navmesh (a nomad on an island of floor can't walk anywhere): project within 1 m sideways
    try:
        r = ue.NavigationSystemV1.project_point_to_navigation(CTX["w"], ue.Vector(p.x, p.y, ip.z), None, None, ue.Vector(100, 100, 300))
        H.R["numbers"].setdefault("nav_project_raw", repr(r)[:140])
        if isinstance(r, tuple):
            b = [x for x in r if isinstance(x, bool)]
            if b and not b[0]: return None
        elif r is False or r is None: return None
    except Exception as e:
        H.R["numbers"].setdefault("nav_error", repr(e)[:140])
    return g
def put(u, loc):
    g = ground(loc)
    if g is None:
        H.R["numbers"].setdefault("put_skipped_no_ground", []).append([u.get_name(), round(loc.x), round(loc.y)]); return False
    try: u.teleport(g, u.get_actor_rotation())
    except Exception: u.set_actor_location(g, False, True)
    return True
def order(u): return str(u.get_active_order().name).upper()
def lines(u):
    lg = u.get_activity_log()
    return list(lg.get_lines()) if lg else []
def has_line(u, text): return any(text in l for l in lines(u))
def now(): return GS.get_time_seconds(CTX["w"])
def pc(): return GS.get_player_controller(CTX["w"], 0)
def set_stam(u, p): u.add_stamina(p / 100.0 * u.get_max_stamina() - u.get_stamina(), True)
def pos(u): return u.get_actor_location()
def lit(u): return bool(CTX["sky"].is_lit(pos(u)))
def ok_here(u):
    """Inside the light, or at the edge working a lit resource (the rule allows standing just past the rim at a lit job)."""
    if lit(u): return True
    t = u.get_gather_target()
    return bool(t is not None and state(u) == "Gathering" and lit_frac(t.get_actor_location()) <= 1.0 and lit_frac(pos(u)) <= 1.3)
def working(u, r):
    try: gip = u.is_gathering_in_place()
    except Exception: gip = False
    return u.get_working_resource() == r or bool(gip and u.get_gather_target() == r)
def tag(u): return (str(u.get_action_source().name).upper(), str(u.get_action_kind().name).upper())
def text(u):
    try: return str(u.get_task_text())
    except Exception as e: return "?" + repr(e)[:40]
def stock(patch, t): return patch.get_stored_amount(t)
def set_stock(patch, t, n):
    patch.withdraw(t, patch.get_stored_amount(t))
    if n: patch.deposit(t, n)
def clear_bag(u):
    for t in (ROCK, W, P, WOOD):
        n = u.get_carried_amount(t)
        if n: u.add_carried(t, -n)
def clear_supply(u):
    sv = u.get_survival()
    for t in (W, P):
        while sv.get_supply(t) > 0: sv.consume_from_supply(t)
def select(*us):
    c = pc(); c.clear_selection()
    for u in us: c.select_unit(u, True)
def chances(us, wo=0.0, dp=0.0, sp=0.0, ob=0.0):
    for u in us:
        for k, v in zip(BORED, (wo, dp, sp, ob)): u.set_editor_property(k, float(v))
def nearest(p):
    """FindNearestLight -> (Vector, radius) or None (the raw shape differs between UE builds, as in lane B)."""
    r = CTX["sky"].find_nearest_light(p)
    if r is None or r is False: return None
    if isinstance(r, tuple):
        if len(r) == 3: return (r[1], r[2]) if r[0] else None
        if len(r) == 2: return (r[0], r[1]) if r[1] and r[1] > 0 else None
    return None
def all_lights():
    """[(xy Vector, radius)] of every light the sky counts (probe by nearest from far spots is not enough: read from fires)."""
    return [(f[1], f[2]) for f in CTX["fires"].values()]
def lit_frac(p):
    """Smallest distance / lit radius over all fires (<= 1 means lit)."""
    return min(d2(p, loc) / max(rad, 1.0) for loc, rad in all_lights())

async def until(pred, timeout, step=0.25):
    t = 0.0
    while t < timeout:
        if pred(): return True
        await H.sleep(step); t += step
    return pred()
async def gwait(pred, game_seconds, step=0.25):
    """Wait on GAME time (the dilation is 4x, so 1 real s = 4 game s)."""
    t0 = now()
    while now() - t0 < game_seconds:
        if pred(): return True
        await H.sleep(step)
    return pred()


async def calm(free=()):
    """Everybody: needs 0 and frozen, no job, bag empty. Not in `free`: held still. In `free`: brain on, stamina full."""
    for u in CTX["U"]:
        if u.is_dead(): continue
        st = u.get_status()
        if st is None:
            H.R["numbers"].setdefault("calm_no_status", []).append([u.get_name(), u.is_dead(), u.is_collapsed()]); continue
        st.set_frozen(True)
        for e in (TH, HU): st.set_amount(e, 0.0)
        u.clear_gather_target(); clear_bag(u); clear_supply(u)
    await H.sleep(0.5)
    for u in CTX["U"]:
        u.set_held_still(u not in free)
        if u in free:
            u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)
    await H.sleep(0.3)


def res_of(typ, work_sites=False):
    out = []
    for r in GS.get_all_actors_of_class(CTX["w"], ue.NomadsResource):
        try:
            if r.is_work_site() != work_sites or r.is_depleted(): continue
        except Exception: pass
        if r.get_resource_type().name.upper() == typ: out.append(r)
    return out
def dark_resources(typ, min_amount=1):
    """Resources of a type nobody can reach inside any lit circle (the nearest point is outside every circle)."""
    out = []
    for r in res_of(typ):
        if r.get_amount() >= min_amount and lit_frac(r.get_actor_location()) > 1.3: out.append(r)
    return sorted(out, key=lambda r: d2(r.get_actor_location(), CTX["patch"].get_actor_location()))


def reachable(a, b):
    """A complete navmesh path from a to b (a partial path = island of floor: a nomad put there can never get to the light)."""
    try:
        pth = ue.NavigationSystemV1.find_path_to_location_synchronously(CTX["w"], a, b, None, None)
        return bool(pth.is_valid()) and not bool(pth.is_partial())
    except Exception as e:
        H.R["numbers"].setdefault("path_error", repr(e)[:120]); return True
def reachable_to_fire(a, floc):
    """MS2 T6: nomads never stand on a fire, so the fire centre has no complete path. Test a spot 3 m beside the fire instead."""
    for dx, dy in ((300, 0), (-300, 0), (0, 300), (0, -300)):
        g = ground(ue.Vector(floc.x + dx, floc.y + dy, floc.z))
        if g is not None and reachable(a, g): return True
    return False
def ring_spots(floc, R, n):
    """n dark spots around a fire where that fire is the nearest light (a ring 12-22 m beyond its lit radius)."""
    sky = CTX["sky"]; out = []
    for extra in (1200, 1500, 1800, 2200):
        out = []
        for deg in range(0, 360, 10):
            p = near(floc, R + extra, deg)
            nl = nearest(p)
            if nl and d2(nl[0], floc) < 5.0 and not sky.is_lit(p) and ground(p) is not None and reachable_to_fire(ground(p), floc): out.append(p)
        if len(out) >= n: break
    step = max(1, len(out) // n)
    return out[::step][:n]


# ------------------------------------------------------------------ T5: night at a campfire
async def night_case(size):
    sky = CTX["sky"]
    if size not in CTX["fires"]:
        ok("t5_%s_fire_exists" % size, False, "no BP_Campfire_%s in the level" % size); return
    fl, R = CTX["fires"][size][1], CTX["fires"][size][2]
    p = "t5_%s_" % size.lower()
    H.R["numbers"][p + "lit_radius_cm"] = round(R, 1)
    sky.set_hour(12.0); await H.sleep(0.8)
    free = CTX["U"][:6]
    await calm(free)
    chances(CTX["U"])
    spots = ring_spots(fl, R, 6)
    ok(p + "found_4_or_more_dark_start_spots", len(spots) >= 4, len(spots))
    free = free[:len(spots)]
    for u, s in zip(free, spots): put(u, s)
    await H.sleep(0.5)
    diag = []
    for u, s in zip(free, spots):
        d = dict(unit=u.get_name(), spot=[round(s.x), round(s.y)], angle_from_fire=round(math.degrees(math.atan2(s.y - fl.y, s.x - fl.x))))
        try:
            pth = ue.NavigationSystemV1.find_path_to_location_synchronously(CTX["w"], pos(u), fl, None, None)
            d["path_valid"] = bool(pth.is_valid()); d["path_partial"] = bool(pth.is_partial()); d["path_len_cm"] = round(pth.get_path_length())
        except Exception as e:
            d["path_error"] = repr(e)[:100]
        diag.append(d)
    H.R["numbers"][p + "start_diag"] = diag
    sky.set_hour(0.0); await H.sleep(1.0)
    ok(p + "it_is_dark", sky.is_dark(), sky.is_dark())
    ok(p + "start_spots_are_dark", not any(sky.is_lit(sp) for sp in spots), len(spots))
    ok(p + "must_stay_in_light_true_for_all", all(u.must_stay_in_light() for u in free), [u.must_stay_in_light() for u in free])
    t0 = now(); t_all = None
    while now() - t0 < 90.0:
        if all(ok_here(u) for u in free): t_all = now() - t0; break
        await H.sleep(0.25)
    H.R["numbers"][p + "all_lit_after_game_s"] = None if t_all is None else round(t_all, 1)
    ok(p + "all_lit_within_90s", t_all is not None, t_all)
    ok(p + "walk_is_logged", any(has_line(u, "light") for u in free), [lines(u)[:2] for u in free[:2]])
    # 180 s inside the light: nobody outside, nobody flapping, nothing worked
    out_n = 0; rim_n = 0; samples = 0; frac_max = 0.0; dist_max = 0.0; trans = {u.get_name(): [] for u in free}; last = {u.get_name(): state(u) for u in free}
    states = {}
    t1 = now(); trace = []; next_tr = 0.0
    while now() - t1 < 180.0:
        if now() - t1 >= next_tr:
            next_tr += 10.0
            trace.append([round(now() - t1)] + ["%s %.2f (%d,%d)%s%s %s" % (state(u)[:4], lit_frac(pos(u)), pos(u).x, pos(u).y, "D" if u.is_dead() else "", "C" if u.is_collapsed() else "", (u.get_gather_target().get_name() if u.get_gather_target() else "-")) for u in free])
        for u in free:
            s = state(u); nm = u.get_name()
            if s != last[nm]: trans[nm].append(now()); last[nm] = s
            states[s] = states.get(s, 0) + 1
            samples += 1
            if not ok_here(u): out_n += 1
            if not lit(u): rim_n += 1
            frac_max = max(frac_max, lit_frac(pos(u)))
            dist_max = max(dist_max, d2(pos(u), fl))
        await H.sleep(0.25)
    ok(p + "stay_lit_180s", out_n == 0, "%d of %d samples outside the light (and not working a lit job); %d samples at a lit job past the rim" % (out_n, samples, rim_n - out_n))
    walks = [sum(1 for l in lines(u) if "heading to the light" in l) for u in free]
    ok(p + "walk_to_light_is_not_repeated_over_and_over", max(walks) <= 3, walks)
    flap = 0
    for ts in trans.values():
        for t in ts: flap = max(flap, sum(1 for x in ts if t <= x < t + 60.0))
    H.R["numbers"][p + "state_changes_max_per_60s_incl_idle_wander"] = flap
    H.R["numbers"][p + "night"] = dict(max_frac_of_nearest_lit_radius=round(frac_max, 2), max_dist_from_this_fire_cm=round(dist_max), states_seen=states,
                                         radius_cm=round(R), samples=samples, trace_every_10s=trace, logs=[lines(u)[:6] for u in free[:3]])
    # dawn
    sky.set_hour(8.0); await H.sleep(1.0)
    ok(p + "dawn_free_again_must_stay_false", not any(u.must_stay_in_light() for u in free) and not sky.is_dark(), [u.must_stay_in_light() for u in free])
    t2 = now(); far = 0.0; moved_out = 0
    while now() - t2 < 120.0:
        for u in free:
            far = max(far, lit_frac(pos(u)))
        await H.sleep(0.5)
    H.R["numbers"][p + "dawn_max_frac_of_lit_radius_in_120s"] = round(far, 2)
    sky.set_hour(12.0)
    for u in free: u.set_held_still(True)


async def night_orders():
    """Orders into the dark and own/ordered jobs at nightfall (Large fire, else any)."""
    sky = CTX["sky"]
    size = "Large" if "Large" in CTX["fires"] else list(CTX["fires"].keys())[0]
    fl, R = CTX["fires"][size][1], CTX["fires"][size][2]
    U = CTX["U"]
    # --- move order 20 m into the dark: carried out, then it returns
    sky.set_hour(12.0); await H.sleep(0.8)
    u = U[0]
    await calm((u,)); chances(U)
    # direction: away from every other fire (try 8 directions, keep a dark spot 20 m past the rim whose nearest light is this fire)
    dest = None
    for deg in range(0, 360, 45):
        c = near(fl, R + 2000, deg)
        nl = nearest(c)
        if nl and d2(nl[0], fl) < 5.0 and not sky.is_lit(c) and ground(c) is not None: dest = ground(c); break
    ok("t5_move_order_has_a_dark_destination", dest is not None, str(dest))
    if dest is not None:
        put(u, near(fl, 200, 0)); sky.set_hour(0.0); await H.sleep(1.5)
        select(u); pc().issue_move_order_to(dest)
        await H.sleep(0.3)
        dmin = 1e9; must_seen = False; t0 = now(); order_seen = order(u)
        while now() - t0 < 60.0:
            dmin = min(dmin, d2(pos(u), dest))
            if order(u) != "NONE": must_seen |= u.must_stay_in_light()
            if order(u) == "NONE" and dmin < 400: break
            await H.sleep(0.25)
        H.R["numbers"]["t5_move_order"] = dict(order_after_issue=order_seen, closest_cm=round(dmin), seconds=round(now() - t0, 1), dest_lit=bool(sky.is_lit(dest)))
        ok("t5_move_order_into_dark_is_carried_out_within_2m", dmin <= 200.0, round(dmin))
        ok("t5_move_order_unit_does_not_stay_in_light_rule_while_ordered", not must_seen, must_seen)
        back = await gwait(lambda: lit(u), 90.0)
        ok("t5_after_the_order_it_returns_to_the_light_within_90s", back, [lit(u), state(u), order(u)])
    # --- ordered gatherer at nightfall keeps working (dark rock)
    sky.set_hour(12.0); await H.sleep(0.8)
    rocks = dark_resources("ROCK", 15)
    g = CTX["U"][1]
    await calm((g,)); chances(U)
    if not rocks:
        H.R["numbers"]["t5_ordered_gatherer"] = "no dark rock with 15+ units in the level"
    else:
        rk = rocks[0]
        put(g, near(rk.get_actor_location(), 200, 0)); await H.sleep(0.5)
        select(g); pc().issue_gather_order(rk)
        started = await gwait(lambda: working(g, rk), 90.0)
        a0 = rk.get_amount(); sky.set_hour(0.0); await H.sleep(1.0)
        a1 = rk.get_amount(); must = False; kept = True; t0 = now()
        while now() - t0 < 120.0:
            must |= g.must_stay_in_light(); kept &= (g.get_gather_target() == rk or rk.get_amount() == 0)
            await H.sleep(0.5)
        a2 = rk.get_amount()
        H.R["numbers"]["t5_ordered_gatherer"] = dict(rock=rk.get_name(), started=started, amount_at_dusk=a1, amount_after_120s=a2, bag=g.get_carried_total(), state=state(g), lit_now=lit(g), order=order(g))
        ok("t5_ordered_gatherer_started_by_day", started, started)
        ok("t5_ordered_gatherer_keeps_working_all_night", started and kept and not must and (a2 < a1 or g.get_carried_total() > 0), [kept, must, a1, a2, g.get_carried_total()])
        sky.set_hour(12.0)
    # --- own gather job in the dark: paused, not dropped, resumed at dawn
    sky.set_hour(12.0); await H.sleep(0.8)
    woods = dark_resources("WOOD", 30)
    o = CTX["U"][2]
    await calm((o,)); chances(U)
    if not woods:
        H.R["numbers"]["t5_own_job"] = "no dark wood with 30+ units"
    else:
        wd = woods[0]
        put(o, near(wd.get_actor_location(), 200, 0)); await H.sleep(0.5)
        o.set_gather_target(wd)
        w_start = wd.get_amount()
        worked = await gwait(lambda: working(o, wd) or wd.get_amount() < w_start, 150.0)
        ok("t5_own_job_is_worked_by_day", worked, [state(o), o.get_working_resource() is not None])
        # the nomad may have swapped my job for one of its own choice by day: put the wood back and wait until it works it again
        for _ in range(4):
            if o.get_gather_target() == wd and working(o, wd): break
            o.set_gather_target(wd)
            await gwait(lambda: working(o, wd), 60.0)
        H.R["numbers"]["t5_own_job_on_the_wood_at_dusk"] = bool(o.get_gather_target() == wd and working(o, wd))
        sky.set_hour(0.0); await H.sleep(1.0)
        await gwait(lambda: lit(o), 60.0)      # leaves for the light
        arrived_lit = lit(o)
        w0 = wd.get_amount(); t0 = now(); kept = True; tseen = []
        while now() - t0 < 60.0:
            tg = o.get_gather_target(); tn = tg.get_name() if tg else "-"
            if not tseen or tseen[-1] != tn: tseen.append(tn)
            kept &= (tg == wd)
            await H.sleep(0.5)
        H.R["numbers"]["t5_own_job_targets_seen_at_night"] = tseen; H.R["numbers"]["t5_own_job_log"] = lines(o)[:8]
        w1 = wd.get_amount()
        H.R["numbers"]["t5_own_job"] = dict(wood=wd.get_name(), at_light=arrived_lit, amount_before=w0, amount_after=w1, state=state(o), kept=kept)
        ok("t5_own_job_in_the_dark_goes_to_the_light", arrived_lit, state(o))
        ok("t5_own_job_in_the_dark_is_paused_not_dropped", kept and w1 == w0 and arrived_lit, [kept, w0, w1])
        sky.set_hour(8.0); await H.sleep(1.0)
        def snap():
            try: ms = str(o.get_controller().get_move_status().name)
            except Exception as e: ms = "?" + repr(e)[:30]
            return [round(now() - t_dawn), state(o), round(d2(pos(o), wd.get_actor_location())), round(o.get_velocity().length()), ms, lit(o), o.must_stay_in_light(), o.should_go_to_light(),
                    round(100.0 * o.get_stamina() / o.get_max_stamina(), 1), o.is_exhausted(), (o.get_gather_target().get_name() if o.get_gather_target() else "-"), lines(o)[:2]]
        t_dawn = now(); dtr = []; nxt = 0.0; res = False
        while now() - t_dawn < 150.0:
            if working(o, wd) or wd.get_amount() < w1: res = True; break
            if now() - t_dawn >= nxt: nxt += 15.0; dtr.append(snap())
            await H.sleep(0.25)
        H.R["numbers"]["t5_dawn_resume_trace"] = dtr
        ok("t5_own_job_resumes_at_dawn_within_150s", res, [res, state(o), w1, wd.get_amount()])
        sky.set_hour(12.0)
    # --- full bag with the stockpile in the dark: stays in the light, bag kept (own job)
    await H.sleep(0.5)
    f = CTX["U"][3]
    await calm((f,)); chances(U)
    if woods:
        sky.set_hour(0.0); await H.sleep(1.0)
        put(f, near(fl, 300, 90)); f.add_carried(WOOD, 10)
        f.set_gather_target(woods[min(1, len(woods) - 1)])
        s0 = {i: stock(CTX["patch"], t) for i, t in enumerate((WOOD, ROCK))}
        t0 = now(); outn = 0; n = 0
        while now() - t0 < 60.0:
            n += 1; outn += 0 if lit(f) else 1
            await H.sleep(0.5)
        ok("t5_full_bag_dark_stockpile_waits_in_the_light", outn == 0 and f.get_carried_total() == 10 and f.get_gather_target() is not None,
           [outn, n, f.get_carried_total(), state(f)])
        sky.set_hour(12.0)
    # --- a lit resource: it takes lit work. Move a campfire next to a resource (runtime only, put back after)
    cand = res_of("WOOD")
    if cand and "Medium" in CTX["fires"] or "Small" in CTX["fires"]:
        fname = "Medium" if "Medium" in CTX["fires"] else "Small"
        fa, floc0, fR = CTX["fires"][fname]
        target = None
        for r in res_of("WOOD"):
            if r.get_amount() >= 30 and lit_frac(r.get_actor_location()) > 1.5: target = r; break
        if target is not None:
            tl = target.get_actor_location()
            old = fa.get_actor_location()
            fa.set_actor_location(ue.Vector(tl.x, tl.y, old.z), False, True)
            await H.sleep(0.5)
            is_lit_now = bool(sky.is_lit(tl))
            lw = CTX["U"][4]
            await calm((lw,)); chances(U)
            sky.set_hour(0.0); await H.sleep(1.0)
            put(lw, near(tl, 250, 0)); await H.sleep(0.5)
            lw.set_gather_target(target)
            a0 = target.get_amount()
            workedn = await gwait(lambda: working(lw, target) or target.get_amount() < a0, 150.0)
            a1 = target.get_amount()
            inside = lit(lw)
            fa.set_actor_location(old, False, True); await H.sleep(0.3)
            H.R["numbers"]["t5_lit_job"] = dict(wood=target.get_name(), resource_lit=is_lit_now, working=workedn, amount0=a0, amount1=a1, unit_lit=inside)
            if is_lit_now:
                ok("t5_lit_resource_is_worked_at_night_inside_the_light", workedn and inside, [workedn, a0, a1, inside])
            else:
                H.R["numbers"]["t5_lit_job_not_testable"] = "moved fire did not light the wood (is_lit false)"
            sky.set_hour(12.0)


async def night_needs():
    sky = CTX["sky"]; U = CTX["U"]; patch = CTX["patch"]
    size = "Large" if "Large" in CTX["fires"] else list(CTX["fires"].keys())[0]
    fl, R = CTX["fires"][size][1], CTX["fires"][size][2]
    sky.set_hour(12.0); await H.sleep(0.8)
    a, b, c, d = U[0], U[1], U[2], U[3]
    await calm((a, b, c, d)); chances(U)
    set_stock(patch, W, 10)
    wl = [ (r.get_actor_location(), lit_frac(r.get_actor_location())) for r in res_of("WATER")]
    H.R["numbers"]["t5_needs_setup"] = dict(patch_lit=lit_frac(patch.get_actor_location()) <= 1.0, water_lit_frac=[round(x[1], 1) for x in wl])
    # A: Thirsty 60, only dark water: stays in the light
    for u in (a, b, c, d):
        u.get_status().set_frozen(True)
    put(a, near(fl, 250, 0)); put(b, near(fl, 250, 120)); put(c, near(fl, 250, 240))
    sky.set_hour(0.0); await H.sleep(1.0)
    setneed(a, TH, 60.0)
    t0 = now(); outn = 0; n = 0; need_min = 999
    while now() - t0 < 60.0:
        n += 1; outn += 0 if lit(a) else 1; need_min = min(need_min, need(a, W))
        await H.sleep(0.5)
    ok("t5_thirsty_60_dark_water_stays_in_the_light", outn == 0 and need_min >= 59.0, [outn, n, need_min, state(a)])
    setneed(a, TH, 0.0)
    # B: Thirsty 85 with nothing lit: goes into the dark, drinks, comes back
    b.get_status().set_frozen(False); clear_supply(b); setneed(b, TH, 85.0)
    went_dark = False; drank = False; seen = []; t0 = now(); d_patch_min = 1e9
    while now() - t0 < 200.0:
        s = state(b)
        if not seen or seen[-1] != s: seen.append(s)
        went_dark |= not lit(b)
        d_patch_min = min(d_patch_min, d2(pos(b), patch.get_actor_location()))
        if need(b, W) < 80.0: drank = True; break
        await H.sleep(0.25)
    H.R["numbers"]["t5_thirsty_85"] = dict(went_dark=went_dark, drank=drank, states=seen[:12], closest_to_stockpile_cm=round(d_patch_min), need=need(b, W))
    ok("t5_thirsty_85_goes_into_the_dark_and_drinks", went_dark and drank, [went_dark, drank, seen[:8]])
    tr = []; t0 = now(); back = False; nxt = 0.0
    while now() - t0 < 300.0:
        if lit(b): back = True; break
        if now() - t0 >= nxt:
            nxt += 15.0
            try: ms = str(b.get_controller().get_move_status().name)
            except Exception as e: ms = "?" + repr(e)[:30]
            tr.append([round(now() - t0), state(b), round(lit_frac(pos(b)), 2), [round(pos(b).x), round(pos(b).y)], round(b.get_velocity().length()), ms, b.must_stay_in_light(), b.should_go_to_light(), need(b, W), round(100.0 * b.get_stamina() / b.get_max_stamina(), 1), b.is_exhausted(), order(b), lines(b)[:2]])
        await H.sleep(0.25)
    H.R["numbers"]["t5_after_drink_trace"] = tr
    ok("t5_after_drinking_it_is_back_in_the_light_within_300s", back, [lit(b), state(b), need(b, W)])
    b.get_status().set_frozen(True); setneed(b, TH, 0.0)
    # C: Tired 20 % in the dark: light first, then rests there. 0 %: rests where it stands.
    dk = None
    for deg in range(0, 360, 30):
        c0 = near(fl, R + 900, deg); nl = nearest(c0)
        if nl and d2(nl[0], fl) < 5.0 and not sky.is_lit(c0) and ground(c0) is not None: dk = c0; break
    if dk is not None:
        put(c, dk); await H.sleep(0.5); set_stam(c, 20.0)
        t0 = now(); lit_at_rest = None; seen = []
        while now() - t0 < 90.0:
            s = state(c)
            if not seen or seen[-1] != s: seen.append(s)
            if s == "Resting": lit_at_rest = lit(c); break
            await H.sleep(0.25)
        ok("t5_tired_in_the_dark_goes_to_the_light_before_resting", lit_at_rest is True, [lit_at_rest, seen])
        c.add_stamina(c.get_max_stamina(), True)
        await H.sleep(0.5)
        put(d, dk); await H.sleep(0.5); start = pos(d)
        d.add_stamina(-d.get_max_stamina(), True)
        await H.sleep(2.0)
        moved = d2(pos(d), start)
        ok("t5_exhausted_rests_where_it_stands", state(d) == "Resting" and moved < 300 and not lit(d), [state(d), round(moved), lit(d)])
    else:
        H.R["numbers"]["t5_tired_not_testable"] = "start spot is lit"
    sky.set_hour(12.0)
    for u in (a, b, c, d): u.add_stamina(u.get_max_stamina(), True)


async def night_nolight():
    sky = CTX["sky"]; U = CTX["U"]
    size = "Large" if "Large" in CTX["fires"] else list(CTX["fires"].keys())[0]
    fl, R = CTX["fires"][size][1], CTX["fires"][size][2]
    sky.set_hour(12.0); await H.sleep(0.8)
    free = U[:4]
    await calm(free); chances(U)
    spots = ring_spots(fl, R, 4)
    for u, s in zip(free, spots): put(u, s)
    comps = []
    for a in GS.get_all_actors_of_class(CTX["w"], ue.Actor):
        if a.get_class().get_name().startswith("BP_Campfire_"):
            for c in a.get_components_by_class(ue.PointLightComponent): comps.append((c, c.is_visible()))
    sky.set_hour(0.0); await H.sleep(1.0)
    with_light = [u.must_stay_in_light() for u in free]
    for c, _ in comps: c.set_visibility(False)
    await H.sleep(0.6)
    no_light = [u.must_stay_in_light() for u in free]; go = [u.should_go_to_light() for u in free]
    start = [pos(u) for u in free]
    await gwait(lambda: False, 40.0)
    moved_somewhere = [round(d2(pos(u), s)) for u, s in zip(free, start)]
    states = [state(u) for u in free]
    toward = [d2(pos(u), fl) < d2(s, fl) - 800 for u, s in zip(free, start)]
    for c, v in comps: c.set_visibility(v)
    await H.sleep(0.6)
    again = [u.must_stay_in_light() for u in free]
    H.R["numbers"]["t5_no_light"] = dict(lights_hidden=len(comps), with_light=with_light, no_light=no_light, go=go, moved_cm=moved_somewhere, states=states, toward_fire=toward, light_back=again)
    ok("t5_with_a_light_the_rule_is_on", all(with_light) and len(spots) >= 4, with_light)
    ok("t5_no_light_on_the_map_the_rule_is_off", len(comps) > 0 and not any(no_light) and not any(go), [no_light, go])
    ok("t5_no_light_nobody_walks_to_the_old_fire", not any(toward), toward)
    ok("t5_light_back_the_rule_is_on_again", all(again), again)
    sky.set_hour(12.0)


def navpt(x, y, z):
    """Navmesh point near (x, y, z) as a Vector, or None (the raw shape differs between UE builds)."""
    try:
        r = ue.NavigationSystemV1.project_point_to_navigation(CTX["w"], ue.Vector(x, y, z), None, None, ue.Vector(120, 120, 400))
    except Exception:
        return None
    if isinstance(r, tuple):
        if r and r[0] is False: return None
        r = [v for v in r if hasattr(v, "x")]
        r = r[0] if r else None
    return r if (r is not None and hasattr(r, "x")) else None


async def night_nopath():
    """Q6 fix: a nomad with no walkable path to the light says "Getting dark" ONCE per night, and again the next night."""
    sky = CTX["sky"]; U = CTX["U"]
    size = "Large" if "Large" in CTX["fires"] else list(CTX["fires"].keys())[0]
    fl, R = CTX["fires"][size][1], CTX["fires"][size][2]
    sky.set_hour(12.0); await H.sleep(0.8)
    a = U[0]
    await calm((a,)); chances(U)
    home = navpt(fl.x, fl.y, fl.z)
    pocket = None; tried = 0
    for gx in range(-7000, 7001, 500):
        for gy in range(-7000, 7001, 500):
            p = navpt(gx, gy, fl.z)
            if p is None or lit_frac(p) <= 1.05: continue
            nl = nearest(p)
            if nl is None or d2(p, nl[0]) < nl[1] + 1200: continue
            if any(d2(p, r.get_actor_location()) < 1200 for r in GS.get_all_actors_of_class(CTX["w"], ue.NomadsResource)): continue
            tried += 1
            hm = navpt(nl[0].x, nl[0].y, nl[0].z)
            try:
                pth = ue.NavigationSystemV1.find_path_to_location_synchronously(CTX["w"], p, hm, None, None)
            except Exception:
                continue
            if not (pth and pth.is_valid()) or pth.is_partial():
                pocket = p; break
        if pocket: break
    H.R["numbers"]["t5_nopath_pocket"] = dict(tried=tried, spot=[round(pocket.x), round(pocket.y), round(pocket.z)] if pocket else None)
    if pocket is None:
        H.R["numbers"]["t5_nopath_not_testable"] = "no navmesh pocket without a path to the fire found"; return
    base = [l for l in lines(a)]
    a.teleport(ue.Vector(pocket.x, pocket.y, pocket.z + 95.0), a.get_actor_rotation()); await H.sleep(0.5)
    def dark_lines(): return [l for l in lines(a) if "Getting dark" in l and l not in base]
    H.R['numbers']['t5_nopath_start'] = [round(pos(a).x), round(pos(a).y), round(pos(a).z), round(lit_frac(pos(a)), 2), lit(a), state(a), order(a)]
    sky.set_hour(0.0)
    await H.sleep(1.0)
    H.R['numbers']['t5_nopath_after1s'] = [round(pos(a).x), round(pos(a).y), round(lit_frac(pos(a)), 2), lit(a), state(a), a.must_stay_in_light(), a.should_go_to_light(), lines(a)[:3]]
    await gwait(lambda: False, 150.0)
    H.R['numbers']['t5_nopath_end1'] = [round(pos(a).x), round(pos(a).y), round(lit_frac(pos(a)), 2), lit(a), state(a)]
    n1 = len(dark_lines()); stuck = pos(a)
    if lit(a):  # it reached the light: there WAS a path, so this run says nothing about "no path"
        H.R["numbers"]["t5_nopath_not_testable"] = "the nomad found a path to the light (teleport into the pocket does not land); no check made"
        sky.set_hour(12.0); return
    ok("t5_no_path_night1_logged_once", n1 == 1, [n1, dark_lines()[:3], state(a), lit(a)])
    sky.set_hour(12.0)
    await gwait(lambda: False, 90.0)
    base = list(lines(a)); n_before = len([l for l in base if "Getting dark" in l])
    a.teleport(ue.Vector(stuck.x, stuck.y, stuck.z), a.get_actor_rotation()); await H.sleep(0.5)  # it strolled during the day: back to where night 1 left it
    H.R['numbers']['t5_nopath_night2_start'] = [round(pos(a).x), round(pos(a).y), round(lit_frac(pos(a)), 2), lit(a)]
    sky.set_hour(0.0)
    await gwait(lambda: False, 150.0)
    n2 = len([l for l in lines(a) if "Getting dark" in l])
    H.R["numbers"]["t5_nopath_lines_end"] = lines(a)[:12]
    ok("t5_no_path_night2_says_it_again_once", n2 == n_before + 1, [n_before, n2, state(a), lit(a)])
    sky.set_hour(12.0)


# ------------------------------------------------------------------ T6: counts at the moment of decision
def expect(setting, factor):
    if setting <= 0: return 0.0
    if setting >= 1: return 1.0
    return min(1.0, setting * factor)

async def t6_roll():
    sky = CTX["sky"]; U = CTX["U"]
    sky.set_hour(12.0); await H.sleep(0.5)
    await calm(())
    wood = [r for r in res_of("WOOD") if r.get_amount() >= 30][0]
    N = 1000
    fac = [round(float(u.get_editor_property("boredom_factor")), 3) for u in U]
    H.R["numbers"]["t6_boredom_factors"] = fac
    ok("t6_nomads_differ_in_patience", len(set(fac)) >= 8 and max(fac) - min(fac) > 0.4, [min(fac), max(fac), len(set(fac))])
    for u in U: u.set_gather_target(wood); clear_bag(u)
    table = {}
    for name, wo, dp in (("wander_only_25", 0.25, 0.0), ("deliver_only_25", 0.0, 0.25), ("both_12_5", 0.125, 0.125), ("none_0", 0.0, 0.0), ("wander_1", 1.0, 0.0), ("deliver_1", 0.0, 1.0)):
        shares = []
        for u, f in zip(U, fac):
            chances([u], wo=wo, dp=dp)
            n = 0
            for _ in range(N):
                u.roll_boredom()
                if u.get_units_until_bored() > 0: n += 1
            shares.append(round(n / N, 3))
        exp = [round(min(1.0, expect(wo, f) + expect(dp, f)), 3) for f in fac]
        table[name] = dict(share=shares, expected=exp)
        tol = 0.0 if name in ("none_0",) else (0.0 if wo >= 1 or dp >= 1 else 0.06)
        bad = [(i, s, e) for i, (s, e) in enumerate(zip(shares, exp)) if abs(s - e) > tol]
        ok("t6_roll_%s_each_nomad_matches_setting_times_its_factor" % name, not bad, bad or "12 nomads x %d rolls, tolerance %.2f" % (N, tol))
        if name in ("wander_only_25", "deliver_only_25", "both_12_5"):
            mean = sum(shares) / len(shares)
            ok("t6_roll_%s_mean_is_about_the_setting" % name, abs(mean - 0.25) < 0.05, round(mean, 3))
            ok("t6_roll_%s_nomads_differ" % name, max(shares) - min(shares) > 0.12, [min(shares), max(shares)])
    H.R["numbers"]["t6_roll_table"] = table
    for u in U: u.clear_gather_target()


async def isolate(spot, keep, radius=2500.0):
    """All other nomads on a ring `radius` cm from spot (held still), so `keep` have no one near."""
    others = [u for u in CTX["U"] if u not in keep]
    cand = []
    for r in (1500.0, 2000.0, 2500.0, 3000.0, 3500.0):
        for deg in range(0, 360, 10):
            c0 = near(spot, r, deg)
            if ground(c0) is not None: cand.append(c0)
    for i, u in enumerate(others):
        put(u, cand[(i * max(1, len(cand) // max(1, len(others)))) % len(cand)]) if cand else None
        u.set_held_still(True)
    await H.sleep(0.4)

def parse_spot(r):
    """pick_space_spot -> (success, Vector); the tuple shape is recorded once."""
    H.R["numbers"].setdefault("pick_space_spot_raw", repr(r)[:140])
    if r is None: return (False, None)
    if isinstance(r, ue.Vector): return (True, r)
    if isinstance(r, tuple):
        v = [x for x in r if isinstance(x, ue.Vector)]
        b = [x for x in r if isinstance(x, bool)]
        if v:
            if b: return (b[0], v[0])
            return (abs(v[0].x) + abs(v[0].y) > 1.0, v[0])
        return (bool(r[0]), None)
    return (bool(r), None)

async def t6_space():
    sky = CTX["sky"]; U = CTX["U"]
    sky.set_hour(12.0); await H.sleep(0.5)
    await calm(())
    S = pos(U[0]); S = ue.Vector(S.x, S.y, S.z)
    N = 600
    fac = [round(float(u.get_editor_property("space_factor")), 3) for u in U]
    H.R["numbers"]["t6_space_factors"] = fac
    ok("t6_nomads_differ_in_need_for_space", len(set(fac)) >= 8 and max(fac) - min(fac) > 0.4, [min(fac), max(fac), len(set(fac))])
    res = {"25": [], "0": [], "far": [], "1": []}; dist_all = []; dist_old = []; off_s = []   # dist_all: from the nomad's own position (what the game measures); dist_old: from S; off_s: how far each nomad stood from S
    for i, u in enumerate(U):
        nb = U[(i + 1) % len(U)]
        await isolate(S, (u, nb))
        put(u, S); put(nb, near(S, 200, 0)); await H.sleep(0.3)
        for key, setting, nbdist in (("25", 0.25, 200), ("0", 0.0, 200), ("far", 1.0, 2000), ("1", 1.0, 200)):
            if key == "1" and i > 2: continue
            chances([u], sp=setting)
            for deg in range(0, 360, 30):
                put(nb, near(S, nbdist, deg)); await H.sleep(0.1)
                if abs(d2(pos(nb), S) - nbdist) < 150: break
            others_min = min(d2(pos(x), S) for x in U if x is not u)
            if (nbdist >= 1000 and others_min < 1000) or (nbdist < 1000 and abs(others_min - nbdist) > 150): res.setdefault("bad_setup", []).append([i, key, round(others_min)])
            n = 0
            for _ in range(N if key != "1" else 200):
                me = pos(u); me = ue.Vector(me.x, me.y, me.z)   # read just before the call
                okp, sp = parse_spot(u.pick_space_spot())
                if okp:
                    n += 1
                    if sp is not None:
                        dist_all.append(d2(me, sp)); dist_old.append(d2(S, sp)); off_s.append(d2(me, S))
            res[key].append(round(n / (N if key != "1" else 200), 3))
    exp = [round(expect(0.25, f), 3) for f in fac]
    H.R["numbers"]["t6_space_table"] = dict(share_at_25=res["25"], expected=exp, at_0=res["0"], neighbour_20m_chance_1=res["far"], neighbour_2m_chance_1=res["1"],
                                             spot_distance_cm_min_max=[round(min(dist_all)), round(max(dist_all))] if dist_all else None,
                                             spot_distance_from_S_cm_min_max=[round(min(dist_old)), round(max(dist_old))] if dist_old else None,
                                             nomad_off_S_cm_max=round(max(off_s)) if off_s else None)
    bad = [(i, s, e) for i, (s, e) in enumerate(zip(res["25"], exp)) if abs(s - e) > 0.07]
    ok("t6_space_each_nomad_matches_25_percent_times_its_factor", not bad, bad or "12 nomads x %d tries, tolerance 0.07" % N)
    ok("t6_space_mean_is_about_the_setting", abs(sum(res["25"]) / 12.0 - 0.25) < 0.05, round(sum(res["25"]) / 12.0, 3))
    ok("t6_space_nomads_differ", max(res["25"]) - min(res["25"]) > 0.12, [min(res["25"]), max(res["25"])])
    ok("t6_space_chance_0_never", max(res["0"]) == 0.0, res["0"])
    bad_far = [b[0] for b in res.get("bad_setup", []) if b[1] == "far"]
    H.R["numbers"]["t6_space_bad_setup"] = res.get("bad_setup", [])
    ok("t6_space_neighbour_20m_away_never", all(x == 0.0 for j, x in enumerate(res["far"]) if j not in bad_far) and len(bad_far) <= 3, [res["far"], "setup not clean for", bad_far])
    ok("t6_space_chance_1_nearly_always_with_a_neighbour_2m_away", all(x >= 0.9 for x in res["1"]), res["1"])
    ok("t6_space_spot_is_5_to_10_m_away", bool(dist_all) and min(dist_all) >= 490.0 and max(dist_all) <= 1010.0, [round(min(dist_all)), round(max(dist_all))] if dist_all else None)
    for u in U: chances([u])


def put_at(u, centre, dist):
    """Put u `dist` cm from centre on floor+navmesh (tries 12 angles); True when it really stands within 100 cm of that distance."""
    for deg in range(0, 360, 30):
        c = near(centre, dist, deg)
        g = ground(c)
        if g is not None and put(u, c) and abs(d2(pos(u), centre) - dist) < 100: return True
    return False

def quiet_spot():
    """A floor+navmesh spot at least 18 m from every resource and 25 m from the fires (a nomad there has nothing to gather by itself)."""
    pts = [r.get_actor_location() for r in GS.get_all_actors_of_class(CTX["w"], ue.NomadsResource)]
    best = None; bd = 0.0
    for x in range(-6000, 6001, 500):
        for y in range(-4500, 4501, 500):
            p = ue.Vector(x, y, 0)
            md = min(d2(p, q) for q in pts)
            if md > bd and md >= 1800 and lit_frac(p) > 3.0:
                g = ground(p)
                if g is not None: best, bd = g, md
    H.R["numbers"]["t6_quiet_spot"] = [round(best.x), round(best.y), round(bd)] if best is not None else None
    return best

async def t6_space_rest():
    """Real rest, space chance 1, neighbour 3 m away: walks 5-10 m, then rests to 100 %."""
    sky = CTX["sky"]; U = CTX["U"]
    sky.set_hour(12.0); await H.sleep(0.5)
    S = quiet_spot()
    if S is None:
        ok("t6_real_rest_has_a_quiet_spot", False, "no spot 18 m from every resource"); return
    results = []
    GS.set_global_time_dilation(CTX["w"], 16.0)
    for k in range(3):
        u, nb = U[4 + k], U[8 + k]
        await calm((u,)); chances(U); chances([u], sp=1.0)
        for x in U:
            try: x.set_editor_property("rest_near_chance", 0.0)      # T11 must not interfere
            except Exception: pass
        await isolate(S, (u, nb))
        u.set_held_still(True); nb.set_held_still(True)             # both held until the case starts
        put(u, S); put_at(nb, S, 300); await H.sleep(0.5)
        u.set_held_still(False)
        u.get_status().set_frozen(False); u.clear_gather_target()     # the freeze cheat also stops stamina from coming back
        set_stam(u, 20.0)
        r = dict(unit=u.get_name(), seen=[], nb_cm=round(d2(pos(nb), pos(u))), start_stam=round(100.0 * u.get_stamina() / u.get_max_stamina()))
        base = set(lines(u)); t0 = now(); walked = False; still_since = None; stop_pos = None
        while now() - t0 < 120.0:
            s = state(u)
            if not r["seen"] or r["seen"][-1] != s: r["seen"].append(s)
            v = u.get_velocity().length()
            if v > 50: walked = True; still_since = None
            elif walked and still_since is None: still_since = now()
            if walked and still_since is not None and now() - still_since > 2.0: stop_pos = pos(u); break
            if not walked and now() - t0 > 20.0: break
            await H.sleep(0.1)
        r["walked"] = walked; r["walk_end_cm_from_start"] = round(d2(S, stop_pos)) if stop_pos is not None else None
        r["log"] = [l for l in lines(u) if l not in base and "space" in l.lower()][:2]
        s0 = u.get_stamina()
        full = await gwait(lambda: u.get_stamina() >= u.get_max_stamina() * 0.99, 700.0)
        r["rested_to_full"] = full; r["stamina_end"] = round(100.0 * u.get_stamina() / u.get_max_stamina()); r["final_moved_cm"] = round(d2(S, pos(u)))
        results.append(r)
        u.set_held_still(True)
    GS.set_global_time_dilation(CTX["w"], DIL)
    H.R["numbers"]["t6_real_rest_with_space"] = results
    good = [r for r in results if r["nb_cm"] <= 400]     # a neighbour at exactly 5 m (the limit) needs no walk
    H.R["numbers"]["t6_real_rest_setup_wrong_cases"] = [[r["unit"], r["nb_cm"]] for r in results if r["nb_cm"] > 400]
    if not good:
        H.R["numbers"]["t6_real_rest_not_testable"] = "setup wrong: neighbour never within 4 m (nb_cm %s); not judged" % [r["nb_cm"] for r in results]
        return
    results = good
    ok("t6_real_rest_walks_5_to_10_m_first", all(r["walked"] and r["walk_end_cm_from_start"] is not None and 480 <= r["walk_end_cm_from_start"] <= 1050 for r in results), [[r["walked"], r["walk_end_cm_from_start"], r["nb_cm"]] for r in results])
    ok("t6_real_rest_then_rests_to_100", all(r["rested_to_full"] for r in results), [r["rested_to_full"] for r in results])
    ok("t6_real_rest_logs_why", all(len(r["log"]) > 0 for r in results), [r["log"] for r in results])


# ------------------------------------------------------------------ T6: the real thing, with chance 1
async def run_jobs(specs, wait=150.0):
    """specs = dicts: u, rk, ordered, wo, dp, ob, thirsty, hungry. All start together; one polling loop; returns a result dict per spec."""
    sky = CTX["sky"]; patch = CTX["patch"]
    sky.set_hour(12.0); await H.sleep(0.5)
    us = [s["u"] for s in specs]
    await calm(tuple(us)); chances(CTX["U"])
    for e in (WOOD, W, P, ROCK): pass
    base = {t: stock(patch, t) for t in (WOOD, W, P, ROCK)}
    for s in specs:
        u = s["u"]; chances([u], wo=s.get("wo", 0), dp=s.get("dp", 0), sp=0, ob=s.get("ob", 0))
        if s.get("thirsty"): setneed(u, TH, s["thirsty"])
        if s.get("hungry"): setneed(u, HU, s["hungry"])
        put(u, near(s["rk"].get_actor_location(), 200, 40 * specs.index(s)))
    await H.sleep(0.6)
    for s in specs:
        u = s["u"]
        if s.get("ordered"):
            select(u); pc().issue_gather_order(s["rk"])
        else:
            u.set_gather_target(s["rk"])
        s["rec"] = dict(max_bag=0, bag_by_type={}, bored_line=None, bored_at=None, task_text=None, target_after=None, order_at_bored=None, tags=[], started=False,
                        want=s.get("want", ""), tag_trace=[], need_at_bored=None, delivered_after=None, bag_zero_after_bored=False); s["order_at_issue"] = order(u); s["base"] = set(lines(u))
    t0 = now()
    while now() - t0 < wait:
        done = True
        for s in specs:
            u, r = s["u"], s["rec"]
            r["max_bag"] = max(r["max_bag"], u.get_carried_total())
            for t in (WOOD, W, P):
                r["bag_by_type"][t.name] = max(r["bag_by_type"].get(t.name, 0), u.get_carried_amount(t))
            if not r["started"] and u.get_working_resource() == s["rk"]: r["started"] = True
            if s.get("thirsty"): setneed(u, TH, s["thirsty"])
            if s.get("hungry"): setneed(u, HU, s["hungry"])
            if r["bored_line"] is None and state(u) == "Gathering" and len(r["tag_trace"]) < 12 and now() - t0 >= 5.0 * len(r["tag_trace"]):
                r["tag_trace"].append([round(now() - t0)] + list(tag(u)) + [order(u), u.get_gather_target().get_name() if u.get_gather_target() else "-", need(u, W), need(u, P)])
                if not r["tags"] and state(u) == "Gathering" and u.get_working_resource() == s["rk"]: r["tags"].append(tag(u))
            if r["bored_line"] is None:
                for l in lines(u):
                    if "Got bored" in l and l not in s["base"]:
                        r["bored_line"] = l; r["bored_at"] = now() - t0; r["task_text"] = text(u); r["order_at_bored"] = order(u); r["need_at_bored"] = [need(u, W), need(u, P)]; break
            elif r["delivered_after"] is None and any(("Delivered" in l and l not in s["base"]) for l in lines(u)):
                r["delivered_after"] = [l for l in lines(u) if "Delivered" in l][0]
            if r["bored_line"] is not None and u.get_carried_total() == 0 and r["bored_at"] is not None and now() - t0 > r["bored_at"] + 2.0: r["bag_zero_after_bored"] = True
            if r["bored_line"] is not None and r["target_after"] is None and now() - t0 > r["bored_at"] + 25.0:
                r["target_after"] = (u.get_gather_target() is not None); r["text_after_25s"] = text(u)
            fin = (r["bored_line"] is not None and r["target_after"] is not None and (not s.get("dp") or s.get("wo") or r["delivered_after"] is not None)) \
                or (r["bored_line"] is None and r["max_bag"] >= 10 and now() - t0 > 60.0 and s.get("expect_never"))
            if not fin: done = False
        if done: break
        await H.sleep(0.25)
    for s in specs:
        r = s["rec"]; u = s["u"]
        r["final_bag"] = u.get_carried_total(); r["order_end"] = order(u); r["stock_delta"] = {t.name: stock(patch, t) - base[t] for t in (WOOD, W, P, ROCK)}
        r["name"] = s["name"]; r["seconds"] = round(now() - t0)
    return [s["rec"] for s in specs]


async def t6_jobs():
    U = CTX["U"]; patch = CTX["patch"]
    woods = sorted([r for r in res_of("WOOD") if r.get_amount() >= 30], key=lambda r: d2(r.get_actor_location(), patch.get_actor_location()))
    waters = res_of("WATER")
    grass = sorted([r for r in res_of("PLANTS") if r.get_amount() >= 6], key=lambda r: d2(r.get_actor_location(), patch.get_actor_location()))
    if len(woods) < 6 or not waters or len(grass) < 2:
        ok("t6_jobs_level_has_resources", False, [len(woods), len(waters), len(grass)]); return
    set_stock(patch, W, 0); set_stock(patch, P, 0)      # nothing to drink or eat: the need stays what the test set
    specs = [
        dict(name="own_wander_off_1", u=U[0], rk=woods[0], ordered=False, wo=1.0),
        dict(name="own_deliver_part_1", u=U[1], rk=woods[1], ordered=False, dp=1.0),
        dict(name="ordered_wood_wander_off_1", u=U[2], rk=woods[2], ordered=True, wo=1.0),
        dict(name="ordered_water_thirsty60_both_1", u=U[3], rk=waters[0], ordered=True, wo=1.0, dp=1.0, thirsty=60.0, expect_never=True),
        dict(name="ordered_plants_hungry60_both_1", u=U[4], rk=grass[0], ordered=True, wo=1.0, dp=1.0, hungry=60.0, expect_never=True),
        dict(name="ordered_wood_while_thirsty60_both_1", u=U[5], rk=woods[3], ordered=True, wo=1.0, dp=0.0, thirsty=60.0),
        dict(name="ordered_water_NOT_thirsty_wander_1", u=U[6], rk=waters[0], ordered=True, wo=1.0),
        dict(name="control_chances_0_own_wood", u=U[7], rk=woods[4], ordered=False, expect_never=True),
        dict(name="own_water_thirsty60_both_1", u=U[8], rk=waters[0], ordered=False, wo=1.0, dp=1.0, thirsty=60.0, expect_never=True),
    ]
    GS.set_global_time_dilation(CTX["w"], 16.0)        # one gathered unit takes about 60 game seconds: a bag is 10 minutes
    try:
        R = await run_jobs(specs, 750.0)
    finally:
        GS.set_global_time_dilation(CTX["w"], DIL)
    H.R["numbers"]["t6_jobs"] = R
    by = {r["name"]: r for r in R}
    a = by["own_wander_off_1"]
    ok("t6_wander_off_job_is_dropped_before_the_bag_is_full", a["bored_line"] is not None and a["max_bag"] < 10, [a["max_bag"], a["bored_line"]])
    ok("t6_wander_off_log_says_why", a["bored_line"] is not None and "wandering off" in a["bored_line"] and "dropped your order" not in a["bored_line"], a["bored_line"])
    ok("t6_wander_off_bag_kept_and_job_gone_for_25s", a["bored_line"] is not None and a["final_bag"] >= 1 and a["target_after"] is False, [a["final_bag"], a["target_after"]])
    ok("t6_wander_off_shows_bored_label", a["task_text"] is not None and "(bored" in a["task_text"] or (a["task_text"] is not None and "bored)" in a["task_text"]), a["task_text"])
    b = by["own_deliver_part_1"]
    ok("t6_deliver_part_bag_is_partly_filled_when_it_delivers", b["bored_line"] is not None and "delivering" in b["bored_line"] and 1 <= b["max_bag"] < 10, [b["max_bag"], b["bored_line"]])
    ok("t6_deliver_part_reaches_the_stockpile", b["delivered_after"] is not None and b["bag_zero_after_bored"] and b["max_bag"] > 0, [b["delivered_after"], b["bag_zero_after_bored"], b["max_bag"], b["bored_line"]])
    c = by["ordered_wood_wander_off_1"]
    ok("t6_ordered_gather_can_bore_log_says_dropped_your_order", c["bored_line"] is not None and "dropped your order" in c["bored_line"] and c["order_at_bored"] == "NONE" and c["order_end"] == "NONE",
       [c["bored_line"], c["order_at_bored"], c["order_end"]])
    d = by["ordered_water_thirsty60_both_1"]
    ok("t6_order_water_while_thirsty_is_never_dropped", d["bored_line"] is None and d["bag_by_type"].get("WATER", 0) >= 10,
       [d["bored_line"], d["bag_by_type"], d["need_at_bored"], d["tag_trace"][:4]])
    e = by["ordered_plants_hungry60_both_1"]
    ok("t6_order_plants_while_hungry_is_never_dropped", e["bored_line"] is None and e["bag_by_type"].get("PLANTS", 0) >= 3, [e["bored_line"], e["bag_by_type"], e["need_at_bored"], e["tag_trace"][:4]])
    f = by["ordered_wood_while_thirsty60_both_1"]
    ok("t6_order_wood_while_thirsty_is_not_a_need_so_it_bores", f["bored_line"] is not None and "dropped your order" in f["bored_line"], [f["bored_line"], f["bag_by_type"]])
    g = by["ordered_water_NOT_thirsty_wander_1"]
    ok("t6_order_water_without_thirst_bores", g["bored_line"] is not None and "dropped your order" in g["bored_line"], [g["bored_line"], g["max_bag"]])
    h = by["control_chances_0_own_wood"]
    ok("t6_all_chances_0_never_bored_bag_fills", h["bored_line"] is None and h["max_bag"] >= 10, [h["bored_line"], h["max_bag"]])
    i = by["own_water_thirsty60_both_1"]
    ok("t6_own_water_job_while_thirsty_is_never_dropped", i["bored_line"] is None and i["bag_by_type"].get("WATER", 0) >= 10, [i["bored_line"], i["bag_by_type"], i["need_at_bored"], i["tag_trace"][:4]])
    def seen(name, kind, src=None):
        return any(t[2] == kind and (src is None or t[1] == src) for t in by[name]["tag_trace"])
    ok("t6_tags_water_or_plants_gather_while_needy_is_survival", seen("ordered_water_thirsty60_both_1", "SURVIVAL") and seen("ordered_plants_hungry60_both_1", "SURVIVAL") and seen("own_water_thirsty60_both_1", "SURVIVAL"),
       {n: by[n]["tag_trace"][:3] for n in ("ordered_water_thirsty60_both_1", "ordered_plants_hungry60_both_1", "own_water_thirsty60_both_1")})
    ok("t6_tags_ordered_gather_is_ordered_forced", seen("ordered_wood_wander_off_1", "FORCED", "ORDERED"), by["ordered_wood_wander_off_1"]["tag_trace"][:4])
    ok("t6_tags_own_gather_not_needy_is_autonomous_enrichment", seen("control_chances_0_own_wood", "ENRICHMENT", "AUTONOMOUS"), by["control_chances_0_own_wood"]["tag_trace"][:3])


async def t6_other():
    """Move and deliver orders (other_bored_chance 1) are dropped partway, bag unchanged; a deliver order while thirsty is never dropped."""
    sky = CTX["sky"]; U = CTX["U"]; patch = CTX["patch"]
    sky.set_hour(12.0); await H.sleep(0.5)
    m, d1, d2_ = U[0], U[1], U[2]
    await calm((m, d1, d2_)); chances(U)
    chances([m, d1, d2_], ob=1.0)
    set_stock(patch, W, 10); set_stock(patch, P, 10)
    S0 = pos(U[3]); S = ue.Vector(S0.x, S0.y, S0.z)
    put(m, S); put(d1, near(patch.get_actor_location(), 1200, 0)); put(d2_, near(patch.get_actor_location(), 1200, 120))
    d1.add_carried(WOOD, 3); d2_.add_carried(WOOD, 3)
    setneed(d2_, TH, 77.0)  # T4 (MS3): a need only from 75 %, 80 % is urgent and interrupts
    await H.sleep(0.6)
    dest = None
    for deg in range(0, 360, 20):
        c = near(S, 3000, deg); g = ground(c)
        if g is not None and reachable(ground(S), g): dest = g; break
    H.R["numbers"]["t6_other_dest"] = [round(dest.x), round(dest.y)] if dest is not None else None
    if dest is None:
        ok("t6_other_has_a_move_destination", False, "no reachable spot 30 m away"); return
    select(m); pc().issue_move_order_to(dest)
    d1.order_deliver_to_stockpile(patch)
    d2_.order_deliver_to_stockpile(patch)
    base = stock(patch, WOOD)
    old = {u.get_name(): set(lines(u)) for u in (m, d1, d2_)}
    rec = {u.get_name(): dict(bored=None, closest=1e9) for u in (m, d1, d2_)}
    t0 = now()
    while now() - t0 < 120.0:
        for u in (m, d1, d2_):
            r = rec[u.get_name()]
            if r["bored"] is None:
                for l in lines(u):
                    if "Got bored" in l and l not in old[u.get_name()]: r["bored"] = l; break
        rec[m.get_name()]["closest"] = min(rec[m.get_name()]["closest"], d2(pos(m), dest))
        if rec[m.get_name()]["bored"] is not None and rec[d1.get_name()]["bored"] is not None and d2_.get_carried_total() == 0: break
        if order(m) == "NONE" and order(d1) == "NONE" and order(d2_) == "NONE" and now() - t0 > 20: break
        await H.sleep(0.25)
    H.R["numbers"]["t6_other"] = dict(move=rec[m.get_name()], deliver=rec[d1.get_name()], deliver_thirsty=rec[d2_.get_name()], bag_d1=d1.get_carried_total(), bag_d2=d2_.get_carried_total(),
                                       stock_delta=stock(patch, WOOD) - base, m_dist_to_dest=round(d2(pos(m), dest)))
    ok("t6_move_order_is_dropped_partway_and_logged", rec[m.get_name()]["bored"] is not None and d2(pos(m), dest) > 150, [rec[m.get_name()]["bored"], round(d2(pos(m), dest))])
    ok("t6_deliver_order_is_dropped_partway_bag_unchanged", rec[d1.get_name()]["bored"] is not None and d1.get_carried_total() == 3, [rec[d1.get_name()]["bored"], d1.get_carried_total()])
    ok("t6_deliver_order_while_thirsty_is_delivered_never_bored", rec[d2_.get_name()]["bored"] is None and d2_.get_carried_total() == 0, [rec[d2_.get_name()]["bored"], d2_.get_carried_total()])


# ------------------------------------------------------------------ main
async def body():
    w = await H.start_pie(3.0)
    if not w:
        H.R["errors"].append("PIE did not start"); return
    CTX["w"] = w
    try:
        U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
        CTX["U"] = U
        CTX["sky"] = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)[0]
        CTX["sky"].set_editor_property("hold_clock", True); CTX["sky"].set_hour(12.0)
        CTX["patch"] = sorted(GS.get_all_actors_of_class(w, ue.NomadsResourcePatch), key=lambda p: p.get_name())[0]
        fires = {}
        for a in GS.get_all_actors_of_class(w, ue.Actor):
            n = a.get_class().get_name()
            if n.startswith("BP_Campfire_"):
                loc = a.get_actor_location(); nl = nearest(loc)
                fires[n.split("_")[2]] = (a, ue.Vector(loc.x, loc.y, loc.z), nl[1] if nl else 0.0)
        CTX["fires"] = fires
        H.R["numbers"]["fires"] = {k: [round(v[1].x), round(v[1].y), round(v[2], 1)] for k, v in fires.items()}
        ok("twelve_nomads", len(U) == 12, len(U))
        ok("lit_radius_grows_with_fire_size", all(k in fires for k in ("Small", "Medium", "Large")) and fires["Small"][2] < fires["Medium"][2] < fires["Large"][2],
           {k: round(v[2], 1) for k, v in fires.items()})
        chances(U)
        GS.set_global_time_dilation(w, DIL)
        await H.sleep(2.0)
        case = os.environ.get("QA_CASE", "")
        parts = {"night_small": lambda: night_case("Small"), "night_large": lambda: night_case("Large"), "orders": night_orders, "needs": night_needs, "nolight": night_nolight, "nopath": night_nopath,
                 "roll": t6_roll, "space": t6_space, "jobs": t6_jobs, "spacerest": t6_space_rest, "other": t6_other}
        for name in (case.split(",") if case else list(parts.keys())):
            H.R["numbers"]["part_" + name + "_started_at_game_s"] = round(now())
            await parts[name]()
        H.R["numbers"]["results"] = "done"
    finally:
        GS.set_global_time_dilation(w, 1.0)
        await H.end_pie()


H.start(body, RESULT)
