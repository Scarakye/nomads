# MS2 T5 (distress + held death) and T22 (helping + calling) animation playback. QA, 2026-12-23. HEADLESS, PIE only, nothing saved.
# User's words: T5 "It could just be sleeping. Needs to be clearer it is in trouble. Needs animation?" "Create a new 'Dead' pose".
#   T22 "Rescuing should take longer to complete (10s)." "If they notice a nearby nomad needs rescuing but cannot do it themselves, they wait
#   nearby and call for help, which attracts other nomads' attention."
# What a script can prove: which clip the Torso mesh really plays, that the bones keep moving (loop) or stand still (held), that the pose
# is not the rest pose, the 10 s window, and that no clip sticks after the state ends. Looks and feel stay with the user.
# Parts (env QA_CASE, comma list): cfg, t5, exit, call, break.  Result: nomads_v1/Saved/QA/ms2-anim/t5_t22.json
import math, os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anim/t5_t22.json")
CASES = os.environ.get("QA_CASE", "cfg,t5,exit,call,break").split(",")
ok, N = H.ok, H.R["numbers"]
FAMS = ["Cat", "Dog", "Rabbit"]
DIST, DEAD, RESC, CALL = "A_Biped_Distress", "A_Biped_Dead", "A_Biped_Rescue", "A_Biped_CallForHelp"
SPECIAL = {DIST, DEAD, RESC, CALL}
PROBE = {}
PRES = []   # the families present in this run (random morphs)
_BONES = {}


# ---------- reading what the mesh plays ----------
def comps(u): return list(u.get_components_by_class(ue.SkeletalMeshComponent))

def mesh_name(c):
    for k in ("skeletal_mesh_asset", "skinned_asset"):
        try:
            m = c.get_editor_property(k)
            if m: return m.get_name()
        except Exception: pass
    return ""

def family(u):
    for c in comps(u):
        n = mesh_name(c)
        for f in FAMS:
            if f in n: return f
    return "?"

def leader(u):
    for c in comps(u):
        if "Torso" in mesh_name(c): return c
    return None

def aname(u):
    """name of the clip the Torso is playing now (None = none / standing reference pose)"""
    c = leader(u)
    if not c: return None
    for getter in ("get_anim_instance", "get_single_node_instance"):
        try:
            inst = getattr(c, getter)()
            if inst:
                a = inst.get_animation_asset()
                if a: return a.get_name()
        except Exception as e: PROBE[getter] = repr(e)[:80]
    try:
        return c.animation_data.anim_to_play.get_name()
    except Exception: return None

def pose(u):
    """what the unit asks for: (clip name, loops)"""
    try:
        r = u.get_pose_animation()
        if isinstance(r, tuple): return (r[0].get_name() if r[0] else None, bool(r[1]))
        return (r.get_name() if r else None, None)
    except Exception as e: return ("ERR " + repr(e)[:60], None)

def bones_of(c):
    k = mesh_name(c)
    if k not in _BONES: _BONES[k] = [str(c.get_bone_name(i)) for i in range(c.get_num_bones())]
    return _BONES[k]

def sig(u):
    """every bone of the Torso, in the unit's own frame (so turning doesn't count)"""
    c = leader(u); loc = pos(u); yaw = math.radians(u.get_actor_rotation().yaw)
    cy, sy = math.cos(-yaw), math.sin(-yaw); out = []
    for b in bones_of(c):
        p = c.get_socket_location(b); dx, dy = p.x - loc.x, p.y - loc.y
        out.append((dx * cy - dy * sy, dx * sy + dy * cy, p.z - loc.z))
    return out

def sdiff(a, b): return sum(math.dist(p, q) for p, q in zip(a, b)) / max(1, len(a))

def span(sigs):
    m = 0.0
    for i in range(len(sigs[0])):
        xs, ys, zs = [s[i][0] for s in sigs], [s[i][1] for s in sigs], [s[i][2] for s in sigs]
        m = max(m, math.sqrt((max(xs) - min(xs)) ** 2 + (max(ys) - min(ys)) ** 2 + (max(zs) - min(zs)) ** 2))
    return m

def speed(u):
    v = u.get_velocity(); return math.hypot(v.x, v.y)

async def sample(u, secs, hz=10):
    out = []
    for _ in range(int(secs * hz)):
        out.append((now(), aname(u), sig(u))); await H.sleep(1.0 / hz)
    return out

def seq(names):
    s = []
    for n in names:
        if not s or s[-1] != n: s.append(n)
    return s


# ---------- scenes ----------
def alive(f=None): return [u for u in C["U"] if not u.is_dead() and (f is None or family(u) == f)]

async def stash(keep):
    for i, u in enumerate(C["U"]):
        if u.is_dead() or any(u == k for k in keep): continue
        u.set_held_still(True)   # QA 2026-12-23: stay at the start; parking 60 m off dropped them off the map

async def scene(T, A=None, metres=9, supply=1, deg=40):
    await reset()
    await stash([x for x in (T, A) if x])
    place(T, C["base"]); T.set_held_still(False)
    if A:
        place(A, C["spots"].get(metres, C["spots"][9])); A.set_held_still(False)
        if supply: A.get_survival().add_supply(RT.WATER, supply)
    await H.sleep(0.8)

def kill_in(T, secs):
    T.get_survival().set_editor_property("collapse_seconds_to_death", float(secs))
    T.get_status().set_frozen(False)   # collapse() froze it, and that also stops the death timer


# ---------- parts ----------
async def part_cfg():
    u0 = C["U"][0]
    for prop, want in (("collapsed_animation", DIST), ("dead_animation", DEAD), ("rescue_animation", RESC), ("call_for_help_animation", CALL)):
        try: v = str(u0.get_editor_property(prop))
        except Exception as e: v = "ERR " + repr(e)[:60]
        ok("cfg_" + prop + "_is_" + want, want in v, v)
    try: rs = u0.get_survival().get_editor_property("rescue_seconds")
    except Exception as e: rs = repr(e)[:60]
    ok("cfg_rescue_seconds_is_10", rs == 10.0, rs)
    N["families"] = {f: len(alive(f)) for f in FAMS}
    ok("cfg_three_families_present", sum(1 for f in FAMS if len(alive(f)) >= 2) >= 2, N["families"])   # the 12 families are random: a run may have none of one
    N["bones"] = {f: len(bones_of(leader(alive(f)[0]))) for f in FAMS if alive(f)}


async def part_t5(f):
    """Distress loop (from resting, the worst case for 'it could just be sleeping'), then death: held pose."""
    T = alive(f)[0]; p = "t5_%s_" % f
    await scene(T); await H.sleep(0.5)
    s_stand = sig(T); n_stand = aname(T)
    T.add_stamina(-T.get_stamina() + 0.15 * T.get_max_stamina(), True)
    rested = await until(lambda: state(T) == "Resting", 8)
    await H.sleep(3.5)                                          # let the sit-down finish
    rest_sigs = [s[2] for s in await sample(T, 1.0, 5)]; n_rest = aname(T)
    ok(p + "setup_was_resting_and_sat", rested and n_rest not in (None, DIST, DEAD), [state(T), n_rest])
    await collapse(T); await H.sleep(0.3)
    pn, lp = pose(T)
    ok(p + "collapse_asks_for_distress_looping", pn == DIST and lp is True, [pn, lp])
    smp = await sample(T, 6.0, 10)
    names = seq([s[1] for s in smp]); sigs = [s[2] for s in smp]
    ok(p + "mesh_plays_only_distress_for_6s", names == [DIST], names)
    h1, h2 = span(sigs[:28]), span(sigs[30:58])
    ok(p + "loop_keeps_moving_past_one_clip_length_2_8s", h1 > 2.0 and h2 > 2.0, [round(h1, 1), round(h2, 1)])
    d_rest = min(sdiff(s, r) for s in sigs for r in rest_sigs); d_stand = min(sdiff(s, s_stand) for s in sigs)
    ok(p + "distress_pose_differs_from_rest_pose", d_rest > 3.0, round(d_rest, 1))
    ok(p + "distress_pose_differs_from_standing", d_stand > 3.0, round(d_stand, 1))
    N[p + "numbers"] = dict(span_first=round(h1, 1), span_second=round(h2, 1), vs_rest=round(d_rest, 1), vs_stand=round(d_stand, 1), standing_clip=n_stand, rest_clip=n_rest)
    # death: the live transition
    kill_in(T, 1.0)
    tr = await sample(T, 2.5, 20); tn = [s[1] for s in tr]
    ok(p + "transition_goes_distress_to_dead_nothing_else", set(tn) <= {DIST, DEAD} and tn[-1] == DEAD and seq(tn) in ([DIST, DEAD], [DEAD]), seq(tn))
    ok(p + "dead_flag_state_and_pose_request", T.is_dead() and state(T) == "Dead" and pose(T) == (DEAD, False), [state(T), pose(T)])
    held = await sample(T, 3.0, 10); hs = [s[2] for s in held]
    ok(p + "dead_pose_is_held_still_3s", span(hs) < 0.3 and {s[1] for s in held} == {DEAD}, [round(span(hs), 2), seq([s[1] for s in held])])
    d_d = min(sdiff(hs[-1], s) for s in sigs); d_r = min(sdiff(hs[-1], r) for r in rest_sigs); d_s = sdiff(hs[-1], s_stand)
    ok(p + "dead_pose_differs_from_distress_rest_and_standing", d_d > 3.0 and d_r > 3.0 and d_s > 10.0, [round(d_d, 1), round(d_r, 1), round(d_s, 1)])
    await H.sleep(10.0)
    ok(p + "dead_pose_still_held_10s_later", sdiff(sig(T), hs[-1]) < 0.3 and aname(T) == DEAD, [round(sdiff(sig(T), hs[-1]), 2), aname(T)])


def special_now(u): return aname(u) in SPECIAL

async def run_rescue(T, A, timeout=45, settle=4.0):
    rec, sigs, k, t_up = [], [], 0, None
    end = now() + timeout
    while now() < end:
        tt = now(); st = stage(A)
        rec.append((tt, st, aname(A), aname(T), T.is_collapsed(), pose(A)[0]))
        if st == "HELPING" and k % 4 == 0: sigs.append(sig(A))
        k += 1
        if not T.is_collapsed() and t_up is None: t_up = tt
        if t_up is not None and tt - t_up > settle: break
        await H.sleep(0.05)
    return rec, sigs, t_up

def judge_rescue(p, rec, sigs, t_up, T, A, label=""):
    hp = [r for r in rec if r[1] == "HELPING"]
    ok(p + "helper_reached_the_hand_over", bool(hp) and t_up is not None, [len(hp), t_up])
    if not hp or t_up is None: return
    t0, t1 = hp[0][0], hp[-1][0]; dur = t1 - t0
    ok(p + "hand_over_takes_10s", 9.5 <= dur <= 11.5, round(dur, 2))
    mid = [r for r in hp if r[0] > t0 + 0.4]
    share = sum(1 for r in mid if r[2] == RESC) / max(1, len(mid))
    ok(p + "helper_plays_rescue_clip_for_the_whole_hand_over", share >= 0.95, [round(share, 3), seq([r[2] for r in hp])])
    ok(p + "helper_asks_for_looping_rescue", all(r[5] == RESC for r in mid), seq([r[5] for r in hp]))
    ok(p + "rescue_clip_moves_the_body", bool(sigs) and span(sigs) > 2.0, round(span(sigs), 1) if sigs else None)
    ok(p + "target_stays_in_distress_until_up", all(r[3] == DIST for r in rec if r[0] < t_up - 0.2 and r[4]), seq([r[3] for r in rec if r[4]]))
    after_h = [r for r in rec if r[0] > t1 + 0.5]
    ok(p + "helper_leaves_rescue_clip_at_the_end", bool(after_h) and all(r[2] != RESC for r in after_h), seq([r[2] for r in rec if r[0] > t1]))
    after_t = [r for r in rec if r[0] > t_up + 0.5]
    ok(p + "target_leaves_distress_when_up", bool(after_t) and all(r[3] not in SPECIAL for r in after_t), seq([r[3] for r in rec if r[0] >= t_up]))
    last = rec[-1]
    ok(p + "nobody_stuck_in_a_special_pose_at_the_end", last[2] not in SPECIAL and last[3] not in SPECIAL, [last[2], last[3], state(A), state(T)])
    N[p + "numbers"] = dict(handover_s=round(dur, 2), target_up_after_start_s=round(t_up - t0, 2), rescue_share=round(share, 3), helper_end_clip=last[2], target_end_clip=last[3], log=lines(A, 4))

async def part_exit(f_t, f_h, kind):
    """Target in a real T4 state collapses, a free helper with supply rescues: distress, the 10 s, the way out."""
    T = alive(f_t)[0]
    hs = [u for u in alive(f_h) if u != T]
    A = hs[0]; p = "exit_%s_t%s_h%s_" % (kind, f_t, f_h)
    await scene(T, A, 9)
    A.set_held_still(True)                                      # keep the helper out of it until the target is down
    if kind == "gather":
        T.gather_resource(C["rock"]); await until(lambda: T.get_working_resource() == C["rock"], 25)
        await until(lambda: aname(T) == "A_Biped_Gather", 6)
    elif kind == "move":
        T.move_to_location(C["spots"][25]); await until(lambda: speed(T) > 100, 4)
    elif kind == "rest":
        T.add_stamina(-T.get_stamina() + 0.15 * T.get_max_stamina(), True); await until(lambda: state(T) == "Resting", 8); await H.sleep(3.5)
    before = aname(T)
    await collapse(T); await H.sleep(0.4)
    ok(p + "collapse_replaces_the_old_clip_with_distress", aname(T) == DIST and speed(T) <= 10, [before, aname(T), round(speed(T))])
    if kind == "gather": place(A, C["base"])                   # the target walked 9 m to the rock: bring the helper within sight of it
    A.set_held_still(False)
    rec, sigs, t_up = await run_rescue(T, A)
    judge_rescue(p, rec, sigs, t_up, T, A)

async def part_call(f_c, f_t, f_b):
    """Caller with nothing to give: waits and calls; a nomad out of sight hears it; the caller's clip ends with the call."""
    T = alive(f_t)[0]; A = [u for u in alive(f_c) if u != T][0]; B = [u for u in alive(f_b) if u != T and u != A][0]
    p = "call_c%s_t%s_b%s_" % (f_c, f_t, f_b)
    await scene(T, A, 9, supply=0)
    await collapse(T)
    calls = await until(lambda: A.is_calling_for_help(), 25)
    await H.sleep(0.5)
    ok(p + "empty_handed_nomad_waits_and_calls", calls and stage(A) == "CALLING", [calls, stage(A), lines(A, 3)])
    ok(p + "call_asks_for_looping_call_clip", pose(A) == (CALL, True), pose(A))
    cs = await sample(A, 3.2, 10); cn = seq([s[1] for s in cs])
    ok(p + "mesh_plays_call_clip_the_whole_time", cn == [CALL], cn)
    ok(p + "call_clip_moves_the_raised_arm", span([s[2] for s in cs]) > 2.0, round(span([s[2] for s in cs]), 1))
    d_dist = sdiff(cs[-1][2], sig(T)) if False else None
    # help arrives from out of sight
    place(B, C["other"]); B.set_held_still(False); B.get_survival().add_supply(RT.WATER, 1)
    B.move_to_location(C["base"])
    heard = await until(lambda: state(B) == "Rescuing", 6)
    ok(p + "call_attracts_the_nomad_out_of_sight", heard, [state(B), round(dist(A, B)), lines(B, 3)])
    quiet = await until(lambda: stage(A) == "WAITING", 5)
    await H.sleep(0.6)
    ok(p + "caller_stops_calling_when_help_comes", quiet and aname(A) != CALL and pose(A)[0] != CALL, [stage(A), aname(A), pose(A)])
    rec, sigs, t_up = await run_rescue(T, B, settle=4.0)
    judge_rescue(p + "helper_", rec, sigs, t_up, T, B)
    await H.sleep(1.0)
    ok(p + "caller_is_free_and_not_stuck_after", state(A) != "Rescuing" and aname(A) not in SPECIAL and stage(A) == "NONE", [state(A), aname(A), stage(A)])


async def part_break(f):
    A_, B_, C_ = None, None, None
    # 1. the target dies while the caller calls
    T = alive(f)[0]; A = [u for u in alive(f) if u != T][0]; p = "break_%s_" % f
    await scene(T, A, 9, supply=0); await collapse(T); await until(lambda: A.is_calling_for_help(), 25)
    kill_in(T, 1.0); await until(lambda: T.is_dead(), 4); await H.sleep(2.0)
    ok(p + "target_dies_while_calling_caller_stops_the_call_clip", aname(A) != CALL and stage(A) == "NONE" and aname(A) not in SPECIAL, [aname(A), stage(A), state(A), lines(A, 3)])
    ok(p + "dead_target_keeps_dead_pose_beside_a_helper", aname(T) == DEAD, aname(T))
    # 2. the target dies halfway through the hand-over
    T = alive(f)[0]; A = [u for u in alive(f) if u != T][0]
    await scene(T, A, 9); A.set_held_still(True); await collapse(T); A.set_held_still(False)
    await until(lambda: stage(A) == "HELPING", 25); await H.sleep(3.0)
    kill_in(T, 1.0)
    await until(lambda: T.is_dead(), 4); await H.sleep(2.0)
    ok(p + "target_dies_mid_hand_over_helper_leaves_rescue_clip", T.is_dead() and aname(A) != RESC and stage(A) == "NONE", [stage(A), aname(A), state(A), lines(A, 3)])
    await H.sleep(2.0)
    ok(p + "helper_not_stuck_2s_later", aname(A) not in SPECIAL, aname(A))
    # 3. a new order halfway through a call: obeyed, clip ends, not stuck at the goal
    T = alive(f)[0]; A = [u for u in alive(f) if u != T][0]
    await scene(T, A, 6, supply=0); await collapse(T); await until(lambda: A.is_calling_for_help(), 25)
    goal = C["spots"][20]; A.move_to_location(goal); await H.sleep(1.5)
    ok(p + "move_order_during_call_ends_the_call_clip", aname(A) != CALL and state(A) == "Moving", [aname(A), state(A), stage(A)])
    await until(lambda: d2(pos(A), goal) < 200, 30); await H.sleep(1.5)
    ok(p + "arrived_and_standing_not_calling", aname(A) not in SPECIAL, [aname(A), state(A), stage(A)])
    # 4. the same rescue order six times in a row while handing over
    kill_in(T, 180.0)
    await scene(T, A, 6); A.set_held_still(True); await collapse(T); A.set_held_still(False)
    await until(lambda: stage(A) == "HELPING", 25)
    for _ in range(6):
        A.rescue_nomad(T); await H.sleep(0.15)
    rec, sigs, t_up = await run_rescue(T, A)
    hp = [r for r in rec if r[1] == "HELPING"]
    ok(p + "repeated_rescue_orders_one_hand_over_no_stuck_pose", t_up is not None and rec[-1][2] not in SPECIAL and rec[-1][3] not in SPECIAL, [rec[-1][2], rec[-1][3], len(hp)])
    # 5. 4x speed: the loops still play
    T = alive(f)[0]; A = [u for u in alive(f) if u != T][0]
    await scene(T, A, 9, supply=0); await collapse(T)
    GS.set_global_time_dilation(C["w"], 4.0)
    cs = await sample(T, 3.0, 10)
    GS.set_global_time_dilation(C["w"], 1.0)
    ok(p + "distress_loop_plays_at_4x", seq([s[1] for s in cs]) == [DIST] and span([s[2] for s in cs]) > 2.0, [seq([s[1] for s in cs]), round(span([s[2] for s in cs]), 1)])
    # 6. night
    C["sky"].set_hour(0.0); await H.sleep(0.5)
    ok(p + "distress_clip_at_night", aname(T) == DIST and T.is_collapsed(), [aname(T), T.is_collapsed()])
    C["sky"].set_hour(12.0)


async def body():
    await fresh()
    rock = max(res(RT.ROCK), key=lambda r: r.get_editor_property("amount"))
    fp = find_place()
    if not fp: raise RuntimeError("no checked place found")
    PRES.extend(f for f in FAMS if len(alive(f)) >= 3)   # families with 3+ nomads
    if len(PRES) < 2: raise RuntimeError("fewer than 2 families with 3 nomads: %s" % {f: len(alive(f)) for f in FAMS})
    C.update(fp)   # rock, base, spots{3,6,9,20,25}, other
    await stash([])
    if "cfg" in CASES: await part_cfg()
    if "t5" in CASES:
        for f in PRES: await part_t5(f)
    if "exit" in CASES:
        for f in PRES: await part_exit(f, f, "idle")
        n = len(PRES)
        for i, k in enumerate(("gather", "move", "rest")): await part_exit(PRES[i % n], PRES[(i + 1) % n], k)
    if "call" in CASES:
        n = len(PRES)
        for i in range(3): await part_call(PRES[i % n], PRES[(i + 1) % n], PRES[(i + 2) % n])
    if "break" in CASES:
        for f in [f for f in PRES if len(alive(f)) >= 2][:2]: await part_break(f)   # earlier parts killed some nomads
    N["probe"] = PROBE
    N["dead"] = sum(1 for u in C["U"] if u.is_dead())
    await H.end_pie()

H.start(body, RESULT)
