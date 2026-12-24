# QA, MS3 T12 pond ripples ("Ripples are nice, the lines still look weird."). Adapted from MS2 verify_t17_pond.py by QA 2026-12-24, never run yet.
# HEADLESS, REAL PROJECT (F:/UnrealProjects/Nomads) under its own editor.lock, PIE only, saves nothing. Run: bash Notes/qa-harness/run_ms3_art2.sh t12
# Result: nomads_v1/Saved/QA/ms3-art2/t12.json, pictures ms3-art2/t12/*.png, then analyse_ms3_t12.py (Blender's Python) -> t12_images.json.
# Only M_Water_Still changed in T12. What is checked: only that file changed; M_Water_Pond (the river control) is intact and still flows; the pond uses
# M_Water_Still; the ripples CHANGE between frames without a net shift (day, rain, night: picture part); select + clear, hover + outline, click trace;
# gathering, depth-only depletion, footprint, gone at 0. A generated pond is tried only if this PIE has a journey (the Gym normally has none: then it is recorded as not tested).
# The lines themselves ("do they still look weird") are the designer's eye: Notes/qa.md "Left for the user".
import os
import subprocess
import sys

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import art_common as A
from art_common import H, N, V, ue, GS

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms3-art2"
A.OUT = OUT
FOLDER = "/Game/Nomads/Environment/Resources/Water/"
SPAN, FRAMES = 1.5, 6


def bounds(a):
    o, e, _ = ue.SystemLibrary.get_component_bounds(a.root_component)
    return [round(o.x), round(o.y), round(o.z)], [round(e.x), round(e.y), round(e.z)]


async def sequence(tag):
    tags = []
    for i in range(FRAMES):
        tags.append("%s%d" % (tag, i))
        await A.shot(tags[-1])
        await H.sleep(SPAN)
    return tags


def assets():
    still, flow = ue.load_asset(FOLDER + "M_Water_Still"), ue.load_asset(FOLDER + "M_Water_Pond")
    H.ok("t12_M_Water_Still_exists", bool(still))
    H.ok("t12_M_Water_Pond_river_control_still_exists", bool(flow))
    ML = ue.MaterialEditingLibrary
    for tag, m in (("still", still), ("river", flow)):
        if not m:
            continue
        sc = sorted(str(x) for x in ML.get_scalar_parameter_names(m))
        vc = sorted(str(x) for x in ML.get_vector_parameter_names(m))
        N[tag + "_scalar_parameters"], N[tag + "_vector_parameters"] = sc, vc
        H.ok("t12_%s_has_tuning_parameters" % tag, len(sc) + len(vc) >= 2, [sc, vc])
        H.ok("t12_%s_has_Nanite_usage_flag_for_the_pond_mesh" % tag, bool(ML.has_material_usage(m, ue.MaterialUsage.MATUSAGE_NANITE)))
        H.ok("t12_%s_has_no_shader_errors" % tag, not ML.get_material_error_expressions(m))
    if flow:
        # the river control keeps the parameters that make it flow (the MS2 test found PondSpeed on the still one; the flowing one must still have its own)
        H.ok("t12_river_material_has_a_speed_or_flow_parameter", any(("speed" in s.lower() or "flow" in s.lower()) for s in N.get("river_scalar_parameters", [])), N.get("river_scalar_parameters"))
    if still:
        H.ok("t12_still_material_has_a_ripple_parameter", any("ripple" in s.lower() for s in N.get("still_scalar_parameters", [])), N.get("still_scalar_parameters"))
    # only M_Water_Still changed on disk in the water folder (git status: uncommitted changes; a committed change shows nothing and passes)
    try:
        out = subprocess.run(["git", "-C", "F:/UnrealProjects/Nomads", "status", "--porcelain", "--", "nomads_v1/Content/Nomads/Environment/Resources/Water"],
                             capture_output=True, text=True, timeout=30).stdout
        changed = [l[3:] for l in out.splitlines()]
        N["water_folder_changed_on_disk"] = changed
        H.ok("t12_only_M_Water_Still_changed_in_the_water_folder", all(c.endswith("M_Water_Still.uasset") for c in changed), changed)
    except Exception as e:
        N["git_unavailable"] = repr(e)[:100]
    bp = ue.load_asset("/Game/Nomads/Blueprints/Resources/BP_Water")
    H.ok("t12_BP_Water_loads", bool(bp))
    return still, flow


def stencil_250(actor):
    return any(c.get_editor_property("render_custom_depth") and c.get_editor_property("custom_depth_stencil_value") == 250
               for c in actor.get_components_by_class(ue.PrimitiveComponent))


async def body():
    still, flow = None, None
    try:
        still, flow = assets()
    except Exception as e:
        import traceback
        H.ok("t12_assets_ran", False, repr(e)[:160] + traceback.format_exc()[-300:])
    w = await A.pie("t12", reveal=True, hour=12.0)
    if not w:
        H.ok("pie_started", False)
        return
    pc, tw = A.C["pc"], A.C["tw"]
    A.hold_all_units(V(5200, -3800, 0))
    pond = A.by_label().get("GYM_Water_Surface")
    H.ok("t12_pond_actor_GYM_Water_Surface_present", bool(pond))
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
    H.ok("t12_pond_uses_M_Water_Still", "M_Water_Still" in str(N["pond_material_in_game"]) or "M_Water_Still" in str(parent), [N["pond_material_in_game"], parent])
    H.ok("t12_pond_does_not_use_the_river_material", "M_Water_Pond" not in str(N["pond_material_in_game"]) and "M_Water_Pond" not in str(parent))

    # select + clear (the selection outline must go with the selection: "water selection and clearing")
    pc.clear_selection()
    pc.select_environment_actor(pond)
    H.ok("t12_pond_can_be_selected", pc.get_selected_environment_actor() == pond)
    # ClearSelection() only lets go of nomads (NomadsRTSController.cpp:469); a selected resource is released by SelectEnvironmentActor(nullptr) (what a click on empty ground does).
    # First run: clear_selection() alone left the pond selected, its outline stayed at the SELECTED stencil 251, and "hover outline" read 251 instead of 250: script faults, not bugs.
    pc.clear_selection()
    pc.select_environment_actor(None)
    await H.sleep(0.3)
    after = pc.get_selected_environment_actor()
    H.ok("t12_selection_cleared", after is None, repr(after)[:120])
    N["selected_after_clear"] = repr(after)[:120]
    o, e = bounds(pond)
    N["bounds_full"] = [o, e]
    hit = ue.SystemLibrary.line_trace_single(w, V(o[0], o[1], o[2] + 300), V(o[0], o[1], o[2] - 100), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    H.ok("t12_click_trace_from_above_hits_pond", bool(hit) and hit.to_tuple()[9] == pond)

    # hover with the real cursor, outline (stencil 250) on, and off again after the cursor leaves. The headless picture is 1093 x 624 and the pond's centre sits where
    # the camera cannot centre it (batch 1: off screen), so aim at the point of the surface nearest the map middle, and say so when even that is off screen.
    centre = V(o[0], o[1], o[2])
    cands = [V(o[0] + sx * e[0] * 0.6, o[1] + sy * e[1] * 0.6, o[2]) for sx in (-1, 0, 1) for sy in (-1, 0, 1)]
    spot = min(cands, key=lambda c: c.x * c.x + c.y * c.y)
    vp = pc.get_viewport_size()
    px = None
    for _ in range(3):
        await A.aim(spot, 1500)
        px = A.pixel(spot)
        if px and 0 <= px[0] < vp[0] and 0 <= px[1] < vp[1]:
            break
    N["hover_px_and_viewport"] = [px, list(vp)]
    if px and 0 <= px[0] < vp[0] and 0 <= px[1] < vp[1]:
        pc.set_mouse_location(int(px[0]), int(px[1]))
        await H.sleep(1.0)
        hv = pc.get_hovered_environment_actor()
        H.ok("t12_hover_picks_the_pond", hv == pond, hv.get_actor_label() if hv else None)
        N["pond_components_outline_state"] = [(c.get_class().get_name(), c.get_name(), bool(c.get_editor_property("render_custom_depth")), c.get_editor_property("custom_depth_stencil_value")) for c in pond.get_components_by_class(ue.PrimitiveComponent)]
        H.ok("t12_hover_outline_on", hv == pond and stencil_250(pond), N["pond_components_outline_state"])
        pc.set_mouse_location(5, 5)
        await H.sleep(0.5)
        H.ok("t12_hover_outline_off_after_the_cursor_leaves", not stencil_250(pond))
    else:
        H.ok("t12_hover_cursor_placed", False, [px, list(vp)])

    # pictures: fixed camera, 6 frames 1.5 s apart, still material at noon, in rain, at night, then the control (flowing river material, PIE only)
    await A.aim(spot, 1300)   # the pond's own centre cannot be centred (map edge): the picture is clamped to the screen by the analyser
    N["pond_corner_px"] = [A.pixel(V(o[0] + sx * e[0] * 0.7, o[1] + sy * e[1] * 0.7, o[2])) for sx in (-1, 1) for sy in (-1, 1)]
    N["viewport"] = list(pc.get_viewport_size())
    N["frames_day"] = await sequence("day")
    tw.set_weather_instant(ue.NomadsWeather.RAIN, 1.0)
    await H.sleep(2.0)
    N["frames_rain"] = await sequence("rain")
    tw.set_weather_instant(ue.NomadsWeather.CLEAR, 1.0)
    tw.set_hour(23.0)
    await H.sleep(2.0)
    N["frames_night"] = await sequence("night")
    tw.set_hour(12.0)
    await H.sleep(1.0)
    if flow:
        comp.set_material(0, flow)  # PIE copy only, nothing saved
        await H.sleep(1.0)
        N["frames_flow"] = await sequence("flow")
        comp.set_material(0, mat)
        await H.sleep(0.5)
    N["span_s"] = SPAN
    N["picture_dir"] = A.C["folder"]

    # a generated pond: only with a journey in this PIE
    try:
        j = ue.NomadsJourneySubsystem.get(w)
        N["journey_in_this_pie"] = bool(j and j.is_journey())
    except Exception as ex:
        N["journey_in_this_pie"] = False
        N["journey_error"] = repr(ex)[:100]
    if not N["journey_in_this_pie"]:
        N["generated_pond"] = "NOT TESTED: the Gym PIE has no journey (map generator). Needs the game run (-game) of lane D: left for the Producer's slot"

    # gathering and depletion: depth only, footprint kept, gone at 0
    amount0 = pond.get_amount()
    o0, e0 = bounds(pond)
    N["amount_start"] = amount0
    nomad = sorted(A.actors(ue.NomadsUnit), key=lambda u: u.get_name())[0]
    bank = ue.NavigationSystemV1.project_point_to_navigation(w, centre + V(e[0] + 170, 0, 0), None, None, V(150, 150, 200))
    H.ok("t12_walkable_bank_next_to_the_pond", bank is not None)
    nomad.teleport((bank if bank is not None else V(o[0] + e[0] + 170, o[1], 0)) + V(0, 0, 95), nomad.get_actor_rotation())
    nomad.set_held_still(False)
    nomad.add_stamina(nomad.get_max_stamina(), True)
    nomad.gather_resource(pond)
    GS.set_global_time_dilation(w, 8.0)
    try:
        got = await H.until(lambda: pond.get_amount() < amount0, 25, 0.2)
    finally:
        GS.set_global_time_dilation(w, 1.0)
    H.ok("t12_a_nomad_gathers_one_unit_from_the_pond", got, [amount0, pond.get_amount()])
    nomad.clear_gather_target()
    nomad.set_held_still(True)
    mid = max(2, int(pond.get_amount() / 2))
    pond.take_units(pond.get_amount() - mid)
    await H.sleep(0.8)
    o1, e1 = bounds(pond)
    H.ok("t12_depletion_keeps_the_footprint_x_y", e1[0] == e0[0] and e1[1] == e0[1], [e0, e1])
    H.ok("t12_depletion_lowers_the_depth_z", e1[2] < e0[2], [e0[2], e1[2]])
    pond.take_units(max(0, pond.get_amount() - 1))
    await H.sleep(0.8)
    H.ok("t12_last_unit_pond_still_exists", pond in A.actors(ue.NomadsResource) and pond.get_amount() == 1, pond.get_amount())
    pond.take_units(1)
    await H.sleep(1.0)
    H.ok("t12_pond_is_gone_at_zero", all(a.get_actor_label() != "GYM_Water_Surface" for a in A.actors(ue.Actor)))
    await H.end_pie()


H.start(body, OUT + "/t12.json")
