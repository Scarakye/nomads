# QA probe (2026-12-23): T4 check "in_the_dark_it_sees_3_m" was red on build 1 (state Wandering 4 s after a helper stood 3 m from a collapsed nomad at hour 0).
# Reuses the scene helpers of lane A's verify_t4_rescue.py (everything before `async def body`). Headless, PIE only.
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
_src = open("F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests/verify_t4_rescue.py", encoding="utf-8").read().split("async def body")[0]
RESULT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anim/probe_t4_dark.json"
exec(_src.replace('RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/t4.json")', ""))
N = H.R["numbers"]

def snap(A, T, fog):
    try: vr = round(fog.get_vision_radius(A))
    except Exception as e: vr = "ERR " + repr(e)[:50]
    return dict(t=round(now(), 1), state=state(A), stage=stage(A), d=round(dist(A, T)), order=order(A), vision=vr, dark=C["sky"].is_dark(), lit=C["sky"].is_lit(pos(A)), tcol=T.is_collapsed(), sup=A.get_survival().get_supply(RT.WATER))

async def watch(label, A, T, fog, secs):
    out = []; end = now() + secs
    while now() < end: out.append(snap(A, T, fog)); await H.sleep(0.5)
    N[label] = out; N[label + "_log"] = lines(A, 8)

async def body():
    await fresh()
    U = C["U"]; T, A, B, D = U[0], U[1], U[2], U[3]
    found = find_place(); C.update(found); C["home"] = {u: pos(u) for u in (A, B, D)}
    fog = ue.NomadsDiscovery.get(C["w"])
    # as in the script: collapse in the dark with A at 9 m, then A is placed 3 m away and told to move there
    await scene(T, A, 9); C["sky"].set_hour(0.0); await H.sleep(1.0)
    N["lit_at_start"] = C["sky"].is_lit(pos(A))
    A.move_to_location(near(pos(A), 30, 0)); await H.sleep(1.5); await collapse(T); await H.sleep(2)
    N["dark_9m"] = snap(A, T, fog)
    place(A, C["spots"][3]); A.move_to_location(C["spots"][3])
    await watch("same_as_script", A, T, fog, 8)
    # without the move order
    await scene(T, A, 9); await H.sleep(0.5)
    await collapse(T); await H.sleep(2)
    place(A, C["spots"][3])
    await watch("no_move_order", A, T, fog, 8)
    # 2 m, no order, helper arrives idle
    await scene(T, A, 3); await H.sleep(0.5)
    await collapse(T)
    await watch("walks_in_at_3m_scene", A, T, fog, 8)
    await H.end_pie()

H.start(body, RESULT)
