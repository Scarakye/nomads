# MS2 build 2, lane A gaps (QA 2026-12-23): the bored clip (BoredAnimation) and the 100 % boredom roll (T9 fix, M11). HEADLESS, PIE only, nothing saved.
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/b2_gaps.json")
ok, N = H.ok, H.R["numbers"]

def leader(u):
    for c in u.get_components_by_class(ue.SkeletalMeshComponent):
        m = c.get_skeletal_mesh_asset()
        if m and "Torso" in m.get_name(): return c
def clip(u):
    a = leader(u).get_anim_instance()
    s = a.get_animation_asset() if a else None
    return s.get_name() if s else ""

async def body():
    await fresh()
    U = C["U"]; A = U[0]
    found = find_place(700) or find_place()
    if not found: raise RuntimeError("no place on this map fits the test")
    C.update(found); rock, base = C["rock"], C["base"]
    # 1. bored clip: gather one unit with the wander-off chance at 100 %, then it is bored and Idle: the Bored clip must show (not while held still)
    await reset(); place(A, base)
    for u in U: u.set_held_still(u is not A)
    A.set_editor_property("wander_off_chance", 1.0); A.set_editor_property("gather_seconds_per_unit", 2.0)
    A.set_held_still(False); A.gather_resource(rock)
    got = await until(lambda: any("Got bored" in l for l in lines(A, 40)), 60, 0.2)
    ok("bored_log_line_appears", got, lines(A, 5))
    seen = set(); st = []
    end = now() + 20
    while now() < end:
        seen.add(clip(A)); st.append(state(A)); await H.sleep(0.2)
        if any("Bored" in x for x in seen): break
    N["bored_clips_seen"] = sorted(seen); N["bored_states_seen"] = sorted(set(st))
    ok("bored_clip_plays_when_bored_and_idle", any("Bored" in x for x in seen), [sorted(seen), sorted(set(st)), lines(A, 4)])
    if any("Bored" in x for x in seen):
        A.set_held_still(True); await H.sleep(0.5)
        ok("bored_clip_not_when_held_still", "Bored" not in clip(A), clip(A))
        A.set_held_still(False)
    A.set_editor_property("wander_off_chance", 0.0)
    # 2. 100 % roll: 12 nomads x 1000 rolls each, wander-off 1.0 and then deliver-part 1.0: every roll must make the nomad bored
    await reset()
    wood = [r for r in res(RT.WOOD) if r.get_amount() >= 30]
    ok("roll_has_wood_to_roll_on", bool(wood), len(wood))
    if wood:
        for name, wo, dp in (("wander_1", 1.0, 0.0), ("deliver_1", 0.0, 1.0)):
            shares = []
            for u in U:
                for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"): u.set_editor_property(k, 0.0)
                u.set_editor_property("wander_off_chance", wo); u.set_editor_property("deliver_part_chance", dp)
                u.set_gather_target(wood[0]); n = 0
                for _ in range(1000):
                    u.roll_boredom()
                    if u.get_units_until_bored() > 0: n += 1
                shares.append(round(n / 1000.0, 3)); u.clear_gather_target()
            N["roll_" + name] = shares
            ok("roll_%s_every_nomad_always_bored" % name, all(s == 1.0 for s in shares), shares)
    await H.end_pie()

H.start(body, RESULT)
