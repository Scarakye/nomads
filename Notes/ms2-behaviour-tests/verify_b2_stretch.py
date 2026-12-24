# MS2 build 2, lane A: T12 personal hunger/thirst, T11 resting near someone, T9 log lines, T23 stockpile, T24 everyday, T25 getting up.
# HEADLESS, PIE only, nothing saved. Needs the clips set on BP_NomadsUnit.
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/b2.json")
ok, N = H.ok, H.R["numbers"]
CS = ue.RelativeTransformSpace.RTS_COMPONENT

def leader(u):
    for c in u.get_components_by_class(ue.SkeletalMeshComponent):
        m = c.get_skeletal_mesh_asset()
        if m and "Torso" in m.get_name(): return c
def torso_name(u):
    c = leader(u); m = c.get_skeletal_mesh_asset() if c else None
    return m.get_name() if m else "?"
def clip(u):
    a = leader(u).get_anim_instance()
    s = a.get_animation_asset() if a else None
    return s.get_name() if s else ""
def facing(u, at):
    f, p = u.get_actor_forward_vector(), pos(u); l = max(1.0, d2(p, at))
    return (f.x * (at.x - p.x) + f.y * (at.y - p.y)) / l
def stamina(u, share): u.add_stamina(share * u.get_max_stamina() - u.get_stamina(), True)

class Watch:
    """Samples one nomad every tick: clips in order, and the fastest bone (cm/s, inside the body), to find snaps."""
    def __init__(s, u):
        s.u, s.c = u, leader(u); s.seq = []; s.fast = (0, ""); s.moved_held = 0.0; s.held_until = None; s.last = None; s.t = now(); s.p = pos(u)
        s.c.set_editor_property("visibility_based_anim_tick_option", ue.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
        s.names = [s.c.get_bone_name(i) for i in range(s.c.get_num_bones())]
    def tick(s):
        t = now(); dt = t - s.t
        if dt <= 0: return
        n = clip(s.u)
        if not s.seq or s.seq[-1] != n: s.seq.append(n)
        b = [s.c.get_socket_transform(x, CS).translation for x in s.names]
        if s.last:
            v = max((p - q).length() for p, q in zip(b, s.last)) / dt
            if v > s.fast[0]: s.fast = (round(v), n)
        if s.u.are_feet_held(): s.moved_held = max(s.moved_held, d2(pos(s.u), s.p)); s.held_until = t
        else: s.p = pos(s.u)
        s.last, s.t = b, t
    async def run(s, seconds, stop=None):
        end = now() + seconds
        while now() < end:
            s.tick()
            if stop and stop(): return True
            await H.sleep(0.0)
        return not stop
    def plays(s, name): return sum(1 for x in s.seq if name in x)

SNAP = 1500  # cm/s: a 0.2 s fade from lying to standing stays well below, one frame for the same way is 3000+


async def body():
    await fresh()
    U = C["U"]; A, B = U[0], U[1]
    pick = os.environ.get("QA_PICK")   # QA 2026-12-23: run the whole script with a nomad of this body family (substring of the Torso mesh name) as A
    N["families"] = {}
    for u in U: N["families"][torso_name(u)] = N["families"].get(torso_name(u), 0) + 1
    if pick:
        cand = [u for u in U if pick in torso_name(u)]
        if not cand: raise RuntimeError("no nomad of family %s in this run: %s" % (pick, N["families"]))
        A = cand[0]; B = next(u for u in U if u is not A)
    N["family_of_A"] = torso_name(A)
    found = find_place(700) or find_place()   # checked floor; the others stay where they started, held, not near the spots
    if not found: raise RuntimeError("no place on this map fits the test")
    C.update(found); rock, base, spots, home_b = C["rock"], C["base"], C["spots"], pos(B)
    N["place"] = {k: str(v)[:400] for k, v in found.items()}
    async def free(*units):
        await reset()
        place(A, base); put(B, home_b)
        for u in units: u.set_held_still(False)
        await H.sleep(0.5)

    # T12
    sp = [(u.get_status().get_need_speed(SE.HUNGRY), u.get_status().get_need_speed(SE.THIRSTY)) for u in U]; N["need_speeds"] = [[round(x, 3) for x in p] for p in sp]
    flat = [x for p in sp for x in p]
    ok("t12_all_within_15_percent", all(0.799 <= x <= 1.201 for x in flat), [min(flat), max(flat)])  # T5 (MS3): each nomad has its own rate, +-20 % (was 15 %)
    ok("t12_they_differ", len(set(round(x, 4) for x in flat)) > len(U), N["need_speeds"])
    for u in U: setneed(u, SE.THIRSTY, 5.0); u.get_status().set_frozen(False)
    t0 = now(); a0 = [u.get_status().get_amount(SE.THIRSTY) for u in U]; await H.sleep(12)
    rate = [(u.get_status().get_amount(SE.THIRSTY) - a) / (now() - t0) for u, a in zip(U, a0)]
    k = [r / p[1] for r, p in zip(rate, sp)]
    ok("t12_thirst_rises_at_its_own_speed", min(k) > 0 and max(k) / min(k) < 1.03, [round(x, 4) for x in k])
    ok("t12_speed_stays_fixed", sp == [(u.get_status().get_need_speed(SE.HUNGRY), u.get_status().get_need_speed(SE.THIRSTY)) for u in U])

    # T9
    await free(A); A.set_editor_property("gather_seconds_per_unit", 2.0)
    A.gather_resource(rock); await until(lambda: A.get_carried_amount(RT.ROCK) >= 3, 40)
    n = A.get_carried_amount(RT.ROCK); L = lines(A, 40)
    ok("t9_one_line_per_unit_with_work_time", sum("Gathered 1 Rock (2 s of work)" in l for l in L) == n, [n, L[:6]])
    A.set_editor_property("gather_seconds_per_unit", 60.0); await H.sleep(2); A.move_to_location(spots[6]); await H.sleep(1)
    L = lines(A, 40); ok("t9_no_yet_after_lines", not any("yet after" in l or "Gathering for" in l for l in L), L[:6])

    # T11
    await free(A); place(B, spots[6]); A.set_editor_property("space_before_rest_chance", 0.0); await H.sleep(0.3)
    stamina(A, 0.5); A.set_editor_property("rest_near_chance", 0.3)
    hits = 0
    for _ in range(600):
        r = A.pick_rest_companion(); r = r[0] if isinstance(r, tuple) else r
        hits += bool(r)
    N["t11_rate"] = hits / 600.0; ok("t11_as_often_as_the_setting", 0.23 <= hits / 600.0 <= 0.37, N["t11_rate"])
    A.set_editor_property("rest_near_chance", 1.0); stamina(A, 0.24)
    sat = await until(lambda: state(A) == "Resting" and A.is_sitting_to_rest() and "SitDown" in clip(A), 12); await H.sleep(0.5)
    ok("t11_sits_near_and_faces", sat and dist(A, B) < 260 and facing(A, pos(B)) > 0.95, [sat, round(dist(A, B)), round(facing(A, pos(B)), 2), lines(A, 3)])
    A.set_editor_property("rest_near_chance", 0.0); full(A); await H.sleep(3); L0 = len([l for l in lines(A, 40) if "Resting near" in l])
    stamina(A, 0.2); await H.sleep(2); ok("t11_chance_0_never", len([l for l in lines(A, 40) if "Resting near" in l]) == L0, lines(A, 3))

    # T25: after a rest, with an order; after a collapse, with an order
    await free(A); stamina(A, 0.2); await until(lambda: "SitDown" in clip(A), 8); await H.sleep(2.5)
    w = Watch(A); w.tick(); full(A); A.move_to_location(spots[20]); t0 = now()
    await w.run(4.0); N["t25_rest"] = dict(seq=w.seq, fast=w.fast, held=round((w.held_until or t0) - t0, 2))
    ok("t25_stands_up_after_a_rest", w.plays("StandUp") == 1, N["t25_rest"])
    ok("t25_rest_no_snap", w.fast[0] < SNAP, w.fast)
    ok("t25_rest_order_right_after", w.moved_held < 5 and state(A) == "Moving" and d2(pos(A), base) > 150, [w.moved_held, state(A), round(d2(pos(A), base))])
    await free(A); await collapse(A); await H.sleep(1.9)
    w = Watch(A); w.tick(); setneed(A, SE.THIRSTY, 0.0); t0 = now(); await w.run(0.5); A.move_to_location(spots[20])
    await w.run(4.5); N["t25_rescue"] = dict(seq=w.seq, fast=w.fast, held=round((w.held_until or t0) - t0, 2))
    ok("t25_gets_up_after_a_collapse", w.plays("GetUp") == 1 and 2.0 < N["t25_rescue"]["held"] < 3.0, N["t25_rescue"])
    ok("t25_rescue_no_snap", w.fast[0] < SNAP, w.fast)
    ok("t25_rescue_order_right_after", w.moved_held < 5 and state(A) in ("Moving", "Idle", "Wandering") and d2(pos(A), base) > 150, [w.moved_held, state(A), round(d2(pos(A), base)), lines(A, 4)])

    # T23
    P = min(patches(), key=lambda p: d2(pos(p), base)); sides = [ground(near(pos(P), P.get_radius() + 250, a)) for a in range(0, 360, 30)]
    edge = next(g for g in sides if g is not None and walk(g, base, 2.0))
    async def deliver():
        await free(A); place(A, edge); P.deposit(RT.WATER, 5); A.add_carried(RT.ROCK, 6); await H.sleep(0.3)
        w = Watch(A); A.order_deliver_to_stockpile(P); await w.run(20, lambda: "DropOff" in clip(A)); return w
    w = await deliver(); empty_at_start = A.get_carried_total() == 0; face = facing(A, P.get_pile_location(RT.ROCK))
    ok("t23_goods_are_down_at_the_start", empty_at_start and P.get_stored_amount(RT.ROCK) >= 3, [A.get_carried_total(), P.get_stored_amount(RT.ROCK)])  # T4 (MS3): carries 3
    ok("t23_faces_the_pile", face > 0.95, round(face, 2))
    await w.run(5); ok("t23_drop_and_take_once_each", w.plays("DropOff") == 1 and w.plays("Take") == 1, [w.seq, lines(A, 5)])
    ok("t23_took_supplies", A.get_survival().get_supply(RT.WATER) > 0); ok("t23_no_snap", w.fast[0] < SNAP, w.fast)
    ok("t23_carries_on", state(A) != "Delivering", state(A))
    w = await deliver(); await w.run(0.4); A.move_to_location(base); await w.run(0.6)
    ok("t23_an_order_cuts_it", "Walk" in clip(A) and state(A) == "Moving", [clip(A), state(A), w.seq]); ok("t23_cut_no_snap", w.fast[0] < SNAP, w.fast)

    # T24
    look = A.get_appearance().get_editor_property("lookup"); auth = look.get_editor_property("authored_walk_speed"); N["authored_walk_speed"] = auth
    async def walks(want, name):
        A.move_to_location(spots[25]); await H.sleep(1.2); v = A.get_velocity().length(); r = leader(A).get_play_rate()
        ok(name, want in clip(A) and abs(r - v / auth) < 0.1 * r and 170 <= auth <= 180, [clip(A), round(v), round(r, 2), auth])
    await free(A); A.add_carried(RT.ROCK, 6); await walks("LoadedWalk", "t24_loaded_walk")
    await free(A); A.move_to_location(spots[25]); await H.sleep(0.5); stamina(A, 0.24); await H.sleep(0.1)
    ok("t24_tired_walk", "TiredWalk" in clip(A), clip(A))
    await free(A); A.get_survival().add_supply(RT.WATER, 2); A.get_status().set_frozen(True); setneed(A, SE.THIRSTY, 77.0)  # T4 (MS3): needs act from 75 %
    ok("t24_drinks", await until(lambda: "Consume" in clip(A), 8, 0.05), [clip(A), lines(A, 3)])
    await free(A); place(B, spots[3]); A.get_survival().add_supply(RT.WATER, 2); setneed(B, SE.THIRSTY, 77.0); w = Watch(A)
    gave = await w.run(20, lambda: "Give" in clip(A)); f = facing(A, pos(B)); await w.run(2.0)
    ok("t24_hands_over_facing", gave and f > 0.95 and w.moved_held < 5 and w.plays("Give") == 1, [gave, round(f, 2), w.seq, lines(A, 3)]); ok("t24_give_no_snap", w.fast[0] < SNAP, w.fast)
    await H.end_pie()

H.start(body, RESULT)
