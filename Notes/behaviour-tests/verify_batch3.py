# behaviour-2, batch 3: PIE checks for items 5 (order override bug), 4 (rest rules), 2 (haul bands + deliver order), 7 (watching).
# Run with the Editor slot held, Lvl_Gym open, PIE NOT running. Call 1: this file (ends in `await main("one")`).
# Call 2: import sys / await sys.modules["b3_verify"].main("two")  (stops PIE). PIE only, nothing saved. 4x time dilation.
import asyncio, json, math, re, sys, types
import unreal as ue
GS = ue.GameplayStatics
LES = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
S = sys.modules.setdefault("b3_verify", types.ModuleType("b3_verify"))
DIL = 4.0

def ok(name, cond, detail=""):
    S.R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")

def tname(tag):
    m = re.search(r'TagName="([^"]*)"', tag.export_text()); return m.group(1) if m else ""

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

async def until(pred, timeout, step=0.25):
    t = 0.0
    while t < timeout:
        if pred(): return True
        await asyncio.sleep(step); t += step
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
    R = S.R
    await asyncio.sleep(3.0)
    GS.set_global_time_dilation(w, DIL)
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    S.U = U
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
    put(u1, near(g.get_actor_location(), 150)); await asyncio.sleep(0.3)
    u1.gather_resource(g)
    worked = await until(lambda: u1.get_working_resource() == g, 20)
    lk = min(lake, key=lambda r: d2(r.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location()))
    d0 = d2(lk.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location())
    u1.gather_resource(lk)
    await asyncio.sleep(0.5)
    fake = u1.get_working_resource() == lk and d0 > 300
    d1 = d2(lk.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location())
    S.item5 = (u1, lk, d0)
    ok("item5_no_remote_gather", worked and not fake, {"worked_plant": worked, "dist_to_water_cm": round(d0), "working_water_at_once": fake, "state": state(u1)})
    # 4 deliver order (U2): gather job on a rock, 3 in the bag, order deliver to the patch
    u2 = U[2]; rk = rocks[0]
    put(u2, near(rk.get_actor_location(), 200)); await asyncio.sleep(0.3)
    u2.gather_resource(rk)
    await asyncio.sleep(0.5)
    u2.add_carried(ue.NomadsResourceType.WOOD, 3)
    patch = GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)[0]
    u2.order_deliver_to_stockpile(patch)
    await asyncio.sleep(0.5)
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
    lp = lk.get_closest_point_to(u4.get_actor_location()); here = u4.get_actor_location()
    dd = max(d2(lp, here), 1.0); far = ue.Vector(lp.x + (here.x - lp.x) / dd * 400, lp.y + (here.y - lp.y) / dd * 400, here.z)
    u4.move_to_location(far); await asyncio.sleep(0.2); set_stam(u4, 24)   # ordered walker, tired: keeps walking
    await asyncio.sleep(0.4)
    ok("tired_ordered_walker_keeps_walking", state(u4) == "Moving", [state(u4), pct(u4), u4.get_active_order().name])
    ok("tired_idle_rests", state(u3) == "Resting", [state(u3), pct(u3)])
    # tired on their own, ordered in the same tick (before any rest can lift them above 25 %)
    set_stam(u5, 20); u5.gather_resource(rocks[-1])
    set_stam(u6, 20); u6.move_to_location(near(goal, 300, 200))
    ok("tired_on_own_gather_order_waits_100", u5.get_queued_order().name.upper() == "GATHER" and has_log(u5, "waits until stamina is 100%"), [u5.get_queued_order().name, logs(u5, 2)])
    ok("tired_on_own_move_order_waits_50", u6.get_queued_order().name.upper() == "MOVE" and has_log(u6, "waits until stamina is 50%"), [u6.get_queued_order().name, logs(u6, 2)])
    set_stam(u4, 0.5)   # exhausts on the walk
    return True

async def two(w):
    R = S.R; U = S.U
    u1, lk, d0 = S.item5
    walked = await until(lambda: u1.get_working_resource() == lk, 30)
    ok("item5_walks_and_gathers_water", walked, {"state": state(u1), "dist_now": round(d2(lk.get_closest_point_to(u1.get_actor_location()), u1.get_actor_location())), "log": [l for l in logs(u1, 6) if "Water" in l][:3]})
    u3, u4, u5, u6 = U[3], U[4], U[5], U[6]
    # exhausted walker resumes at 50
    mark = {}
    def resumed():
        if state(u4) == "Moving" and not u4.is_exhausted():
            mark.setdefault("p", pct(u4)); return True
        return False
    got = await until(lambda: resumed() or False, 30, 0.1)
    ok("exhausted_move_resumes_at_50", got and 49 <= mark.get("p", 0) <= 56, [mark, state(u4)])
    got6 = await until(lambda: state(u6) == "Moving", 30, 0.1)
    ok("queued_move_starts_at_50", got6 and 49 <= pct(u6) <= 56, [state(u6), pct(u6)])
    got5 = await until(lambda: state(u5) == "Gathering", 40, 0.2)
    ok("queued_gather_starts_at_100", got5 and pct(u5) >= 98, [state(u5), pct(u5)])
    got3 = await until(lambda: state(u3) != "Resting", 30, 0.2)
    ok("idle_rest_to_100", got3 and pct(u3) >= 98, [state(u3), pct(u3)])
    # 6 watching: worker U7 on a rock, watcher U8 3 m away, test speed-up on the watcher
    u7, u8, u9 = U[7], U[8], U[9]
    for u in (u7, u8, u9): freeze(u, True)
    rk = min([r for r in GS.get_all_actors_of_class(w, ue.NomadsResource) if r.get_resource_type().name.upper() == "ROCK" and not r.is_depleted()], key=lambda r: d2(r.get_actor_location(), u7.get_actor_location()))
    put(u7, near(rk.get_actor_location(), 200)); await asyncio.sleep(0.3); u7.gather_resource(rk)
    wk = await until(lambda: u7.get_working_resource() == rk, 20)
    u8.set_editor_property("watch_chance", 1.0); u8.set_editor_property("watch_decision_interval", 0.2)
    u8.set_editor_property("watch_min_seconds", 12.0); u8.set_editor_property("watch_max_seconds", 12.0)
    u8.move_to_location(near(u7.get_actor_location(), 300, 200)); await until(lambda: state(u8) == "Idle", 30)
    watching = await until(lambda: state(u8) == "Watching", 15)
    s0 = u8.get_stamina()
    kt = tname(u7.get_knowledge().get_editor_property("task_tag"))
    e0 = {tname(e.tag): e.experience for e in u8.get_knowledge().get_knowledge()}.get(kt, 0.0)
    await asyncio.sleep(1.0)
    e1 = {tname(e.tag): e.experience for e in u8.get_knowledge().get_knowledge()}.get(kt, 0.0)
    ok("watching_starts_and_logs", wk and watching and u8.get_watch_target() == u7 and has_log(u8, "Watching " + str(u7.get_nomad_name())), [wk, watching, logs(u8, 2)])
    ok("watching_learns_worker_tag", e1 > e0 and u8.get_knowledge().get_editor_property("watched_worker") == u7, [kt, e0, e1])
    # shared boost: U9 joins the same rock
    rate1 = u7.get_knowledge().get_editor_property("task_exp_per_second")
    put(u9, near(rk.get_actor_location(), 200, 120)); await asyncio.sleep(0.3); u9.gather_resource(rk)
    await until(lambda: u9.get_working_resource() == rk, 20); await asyncio.sleep(0.6)
    rate2 = u7.get_knowledge().get_editor_property("task_exp_per_second")
    ok("shared_boost_x1_1", abs(rate2 / max(rate1, 1e-9) - 1.1) < 0.01, [rate1, rate2])
    ended = await until(lambda: has_log(u8, "Finished watching"), 20)
    ok("watch_ends_after_duration", ended and abs(u8.get_stamina() - s0) < 0.01, logs(u8, 3))
    await until(lambda: state(u8) == "Watching", 5)
    u8.move_to_location(near(u8.get_actor_location(), 800, 0)); await asyncio.sleep(0.5)
    ok("order_breaks_watching", state(u8) == "Moving", state(u8))
    return True

async def main(stage):
    if stage == "one":
        S.R = {"checks": {}, "numbers": {}, "errors": []}
        if UES.get_game_world():
            S.R["errors"].append("PIE already running"); return json.dumps(S.R)
        if UES.get_editor_world().get_name() != "Lvl_Gym":
            S.R["errors"].append("level is " + UES.get_editor_world().get_name()); return json.dumps(S.R)
        LES.editor_request_begin_play()
        if not await until(lambda: UES.get_game_world() is not None, 30):
            S.R["errors"].append("PIE did not start"); return json.dumps(S.R)
        try:
            await one(UES.get_game_world())
        except Exception as e:
            S.R["errors"].append("exception one: " + repr(e)[:300]); LES.editor_request_end_play()
        return json.dumps(S.R)
    w = UES.get_game_world()
    if not w: return json.dumps({"errors": ["PIE not running"]})
    try:
        await two(w)
    except Exception as e:
        S.R["errors"].append("exception two: " + repr(e)[:300])
    finally:
        LES.editor_request_end_play()
    p = sum(1 for v in S.R["checks"].values() if v.startswith("PASS"))
    S.R["summary"] = "%d/%d PASS (PIE stopped)" % (p, len(S.R["checks"]))
    return json.dumps(S.R)

S.main = main
