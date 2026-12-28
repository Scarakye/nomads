# Batch 3 behaviour checks, HEADLESS port of verify_batch3.py + verify_batch3_focus.py (ported by QA 2026-12-22).
# Items 5 (order override bug), 4 (rest rules), 2 (haul bands + deliver order), 7 (watching). Rules: Notes/nomad-behaviour.md "Batch 3".
# Run: Notes/qa-harness/run_headless.ps1 (see Notes/unreal-mcp-lessons.md "Headless Editor tests"). PIE only, nothing saved. 4x time dilation.
# Run 1 = the old verify_batch3 (stages one + two in one PIE). Run 2 (fresh PIE) = the old focus script; its order_breaks_watching
# check is named focus_order_breaks_watching. Result: nomads_v1/Saved/QA/behaviour/result.json
import math, sys, types
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
GS = ue.GameplayStatics
S = types.SimpleNamespace()
DIL = 4.0
ok = H.ok

tname = H.tname

def state(u): return tname(u.get_unit_state()).split(".")[-1]
def pct(u): return round(100.0 * u.get_stamina() / u.get_max_stamina(), 1)
def logs(u, n=8): return list(u.get_activity_log().get_lines())[:n]
def has_log(u, text): return any(text in l for l in u.get_activity_log().get_lines())
def put(u, loc):
    try: u.teleport(loc, u.get_actor_rotation())
    except Exception: u.set_actor_location(loc, False, True)
def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)
def near(base, dist, deg=0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return ue.Vector(base.x + c * dist, base.y + s * dist, base.z + 40.0)
def freeze(u, on): u.get_status().set_frozen(on)
def set_stam(u, p): u.add_stamina(p / 100.0 * u.get_max_stamina() - u.get_stamina(), True)
def wspeed(u): return round(u.get_editor_property("character_movement").get_editor_property("max_walk_speed"), 1)

def no_boredom(U):
    """MS1 T6 (build 3): bored nomads drop a job / deliver part / walk off before resting. These tests need nomads to do exactly what they
    are told, so the three Unit|Boredom chances go to 0 (Producer's instruction, 2026-12-23)."""
    for u in U:
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            u.set_editor_property(k, 0.0)

OBS = {}
def poll():
    if "u" not in OBS: return
    u3, u4, u5, u6 = OBS["u"]
    if state(u4) == "Resting": OBS["u4_rest"] = pct(u4)
    if state(u4) == "Moving" and "u4_rest" in OBS and "u4" not in OBS and not u4.is_exhausted(): OBS["u4"] = pct(u4)
    if state(u6) == "Resting": OBS["u6_rest"] = pct(u6)
    if state(u6) == "Moving" and "u6" not in OBS: OBS["u6"] = pct(u6)
    if state(u5) == "Resting": OBS["u5_rest"] = pct(u5)
    if state(u5) == "Gathering" and "u5" not in OBS: OBS.setdefault("u5_first_gathering_any", pct(u5))
    if state(u5) == "Gathering" and "u5_rest" in OBS and "u5" not in OBS: OBS["u5"] = pct(u5)   # first Gathering AFTER a rest
    if state(u3) != "Resting" and "u3" not in OBS: OBS["u3"] = pct(u3)

async def until(pred, timeout, step=0.1):
    # like H.until but polls the observer every step (headless: the whole test is one call, so waits are long)
    t = 0.0
    while t < timeout:
        poll()
        if pred(): return True
        await H.sleep(0.1); t += 0.1
    poll()
    return pred()

def res_of(w, typ):
    out = []
    for r in GS.get_all_actors_of_class(w, ue.NomadsResource):
        try:
            if r.is_work_site() or r.is_depleted(): continue
        except Exception: pass
        if r.get_resource_type().name.upper() == typ: out.append(r)
    return out

async def one(w):
    R = H.R
    await H.sleep(3.0)
    GS.set_global_time_dilation(w, DIL)
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    S.U = U
    no_boredom(U)
    R["numbers"]["nomads"] = len(U)
    u0 = U[0]
    # 1 readback
    rb = {k: round(u0.get_editor_property(k), 3) for k in ["tired_fraction", "resume_order_fraction", "resume_gather_order_fraction", "rest_until_fraction", "watch_start_range", "watch_chance", "watch_decision_interval", "watch_min_seconds", "watch_max_seconds"]}
    bands = [(round(b.up_to_fullness, 2), round(b.speed_multiplier, 2)) for b in u0.get_editor_property("haul_speed_bands")]
    ok("readback", rb == {"tired_fraction": 0.25, "resume_order_fraction": 0.5, "resume_gather_order_fraction": 1.0, "rest_until_fraction": 1.0, "watch_start_range": 500.0, "watch_chance": 0.3, "watch_decision_interval": 5.0, "watch_min_seconds": 60.0, "watch_max_seconds": 180.0} and bands == [(0.2, 1.0), (0.5, 0.85), (0.8, 0.6), (1.0, 0.3)], [rb, bands])
    for u in U: freeze(u, True)
    # 2 haul bands (U0, held still so it doesn't walk)
    u0.set_held_still(True)
    base = wspeed(u0); sp = {}
    ROCK = ue.NomadsResourceType.ROCK
    for n in [2, 3, 5, 6, 8, 9, 10]:
        u0.add_carried(ROCK, n - u0.get_carried_total()); sp[n] = wspeed(u0)
    u0.add_carried(ROCK, -u0.get_carried_total()); sp[0] = wspeed(u0)
    exp = {2: base, 3: base * .85, 5: base * .85, 6: base * .6, 8: base * .6, 9: base * .3, 10: base * .3, 0: base}
    ok("haul_bands", all(abs(sp[k] - exp[k]) < 1 for k in exp), sp)
    # 3 item 5: gathering a plant, then ordered to water -> walks to the water and gathers it
    grass, lake, rocks = res_of(w, "PLANTS"), res_of(w, "WATER"), res_of(w, "ROCK")
    R["numbers"]["res"] = [len(grass), len(lake), len(rocks)]
    u1 = U[1]; g = grass[0]
    put(u1, near(g.get_actor_location(), 150)); await H.sleep(0.3)
    u1.gather_resource(g)
    worked = await until(lambda: u1.get_working_resource() == g, 20)
    lk = min(lake, key=lambda r: d2(r.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location()))
    d0 = d2(lk.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location())
    u1.gather_resource(lk)
    await H.sleep(0.5)
    fake = u1.get_working_resource() == lk and d0 > 300
    d1 = d2(lk.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location())
    S.item5 = (u1, lk, d0)
    ok("item5_no_remote_gather", worked and not fake, {"worked_plant": worked, "dist_to_water_cm": round(d0), "working_water_at_once": fake, "state": state(u1)})
    # 4 deliver order (U2): gather job on a rock, 3 in the bag, order deliver to the patch
    u2 = U[2]; rk = rocks[0]
    put(u2, near(rk.get_actor_location(), 200)); await H.sleep(0.3)
    u2.gather_resource(rk)
    await H.sleep(0.5)
    u2.add_carried(ue.NomadsResourceType.WOOD, 3)
    patch = GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)[0]
    u2.order_deliver_to_stockpile(patch)
    await H.sleep(0.5)
    st_d = state(u2)
    delivered = await until(lambda: u2.get_carried_total() == 0, 40)
    back = await until(lambda: state(u2) == "Gathering" and u2.get_gather_target() == rk, 10)
    ok("deliver_order", st_d == "Delivering" and delivered and back, {"state_after_order": st_d, "bag0": delivered, "back_to_rock": back, "log": [l for l in logs(u2, 12) if "eliver" in l][:3]})
    # empty-bag order
    u2.order_deliver_to_stockpile(patch); ok("deliver_empty_bag_logs", has_log(u2, "bag is empty"))
    # 5 rest setup (unfrozen units)
    u3, u4, u5, u6 = U[3], U[4], U[5], U[6]
    for u in (u3, u4, u5, u6): freeze(u, False)
    set_stam(u3, 24)                                   # idle, tired -> rests to 100
    goal = patch.get_actor_location()
    # headless port: u4 is put 40 m from its goal first (the old script trusted the wanderer's random spot, so the walk could be 0 m)
    lp = lk.get_closest_point_to(u4.get_actor_location()); here = u4.get_actor_location()
    dd = max(d2(lp, here), 1.0); ux, uy = (here.x - lp.x) / dd, (here.y - lp.y) / dd
    far = ue.Vector(lp.x + ux * 400, lp.y + uy * 400, here.z)
    put(u4, ue.Vector(far.x + ux * 4000, far.y + uy * 4000, here.z + 40.0)); await H.sleep(0.3)
    u4.move_to_location(far); await H.sleep(0.2); set_stam(u4, 24)   # ordered walker, tired: keeps walking
    await H.sleep(0.4)
    ok("tired_ordered_walker_keeps_walking", state(u4) == "Moving", [state(u4), pct(u4), u4.get_active_order().name])
    ok("tired_idle_rests", state(u3) == "Resting", [state(u3), pct(u3)])
    # tired on their own, ordered in the same tick (before any rest can lift them above 25 %)
    set_stam(u5, 20); u5.gather_resource(rocks[-1])
    set_stam(u6, 20); u6.move_to_location(near(goal, 300, 200))
    ok("tired_on_own_gather_order_waits_100", u5.get_queued_order().name.upper() == "GATHER" and has_log(u5, "waits until stamina is 100%"), [u5.get_queued_order().name, logs(u5, 2)])
    ok("tired_on_own_move_order_waits_50", u6.get_queued_order().name.upper() == "MOVE" and has_log(u6, "waits until stamina is 50%"), [u6.get_queued_order().name, logs(u6, 2)])
    set_stam(u4, 0.5)   # exhausts on the walk
    OBS["u"] = (u3, u4, u5, u6)
    return True

async def two(w):
    R = H.R; U = S.U
    u1, lk, d0 = S.item5
    walked = await until(lambda: u1.get_working_resource() == lk, 30)
    ok("item5_walks_and_gathers_water", walked, {"state": state(u1), "dist_now": round(d2(lk.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location())), "log": [l for l in logs(u1, 6) if "Water" in l][:3]})
    u3, u4, u5, u6 = U[3], U[4], U[5], U[6]
    # exhausted walker resumes at 50 (first moment each unit left its rest, recorded by poll(); tolerance 45..56 because walking
    # drains 10/s x4 time and the poll is one frame late)
    await until(lambda: all(k in OBS for k in ("u3", "u4", "u5", "u6")), 90)
    ok("exhausted_move_resumes_at_50", "u4" in OBS and 45 <= OBS["u4"] <= 56, [OBS.get("u4"), OBS.get("u4_rest"), state(u4)])
    ok("queued_move_starts_at_50", "u6" in OBS and 45 <= OBS["u6"] <= 56, [OBS.get("u6"), OBS.get("u6_rest"), state(u6)])
    ok("queued_gather_starts_at_100", "u5" in OBS and OBS["u5"] >= 90, [OBS.get("u5"), OBS.get("u5_rest"), OBS.get("u5_first_gathering_any"), state(u5)])
    ok("idle_rest_to_100", "u3" in OBS and OBS["u3"] >= 98, [OBS.get("u3"), state(u3), pct(u3)])
    # 6 watching: worker U7 on a rock, watcher U8 3 m away, test speed-up on the watcher
    u7, u8, u9 = U[7], U[8], U[9]
    for u in (u7, u8, u9): freeze(u, True)
    # headless port: the old script only worked when no wanderer happened to join the rock. Hold every other nomad still so the
    # worker/watcher/booster roles are deterministic (u8 keeps its brain on: it must decide to watch).
    for u in U:
        if u is not u8: u.set_held_still(True)
    rk = min([r for r in GS.get_all_actors_of_class(w, ue.NomadsResource) if r.get_resource_type().name.upper() == "ROCK" and not r.is_depleted()], key=lambda r: d2(r.get_actor_location(), u7.get_actor_location()))
    put(u7, near(rk.get_actor_location(), 200)); await H.sleep(0.3); u7.gather_resource(rk)
    wk = await until(lambda: u7.get_working_resource() == rk, 20)
    u8.set_editor_property("watch_chance", 1.0); u8.set_editor_property("watch_decision_interval", 0.2)
    u8.set_editor_property("watch_min_seconds", 12.0); u8.set_editor_property("watch_max_seconds", 12.0)
    u8.move_to_location(near(u7.get_actor_location(), 300, 200)); await until(lambda: state(u8) == "Idle", 30)
    watching = await until(lambda: state(u8) == "Watching", 15)
    s0 = u8.get_stamina()
    kt = tname(u7.get_knowledge().get_editor_property("task_tag"))
    e0 = {tname(e.tag): e.experience for e in u8.get_knowledge().get_knowledge()}.get(kt, 0.0)
    await H.sleep(1.0)
    e1 = {tname(e.tag): e.experience for e in u8.get_knowledge().get_knowledge()}.get(kt, 0.0)
    ok("watching_starts_and_logs", wk and watching and u8.get_watch_target() == u7 and has_log(u8, "Watching " + str(u7.get_nomad_name())), [wk, watching, logs(u8, 2)])
    ok("watching_learns_worker_tag", e1 > e0 and u8.get_knowledge().get_editor_property("watched_worker") == u7, [kt, e0, e1])
    # shared boost: U9 joins the same rock
    rate1 = u7.get_knowledge().get_editor_property("task_exp_per_second")
    put(u9, near(rk.get_actor_location(), 200, 120)); await H.sleep(0.3); u9.gather_resource(rk)
    await until(lambda: u9.get_working_resource() == rk, 20); await H.sleep(0.6)
    rate2 = u7.get_knowledge().get_editor_property("task_exp_per_second")
    ok("shared_boost_x1_1", abs(rate2 / max(rate1, 1e-9) - 1.1) < 0.01, [rate1, rate2])
    ended = await until(lambda: has_log(u8, "Finished watching"), 20)
    ok("watch_ends_after_duration", ended and abs(u8.get_stamina() - s0) < 0.01, logs(u8, 3))
    await until(lambda: state(u8) == "Watching", 5)
    u8.move_to_location(near(u8.get_actor_location(), 800, 0)); await H.sleep(0.5)
    p0 = u8.get_actor_location(); seen=[]; mx=0
    for _ in range(40):
        await H.sleep(0.1); seen.append(state(u8)); mx=max(mx,d2(p0,u8.get_actor_location()))
    H.R["numbers"]["qa_watch_order_states"]=[seen[0], seen[4], sorted(set(seen)), round(mx), u8.get_watch_target() is None]
    ok("order_breaks_watching", state(u8) == "Moving", state(u8))
    ok("qa_watch_order_nomad_really_moved_8m", mx > 500 and u8.get_watch_target() is None, [round(mx), sorted(set(seen))])
    return True

async def focus_run_w(w):
    GS.set_global_time_dilation(w, 2.0)  # 2x (not 4x): the 'resumes at 50' read is one frame late, and walking drains 10/s
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    no_boredom(U)
    lake = res_of(w, "WATER")[0]
    a, wt = U[1], U[8]
    for u in U:
        if u not in (a, wt): u.set_held_still(True)
    # exhausted ordered walker: 50 m walk, exhausted after 0.3 s
    lp = lake.get_closest_point_to(a.get_actor_location())
    a.move_to_location(ue.Vector(lp.x, lp.y, a.get_actor_location().z)); await H.sleep(0.3)
    a.add_stamina(-a.get_stamina() + 0.2, True)
    await H.sleep(0.2)
    ex = (state(a), a.is_exhausted(), a.get_queued_order().name)
    seen = {}
    def resumed():
        if state(a) == "Moving": seen.setdefault("p", pct(a)); return True
        return False
    got = await H.until(resumed, 20, 0.05)
    ok("exhausted_walker_rests_then_resumes_at_50", ex[0] == "Resting" and ex[1] and ex[2].upper() == "MOVE" and got and 45 <= seen.get("p", 0) <= 55, [ex, seen])
    # watching: worker = a held still? use U[2] gathering a rock, watcher wt 3 m away, stamina 80 %, not frozen
    wk = U[2]; wk.set_held_still(False); wk.get_status().set_frozen(True)
    rk = res_of(w, "ROCK")[0]
    put(wk, near(rk.get_actor_location(), 200)); await H.sleep(0.2); wk.gather_resource(rk)
    await H.until(lambda: wk.get_working_resource() == rk, 20)
    for k, v in [("watch_chance", 1.0), ("watch_decision_interval", 0.2), ("watch_min_seconds", 30.0), ("watch_max_seconds", 30.0)]:
        wt.set_editor_property(k, v)
    wt.clear_gather_target(); wt.move_to_location(near(wk.get_actor_location(), 300, 200))   # headless port: drop its own job first, then arrive Idle (as stage one does)
    await H.until(lambda: state(wt) == "Idle", 30, 0.1); wt.add_stamina(80 - wt.get_stamina(), True)
    watching = await H.until(lambda: state(wt) == "Watching", 15, 0.1)
    s0 = wt.get_stamina(); kt = tname(wk.get_knowledge().get_editor_property("task_tag"))
    e0 = {tname(e.tag): e.experience for e in wt.get_knowledge().get_knowledge()}.get(kt, 0.0)
    await H.sleep(2.0)
    e1 = {tname(e.tag): e.experience for e in wt.get_knowledge().get_knowledge()}.get(kt, 0.0)
    ok("watching_target_is_the_worker", watching and wt.get_watch_target() == wk and has_log(wt, "Watching " + str(wk.get_nomad_name()) + " gather Rock"), logs(wt, 2))
    ok("watching_no_stamina_change", state(wt) == "Watching" and abs(wt.get_stamina() - s0) < 0.01, [s0, wt.get_stamina()])
    ok("watching_learns_20pct_of_worker", e1 > e0, [kt, round(e0, 4), round(e1, 4)])
    wt.move_to_location(near(wt.get_actor_location(), 1500, 0))
    moved = await H.until(lambda: state(wt) == "Moving", 1.0, 0.05)
    ok("focus_order_breaks_watching", moved and wt.get_watch_target() is None, state(wt))


async def run_one_two():
    w = await H.start_pie(0.5)
    if not w:
        H.R["errors"].append("PIE did not start"); return
    try:
        await one(w)
        await two(w)
    finally:
        GS.set_global_time_dilation(w, 1.0)
        await H.end_pie()


async def body():
    await run_one_two()
    w = await H.start_pie(3.0)
    if not w:
        H.R["errors"].append("PIE 2 did not start"); return
    try:
        await focus_run_w(w)
    finally:
        GS.set_global_time_dilation(w, 1.0)


H.start(body, "F:/UnrealProjects/Nomads/Notes/ms4-qa-tests/watch_diag_result.json")
