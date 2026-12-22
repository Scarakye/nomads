# behaviour-2 batch 3 focused retest: exhausted walker resumes at 50 %, watching (stamina flat, learns, order breaks it). PIE only.
import asyncio, json, sys
p = r'F:/UnrealProjects/Nomads/Notes/behaviour-tests/verify_batch3.py'
_g = {}
exec(compile(open(p).read(), p, 'exec'), _g)
V = type('V', (), {})()
for _k, _v in _g.items(): setattr(V, _k, _v)
ue = V.ue; GS = V.GS
R = {"checks": {}, "errors": []}
def ok(n, c, d=""): R["checks"][n] = ("PASS" if c else "FAIL") + (": " + str(d) if d != "" else "")
async def run():
    V.LES.editor_request_begin_play()
    await V.until(lambda: V.UES.get_game_world() is not None, 30)
    w = V.UES.get_game_world(); await asyncio.sleep(3.0)
    GS.set_global_time_dilation(w, 4.0)
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    lake = V.res_of(w, "WATER")[0]
    a, wt = U[1], U[8]
    for u in U:
        if u not in (a, wt): u.set_held_still(True)
    # exhausted ordered walker: 50 m walk, exhausted after 0.3 s
    lp = lake.get_closest_point_to(a.get_actor_location())
    a.move_to_location(ue.Vector(lp.x, lp.y, a.get_actor_location().z)); await asyncio.sleep(0.3)
    a.add_stamina(-a.get_stamina() + 0.2, True)
    await asyncio.sleep(0.2)
    ex = (V.state(a), a.is_exhausted(), a.get_queued_order().name)
    seen = {}
    def resumed():
        if V.state(a) == "Moving": seen.setdefault("p", V.pct(a)); return True
        return False
    got = await V.until(resumed, 20, 0.05)
    ok("exhausted_walker_rests_then_resumes_at_50", ex[0] == "Resting" and ex[1] and ex[2].upper() == "MOVE" and got and 49 <= seen.get("p", 0) <= 55, [ex, seen])
    # watching: worker = a held still? use U[2] gathering a rock, watcher wt 3 m away, stamina 80 %, not frozen
    wk = U[2]; wk.set_held_still(False); wk.get_status().set_frozen(True)
    rk = V.res_of(w, "ROCK")[0]
    V.put(wk, V.near(rk.get_actor_location(), 200)); await asyncio.sleep(0.2); wk.gather_resource(rk)
    await V.until(lambda: wk.get_working_resource() == rk, 20)
    for k, v in [("watch_chance", 1.0), ("watch_decision_interval", 0.2), ("watch_min_seconds", 30.0), ("watch_max_seconds", 30.0)]:
        wt.set_editor_property(k, v)
    V.put(wt, V.near(wk.get_actor_location(), 300, 200)); wt.add_stamina(80 - wt.get_stamina(), True)
    watching = await V.until(lambda: V.state(wt) == "Watching", 15, 0.1)
    s0 = wt.get_stamina(); kt = V.tname(wk.get_knowledge().get_editor_property("task_tag"))
    e0 = {V.tname(e.tag): e.experience for e in wt.get_knowledge().get_knowledge()}.get(kt, 0.0)
    await asyncio.sleep(2.0)
    e1 = {V.tname(e.tag): e.experience for e in wt.get_knowledge().get_knowledge()}.get(kt, 0.0)
    ok("watching_target_is_the_worker", watching and wt.get_watch_target() == wk and V.has_log(wt, "Watching " + str(wk.get_nomad_name()) + " gather Rock"), V.logs(wt, 2))
    ok("watching_no_stamina_change", V.state(wt) == "Watching" and abs(wt.get_stamina() - s0) < 0.01, [s0, wt.get_stamina()])
    ok("watching_learns_20pct_of_worker", e1 > e0, [kt, round(e0, 4), round(e1, 4)])
    wt.move_to_location(V.near(wt.get_actor_location(), 1500, 0))
    moved = await V.until(lambda: V.state(wt) == "Moving", 1.0, 0.05)
    ok("order_breaks_watching", moved and wt.get_watch_target() is None, V.state(wt))
try:
    await run()
except Exception as e:
    R["errors"].append(repr(e)[:300])
finally:
    V.LES.editor_request_end_play()
RESULT = json.dumps(R)
