# MS2 T16 reeds and posts. HEADLESS, QA 2026-12-23. Editor part only: everything here is a number or a trace; looks go to "Left for the user".
# User's words: "T16 rocks: Good" (his review of build 1: real art for the plain cylinders). Done when (T16): "the 4 in the pond and the dark posts on some areas have real art";
# milestone note: "reeds in the pond, weathered posts on land, still readable as markers". Don't: change collision / selection.
# Checks: 4 reed groups (one per pond cylinder, right mesh, no collision of their own, rooted below the bed), the 4 pond cylinders keep collision and are hidden,
# the 15 land work sites show a post mesh (A or B) with the base mesh hidden but still the clickable / work-site proxy, the same 15 work sites and footprints as before,
# select + label + trace per site, pond depletion keeps the reeds. Known from Codex's receipt: 4 land sites (Pit_POI_A, A_Field_1, A_Field_2, B_Field) have a status area
# above them, so a trace from above hits that area: this is how it was BEFORE T16; the script records which sites do and checks only that the set is the same 4 (or fewer).
# Result: nomads_v1/Saved/QA/ms2-art/t16.json. Run: bash Notes/qa-harness/run_ms2_art.sh t16_markers
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import art_common as A
from art_common import H, N, V, ue, GS

WATER = ["GYM_Water_POI_%d" % i for i in range(4)]
LAND = ["GYM_Pit_POI_A", "GYM_A_Field_1", "GYM_A_Field_2", "GYM_B_Field", "GYM_A_Tier1", "GYM_B_Tier1", "GYM_A_Tier2", "GYM_A_CliffBase_West", "GYM_A_CliffBase_South",
        "GYM_A_Maze_InUTrap", "GYM_A_Maze_BehindTightGap", "GYM_A_BehindTallWall", "GYM_A_UnderOverhang", "GYM_A_InCanyon", "GYM_B_NearPillars"]
REEDS = ["MS2_Reeds_%d" % i for i in range(4)]
KNOWN_OVERLAP = {"GYM_Pit_POI_A", "GYM_A_Field_1", "GYM_A_Field_2", "GYM_B_Field"}  # Codex's baseline (MS2Markers/status.md): status area hit first, before T16 too
ECR_BLOCK = "BLOCK"


def prop(o, k):
    return o.get_editor_property(k)


def path(o):
    return o.get_path_name() if o else None


def top(a, w, z0, z1):
    p = a.get_actor_location()
    hit = ue.SystemLibrary.line_trace_single(w, V(p.x, p.y, z0), V(p.x, p.y, z1), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    return hit.to_tuple()[9] if hit else None


async def body():
    w = await A.pie("t16", reveal=True, hour=12.0)
    if not w:
        H.ok("pie_started", False)
        return
    pc = A.C["pc"]
    L = A.by_label()
    for u in A.actors(ue.NomadsUnit):
        u.set_held_still(True)
    missing = [k for k in WATER + LAND + REEDS if k not in L]
    H.ok("t16_all_19_markers_and_4_reed_groups_exist", not missing, missing)
    if missing:
        return
    sites = sorted(a.get_actor_label() for a in A.actors(ue.NomadsResource) if a.is_work_site())
    H.ok("t16_work_sites_are_exactly_the_15_land_markers", sites == sorted(LAND), sites)

    # --- pond: reeds + hidden cylinder with its collision kept ---------------------------------------------------------------
    for i, k in enumerate(WATER):
        cyl, reed = L[k], L[REEDS[i]]
        c, rc = cyl.root_component, reed.root_component
        cp, rp = cyl.get_actor_location(), reed.get_actor_location()
        H.ok("t16_%s_reed_group_stands_on_the_cylinder_within_10cm" % k, abs(cp.x - rp.x) < 10 and abs(cp.y - rp.y) < 10, [round(cp.x - rp.x), round(cp.y - rp.y)])
        sm = prop(rc, "static_mesh") if isinstance(rc, ue.StaticMeshComponent) else None
        H.ok("t16_%s_reed_mesh_is_SM_Gym_Reeds" % k, bool(sm) and "SM_Gym_Reeds" in path(sm), path(sm))
        H.ok("t16_%s_reeds_have_no_collision_of_their_own" % k, "NO_COLLISION" in str(rc.get_collision_enabled()).upper(), str(rc.get_collision_enabled()))
        H.ok("t16_%s_reeds_do_not_block_the_navmesh" % k, not prop(rc, "can_ever_affect_navigation"))
        H.ok("t16_%s_cylinder_is_hidden" % k, not c.is_visible())
        H.ok("t16_%s_cylinder_keeps_BlockAll_collision" % k, str(c.get_collision_profile_name()) == "BlockAll" and "NO_COLLISION" not in str(c.get_collision_enabled()).upper(), [str(c.get_collision_profile_name()), str(c.get_collision_enabled())])
        o, e, _ = ue.SystemLibrary.get_component_bounds(rc)
        N.setdefault("reed_bounds", {})[k] = [round(o.z - e.z), round(o.z + e.z)]
        H.ok("t16_%s_reeds_root_below_the_bed_and_rise_above_the_water" % k, o.z - e.z <= -60 and o.z + e.z >= 40, N["reed_bounds"][k])
        hit = ue.SystemLibrary.line_trace_single(w, V(cp.x, cp.y, cp.z + 300), V(cp.x, cp.y, cp.z - 100), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
        H.ok("t16_%s_click_trace_hits_the_cylinder_not_the_reeds" % k, bool(hit) and hit.to_tuple()[9] == cyl)

    # --- land: post art on top of the unchanged work site --------------------------------------------------------------------
    overlap = set()
    for k in LAND:
        a = L[k]
        want = "SM_Gym_PostB" if k.startswith("GYM_B_") else "SM_Gym_PostA"
        dm = prop(a, "display_mesh")
        H.ok("t16_%s_shows_%s" % (k, want), bool(dm) and want in path(dm), path(dm))
        H.ok("t16_%s_base_cylinder_hidden_but_site_kept" % k, bool(prop(a, "hide_base_mesh")) and a.is_work_site() and abs(a.get_footprint_radius() - 75) < 0.5, [prop(a, "hide_base_mesh"), a.is_work_site(), a.get_footprint_radius()])
        H.ok("t16_%s_post_is_not_a_second_click_target" % k, not prop(a, "display_clickable"))
        H.ok("t16_%s_collision_BlockAll_unchanged" % k, str(a.root_component.get_collision_profile_name()) == "BlockAll")
        pc.clear_selection()
        pc.select_environment_actor(a)
        H.ok("t16_%s_can_be_selected" % k, pc.get_selected_environment_actor() == a)
        a.set_inspected(True)
        labels = a.get_components_by_class(ue.TextRenderComponent)
        H.ok("t16_%s_label_visible_when_inspected" % k, any(c.is_visible() for c in labels), len(labels))
        a.set_inspected(False)
        pc.clear_selection()
        first = top(a, w, a.get_actor_location().z + 110, a.get_actor_location().z + 20)
        if first != a:
            first = top(a, w, a.get_actor_location().z + 1500, a.get_actor_location().z - 50)
        if first != a:
            overlap.add(k)
            N.setdefault("trace_first_hit", {})[k] = first.get_actor_label() if first else None
    N["trace_not_the_site"] = sorted(overlap)
    H.ok("t16_trace_hits_the_site_except_the_known_status_area_overlaps", overlap <= KNOWN_OVERLAP, sorted(overlap))
    H.ok("t16_known_overlaps_are_no_worse_than_baseline_4", len(overlap) <= 4, sorted(overlap))

    # --- depletion: reeds stay when the pond is used up ---------------------------------------------------------------------
    water = next((a for a in A.actors(ue.NomadsResource) if a.get_actor_label() == "GYM_Water_Surface"), None)
    if water:
        water.take_units(water.get_amount())
        await H.sleep(1.0)
        L2 = A.by_label()
        H.ok("t16_reeds_stay_when_the_pond_is_empty", all(r in L2 for r in REEDS), [r for r in REEDS if r not in L2])
        H.ok("t16_pond_cylinders_stay_when_the_pond_is_empty", all(k in L2 for k in WATER))
    await H.end_pie()


H.start(body, A.OUT + "/t16.json")
