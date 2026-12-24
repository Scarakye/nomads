# MS1 T7 gather animation (QA, 2026-12-23). Headless: Notes/qa-harness/run_headless.ps1. PIE only, nothing saved.
# User's words: "When a nomad is gathering a resource, they play an animation that depicts grabbing something with their hands."
# Expected: while a nomad really gathers (in reach, standing), the unit's mesh plays A_Biped_Gather and the hands MOVE;
# it stops the moment the nomad walks, rests, delivers, is re-ordered, or the resource is gone. Cat, Dog, Rabbit x Rock/Water/Plants/Wood.
# Result: nomads_v1/Saved/QA/gather-anim/result.json
import math, sys, types
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
GS = ue.GameplayStatics
ok = H.ok
tname = H.tname
GATHER = "A_Biped_Gather"
TYPES = ["ROCK", "WATER", "PLANTS", "WOOD"]
FAMS = ["Cat", "Dog", "Rabbit"]


def state(u): return tname(u.get_unit_state()).split(".")[-1]
def put(u, loc):
    try: u.teleport(loc, u.get_actor_rotation())
    except Exception: u.set_actor_location(loc, False, True)
def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)
def near(base, dist, deg=0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return ue.Vector(base.x + c * dist, base.y + s * dist, base.z + 40.0)
def set_stam(u, p): u.add_stamina(p / 100.0 * u.get_max_stamina() - u.get_stamina(), True)
def speed(u):
    v = u.get_velocity(); return math.hypot(v.x, v.y)


PROBE = {}


def comps(u):
    return list(u.get_components_by_class(ue.SkeletalMeshComponent))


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


def single_anim(c):
    """the clip a single-node mesh component is playing right now (None if none / not readable)"""
    for getter in ("get_anim_instance", "get_single_node_instance"):
        try:
            inst = getattr(c, getter)()
            if inst:
                a = inst.get_animation_asset()
                if a: return a
        except Exception as e:
            PROBE[getter] = repr(e)[:80]
    try:
        return c.animation_data.anim_to_play
    except Exception: return None


def anim_names(u):
    c = leader(u)
    a = single_anim(c) if c else None
    return {a.get_name()} if a else set()


def anim_comp(u):
    return leader(u)


def hands(u):
    c = leader(u)
    if not c: return None
    try:
        l, r = c.get_socket_location("Hand_L"), c.get_socket_location("Hand_R")
        return (l.x, l.y, l.z, r.x, r.y, r.z)
    except Exception: return None


async def sample(u, secs=1.0, n=10):
    """-> dict: how often the gather clip was playing, hand travel (cm), playing flag"""
    g = 0; pos = []; names = set(); play = 0
    for _ in range(n):
        an = anim_names(u); names |= an
        if GATHER in an: g += 1
        c = anim_comp(u)
        try:
            if c and c.is_playing(): play += 1
        except Exception: pass
        h = hands(u)
        if h: pos.append(h)
        await H.sleep(secs / n)
    span = 0.0
    if pos:
        span = max(max(p[i] for p in pos) - min(p[i] for p in pos) for i in range(6))
    return {"gather_frac": g / n, "playing_frac": play / n, "hand_span_cm": round(span, 1), "names": sorted(names)}


def res_of(w, typ, min_amount=3):
    out = []
    for r in GS.get_all_actors_of_class(w, ue.NomadsResource):
        try:
            if r.is_work_site() or r.is_depleted() or r.get_amount() < min_amount: continue
        except Exception: continue
        if r.get_resource_type().name.upper() == typ: out.append(r)
    return out


def calm(U, active):
    for u in U:
        u.get_status().set_frozen(True)
        if u not in active: u.set_held_still(True)
    for u in active:
        u.get_status().set_frozen(True); set_stam(u, 100)


async def body():
    R = H.R
    w = await H.start_pie(3.0, calm=True)
    if not w:
        R["errors"].append("PIE did not start"); return
    try:
        await run(w)
    finally:
        GS.set_global_time_dilation(w, 1.0)


async def run(w):
    R = H.R
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    R["numbers"]["nomads"] = len(U)
    fam = {}
    for u in U: fam.setdefault(family(u), []).append(u)
    R["numbers"]["families"] = {k: len(v) for k, v in fam.items()}
    R["numbers"]["mesh_names_first"] = [mesh_name(c) for c in comps(U[0])][:4]
    R["numbers"]["leader_found"] = leader(U[0]) is not None; R["numbers"]["u0_anim_at_start"] = sorted(anim_names(U[0])); R["numbers"]["u0_hands_at_start"] = hands(U[0])
    calm(U, [])
    # --- assignment on BP_NomadsUnit
    u0 = U[0]
    ga = str(u0.get_editor_property("gather_animation")); ca = str(u0.get_editor_property("collapsed_animation"))
    ok("bp_gather_assigned", "A_Biped_Gather" in ga, ga)
    ok("bp_collapse_assigned", "A_Biped_Distress" in ca, ca)  # MS2 T5: the collapsed state plays the Distress clip (was A_Biped_Collapse)
    ok("three_families_present", all(f in fam for f in FAMS), R["numbers"]["families"])
    if not all(f in fam for f in FAMS): return
    test = {f: fam[f][0] for f in FAMS}
    res = {t: res_of(w, t) for t in TYPES}
    R["numbers"]["resources"] = {t: len(v) for t, v in res.items()}
    patch = GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)[0]

    # --- baseline: standing nomads must NOT play the gather clip, hands still
    for f in FAMS:
        u = test[f]; calm(U, [u]); u.set_held_still(True)
        await H.sleep(0.6)
        s = await sample(u, 0.8, 8)
        ok("idle_no_gather_" + f, s["gather_frac"] == 0 and s["hand_span_cm"] < 2.0, s)

    # --- active gathering: family x resource type
    for f in FAMS:
        u = test[f]
        for t in TYPES:
            if not res[t]:
                ok("gather_%s_%s" % (f, t), False, "no resource of this type in the level (cannot test)"); continue
            r = res[t][0]
            calm(U, [u]); u.clear_gather_target(); u.set_held_still(False)
            put(u, near(r.get_actor_location(), 400)); await H.sleep(0.3)
            u.gather_resource(r)
            worked = await H.until(lambda: u.get_working_resource() == r, 25, 0.1)
            await H.sleep(0.3)
            s = await sample(u, 1.0, 10)
            ok("gather_%s_%s" % (f, t), worked and s["gather_frac"] >= 0.9 and s["playing_frac"] >= 0.9 and s["hand_span_cm"] > 5.0,
               {"worked": worked, "state": state(u), **s})
            u.clear_gather_target()

    # --- walking to the resource: no gather clip while walking, gather clip after arrival
    u = test["Cat"]; r = res["ROCK"][0] if res["ROCK"] else res["PLANTS"][0]
    calm(U, [u]); u.set_held_still(False)
    put(u, near(r.get_actor_location(), 3000, 60)); await H.sleep(0.4)
    u.gather_resource(r)
    await H.sleep(0.8)
    s_walk = await sample(u, 0.6, 6)
    ok("walking_to_resource_no_gather_clip", speed(u) > 10 and s_walk["gather_frac"] == 0 and s_walk["names"], {"speed": round(speed(u)), **s_walk})
    arrived = await H.until(lambda: u.get_working_resource() == r, 40, 0.1)
    await H.sleep(0.3)
    s = await sample(u, 0.8, 8)
    ok("arrival_starts_gather_clip", arrived and s["gather_frac"] >= 0.9, {"arrived": arrived, **s})

    # --- exits, each from a unit that is gathering
    async def start_gather(u, r, dist=300):
        calm(U, [u]); u.clear_gather_target(); u.set_held_still(False)
        put(u, near(r.get_actor_location(), dist)); await H.sleep(0.3)
        u.gather_resource(r)
        return await H.until(lambda: u.get_working_resource() == r, 25, 0.1)

    # a) new move order halfway
    u = test["Dog"]; r = res["ROCK"][0] if res["ROCK"] else res["PLANTS"][0]
    wk = await start_gather(u, r); await H.sleep(0.5)
    u.move_to_location(near(u.get_actor_location(), 2500, 90)); await H.sleep(0.8)
    s = await sample(u, 0.5, 5)
    ok("exit_move_order", wk and s["gather_frac"] == 0 and speed(u) > 10, {"was_working": wk, "speed": round(speed(u)), **s})
    # b) cancel (the gather job is cleared)
    u = test["Rabbit"]
    wk = await start_gather(u, r); await H.sleep(0.5)
    u.clear_gather_target(); await H.sleep(0.8)
    s = await sample(u, 0.5, 5)
    ok("exit_cancel_job", wk and s["gather_frac"] == 0, {"was_working": wk, "state": state(u), **s})
    # c) held still (stop)
    u = test["Cat"]
    wk = await start_gather(u, r); await H.sleep(0.5)
    u.set_held_still(True); await H.sleep(0.8)
    s = await sample(u, 0.5, 5)
    ok("exit_held_still", wk and s["gather_frac"] == 0, {"was_working": wk, "state": state(u), **s})
    # d) resource used up: 1 unit left, wait for it to be taken
    u = test["Dog"]
    pool = res_of(w, "ROCK", 1) or res_of(w, "PLANTS", 1)
    rd = pool[-1]
    rd.set_editor_property("amount", 1)
    wk = await start_gather(u, rd)
    gone = await H.until(lambda: (not ue.SystemLibrary.is_valid(rd)) or rd.is_depleted(), 300, 0.1)  # T4 (MS3): a unit takes 180 s of work
    await H.sleep(0.8)
    s = await sample(u, 0.5, 5)
    ok("exit_resource_depleted", wk and gone and s["gather_frac"] == 0, {"was_working": wk, "depleted": gone, "state": state(u), **s})
    # e) full bag mid-gather -> delivers, no gather clip on the way
    u = test["Rabbit"]; r = (res["ROCK"] or res["PLANTS"])[0]
    wk = await start_gather(u, r); await H.sleep(0.5)
    u.add_carried(ue.NomadsResourceType.WOOD, u.get_carry_capacity() - u.get_carried_total())
    seen_deliver = await H.until(lambda: state(u) == "Delivering", 15, 0.1)
    await H.sleep(0.5)
    s = await sample(u, 0.6, 6)
    ok("exit_full_bag_delivers", wk and u.is_carry_full() or seen_deliver, {"was_working": wk, "state_seen_delivering": seen_deliver, "state": state(u), **s})
    ok("full_bag_no_gather_clip_while_delivering", seen_deliver and (state(u) != "Delivering" or s["gather_frac"] == 0), {"state": state(u), **s})
    # f) tired mid-gather -> rests; gather clip stops
    u = test["Cat"]
    wk = await start_gather(u, r); await H.sleep(0.5)
    set_stam(u, 1)  # T4 (MS3): an ordered nomad works down to 0 %, drain 0.4/s
    u.get_status().set_frozen(False)
    rested = await H.until(lambda: state(u) == "Resting", 10, 0.1)
    await H.sleep(0.8)
    s = await sample(u, 0.5, 5)
    ok("exit_rest", wk and rested and s["gather_frac"] == 0, {"was_working": wk, "rested": rested, **s})

    # --- stress
    # g) same order 12 times in a row
    u = test["Dog"]; r = (res["ROCK"] or res["PLANTS"])[0]
    wk = await start_gather(u, r)
    for _ in range(12):
        u.gather_resource(r); await H.sleep(0.05)
    await H.sleep(1.0)
    s = await sample(u, 0.8, 8)
    ok("stress_same_order_12x", wk and s["gather_frac"] >= 0.9 and s["hand_span_cm"] > 5.0, s)
    # h) switch resource type halfway (rock -> water): clip stops while walking, returns at the water
    u = test["Rabbit"]
    if res["ROCK"] and res["WATER"]:
        rk, wt = res["ROCK"][0], res["WATER"][0]
        wk = await start_gather(u, rk); await H.sleep(0.5)
        u.gather_resource(wt)
        back = await H.until(lambda: u.get_working_resource() == wt, 120, 0.1)
        await H.sleep(0.4)
        s = await sample(u, 0.8, 8)
        ok("stress_switch_rock_to_water", wk and back and s["gather_frac"] >= 0.9, {"was_working": wk, "at_water": back, **s})
    # i) 16x time and 16x pause: clip still the gather clip
    u = test["Cat"]
    wk = await start_gather(u, r)
    GS.set_global_time_dilation(w, 16.0); await H.sleep(0.5)
    s16 = await sample(u, 0.8, 8)
    GS.set_global_time_dilation(w, 1.0)
    ok("stress_16x_time", wk and s16["gather_frac"] >= 0.9, s16)
    GS.set_game_paused(w, True) if hasattr(GS, "set_game_paused") else None
    await H.sleep(0.3)
    sp = await sample(u, 0.5, 5)
    GS.set_game_paused(w, False) if hasattr(GS, "set_game_paused") else None
    ok("stress_paused_keeps_clip", wk and sp["gather_frac"] >= 0.9, sp)
    R["numbers"]["probe"] = PROBE
    # j) all 12 nomads gather at once
    calm(U, []); [x.set_held_still(False) for x in U]
    pool = res["ROCK"] or res["PLANTS"]
    for i, x in enumerate(U):
        x.clear_gather_target(); put(x, near(pool[0].get_actor_location(), 300 + 60 * (i % 4), 30 * i)); set_stam(x, 100)
    await H.sleep(0.5)
    for x in U: x.gather_resource(pool[0])
    await H.until(lambda: sum(1 for x in U if x.get_working_resource() is not None) >= len(U) - 2, 40, 0.2)
    await H.sleep(6.0)  # QA final regression: nomads that just got a place are still walking in; give them time to start the clip
    # MS3 T14: a rock has a few free places; the others wait, watch or do something else, so judge those that are in state Gathering
    working = [x for x in U if x.get_working_resource() is not None and state(x) == "Gathering"]
    names = [anim_names(x) for x in working]
    bad = [x.get_name() for x, n in zip(working, names) if GATHER not in n]
    R["numbers"]["all_nomads_working"] = [len(working), len(U)]
    ok("all_nomads_gather_each_plays_clip", len(working) >= 3 and not bad, {"working": len(working), "no_clip": bad})
    # k) night: a gathering nomad at night still plays it when the job runs (informational: time of day is not changed here)
    calm(U, [])


H.start(body, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/gather-anim/result.json")
