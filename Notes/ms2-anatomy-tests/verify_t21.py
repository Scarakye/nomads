# MS2 T21 (one four-legged Cat, "A - Compact"): QA's own test, written 2026-12-23 BEFORE the first run (Codex is still installing the assets).
# User's words (milestone): "one four-legged Cat, 'A - Compact', standing and walking in the Gym next to a normal nomad" - "one rig, one standing pose,
# one walk; paws hold on flat ground; then stop for the user's look" - Don't: "a library of parts, or inheritance".
# Producer's list: one four-legged cat in Lvl_Gym, stands and walks, paws hold on flat ground, the rest of the Gym is unchanged.
# Two modes (env QA_SNAP): unset = the T21 test (needs the map with the visitor). QA_SNAP=write = write a census of the map to
#   Notes/ms2-anatomy-tests/gym_baseline.json (run it on the Gym BEFORE T21 is installed: the file is the "unchanged" reference).
# Run (hold editor.lock): run_headless.ps1 -Script <this> -Result nomads_v1/Saved/QA/ms2-anatomy/t21.json -Log <log> -TimeoutSec 400
# PIE only, nothing saved. The visitor's own sequence plays at PIE start, so the script samples right away, twice (PIE restart replays it).
import json
import math
import os
import sys
import time

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-anatomy-tests")
import anat_common as A  # noqa: E402

H, ue, ok, get = A.H, A.ue, A.ok, A.get
GS = ue.GameplayStatics
R = H.R
SNAP = os.environ.get("QA_SNAP", "")
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anatomy/" + ("t21_snapshot.json" if SNAP else "t21.json")
BASELINE = "F:/UnrealProjects/Nomads/Notes/ms2-anatomy-tests/gym_baseline.json"
TAG = "MS2_Q_"
QUAD_DIR = "/Game/Nomads/MS2/Quadruped/"
PAD_ABOVE_SOLE = 9.0  # Codex: each pad bone is 9 cm above the sole


def d3(a, b):
    return math.dist((a.x, a.y, a.z), (b.x, b.y, b.z))


def tagged(w):
    found = {}
    for a in GS.get_all_actors_of_class(w, ue.Actor):
        for t in get(a, "tags"):
            if str(t).startswith(TAG):
                found.setdefault(str(t)[len(TAG):], []).append(a)
    return found


def census(w):
    """Class counts + every level-placed (non-gameplay) actor as name@rounded position, minus the T21 visitor group."""
    skip = set()
    for lst in tagged(w).values():
        for a in lst:
            skip.add(a.get_path_name())
    counts, placed = {}, []
    for a in GS.get_all_actors_of_class(w, ue.Actor):
        if a.get_path_name() in skip:
            continue
        cn = a.get_class().get_name()
        counts[cn] = counts.get(cn, 0) + 1
        if isinstance(a, (ue.NomadsUnit, ue.Controller, ue.Pawn)):
            continue
        l = a.get_actor_location()
        placed.append("%s@%d,%d,%d" % (a.get_name(), round(l.x), round(l.y), round(l.z)))
    return counts, sorted(placed)


def floor_z(w, p):
    hit = ue.SystemLibrary.line_trace_single(w, ue.Vector(p.x, p.y, p.z + 120), ue.Vector(p.x, p.y, p.z - 200),
                                             ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    if not hit:
        return None
    return hit.to_tuple()[4].z


def pad_bones(comp):
    names = [str(comp.get_bone_name(i)) for i in range(comp.get_num_bones())]
    R["numbers"]["quad_bones"] = names
    pads = [n for n in names if n in ("FL3", "FR3", "HL3", "HR3")]  # last joint of each leg = the pad bone (Codex: 9 cm above the sole)
    return names, pads


async def one_pass(w, label):
    """Sample the visitor for 27 s = 3 rounds of the repeating sequence (3 s stand, 2.4 s walk, 3 s stand, jump back to the start)."""
    vis = tagged(w)
    comp = vis["Compact"][0].root_component
    names, pads = pad_bones(comp)
    ok("t21_%s_four_pad_bones_found" % label, len(pads) == 4, pads)
    if len(pads) != 4:
        return None
    rows = []
    t0 = time.time()
    while time.time() - t0 < 27.0:
        root = vis["Compact"][0].get_actor_location()
        pos = [comp.get_socket_location(n) for n in pads]
        fz = floor_z(w, root)
        rows.append(dict(t=time.time() - t0, root=root, pads=pos, floor=fz))
        await H.sleep(0.03)
    return rows, pads


def analyse(label, rows, pads):
    n = R["numbers"].setdefault(label, {})
    n["samples"] = len(rows)
    floors = [r["floor"] for r in rows if r["floor"] is not None]
    ok("t21_%s_floor_found_under_the_whole_route" % label, len(floors) == len(rows), [len(floors), len(rows)])
    if not floors:
        return
    n["floor_range_cm"] = [min(floors), max(floors)]
    ok("t21_%s_route_is_flat_within_1_cm" % label, max(floors) - min(floors) < 1.0, n["floor_range_cm"])
    # phases from the root's own movement
    x0 = rows[0]["root"]
    speed = []
    for a, b in zip(rows, rows[1:]):
        dt = max(1e-3, b["t"] - a["t"])
        speed.append(d3(a["root"], b["root"]) / dt)
    moving = [i for i, s in enumerate(speed) if s > 40]
    ok("t21_%s_it_walks_at_some_point" % label, len(moving) > 10, len(moving))
    if len(moving) <= 10:
        return
    first, last = moving[0], moving[-1] + 1
    travel = d3(rows[first]["root"], rows[last]["root"])
    n["travel_cm"] = travel
    n["walk_seconds"] = rows[last]["t"] - rows[first]["t"]
    n["walk_speed_cm_s"] = travel / max(0.1, n["walk_seconds"])
    ok("t21_%s_walk_covers_about_240_cm" % label, 232 <= travel <= 248, travel)
    ok("t21_%s_walk_speed_about_100_cm_s" % label, 90 <= n["walk_speed_cm_s"] <= 110, n["walk_speed_cm_s"])
    pre, walk, post = rows[:first], rows[first:last + 1], rows[last + 1:]
    ok("t21_%s_stands_before_and_after_the_walk" % label, len(pre) > 5 and len(post) > 5, [len(pre), len(post)])
    ok("t21_%s_ends_still" % label, post and max(d3(post[0]["root"], r["root"]) for r in post) < 1.0)
    # --- four legs, apart (stand pose)
    st = pre[-5:] if len(pre) >= 5 else pre
    cen = [sum(r["pads"][i].x for r in st) / len(st) for i in range(4)], [sum(r["pads"][i].y for r in st) / len(st) for i in range(4)]
    xs, ys = cen
    span_x, span_y = max(xs) - min(xs), max(ys) - min(ys)
    long_span, short_span = max(span_x, span_y), min(span_x, span_y)
    n["stand_pad_spread_long_short_cm"] = [long_span, short_span]
    ok("t21_%s_stand_four_paws_apart_front_to_back_20_cm_or_more" % label, long_span >= 20, long_span)
    ok("t21_%s_stand_four_paws_apart_left_to_right_10_cm_or_more" % label, short_span >= 10, short_span)
    # body axis (hind pair -> fore pair) points the way it walks
    dirv = (rows[last]["root"].x - rows[first]["root"].x, rows[last]["root"].y - rows[first]["root"].y)
    L = math.hypot(*dirv) or 1
    dirv = (dirv[0] / L, dirv[1] / L)
    # the two pads with the larger along-coordinate along the travel direction are the front ones
    proj = [x * dirv[0] + y * dirv[1] for x, y in zip(xs, ys)]
    order = sorted(range(4), key=lambda i: proj[i])
    front, hind = order[2:], order[:2]
    ok("t21_%s_front_pair_is_ahead_of_hind_pair_along_the_walk_direction" % label, (sum(proj[i] for i in front) - sum(proj[i] for i in hind)) / 2 > 10,
       [proj[i] for i in order])
    # --- changeover pops, judged against the walk's own paw speed at the SAME sample cadence (blends are 0.25 s long, so look +-0.4 s around each cut)
    def body_x(r, i):
        return r["pads"][i].x - r["root"].x

    def worst_jump(lo_t, hi_t):
        idx = [k for k in range(1, len(rows)) if lo_t <= rows[k]["t"] <= hi_t]
        return max((abs(body_x(rows[k], i) - body_x(rows[k - 1], i)) for k in idx for i in range(4)), default=0.0)

    inner = walk[len(walk) // 4: 3 * len(walk) // 4]  # the middle of the walk: normal paw speed
    normal = max((abs(body_x(b, i) - body_x(a, i)) for a, b in zip(inner, inner[1:]) for i in range(4)), default=1.0)
    n["walk_normal_max_paw_step_cm_per_frame"] = normal
    t_first, t_last = rows[first]["t"], rows[last]["t"]
    for tag, tc in (("stand_to_walk", t_first), ("walk_to_stand", t_last)):
        jump = worst_jump(tc - 0.4, tc + 0.4)
        n["pop_" + tag + "_cm"] = jump
        # The 10 cm absolute limit was set when the cut moved paws 22-25 cm in a frame. With blends the walk's OWN fastest paw step is ~10 cm per frame at this
        # sample rate (26 fps), so the absolute number now measures the camera cadence, not a pop: kept as a number, the check is the one against the walk's own step.
        n["pop_%s_over_10cm" % tag] = jump > 10.0
        ok("t21_%s_%s_paw_step_not_bigger_than_the_walks_own_fastest_step" % (label, tag), jump <= normal * 1.05, [jump, normal])
    # soles vs floor: the display was raised 0.75 cm, so the root now stands on the floor
    n["root_z_minus_floor_cm"] = rows[0]["root"].z - rows[0]["floor"]
    ok("t21_%s_root_stands_on_the_floor_within_0_1_cm" % label, abs(n["root_z_minus_floor_cm"]) <= 0.1, n["root_z_minus_floor_cm"])
    # --- paws on flat ground
    f_pad = lambda r, i: r["pads"][i].z - PAD_ABOVE_SOLE - r["floor"]
    # raw samples kept for the report: t, root x, then x and height of every pad (walk only)
    n["raw_walk"] = [[round(r["t"], 3), round(r["root"].x, 2)] + [v for i in range(4) for v in (round(r["pads"][i].x, 2), round(f_pad(r, i), 2))] for r in walk]
    standing = pre + post
    # a planted paw sits at its own constant height (the stand height); "on the ground" = within 0.25 cm of that, so take-off and landing do not count
    base = [sorted(f_pad(r, i) for r in standing)[len(standing) // 2] for i in range(4)]
    n["planted_height_per_paw_cm"] = base
    n["root_z_minus_floor_cm"] = rows[0]["root"].z - rows[0]["floor"]
    stand_err = max(abs(f_pad(r, i)) for r in standing for i in range(4))
    n["stand_sole_height_error_cm"] = stand_err
    ok("t21_%s_stand_all_four_soles_on_the_floor_within_0_75_cm" % label, stand_err <= 0.75, stand_err)
    pen = min(f_pad(r, i) for r in rows for i in range(4))
    n["lowest_sole_vs_floor_cm"] = pen
    ok("t21_%s_no_paw_goes_through_the_floor_more_than_0_75_cm" % label, pen >= -0.75, pen)
    lifts = []
    for i in range(4):
        hs = [f_pad(r, i) for r in walk]
        grounded = [r for r in walk if f_pad(r, i) < base[i] + 0.25]
        share = len(grounded) / max(1, len(walk))
        n["paw%d_grounded_share" % i] = share
        ok("t21_%s_paw%d_is_on_the_ground_about_60_percent_of_the_walk" % (label, i), 0.45 <= share <= 0.8, share)
        lifts.append(max(hs) - base[i])
        # a grounded run must not slide: world position of the paw stays put while the body moves over it
        runs, cur = [], []
        for r in walk[4:-4]:
            if f_pad(r, i) < base[i] + 0.25:
                cur.append(r)
            elif cur:
                runs.append(cur)
                cur = []
        if cur:
            runs.append(cur)
        runs = [g for g in runs if len(g) >= 4]
        slide = max((max(math.hypot(a["pads"][i].x - b["pads"][i].x, a["pads"][i].y - b["pads"][i].y) for a in g for b in g) for g in runs), default=999)
        n["paw%d_worst_slide_cm" % i] = slide
        ok("t21_%s_paw%d_does_not_slide_while_it_holds_the_ground_under_2_cm" % (label, i), slide < 2.0, [slide, len(runs)])
    # slide over the WHOLE walk including the entry into the blend (Codex saw 2.04 cm at the right hind): a "grounded" run is every sample at the planted height
    ext = rows[max(0, first - 10): min(len(rows), last + 11)]
    for i in range(4):
        runs, cur = [], []
        for r in ext:
            if f_pad(r, i) < base[i] + 0.25:
                cur.append(r)
            elif cur:
                runs.append(cur)
                cur = []
        if cur:
            runs.append(cur)
        # only runs that are part of the walk: the stand run before it and after it hold still anyway (no slide), the others are stances
        slide = max((max(math.hypot(a["pads"][i].x - b["pads"][i].x, a["pads"][i].y - b["pads"][i].y) for a in g for b in g) for g in runs if len(g) >= 3), default=0.0)
        n["paw%d_slide_incl_entry_cm" % i] = slide
        if slide >= 2.0:
            n["paw%d_slide_raw" % i] = [[round(r["t"], 3), round(r["root"].x, 1), round(r["pads"][i].x, 2), round(f_pad(r, i), 2)] for r in ext]
        ok("t21_%s_paw%d_slide_incl_blend_entry_under_2_cm" % (label, i), slide < 2.0, slide)
    n["peak_lift_cm"] = lifts
    ok("t21_%s_every_paw_lifts_between_8_and_16_cm_in_the_stride" % label, all(8 <= l <= 16 for l in lifts), lifts)


async def run():
    w = await H.start_pie(settle=1.0, calm=True)
    if not w:
        R["errors"].append("PIE did not start")
        return
    counts, placed = census(w)
    if SNAP:
        json.dump(dict(counts=counts, placed=placed), open(BASELINE, "w"), indent=1)
        R["numbers"]["snapshot_written"] = [BASELINE, len(placed), sum(counts.values())]
        ok("snapshot_written", True)
        await H.end_pie()
        return
    vis = tagged(w)
    names = sorted(vis)
    demo = ["Demo" + x for x in A.PARTS + ("Pair",)]
    ok("t21_group_is_compact_pass_7_cat_parts_and_8_demo_figures", names == sorted(["Compact", "Pass"] + list(A.PARTS) + demo), names)
    units = list(GS.get_all_actors_of_class(w, ue.NomadsUnit))
    ok("t21_demo_figures_are_not_nomads_and_unit_count_is_12", len(units) == 12 and not any(a in units for n in demo for a in vis.get(n, [])), len(units))
    ok("t21_demo_figures_not_game_units_no_genes_no_controller", all(not isinstance(a, (ue.NomadsUnit, ue.Pawn)) and a.get_component_by_class(ue.NomadGeneticsComponent) is None for n in demo for a in vis.get(n, [])))
    winged = [u.get_name() for u in units if any(c.is_visible() and c.get_skeletal_mesh_asset() and ("Wing" in A.pname(c.get_skeletal_mesh_asset()) or "DogFan" in A.pname(c.get_skeletal_mesh_asset())) for c in A.all_skel_components(u))]
    ok("t21_no_nomad_has_wings", not winged, winged)
    R["numbers"]["demo_figure_meshes"] = {n: [A.pname(a.root_component.get_skeletal_mesh_asset()) if hasattr(a.root_component, "get_skeletal_mesh_asset") else "" for a in vis.get(n, [])] for n in demo}
    ok("t21_exactly_one_visitor", len(vis.get("Compact", [])) == 1, len(vis.get("Compact", [])))
    if len(vis.get("Compact", [])) != 1:
        await H.end_pie()
        return
    q = vis["Compact"][0]
    comp = q.root_component
    mesh = comp.get_skeletal_mesh_asset()
    ok("t21_visitor_mesh_is_in_MS2_Quadruped", mesh is not None and A.pname(mesh).startswith(QUAD_DIR), A.pname(mesh))
    ok("t21_one_rig_23_bones", comp.get_num_bones() == 23 and str(comp.get_bone_name(0)) == "Root", [comp.get_num_bones(), str(comp.get_bone_name(0))])
    ok("t21_visitor_is_not_a_game_unit_no_genes_no_ai", not isinstance(q, ue.NomadsUnit) and q.get_component_by_class(ue.NomadGeneticsComponent) is None)
    allq = [a for lst in vis.values() for a in lst if not isinstance(a, ue.LevelSequenceActor)]
    ok("t21_visitor_and_control_have_no_collision_and_no_navigation",
       all("NO_COLLISION" in str(a.root_component.get_collision_enabled()) and not get(a.root_component, "can_ever_affect_navigation") for a in allq),
       [a.get_name() for a in allq if "NO_COLLISION" not in str(a.root_component.get_collision_enabled())])
    # next to a normal nomad: the stock Cat control stands 210 cm to the side, same 7 meshes as a nomad
    ctrl_parts = {p: vis[p][0].root_component.get_skeletal_mesh_asset() for p in A.PARTS}
    ok("t21_control_is_the_seven_stock_cat_meshes", all(A.pname(m) == mp_path(p) for p, m in ctrl_parts.items()), {p: A.pname(m) for p, m in ctrl_parts.items()})
    side = d3(q.get_actor_location(), vis["Torso"][0].get_actor_location())
    ok("t21_control_stands_about_210_cm_from_the_visitor", 200 <= side <= 220, side)
    # the Gym otherwise unchanged: against the census taken before T21, or - if there is none - against what earlier tests recorded
    try:
        base = json.load(open(BASELINE))
        ok("t21_gym_same_class_counts_as_before", base["counts"] == counts, {k: [base["counts"].get(k), counts.get(k)] for k in set(base["counts"]) | set(counts) if base["counts"].get(k) != counts.get(k)})
        ok("t21_gym_same_placed_actors_in_the_same_places", base["placed"] == placed, [sorted(set(base["placed"]) ^ set(placed))[:8]])
    except FileNotFoundError:
        R["numbers"]["gym_baseline_missing"] = "no census from before T21 (run QA_SNAP=write on the old map): only the sanity checks below ran"
        ok("t21_gym_still_has_12_nomads", counts.get("BP_NomadsUnit_C", 0) == 12 or sum(v for k, v in counts.items() if "NomadsUnit" in k) == 12, {k: v for k, v in counts.items() if "Unit" in k})
    R["numbers"]["gym_census_classes"] = counts
    got = await one_pass(w, "r")
    await H.end_pie()
    if not got:
        return
    rows, pads = got
    # split at the deliberate jump back to the start (one sample moves the root > 120 cm); the jump itself is left out of every walk check
    segs, cur, jumps = [], [rows[0]], []
    for a, b in zip(rows, rows[1:]):
        if d3(a["root"], b["root"]) > 120:
            segs.append(cur)
            cur = []
            jumps.append((a, b))
        cur.append(b)
    segs.append(cur)
    R["numbers"]["segments"] = [len(x) for x in segs]
    ok("t21_sequence_repeats_at_least_2_jumps_back_in_27_s", len(jumps) >= 2, len(jumps))
    if jumps:
        starts = [b["root"] for a, b in jumps]
        ok("t21_jump_back_lands_on_the_start_within_1_cm", all(d3(st, starts[0]) < 1.0 for st in starts), [d3(st, starts[0]) for st in starts])
        ok("t21_jump_back_is_the_walk_distance_240_cm", all(abs(d3(a["root"], b["root"]) - 240) < 8 for a, b in jumps), [d3(a["root"], b["root"]) for a, b in jumps])
    if len(jumps) >= 2:
        period = jumps[1][1]["t"] - jumps[0][1]["t"]
        R["numbers"]["round_period_s"] = period
        ok("t21_round_lasts_about_8_4_s", 8.0 <= period <= 8.8, period)
    complete = 0
    for k, seg in enumerate(segs):
        if len(seg) < 100:  # a partial round at the start or the end of the sampling
            continue
        speeds = [d3(a["root"], b["root"]) / max(1e-3, b["t"] - a["t"]) for a, b in zip(seg, seg[1:])]
        if sum(1 for v in speeds if v > 40) < 20 or speeds[0] > 40 or speeds[-1] > 40:
            continue
        complete += 1
        analyse("round%d" % complete, seg, pads)
    ok("t21_at_least_2_complete_rounds_were_judged", complete >= 2, complete)


def mp_path(part):
    return "/Game/Nomads/Biped/Cat/SK_Biped_Cat_" + part


H.start(run, OUT)
