# QA probe (2026-12-23): why were T4 cases "tired_resting_nomad_goes" and "without_anything_it_waits_close_by_and_calls" red on build 1?
# Prints what the helper does every 0.5 s. Headless, PIE only. Result: nomads_v1/Saved/QA/ms2-anim/probe_t4.json
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anim/probe_t4.json"
N = H.R["numbers"]

def snap(A, T):
    sv = A.get_survival()
    try: urgent = sv.is_urgent()
    except Exception as e: urgent = "?"
    return dict(t=round(now(), 1), state=state(A), stage=stage(A), stam=round(A.get_stamina() / A.get_max_stamina(), 2), d=round(dist(A, T)),
                held=A.is_held_still() if hasattr(A, "is_held_still") else "?", order=order(A), urgent=urgent,
                water=need(A, RT.WATER), food=need(A, RT.PLANTS), sup=sv.get_supply(RT.WATER), tcol=T.is_collapsed())

async def watch(label, A, T, secs, every=0.5):
    out = []
    end = now() + secs
    while now() < end:
        out.append(snap(A, T)); await H.sleep(every)
    N[label] = out; N[label + "_log"] = lines(A, 10)

async def scene(T, A, metres, supply):
    await reset()
    base = C["base"]
    put(T, base); put(A, near(base, metres * 100, 40)); T.set_held_still(False); A.set_held_still(False)
    if supply: A.get_survival().add_supply(RT.WATER, supply)
    await H.sleep(0.6)

async def body():
    await fresh()
    U = C["U"]; T, A = U[0], U[1]
    rock = max(res(RT.ROCK), key=lambda r: r.get_editor_property("amount"))
    C["base"] = near(pos(rock), 900, 100); away = near(C["base"], 6000, 200)
    for i, u in enumerate(U[2:]): put(u, near(away, 250 * i, 90)); u.set_held_still(True)
    # P1: tired and resting helper with a unit of water, 9 m
    await scene(T, A, 9, 1)
    A.add_stamina(-A.get_stamina() + 0.2 * A.get_max_stamina(), True)
    N["p1_rests"] = await until(lambda: state(A) == "Resting", 8)
    await collapse(T); await watch("p1_tired", A, T, 25)
    # P2: same, stamina 50 %, state idle (not tired)
    await scene(T, A, 9, 1); await collapse(T); await watch("p2_normal", A, T, 12)
    # P3: empty-handed, 9 m
    await scene(T, A, 9, 0); await collapse(T); await watch("p3_empty", A, T, 25)
    # P4: empty-handed, 4 m
    await scene(T, A, 4, 0); await collapse(T); await watch("p4_empty_4m", A, T, 25)
    await H.end_pie()

H.start(body, RESULT)
