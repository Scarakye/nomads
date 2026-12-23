# MS2 T17 still pond. HEADLESS, QA 2026-12-23. Part 1 of 2 (Editor: numbers + pictures); part 2: analyse_t17.py judges the pictures.
# User's words (T17): "a pond that ripples in place, without a current." Don't: "throw the flowing look away; it is for rivers." (user's review of
# build 1: "The water looks like it's flowing in one direction, which is appropriate for a river but not for a pond.")
# Checks: the pond uses M_Water_Still, M_Water_Pond is still there, gathering / depth-only depletion / disappearance at 0 unchanged, selection + trace still work,
# the material has its tuning parameters and the Nanite flag. Pictures (6 frames 1.5 s apart, fixed camera) go to the analyser: still = no shift between frames, but alive;
# a control (PIE-only swap to the flowing M_Water_Pond) must show a shift, or the analyser can't go red.
# Result: nomads_v1/Saved/QA/ms2-art/t17.json (+ t17_images.json). Run: bash Notes/qa-harness/run_ms2_art.sh t17_pond
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import art_common as A
from art_common import H, N, V, ue, GS

FOLDER = "/Game/Nomads/Environment/Resources/Water/"
SPAN, FRAMES = 1.5, 6


def bounds(a):
    o, e, _ = ue.SystemLibrary.get_component_bounds(a.root_component)
    return [round(o.x), round(o.y), round(o.z)], [round(e.x), round(e.y), round(e.z)]


async def sequence(tag, pond):
    tags = []
    for i in range(FRAMES):
        tags.append("%s%d" % (tag, i))
        await A.shot(tags[-1])
        await H.sleep(SPAN)
    return tags


async def body():
    still, flow = ue.load_asset(FOLDER + "M_Water_Still"), ue.load_asset(FOLDER + "M_Water_Pond")
    H.ok("t17_M_Water_Still_exists", bool(still))
    H.ok("t17_M_Water_Pond_kept_for_rivers", bool(flow))
    ML = ue.MaterialEditingLibrary
    if still:
        names = sorted(str(x) for x in ML.get_scalar_parameter_names(still)) + sorted(str(x) for x in ML.get_vector_parameter_names(still))
        N["still_parameters"] = names
        H.ok("t17_still_has_tuning_parameters_PondSpeed_RippleStrength", "PondSpeed" in names and "RippleStrength" in names, names)
        H.ok("t17_still_has_Nanite_usage_flag_for_the_pond_mesh", bool(ML.has_material_usage(still, ue.MaterialUsage.MATUSAGE_NANITE)))
        H.ok("t17_still_has_no_shader_errors", not ML.get_material_error_expressions(still))
    bp = ue.load_asset("/Game/Nomads/Blueprints/Resources/BP_Water")
    H.ok("t17_BP_Water_loads", bool(bp))

    w = await A.pie("t17", reveal=True, hour=12.0)
    if not w:
        H.ok("pie_started", False)
        return
    pc, pawn = A.C["pc"], A.C["pawn"]
    A.hold_all_units(V(5200, -3800, 0))
    L = A.by_label()
    pond = L.get("GYM_Water_Surface")
    H.ok("t17_pond_actor_GYM_Water_Surface_present", bool(pond))
    if not pond:
        return
    comp = pond.root_component
    mat = comp.get_material(0)
    N["pond_material_in_game"] = mat.get_path_name() if mat else None
    parent = None
    try:
        parent = mat.get_base_material().get_path_name()
    except Exception:
        pass
    N["pond_base_material"] = parent
    H.ok("t17_pond_uses_M_Water_Still", "M_Water_Still" in str(N["pond_material_in_game"]) or "M_Water_Still" in str(parent), [N["pond_material_in_game"], parent])
    H.ok("t17_pond_does_not_use_flowing_M_Water_Pond", "M_Water_Pond" not in str(N["pond_material_in_game"]) and "M_Water_Pond" not in str(parent))

    # selection and click path unchanged
    pc.clear_selection()
    pc.select_environment_actor(pond)
    H.ok("t17_pond_can_be_selected", pc.get_selected_environment_actor() == pond)
    pc.clear_selection()
    o, e = bounds(pond)
    N["bounds_full"] = [o, e]
    hit = ue.SystemLibrary.line_trace_single(w, V(o[0], o[1], o[2] + 300), V(o[0], o[1], o[2] - 100), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    H.ok("t17_click_trace_from_above_hits_pond", bool(hit) and hit.to_tuple()[9] == pond)

    # pictures: still material, then the control with the flowing one (PIE only), same camera, nothing else moving
    centre = V(o[0], o[1], o[2])
    await A.aim(centre, 1200)
    base_px = A.pixel(centre)
    N["pond_centre_px"] = base_px
    N["pond_corner_px"] = [A.pixel(V(o[0] + sx * e[0] * 0.7, o[1] + sy * e[1] * 0.7, o[2])) for sx in (-1, 1) for sy in (-1, 1)]
    N["viewport"] = list(pc.get_viewport_size())
    N["frames_still"] = await sequence("still", pond)
    if flow:
        comp.set_material(0, flow)  # PIE copy only, nothing saved
        await H.sleep(1.0)
        N["frames_flow"] = await sequence("flow", pond)
        comp.set_material(0, mat)
        await H.sleep(0.5)
    N["span_s"] = SPAN
    N["picture_dir"] = A.C["folder"]

    # gathering and depletion: depth only, footprint kept, gone at 0
    amount0 = pond.get_amount()
    o0, e0 = bounds(pond)
    N["amount_start"] = amount0
    nomad = sorted(A.actors(ue.NomadsUnit), key=lambda u: u.get_name())[0]
    top = V(o[0], o[1], o[2])
    bank = ue.NavigationSystemV1.project_point_to_navigation(w, top + V(e[0] + 170, 0, 0), None, None, V(150, 150, 200))
    H.ok("t17_walkable_bank_next_to_the_pond", bank is not None)
    nomad.teleport((bank if bank is not None else V(o[0] + e[0] + 170, o[1], 0)) + V(0, 0, 95), nomad.get_actor_rotation())
    nomad.set_held_still(False)
    nomad.add_stamina(nomad.get_max_stamina(), True)
    nomad.gather_resource(pond)
    GS.set_global_time_dilation(w, 8.0)
    try:
        got = await H.until(lambda: pond.get_amount() < amount0, 25, 0.2)
    finally:
        GS.set_global_time_dilation(w, 1.0)
    H.ok("t17_a_nomad_gathers_one_unit_from_the_pond", got, [amount0, pond.get_amount()])
    nomad.clear_gather_target()
    nomad.set_held_still(True)
    mid = max(2, int(pond.get_amount() / 2))
    pond.take_units(pond.get_amount() - mid)
    await H.sleep(0.8)
    o1, e1 = bounds(pond)
    H.ok("t17_depletion_keeps_the_footprint_x_y", e1[0] == e0[0] and e1[1] == e0[1], [e0, e1])
    H.ok("t17_depletion_lowers_the_depth_z", e1[2] < e0[2], [e0[2], e1[2]])
    pond.take_units(max(0, pond.get_amount() - 1))
    await H.sleep(0.8)
    H.ok("t17_last_unit_pond_still_exists", pond in A.actors(ue.NomadsResource) and pond.get_amount() == 1, pond.get_amount())
    pond.take_units(1)
    await H.sleep(1.0)
    H.ok("t17_pond_is_gone_at_zero", all(a.get_actor_label() != "GYM_Water_Surface" for a in A.actors(ue.Actor)))
    await H.end_pie()


H.start(body, A.OUT + "/t17.json")
