# QA's own checks for MS4 T1 (Build button and menu) + T2 (designate a campfire and a stockpile), written from the user's words
# BEFORE reading the lane's script. Complements verify_ms4_menu.py (the lane's), which stays as it is.
# Differences: real button handlers (on_clicked), the preview actor (follows the cursor, green/red), the allowed-spot rule judged
# by independent traces, marked vs finished, many clicks / many sites / 16x / pause, selection untouched.
# Run: bash Notes/ms4-menu-tests/run.sh verify_ms4_menu_qa real "QA MS4 T1+T2" 600     (from the real project; saves nothing)
import sys
import time
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

OUT = ROOT + "/nomads_v1/Saved/QA/ms4-menu/"
TOOL = ue.NomadsBuildTool
KIND = ue.NomadsSiteKind
N = H.R["numbers"]


def flat(v, dx=0.0, dy=0.0, z=None):
    return ue.Vector(v.x + dx, v.y + dy, v.z if z is None else z)


def d2(a, b):
    return ((a.x - b.x) ** 2 + (a.y - b.y) ** 2) ** 0.5


def actors(w, cls):
    return ue.GameplayStatics.get_all_actors_of_class(w, cls)


def sites(w):
    return actors(w, ue.NomadsSite)


def widget_of(w, cls, name):
    found = ue.WidgetLibrary.get_all_widgets_of_class(w, cls, False)
    return H.widget_named(found[0], name) if found else None


def click(w, name):
    b = widget_of(w, ue.NomadsBuildMenuWidget, name)
    b.on_clicked.broadcast()
    return b


def bg(b):
    c = b.get_editor_property("background_color")
    return (round(c.r, 2), round(c.g, 2), round(c.b, 2))


def is_active(b):
    r, g, _ = bg(b)
    return g > r + 0.2  # active = green, idle = grey


def vis(widget):
    t = str(widget.get_visibility()).upper()
    return "COLLAPSED" if "COLLAPSED" in t else ("HIDDEN" if "HIDDEN" in t else "SHOWN")


def color_of(a):
    """Colour parameter of the first mesh of an actor (the MID that Tint() made), or None."""
    try:
        comps = a.get_components_by_class(ue.StaticMeshComponent)
        m = comps[0].get_material(0)
        c = m.get_vector_parameter_value("Color")
        return (round(c.r, 2), round(c.g, 2), round(c.b, 2))
    except Exception as e:
        return "?" + repr(e)[:60]


def screen_of(pc, p):
    s = pc.project_world_location_to_screen(p)
    if isinstance(s, tuple):
        s = s[-1]
    return s


async def aim(pc, p, refocus=True):
    """Camera onto p, cursor onto p. Returns the ground location under the cursor (from the engine's own trace)."""
    if refocus:
        pc.get_controlled_pawn().focus_on_location(p, 0.05)
        await H.sleep(1.2)
    s = screen_of(pc, p)
    if s is None:
        return None
    pc.set_mouse_location(int(s.x), int(s.y))
    await H.sleep(0.7)
    r = pc.get_hit_result_under_cursor_by_channel(ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False)
    for h in (r if isinstance(r, tuple) else (r,)):
        if isinstance(h, ue.HitResult):
            t = h.to_tuple()
            loc = t[4]
            return loc if isinstance(loc, ue.Vector) else None
    return None


def new_previews(w, before_names):
    return [a for a in actors(w, ue.StaticMeshActor) if a.get_name() not in before_names]


def box_of(a):
    o, e = a.get_actor_bounds(False)
    return o, e


def free_spot(ctrl, kind, around, taken=(), start=600, stop=4000, step=200):
    for r in range(start, stop, step):
        for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
            p = flat(around, dx * r, dy * r)
            if ctrl.can_place_site_at(kind, p) and all(d2(p, t) > 1000 for t in taken):
                return p
    return None


def flat_dist_box(a, p):
    o, e = box_of(a)
    dx = max(o.x - e.x - p.x, 0.0, p.x - (o.x + e.x))
    dy = max(o.y - e.y - p.y, 0.0, p.y - (o.y + e.y))
    return (dx * dx + dy * dy) ** 0.5


async def part_buttons(w, ctrl):
    """T1 with the real button handlers: open, close, many clicks, each option, highlight, brush buttons."""
    menu = ue.NomadsBuildMenuWidget
    options = widget_of(w, menu, "BuildOptions")
    brush = widget_of(w, menu, "BuildBrushList")
    H.ok("q_t1_menu_starts_closed", not ctrl.is_build_menu_open() and options is not None and vis(options) == "COLLAPSED",
         [ctrl.is_build_menu_open(), vis(options) if options else None])
    H.ok("q_t1_tool_starts_none", ctrl.get_build_tool() == TOOL.NONE)
    click(w, "BuildButton")
    await H.sleep(0.4)
    H.ok("q_t1_build_click_opens_menu", ctrl.is_build_menu_open() and vis(options) != "COLLAPSED", [ctrl.is_build_menu_open(), vis(options)])
    for n in ("BuildCampfireButton", "BuildStockpileButton", "BuildZoneButton"):
        b = widget_of(w, menu, n)
        H.ok("q_t1_%s_is_there_and_enabled" % n, b is not None and b.get_is_enabled())
    click(w, "BuildButton")
    await H.sleep(0.4)
    H.ok("q_t1_second_click_closes", not ctrl.is_build_menu_open() and vis(options) == "COLLAPSED", [ctrl.is_build_menu_open(), vis(options)])
    for i in range(9):  # many clicks in a row: parity decides
        click(w, "BuildButton")
    await H.sleep(0.4)
    H.ok("q_t1_nine_clicks_leave_it_open", ctrl.is_build_menu_open() and vis(options) != "COLLAPSED")
    click(w, "BuildButton")
    await H.sleep(0.4)
    H.ok("q_t1_tenth_click_closes", not ctrl.is_build_menu_open())

    # Each option through its button.
    click(w, "BuildButton")
    cf, sp, zn = (widget_of(w, menu, n) for n in ("BuildCampfireButton", "BuildStockpileButton", "BuildZoneButton"))
    click(w, "BuildCampfireButton")
    await H.sleep(0.4)
    H.ok("q_t1_campfire_button_starts_campfire", ctrl.get_build_tool() == TOOL.CAMPFIRE)
    H.ok("q_t1_active_option_is_highlighted", is_active(cf) and not is_active(sp) and not is_active(zn), [bg(cf), bg(sp), bg(zn)])
    H.ok("q_t1_brush_buttons_hidden_for_campfire", vis(brush) == "COLLAPSED", vis(brush))
    click(w, "BuildStockpileButton")
    await H.sleep(0.4)
    H.ok("q_t1_stockpile_button_switches", ctrl.get_build_tool() == TOOL.STOCKPILE and is_active(sp) and not is_active(cf), [bg(cf), bg(sp)])
    click(w, "BuildStockpileButton")
    await H.sleep(0.3)
    H.ok("q_t1_same_button_twice_keeps_the_tool", ctrl.get_build_tool() == TOOL.STOCKPILE)
    click(w, "BuildZoneButton")
    await H.sleep(0.4)
    H.ok("q_t1_zone_button_starts_painting", ctrl.get_build_tool() == TOOL.PAINT_ZONE and is_active(zn))
    pb, eb = widget_of(w, menu, "BuildPaintButton"), widget_of(w, menu, "BuildEraseButton")
    H.ok("q_t1_paint_erase_buttons_show_with_the_zone_tool", vis(brush) != "COLLAPSED" and is_active(pb) and not is_active(eb), [vis(brush), bg(pb), bg(eb)])
    click(w, "BuildEraseButton")
    await H.sleep(0.4)
    H.ok("q_t1_erase_button_switches", ctrl.get_build_tool() == TOOL.ERASE_ZONE and is_active(eb) and not is_active(pb))
    click(w, "BuildCampfireButton")
    await H.sleep(0.4)
    H.ok("q_t1_brush_buttons_hide_again", vis(brush) == "COLLAPSED" and ctrl.get_build_tool() == TOOL.CAMPFIRE)
    click(w, "BuildButton")  # close with a tool on
    await H.sleep(0.4)
    H.ok("q_t1_closing_menu_puts_the_tool_away", ctrl.get_build_tool() == TOOL.NONE and not ctrl.is_build_menu_open() and not any(is_active(b) for b in (cf, sp, zn)))
    # A tool started while the menu is closed opens it (what the options need to stay reachable).
    ctrl.start_build_tool(TOOL.STOCKPILE)
    H.ok("q_t1_tool_with_closed_menu_opens_it", ctrl.is_build_menu_open() and ctrl.get_build_tool() == TOOL.STOCKPILE)
    ctrl.set_build_menu_open(False)


async def part_preview(w, ctrl, start):
    """T2 preview: one actor, follows the cursor, green where allowed, red where not, right size per option, gone afterwards."""
    pc = ctrl
    base_names = set(a.get_name() for a in actors(w, ue.StaticMeshActor))
    ctrl.set_build_menu_open(True)
    click(w, "BuildCampfireButton")
    A = free_spot(ctrl, KIND.CAMPFIRE, start)
    B = free_spot(ctrl, KIND.CAMPFIRE, flat(start, 2500, 0), taken=[A] if A else ())
    H.ok("q_t2_two_allowed_spots_found_for_the_preview", A is not None and B is not None and d2(A, B) > 1000, [A, B])
    if A is None or B is None:
        return
    gA = await aim(pc, A)
    pv = new_previews(w, base_names)
    H.ok("q_t2_exactly_one_preview_while_the_tool_is_on", len(pv) == 1, len(pv))
    if len(pv) != 1 or gA is None:
        N["preview_debug"] = {"previews": [p.get_name() for p in pv], "ground": str(gA)}
        return
    prev = pv[0]
    loc = prev.get_actor_location()
    H.ok("q_t2_preview_sits_on_the_ground_under_the_cursor", d2(loc, gA) < 60 and abs(loc.z - gA.z) < 40, [str(loc), str(gA)])
    cA = color_of(prev)
    H.ok("q_t2_allowed_spot_is_green", isinstance(cA, tuple) and cA[1] > cA[0] + 0.3 and cA[1] > cA[2] + 0.3, cA)
    o, e = box_of(prev)
    N["preview_campfire_extent"] = [round(e.x), round(e.y), round(e.z)]
    H.ok("q_t2_preview_bottom_is_on_the_floor", abs((o.z - e.z) - gA.z) < 25, [round(o.z - e.z), round(gA.z)])
    # moves with the mouse
    gB = await aim(pc, B)
    loc2 = prev.get_actor_location() if ue.SystemLibrary.is_valid(prev) else None
    H.ok("q_t2_preview_follows_the_mouse", loc2 is not None and gB is not None and d2(loc2, gB) < 60 and d2(loc2, loc) > 800,
         [str(loc2), str(gB)])
    # blocked: a resource
    res = [r for r in actors(w, ue.NomadsResource) if d2(r.get_actor_location(), B) < 5000]
    res.sort(key=lambda r: d2(r.get_actor_location(), B))
    blocked_done = 0
    for r in res[:6]:
        name = r.get_name()
        o2, e2 = box_of(r)
        gR = await aim(pc, flat(o2, 0, 0, z=o2.z - e2.z + 5))
        if gR is None or not ue.SystemLibrary.is_valid(prev):
            continue
        cR = color_of(prev)
        refused = not ctrl.can_place_site_at(KIND.CAMPFIRE, gR)
        # judge only when the cursor really lies on the thing (the engine's trace under the cursor)
        if refused:
            blocked_done += 1
            H.ok("q_t2_blocked_spot_%s_is_red" % name, isinstance(cR, tuple) and cR[0] > cR[1] + 0.3 and cR[0] > cR[2] + 0.3, cR)
            H.ok("q_t2_preview_still_follows_on_a_blocked_spot_%s" % name, d2(prev.get_actor_location(), gR) < 400, [str(prev.get_actor_location()), str(gR)])
        if blocked_done >= 3:
            break
    H.ok("q_t2_found_blocked_spots_to_judge_red", blocked_done >= 1, blocked_done)
    # right shape per option
    click(w, "BuildStockpileButton")
    await aim(pc, A)
    pv2 = new_previews(w, base_names)
    H.ok("q_t2_switching_option_leaves_one_preview", len(pv2) == 1, len(pv2))
    if len(pv2) == 1:
        o3, e3 = box_of(pv2[0])
        N["preview_stockpile_extent"] = [round(e3.x), round(e3.y), round(e3.z)]
        H.ok("q_t2_stockpile_preview_is_bigger_than_the_campfire_one", max(e3.x, e3.y) > max(e.x, e.y) * 1.3, [N["preview_campfire_extent"], N["preview_stockpile_extent"]])
    # open / close the menu with a tool on, 10 times: nothing is left behind
    for i in range(10):
        ctrl.set_build_menu_open(False)
        ctrl.start_build_tool(TOOL.CAMPFIRE)
    await H.sleep(0.5)
    ctrl.set_build_menu_open(False)
    await H.sleep(0.5)
    H.ok("q_t2_no_preview_left_after_closing", len(new_previews(w, base_names)) == 0, [a.get_name() for a in new_previews(w, base_names)])
    ctrl.set_build_menu_open(True)


async def part_sites(w, ctrl, start, nomads):
    """T2 designating: one click one site, back to the menu, pale blue, as many as I like, refused spots, selection untouched."""
    menu = ue.NomadsBuildMenuWidget
    before = len(sites(w))
    ctrl.set_build_menu_open(True)
    # all nomads selected: building must not change the selection
    for i, u in enumerate(nomads):
        ctrl.select_unit(u, i > 0)
    sel_before = len(ctrl.get_selected_units())
    states_before = [H.tname(u.get_unit_state()) for u in nomads]
    placed = []
    kinds = [(KIND.CAMPFIRE, "BuildCampfireButton", TOOL.CAMPFIRE), (KIND.STOCKPILE, "BuildStockpileButton", TOOL.STOCKPILE)]
    for kind, btn, tool in kinds:
        spot = free_spot(ctrl, kind, start, placed)
        H.ok("q_t2_%s_spot_found" % kind.name, spot is not None)
        if spot is None:
            continue
        click(w, btn)
        t0 = time.time()
        ok_ = ctrl.use_build_tool_at(spot)
        N["place_%s_ms" % kind.name] = round((time.time() - t0) * 1000)
        await H.sleep(0.3)
        ss = sites(w)
        H.ok("q_t2_%s_click_makes_exactly_one_site" % kind.name, ok_ and len(ss) == before + 1 + len(placed), [ok_, len(ss)])
        mine = [s for s in ss if d2(s.get_actor_location(), spot) < 60]
        H.ok("q_t2_%s_site_is_where_clicked" % kind.name, len(mine) == 1, [len(mine)])
        if mine:
            s = mine[0]
            c = color_of(s)
            H.ok("q_t2_%s_marked_site_is_pale_blue" % kind.name, isinstance(c, tuple) and c[2] >= max(c) - 0.001 and c[2] > 0.9 and c[0] < 0.6, c)
            H.ok("q_t2_%s_site_kind_and_state" % kind.name, s.get_kind() == kind and not s.is_finished() and s.get_finished_actor() is None)
            H.ok("q_t2_%s_site_mesh_is_visible" % kind.name, s.get_components_by_class(ue.StaticMeshComponent)[0].is_visible())
        H.ok("q_t2_%s_back_to_the_open_menu" % kind.name, ctrl.get_build_tool() == TOOL.NONE and ctrl.is_build_menu_open())
        placed.append(spot)
        # the same click again, with the tool on again: refused, no second site, tool stays on (tries again)
        click(w, btn)
        again = ctrl.use_build_tool_at(spot)
        H.ok("q_t2_%s_second_click_on_the_same_spot_refused" % kind.name, not again and len(sites(w)) == before + len(placed), [again, len(sites(w))])
        H.ok("q_t2_%s_refused_click_keeps_the_tool" % kind.name, ctrl.get_build_tool() == tool, str(ctrl.get_build_tool()))
        ctrl.stop_build_tool()
    H.ok("q_t2_building_leaves_the_selection_alone", len(ctrl.get_selected_units()) == sel_before == len(nomads), [len(ctrl.get_selected_units()), sel_before])
    H.ok("q_t2_building_gives_nomads_no_order", [H.tname(u.get_unit_state()) for u in nomads] == states_before, [states_before[:3], [H.tname(u.get_unit_state()) for u in nomads][:3]])
    ctrl.clear_selection()
    # nothing selected: the same
    spot = free_spot(ctrl, KIND.CAMPFIRE, start, placed)
    if spot:
        ctrl.start_build_tool(TOOL.CAMPFIRE)
        n0 = len(sites(w))
        H.ok("q_t2_works_with_nothing_selected", ctrl.use_build_tool_at(spot) and len(sites(w)) == n0 + 1)
        placed.append(spot)

    # Overlap rule, both sides of the boundary: footprints may not overlap, touching-free is fine.
    s0 = [s for s in sites(w) if s.get_kind() == KIND.CAMPFIRE][0]
    r1 = s0.get_footprint_radius()
    N["campfire_footprint_cm"] = round(r1)
    base = s0.get_actor_location()
    inside, outside = None, None
    for ang in ((1, 0), (0, 1), (-1, 0), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
        n = (ang[0] ** 2 + ang[1] ** 2) ** 0.5
        pin = flat(base, ang[0] / n * (r1 * 2 - 40), ang[1] / n * (r1 * 2 - 40))
        pout = flat(base, ang[0] / n * (r1 * 2 + 40), ang[1] / n * (r1 * 2 + 40))
        if inside is None and not ctrl.can_place_site_at(KIND.CAMPFIRE, pin):
            inside = pin
        if outside is None and ctrl.can_place_site_at(KIND.CAMPFIRE, pout):
            outside = pout
    H.ok("q_t2_footprints_may_not_overlap_a_site", inside is not None, "40 cm inside two footprints, some direction refused")
    H.ok("q_t2_just_outside_the_footprint_is_allowed", outside is not None, "40 cm outside two footprints, some direction allowed (terrain permitting)")

    # As many as I like: 10 more, all at once (free and instant)
    n0 = len(sites(w))
    made, t0 = 0, time.time()
    for i in range(10):
        k = KIND.CAMPFIRE if i % 2 == 0 else KIND.STOCKPILE
        spot = free_spot(ctrl, k, flat(start, ((i * 37) % 7 - 3) * 500, ((i * 53) % 7 - 3) * 500), placed, start=200)
        if spot is None:
            continue
        ctrl.start_build_tool(TOOL.CAMPFIRE if k == KIND.CAMPFIRE else TOOL.STOCKPILE)
        if ctrl.use_build_tool_at(spot):
            made += 1
            placed.append(spot)
    N["ten_more_sites"] = {"made": made, "seconds": round(time.time() - t0, 2)}
    H.ok("q_t2_many_sites_no_limit", made >= 6 and len(sites(w)) == n0 + made, [made, len(sites(w)) - n0])

    # 16x and paused
    GS = ue.GameplayStatics
    GS.set_global_time_dilation(w, 16.0)
    spot = free_spot(ctrl, KIND.CAMPFIRE, start, placed)
    ctrl.start_build_tool(TOOL.CAMPFIRE)
    n0 = len(sites(w))
    ok16 = bool(spot) and ctrl.use_build_tool_at(spot) and len(sites(w)) == n0 + 1
    GS.set_global_time_dilation(w, 1.0)
    H.ok("q_t2_designating_at_16x", ok16)
    if spot and ok16:
        placed.append(spot)
    GS.set_game_paused(w, True)
    spot = free_spot(ctrl, KIND.STOCKPILE, start, placed)
    ctrl.start_build_tool(TOOL.STOCKPILE)
    n0 = len(sites(w))
    okp = bool(spot) and ctrl.use_build_tool_at(spot) and len(sites(w)) == n0 + 1
    GS.set_game_paused(w, False)
    H.ok("q_t2_designating_while_paused", okp)
    if spot and okp:
        placed.append(spot)
    ctrl.set_build_menu_open(False)


async def part_rules(w, ctrl, start):
    """T2 rules judged by independent traces: every allowed spot is level, clear of resources/sites and not water; Gym fires/stockpiles refuse."""
    SL = ue.SystemLibrary
    maxdiff = ue.load_asset("/Game/Nomads/Data/DA_NomadsCamp").get_editor_property("max_height_difference")
    N["max_height_difference"] = maxdiff
    res = actors(w, ue.NomadsResource)
    sts = sites(w)
    r_fire = 91.0
    allowed, refused = [], []
    t0 = time.time()
    for ix in range(-12, 13):
        for iy in range(-12, 13):
            p = flat(start, ix * 400, iy * 400)
            (allowed if ctrl.can_place_site_at(KIND.CAMPFIRE, p) else refused).append(p)
    N["sweep"] = {"allowed": len(allowed), "refused": len(refused), "ms_per_call": round((time.time() - t0) * 1000 / 625, 2)}
    H.ok("q_rules_sweep_has_both_allowed_and_refused", len(allowed) > 20 and len(refused) > 20, N["sweep"])
    bad_res = [str(p) for p in allowed if any(flat_dist_box(r, p) < r_fire - 1 for r in res)]
    H.ok("q_rules_no_allowed_spot_is_on_a_resource", not bad_res, bad_res[:3])
    bad_site = [str(p) for p in allowed if any(d2(s.get_actor_location(), p) < r_fire + s.get_footprint_radius() - 1 for s in sts)]
    H.ok("q_rules_no_allowed_spot_overlaps_a_site", not bad_site, bad_site[:3])
    # water: any resource named like water / pond
    water = [r for r in res if any(k in r.get_name().lower() for k in ("water", "pond", "river", "lake"))]
    N["water_resources"] = [r.get_name() for r in water][:6]
    bad_w = []
    for r in water[:6]:
        o, e = box_of(r)
        for fx in (-0.6, 0, 0.6):
            for fy in (-0.6, 0, 0.6):
                p = ue.Vector(o.x + e.x * fx, o.y + e.y * fy, o.z)
                if ctrl.can_place_site_at(KIND.CAMPFIRE, p) or ctrl.can_place_site_at(KIND.STOCKPILE, p):
                    bad_w.append([r.get_name(), str(p)])
    H.ok("q_rules_never_on_water", len(water) >= 1 and not bad_w, [len(water), bad_w[:3]])
    # level: trace the ground at the middle + 8 rim points of each allowed spot with an object trace on world-static
    def ground_z(x, y):
        try:
            r = SL.line_trace_single_for_objects(w, ue.Vector(x, y, start.z + 3000), ue.Vector(x, y, start.z - 3000),
                                                 [ue.ObjectTypeQuery.OBJECT_TYPE_QUERY1], False, [], ue.DrawDebugTrace.NONE, True)
            for h in (r if isinstance(r, tuple) else (r,)):
                if isinstance(h, ue.HitResult):
                    t = h.to_tuple()
                    if t[0]:
                        return t[5].z
        except Exception as e:
            N["trace_error"] = repr(e)[:120]
        return None
    import math
    def spread(p):
        zs = []
        for k in range(9):
            if k == 8:
                zs.append(ground_z(p.x, p.y))
            else:
                a = k * math.pi / 4
                zs.append(ground_z(p.x + math.cos(a) * r_fire, p.y + math.sin(a) * r_fire))
        if any(z is None for z in zs):
            return None
        return max(zs) - min(zs)
    probe = spread(allowed[0]) if allowed else None
    N["trace_probe_spread_cm"] = probe
    if probe is None:
        H.ok("q_rules_level_ground_judged_by_traces", False, "no usable ground trace: not proven (script)")
        return
    sp = [(spread(p), p) for p in allowed[:80]]
    too_steep = [(round(s, 1), str(p)) for s, p in sp if s is not None and s > maxdiff + 15]
    H.ok("q_rules_every_allowed_spot_is_level", not too_steep, [maxdiff, too_steep[:3]])
    # and slopes exist and are refused: refused spots that are clear of things but steep
    steep_refused = 0
    for p in refused[:200]:
        if any(flat_dist_box(r, p) < 400 for r in res):
            continue
        s = spread(p)
        if s is not None and s > maxdiff + 15:
            steep_refused += 1
    N["steep_and_refused"] = steep_refused
    # Gym fires and stockpiles that stand in the level refuse placement
    gym_things = [a for a in actors(w, ue.NomadsResourcePatch)]
    bad_g = [a.get_name() for a in gym_things if ctrl.can_place_site_at(KIND.CAMPFIRE, a.get_actor_location()) or ctrl.can_place_site_at(KIND.STOCKPILE, a.get_actor_location())]
    H.ok("q_rules_never_on_a_stockpile_or_fire_that_stands_in_the_level", len(gym_things) >= 1 and not bad_g, [len(gym_things), bad_g[:3]])


async def part_marked_vs_finished(w, ctrl, start):
    """Marked site against a finished one: different actor, different look; the marked mesh goes away when finished."""
    ss = sites(w)
    camp = [s for s in ss if s.get_kind() == KIND.CAMPFIRE and not s.is_finished()]
    stock = [s for s in ss if s.get_kind() == KIND.STOCKPILE and not s.is_finished()]
    for kind, lst in (("CAMPFIRE", camp), ("STOCKPILE", stock)):
        if len(lst) < 2:
            H.ok("q_look_%s_have_two_sites" % kind, False, len(lst))
            continue
        marked, done = lst[0], lst[1]
        done.finish()
        built = done.get_finished_actor()
        H.ok("q_look_%s_finish_makes_a_real_building" % kind, built is not None and done.is_finished())
        if built is None:
            continue
        mc = marked.get_components_by_class(ue.StaticMeshComponent)[0]
        fm = [c for c in built.get_components_by_class(ue.StaticMeshComponent) if c.is_visible()]
        H.ok("q_look_%s_marked_mesh_hidden_once_finished" % kind, not done.get_components_by_class(ue.StaticMeshComponent)[0].is_visible())
        mats_marked = set(m.get_name() for m in mc.get_materials())
        mats_built = set(m.get_name() for c in fm for m in c.get_materials() if m)
        N["materials_%s" % kind] = {"marked": sorted(mats_marked)[:4], "finished": sorted(mats_built)[:6]}
        # a MID's name carries the parent's: compare the parent chain
        def parents(comp):
            out = set()
            for m in comp.get_materials():
                try:
                    out.add(m.get_base_material().get_name())
                except Exception:
                    pass
            return out
        pm = parents(mc)
        pb = set().union(*[parents(c) for c in fm]) if fm else set()
        N["base_materials_%s" % kind] = {"marked": sorted(pm), "finished": sorted(pb)}
        H.ok("q_look_%s_marked_and_finished_use_different_materials" % kind, bool(pm) and bool(pb) and pm.isdisjoint(pb), [sorted(pm), sorted(pb)])
        sm = mc.get_editor_property("static_mesh")
        bm = sm.get_name() if sm else None
        N["marked_mesh_%s" % kind] = bm
    # picture, for a look: marked ones on the left, finished on the right
    if len(camp) >= 2 and len(stock) >= 2:
        mid = ue.Vector((camp[0].get_actor_location().x + stock[0].get_actor_location().x) / 2,
                        (camp[0].get_actor_location().y + stock[0].get_actor_location().y) / 2, camp[0].get_actor_location().z)
        ctrl.get_controlled_pawn().focus_on_location(camp[0].get_actor_location(), 0.05)
        await H.sleep(1.5)
        ue.AutomationLibrary.take_high_res_screenshot(1280, 720, OUT + "qa_marked_campfire.png")
        await H.sleep(2.5)
        ctrl.get_controlled_pawn().focus_on_location(camp[1].get_actor_location(), 0.05)
        await H.sleep(1.5)
        ue.AutomationLibrary.take_high_res_screenshot(1280, 720, OUT + "qa_finished_campfire.png")
        await H.sleep(2.5)
        ctrl.get_controlled_pawn().focus_on_location(stock[0].get_actor_location(), 0.05)
        await H.sleep(1.5)
        ue.AutomationLibrary.take_high_res_screenshot(1280, 720, OUT + "qa_marked_stockpile.png")
        await H.sleep(2.5)
        ctrl.get_controlled_pawn().focus_on_location(stock[1].get_actor_location(), 0.05)
        await H.sleep(1.5)
        ue.AutomationLibrary.take_high_res_screenshot(1280, 720, OUT + "qa_finished_stockpile.png")
        await H.sleep(2.5)


async def part_probe(w, ctrl):
    """Which of the right-click / Esc paths can a script reach? (numbers only)"""
    names = [n for n in dir(ctrl) if any(k in n for k in ("input_key", "command", "esc", "press", "key"))]
    N["controller_input_functions"] = names[:30]
    hud = ctrl.get_hud()
    N["hud_functions"] = [n for n in dir(hud) if "esc" in n or "key" in n][:20] if hud else None


async def body():
    w = await H.start_pie(4.0, calm=True)
    ctrl = ue.GameplayStatics.get_player_controller(w, 0)
    ctrl.set_editor_property("edge_pan_margin", 0.0)
    nomads = actors(w, ue.NomadsUnit)
    for u in nomads:
        try:
            u.set_held_still(True)
        except Exception:
            pass
    start = nomads[0].get_actor_location()
    start = ue.Vector(start.x, start.y, start.z)
    N["nomads"] = len(nomads)
    N["sites_at_start"] = len(sites(w))
    for name, part in (("buttons", lambda: part_buttons(w, ctrl)), ("preview", lambda: part_preview(w, ctrl, start)),
                       ("sites", lambda: part_sites(w, ctrl, start, nomads)), ("rules", lambda: part_rules(w, ctrl, start)),
                       ("look", lambda: part_marked_vs_finished(w, ctrl, start)), ("probe", lambda: part_probe(w, ctrl))):
        try:
            await part()
            H.ok("q_part_%s_ran" % name, True)
        except Exception as e:
            import traceback
            H.ok("q_part_%s_ran" % name, False, repr(e)[:200] + " | " + traceback.format_exc()[-300:])
        try:
            ctrl.stop_build_tool()
            ctrl.set_build_menu_open(False)
        except Exception:
            pass


H.start(body, OUT + "verify_ms4_menu_qa.json")
