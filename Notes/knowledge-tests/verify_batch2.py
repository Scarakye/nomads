# knowledge-1, batch 2: PIE check of knowledge rates, watching and the shared-resource boost.
# Run: Editor on Lvl_Gym, PIE NOT running, Editor slot held. Two calls to PythonScriptingTools.execute_python
# (the tool asks for short calls; state is kept in sys.modules between them), each returns a JSON receipt:
#   1. this whole file (ends in `await main("setup")`: starts PIE, sends the workers);
#   2. `import sys` + `await sys.modules["knowledge_verify_state"].main("measure")` (watchers, window, stops PIE).
# PIE only, nothing is saved. Test speed-up: DefaultExperiencePerSecond = 1 on the PIE nomads, so solo work = 1.0 %/s.
# Expected: solo 1.0 | 2 or 3 on one resource 1.1 each | watcher 0.2 x worker (0.22 next to shared workers, nearest
# only) | far or busy watcher 0 | wandering watcher 0.2 | worker stops -> watcher 0 | status effect 1.0 | 1 decimal.
import asyncio
import json
import math
import re
import sys
import types
import unreal as ue

GS = ue.GameplayStatics
LES = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
RATE, WINDOW, TOL = 1.0, 10.0, 0.06
S = sys.modules.setdefault("knowledge_verify_state", types.ModuleType("knowledge_verify_state"))


def ok(name, cond, detail=""):
    S.R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")


def tname(tag):
    # GameplayTag -> "Knowledge.Gather.Wood" ("" if empty). No tag library is exposed to Python here: parse the text form.
    try:
        m = re.search(r'TagName="([^"]*)"', tag.export_text())
        return m.group(1) if m else ""
    except Exception as e:
        return "?" + str(e)[:40]


def exps(u):
    return {tname(e.tag): e.experience for e in u.get_knowledge().get_knowledge()}


def kp(u, prop):
    try:
        return u.get_knowledge().get_editor_property(prop)
    except Exception as e:
        S.R["errors"].append("read " + prop + ": " + str(e)[:80])
        return None


def close(a, b, rel=TOL):
    return a is not None and abs(a - b) <= rel * max(abs(b), 1e-6)


def flat_dir(frm, to):
    d = ue.Vector(to.x - frm.x, to.y - frm.y, 0.0)
    n = math.hypot(d.x, d.y)
    return ue.Vector(d.x / n, d.y / n, 0.0) if n > 1e-3 else ue.Vector(1.0, 0.0, 0.0)


def at(base, direction, deg, dist):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    v = ue.Vector(direction.x * c - direction.y * s, direction.x * s + direction.y * c, 0.0)
    return ue.Vector(base.x + v.x * dist, base.y + v.y * dist, base.z + 30.0)


def put(u, loc):
    try:
        u.teleport(loc, u.get_actor_rotation())
    except Exception:
        u.set_actor_location(loc, False, True)


def gather_tag(r):
    try:
        return "Knowledge.Gather." + r.get_resource_type().name.capitalize()
    except Exception:
        return ""


def working(u, r):
    return u.get_working_resource() == r


async def until(pred, timeout, step=0.5):
    t = 0.0
    while t < timeout:
        if pred():
            return True
        await asyncio.sleep(step)
        t += step
    return pred()


async def setup(w):
    R = S.R
    await asyncio.sleep(3.0)  # spawn + BeginPlay
    units = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    R["numbers"]["nomads"] = len(units)
    if len(units) < 9:
        R["errors"].append("need 9 nomads")
        return False

    # 1. Readback of the tuning values on a PIE nomad (before the test speed-up).
    u0 = units[0]
    rb = {p: kp(u0, p) for p in ("default_experience_per_second", "watch_range", "watch_exp_fraction",
                                 "shared_work_exp_multiplier", "display_decimals")}
    rb["tick_interval"] = u0.get_knowledge().get_component_tick_interval()
    R["numbers"]["readback"] = {k: (round(v, 6) if isinstance(v, float) else v) for k, v in rb.items()}
    ok("readback", close(rb["default_experience_per_second"], 1 / 60, 1e-4) and close(rb["watch_range"], 500, 1e-4)
       and close(rb["watch_exp_fraction"], 0.2, 1e-4) and close(rb["shared_work_exp_multiplier"], 1.1, 1e-4)
       and rb["display_decimals"] == 1 and close(rb["tick_interval"], 0.2, 1e-3))

    # 2. Everyone held still (Idle, brain off), bars frozen, stamina full, test speed-up.
    for u in units:
        u.set_held_still(True)
        u.clear_gather_target()
        u.get_status().set_frozen(True)
        u.add_stamina(1000.0, True)
        u.get_knowledge().set_editor_property("default_experience_per_second", RATE)

    # 3. Resources: R1 = most units (room for 3 workers), R2 = another type, as far from R1 as possible.
    res = [r for r in GS.get_all_actors_of_class(w, ue.NomadsResource)
           if not r.is_work_site() and r.get_amount() >= 2 and r.get_resource_type() != ue.NomadsResourceType.WATER]
    if len(res) < 2:
        R["errors"].append("need 2 resources")
        return False
    res.sort(key=lambda r: -r.get_amount())
    r1 = res[0]
    r2 = max([r for r in res if r.get_resource_type() != r1.get_resource_type()] or res[1:],
             key=lambda r: r.get_distance_to(r1))
    t1, t2 = gather_tag(r1), gather_tag(r2)
    R["numbers"]["resources"] = {"r1": r1.get_name(), "r2": r2.get_name(), "apart_cm": round(r1.get_distance_to(r2))}
    if r1.get_distance_to(r2) < 1800:
        R["errors"].append("R1 and R2 too close for separate watcher groups")
        return False

    # 4. Workers: the 3 nomads nearest R1 (a, b, d), the one nearest R2 (c). Teleported to the edge, then ordered.
    pool = list(units)

    def take(target, n):
        pool.sort(key=lambda u: u.get_distance_to(target))
        picked = pool[:n]
        del pool[:n]
        return picked

    a, b, d = take(r1, 3)
    (c,) = take(r2, 1)
    w1, w2, w3, w4, w5 = pool[:5]

    def send(u, r):
        edge = r.get_closest_point_to(u.get_actor_location())
        out = flat_dir(r.get_actor_location(), u.get_actor_location())
        put(u, ue.Vector(edge.x + out.x * 70.0, edge.y + out.y * 70.0, edge.z + 60.0))
        u.gather_resource(r)

    send(a, r1)
    send(b, r1)
    send(c, r2)
    got = await until(lambda: working(a, r1) and working(b, r1) and working(c, r2), 40)
    ok("workers_start", got, {n: working(u, r) for n, u, r in (("a", a, r1), ("b", b, r1), ("c", c, r2))})
    if not got:
        return False
    await asyncio.sleep(0.6)  # a few knowledge updates
    rates = {n: kp(u, "task_exp_per_second") for n, u in (("a", a), ("b", b), ("c", c))}
    R["numbers"]["rates_two_on_r1"] = rates
    ok("rate_shared_two", close(rates["a"], 1.1 * RATE, 1e-3) and close(rates["b"], 1.1 * RATE, 1e-3), rates)
    ok("rate_solo", close(rates["c"], RATE, 1e-3), rates["c"])
    real1, real2 = tname(kp(a, "task_tag")), tname(kp(c, "task_tag"))
    ok("task_tags", real1 == t1 and real2 == t2, [real1, real2])

    send(d, r1)
    got = await until(lambda: working(d, r1), 30)
    await asyncio.sleep(0.6)
    rates3 = {n: kp(u, "task_exp_per_second") for n, u in (("a", a), ("b", b), ("d", d))}
    R["numbers"]["rates_three_on_r1"] = rates3
    ok("rate_shared_three_flat", got and all(close(v, 1.1 * RATE, 1e-3) for v in rates3.values()), rates3)

    S.units = {"a": a, "b": b, "c": c, "d": d, "w1": w1, "w2": w2, "w3": w3, "w4": w4, "w5": w5}
    S.res = {"r1": r1, "r2": r2}
    S.tags = {"t1": real1 or t1, "t2": real2 or t2}  # measure what the component really uses
    return True


async def measure(w):
    R = S.R
    a, b, c, d, w1, w2, w3, w4, w5 = (S.units[k] for k in ("a", "b", "c", "d", "w1", "w2", "w3", "w4", "w5"))
    r1, r2 = S.res["r1"], S.res["r2"]
    t1, t2 = S.tags["t1"], S.tags["t2"]
    ok("workers_still_working", working(a, r1) and working(b, r1) and working(c, r2) and working(d, r1))

    # 5. Watchers (held still = Idle). w1 near c, w2 near a (b and d close too), w3 out of range,
    #    w4 near c but "busy" (Gathering state, no target), w5 near c with the Wandering state.
    for u in (w1, w2, w3, w4, w5):
        u.clear_gather_target()
    cl, al = c.get_actor_location(), a.get_actor_location()
    away_c = flat_dir(r2.get_actor_location(), cl)
    put(w1, at(cl, away_c, 0, 300))
    put(w4, at(cl, away_c, 70, 300))
    put(w5, at(cl, away_c, -70, 300))
    put(w3, at(cl, away_c, 0, 750))
    put(w2, at(al, flat_dir(r1.get_actor_location(), al), 0, 300))
    w4.set_unit_state(a.get_unit_state())  # a real Gathering tag, read from a working nomad
    wander = ue.GameplayTag()
    wander_ok = bool(wander.import_text('(TagName="Unit.State.Wandering")')) and tname(wander) == "Unit.State.Wandering"
    if wander_ok:
        w5.set_unit_state(wander)
    w3.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 30.0)
    await asyncio.sleep(1.0)  # land after the teleport, a few updates
    workers = (a, b, c, d)
    R["numbers"]["watcher_to_nearest_worker_cm"] = {
        n: round(min(u.get_distance_to(x) for x in workers)) for n, u in
        (("w1", w1), ("w2", w2), ("w3", w3), ("w4", w4), ("w5", w5))}

    # 6. Measuring window.
    for u in workers:
        u.add_stamina(1000.0, True)
    watched = (a, b, c, d, w1, w2, w3, w4, w5)
    t0, e0 = GS.get_time_seconds(w), {u.get_name(): exps(u) for u in watched}
    await asyncio.sleep(WINDOW)
    tt, e1 = GS.get_time_seconds(w), {u.get_name(): exps(u) for u in watched}
    dt = max(tt - t0, 1e-3)

    def gain(u, tag):
        return (e1[u.get_name()].get(tag, 0.0) - e0[u.get_name()].get(tag, 0.0)) / dt

    g = {"a_r1": gain(a, t1), "c_r2": gain(c, t2), "w1_r2": gain(w1, t2), "w2_r1": gain(w2, t1),
         "w3_r1_r2": gain(w3, t1) + gain(w3, t2), "w3_thirsty": gain(w3, "Knowledge.Status.Thirsty"),
         "w4_r2": gain(w4, t2), "w5_r2": gain(w5, t2)}
    R["numbers"]["window_s"] = round(dt, 2)
    R["numbers"]["gain_per_s"] = {k: round(v, 4) for k, v in g.items()}
    ww = {}
    for n, u in (("w1", w1), ("w2", w2), ("w3", w3), ("w4", w4), ("w5", w5)):
        v = kp(u, "watched_worker")
        ww[n] = v.get_name() if v else None
    R["numbers"]["watched_worker"] = ww
    ok("gain_solo", close(g["c_r2"], RATE), g["c_r2"])
    ok("gain_shared", close(g["a_r1"], 1.1 * RATE), g["a_r1"])
    ok("watch_solo_worker", close(g["w1_r2"], 0.2 * RATE) and ww["w1"] == c.get_name(), g["w1_r2"])
    ok("watch_shared_worker_nearest_only", close(g["w2_r1"], 0.22 * RATE) and ww["w2"] in
       (a.get_name(), b.get_name(), d.get_name()), g["w2_r1"])
    ok("watch_out_of_range", abs(g["w3_r1_r2"]) < 1e-6 and ww["w3"] is None, g["w3_r1_r2"])
    ok("watch_busy_none", abs(g["w4_r2"]) < 1e-6 and ww["w4"] is None, g["w4_r2"])
    ok("watch_wandering", wander_ok and close(g["w5_r2"], 0.2 * RATE), g["w5_r2"] if wander_ok else "tag import failed")
    ok("status_rate", close(g["w3_thirsty"], RATE), g["w3_thirsty"])

    # 7. Worker stops -> its watcher stops learning.
    c.set_held_still(True)
    await asyncio.sleep(0.6)
    s0 = exps(w1).get(t2, 0.0)
    await asyncio.sleep(3.0)
    s1 = exps(w1).get(t2, 0.0)
    ok("worker_stops_watch_stops", abs(s1 - s0) < 1e-6 and tname(kp(c, "task_tag")) == "", round(s1 - s0, 6))

    # 8. List text: one decimal.
    lines = list(a.get_knowledge().build_display_lines())
    ok("display_one_decimal", bool(lines) and all(re.search(r"\d+\.\d%$", s) for s in lines), lines[:3])


async def main(stage):
    if stage == "setup":
        S.R = {"checks": {}, "numbers": {}, "errors": []}
        if UES.get_game_world():
            S.R["errors"].append("PIE already running: not touched")
            return json.dumps(S.R)
        level = UES.get_editor_world().get_name()
        if level != "Lvl_Gym":
            S.R["errors"].append("open level is " + level + ", expected Lvl_Gym")
            return json.dumps(S.R)
        LES.editor_request_begin_play()
        if not await until(lambda: UES.get_game_world() is not None, 30):
            S.R["errors"].append("PIE did not start")
            return json.dumps(S.R)
        try:
            ready = await setup(UES.get_game_world())
        except Exception as e:
            S.R["errors"].append("exception: " + repr(e)[:200])
            ready = False
        if not ready:
            LES.editor_request_end_play()
        S.R["stage"] = "setup done, run measure next" if ready else "setup FAILED, PIE stopped"
        return json.dumps(S.R)

    if not hasattr(S, "R") or not hasattr(S, "units"):
        return json.dumps({"errors": ["run setup first"]})
    w = UES.get_game_world()
    if not w:
        return json.dumps({"errors": ["PIE not running: run setup again"]})
    try:
        await measure(w)
    except Exception as e:
        S.R["errors"].append("exception: " + repr(e)[:200])
    finally:
        LES.editor_request_end_play()
    passed = sum(1 for v in S.R["checks"].values() if v.startswith("PASS"))
    S.R["summary"] = str(passed) + "/" + str(len(S.R["checks"])) + " checks passed (PIE stopped)"
    return json.dumps(S.R)


S.main = main  # 2nd call: import sys / await sys.modules["knowledge_verify_state"].main("measure")
await main("setup")
