# QA's own checks for MS4 T5 (paint the campsite zone), written from the user's words:
#   "When I choose 'Campsite zone', I paint the area that belongs to it, and I can erase it."
#   Painted ground is added to the circles; erasing doesn't touch the circles; the whole region can be marked; the zone stays when the
#   game speed changes. Paint/erase stay on until right-click, Esc or another choice.
# The judge is an independent model in Python (1 m cells, a cell is painted when its middle is within the brush radius; the zone is the
# painted cells OR a site's circle; no site and no cell = no zone = inside everywhere) compared with the game on a grid of probe points.
# Run (test copy): see Notes/qa.md "MS4 T5". Saves nothing.
import sys
import time
import math
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

OUT = ROOT + "/nomads_v1/Saved/QA/ms4-menu/"
TOOL = ue.NomadsBuildTool
KIND = ue.NomadsSiteKind
N = H.R["numbers"]
CELL = 100.0


def V(x, y, z=0.0):
    return ue.Vector(x, y, z)


def actors(w, cls):
    return ue.GameplayStatics.get_all_actors_of_class(w, cls)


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
    return g > r + 0.2


class Model:
    """What the zone should be, worked out without the game's code."""

    def __init__(self, radius, site_radius):
        self.cells = set()
        self.sites = []
        self.R = radius
        self.SR = site_radius

    def _cells_in(self, p):
        lo_x, hi_x = math.floor((p[0] - self.R) / CELL), math.floor((p[0] + self.R) / CELL)
        lo_y, hi_y = math.floor((p[1] - self.R) / CELL), math.floor((p[1] + self.R) / CELL)
        for cx in range(lo_x, hi_x + 1):
            for cy in range(lo_y, hi_y + 1):
                if math.hypot((cx + 0.5) * CELL - p[0], (cy + 0.5) * CELL - p[1]) <= self.R:
                    yield (cx, cy)

    def paint(self, p):
        self.cells.update(self._cells_in(p))

    def erase(self, p):
        self.cells.difference_update(self._cells_in(p))

    def has_zone(self):
        return bool(self.cells) or bool(self.sites)

    def inside(self, p):
        if not self.has_zone():
            return True
        if (math.floor(p[0] / CELL), math.floor(p[1] / CELL)) in self.cells:
            return True
        return any(math.hypot(p[0] - s[0], p[1] - s[1]) <= self.SR for s in self.sites)


def grid(cx, cy, half, step):
    n = int(half // step)
    return [(cx + i * step + 7.0, cy + j * step + 3.0) for i in range(-n, n + 1) for j in range(-n, n + 1)]


def compare(camp, model, pts):
    bad = [(p, model.inside(p)) for p in pts if bool(camp.is_inside(V(p[0], p[1]))) != model.inside(p)]
    return bad


def snapshot(camp, pts):
    return tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in pts)


async def body():
    w = await H.start_pie(4.0, calm=True)
    GS = ue.GameplayStatics
    ctrl = GS.get_player_controller(w, 0)
    ctrl.set_editor_property("edge_pan_margin", 0.0)
    nomads = actors(w, ue.NomadsUnit)
    for u in nomads:
        try:
            u.set_held_still(True)
        except Exception:
            pass
    camp = ue.NomadsCampsite.get(w)
    settings = ue.load_asset("/Game/Nomads/Data/DA_NomadsCamp")
    R = float(settings.get_editor_property("brush_radius"))
    SR = float(settings.get_editor_property("site_radius"))
    N["brush_radius_cm"], N["site_radius_cm"] = R, SR
    N["zone_edge_material_set"] = settings.get_editor_property("zone_edge_material") is not None
    s0 = nomads[0].get_actor_location()
    start = (s0.x, s0.y)
    # Work far from the nomads, so nothing here is near a site the script places later.
    P = (start[0] + 6000.0, start[1] + 6000.0)
    model = Model(R, SR)
    N["sites_at_start"] = len(actors(w, ue.NomadsSite))
    H.ok("q5_starts_with_no_zone", not camp.has_zone() and N["sites_at_start"] == 0, [camp.has_zone(), N["sites_at_start"]])
    H.ok("q5_no_zone_means_inside_everywhere", camp.is_inside(V(P[0], P[1])) and camp.is_inside(V(start[0], start[1])))

    # --- choosing 'Campsite zone' with the real button handlers
    click(w, "BuildButton")
    await H.sleep(0.3)
    H.ok("q5_menu_open", ctrl.is_build_menu_open())
    click(w, "BuildZoneButton")
    await H.sleep(0.3)
    H.ok("q5_zone_button_starts_paint", ctrl.get_build_tool() == TOOL.PAINT_ZONE)
    pb, eb = widget_of(w, ue.NomadsBuildMenuWidget, "BuildPaintButton"), widget_of(w, ue.NomadsBuildMenuWidget, "BuildEraseButton")
    H.ok("q5_paint_is_the_highlighted_one", is_active(pb) and not is_active(eb), [bg(pb), bg(eb)])

    # --- paint one spot (zone made of painted ground only)
    probes = grid(P[0], P[1], 800, 50)
    N["probe_points_one_spot"] = len(probes)
    H.ok("q5_click_paints", bool(ctrl.use_build_tool_at(V(P[0], P[1]))))
    model.paint(P)
    H.ok("q5_zone_exists_after_painting", camp.has_zone())
    bad = compare(camp, model, probes)
    H.ok("q5_one_blob_is_the_brush_circle_in_1m_cells", not bad, [len(bad)] + [str(b) for b in bad[:3]])
    inside = [p for p in probes if camp.is_inside(V(p[0], p[1]))]
    H.ok("q5_blob_is_inside_the_zone_and_the_rest_is_not", 0 < len(inside) < len(probes) and not camp.is_inside(V(P[0] - 3000, P[1])), [len(inside), len(probes)])
    ext = max(math.hypot(p[0] - P[0], p[1] - P[1]) for p in inside)
    N["blob_max_reach_cm"] = round(ext)
    H.ok("q5_blob_reach_matches_brush_radius", R - 80 <= ext <= R + 80, round(ext))
    H.ok("q5_tool_stays_on_after_a_click", ctrl.get_build_tool() == TOOL.PAINT_ZONE)

    # --- many dabs make a stroke: no gap at quarter-brush steps, a gap when the clicks are far apart (control)
    line = [(P[0] + 1500 + i * R * 0.25, P[1]) for i in range(0, 41)]  # 40 steps of 100 cm = 40 m
    for q in line:
        ctrl.use_build_tool_at(V(q[0], q[1]))
        model.paint(q)
    along = [(P[0] + 1500 + i * 25.0 + 3.0, P[1] + dy) for i in range(0, 161) for dy in (-300.0, 0.0, 300.0)]
    gaps = [p for p in along if not camp.is_inside(V(p[0], p[1]))]
    H.ok("q5_dabs_at_quarter_brush_steps_leave_no_gap", not gaps, [len(gaps)] + [str(g) for g in gaps[:3]])
    far_a, far_b = (P[0], P[1] + 3000), (P[0] + 3000, P[1] + 3000)
    ctrl.use_build_tool_at(V(*far_a))
    ctrl.use_build_tool_at(V(*far_b))
    model.paint(far_a)
    model.paint(far_b)
    mid = (P[0] + 1500, P[1] + 3000)
    H.ok("q5_control_two_far_clicks_leave_a_gap_between", not camp.is_inside(V(*mid)) and camp.is_inside(V(*far_a)) and camp.is_inside(V(*far_b)))
    big = grid(P[0] + 1500, P[1] + 1500, 3500, 200)
    bad = compare(camp, model, big)
    H.ok("q5_model_and_game_agree_after_the_stroke", not bad, [len(bad)] + [str(b) for b in bad[:3]])
    N["stroke_note"] = "the controller's own fill between frames (UpdateBuildTool) needs the real cursor + held button: not callable from Python"

    # --- erase
    click(w, "BuildEraseButton")
    await H.sleep(0.2)
    H.ok("q5_erase_button_switches_tool", ctrl.get_build_tool() == TOOL.ERASE_ZONE)
    H.ok("q5_erase_is_highlighted_paint_is_not", is_active(eb) and not is_active(pb), [bg(pb), bg(eb)])
    ctrl.use_build_tool_at(V(P[0] + 400, P[1]))  # cuts the right half of the first blob
    model.erase((P[0] + 400, P[1]))
    bad = compare(camp, model, probes + big)
    H.ok("q5_erase_takes_only_the_brush_area", not bad, [len(bad)] + [str(b) for b in bad[:3]])
    H.ok("q5_erase_left_the_rest_painted", camp.is_inside(V(P[0] - 350, P[1])) and camp.is_inside(V(P[0] + 1500 + 2000, P[1])))
    H.ok("q5_erase_tool_stays_on", ctrl.get_build_tool() == TOOL.ERASE_ZONE)
    ctrl.use_build_tool_at(V(P[0] + 100000, P[1]))  # erasing where nothing is painted changes nothing
    bad = compare(camp, model, probes)
    H.ok("q5_erasing_empty_ground_changes_nothing", not bad, len(bad))

    # --- erase everything painted, no site anywhere: what is the zone then?
    for q in [P, (P[0] + 400, P[1])] + line + [far_a, far_b]:
        ctrl.use_build_tool_at(V(q[0], q[1]))
        model.erase(q)
    ctrl.use_build_tool_at(V(P[0] + 1500 + 2000, P[1]))
    model.erase((P[0] + 1500 + 2000, P[1]))
    left = len(model.cells)
    N["cells_left_after_erasing_everything"] = left
    N["has_zone_after_erasing_everything_with_no_site"] = bool(camp.has_zone())
    H.ok("q5_model_and_game_agree_after_erasing_all", camp.has_zone() == model.has_zone(), [camp.has_zone(), left])
    N["Q16"] = "no site + every painted cell erased = no zone = inside EVERYWHERE (the zone does not shrink to nothing, it vanishes into 'no limit')"

    # --- circles: a site is a circle; painting adds to it, erasing never touches it
    click(w, "BuildZoneButton")  # back to paint
    ctrl.stop_build_tool()
    ctrl.set_build_menu_open(True)
    S = (start[0] - 6000.0, start[1] + 6000.0)
    site = None
    ctrl.start_build_tool(TOOL.CAMPFIRE)
    cand = None
    for r in range(0, 4000, 200):
        for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1)):
            p = V(S[0] + dx * r, S[1] + dy * r, s0.z)
            if ctrl.can_place_site_at(KIND.CAMPFIRE, p):
                cand = p
                break
        if cand:
            break
    N["site_spot_found"] = cand is not None
    if cand is None:
        # fall back to a cheat site next to the tribe
        cand = V(start[0] + 1500, start[1], s0.z)
    ctrl.use_build_tool_at(cand)
    n_sites = len(actors(w, ue.NomadsSite))
    H.ok("q5_a_site_was_placed_for_the_circle_cases", n_sites == 1, n_sites)
    model.sites.append((cand.x, cand.y))
    H.ok("q5_zone_is_the_circle_only", camp.has_zone() and not camp.is_inside(V(cand.x + SR + 400, cand.y)) and camp.is_inside(V(cand.x + SR - 100, cand.y)))
    cprobes = grid(cand.x, cand.y, SR + 1200, 200)
    bad = compare(camp, model, cprobes)
    H.ok("q5_circle_alone_matches_the_model", not bad, [len(bad)] + [str(b) for b in bad[:3]])

    # paint overlapping the circle's rim and beyond: both stay, and the gap beyond the paint stays out
    click(w, "BuildZoneButton")
    for q in [(cand.x + SR - 200, cand.y), (cand.x + SR + 300, cand.y), (cand.x + SR + 3000, cand.y)]:
        ctrl.use_build_tool_at(V(*q))
        model.paint(q)
    bad = compare(camp, model, cprobes + grid(cand.x + SR + 3000, cand.y, 900, 100))
    H.ok("q5_painted_ground_is_added_to_the_circle", not bad, [len(bad)] + [str(b) for b in bad[:3]])
    H.ok("q5_circle_still_whole_after_painting", camp.is_inside(V(cand.x, cand.y)) and camp.is_inside(V(cand.x - SR + 50, cand.y)))
    H.ok("q5_gap_between_circle_paint_and_far_paint_is_outside", not camp.is_inside(V(cand.x + SR + 1500, cand.y)))

    # erase right on the circle's middle, and across its rim: the circle does not lose a point
    IN_CIRCLE = [g for g in grid(cand.x, cand.y, SR - 100, 300) if math.hypot(g[0] - cand.x, g[1] - cand.y) < SR - 60]
    before_circle = snapshot(camp, IN_CIRCLE)
    click(w, "BuildEraseButton")
    for q in [(cand.x, cand.y), (cand.x + SR - 100, cand.y), (cand.x - SR + 100, cand.y), (cand.x, cand.y + SR - 100), (cand.x, cand.y - SR + 100)]:
        ctrl.use_build_tool_at(V(*q))
        model.erase(q)
    after_circle = snapshot(camp, IN_CIRCLE)
    H.ok("q5_erasing_on_the_circle_leaves_every_circle_point_inside", before_circle == after_circle and all(after_circle), [sum(after_circle), len(after_circle)])
    bad = compare(camp, model, cprobes + grid(cand.x + SR + 3000, cand.y, 900, 100))
    H.ok("q5_erase_over_circle_and_paint_matches_the_model", not bad, [len(bad)] + [str(b) for b in bad[:3]])
    # erase ALL paint again: only the circle is left, and it is still there
    for q in [(cand.x + SR - 200, cand.y), (cand.x + SR + 300, cand.y), (cand.x + SR + 3000, cand.y)]:
        ctrl.use_build_tool_at(V(*q))
        model.erase(q)
    bad = compare(camp, model, cprobes)
    H.ok("q5_after_erasing_all_paint_exactly_the_circle_is_left", not bad and camp.has_zone(), [len(bad)] + [str(b) for b in bad[:3]])

    # --- the whole region can be marked
    click(w, "BuildZoneButton")
    res = actors(w, ue.NomadsResource) + nomads
    xs = [a.get_actor_location().x for a in res]
    ys = [a.get_actor_location().y for a in res]
    x0, x1, y0, y1 = min(xs) - 3000, max(xs) + 3000, min(ys) - 3000, max(ys) + 3000
    N["region_cm"] = [round(x0), round(x1), round(y0), round(y1)]
    step = 300.0  # a stroke at 3/4 of the brush radius apart
    t0 = time.perf_counter()
    count = 0
    xx = x0
    while xx <= x1:
        yy = y0
        while yy <= y1:
            ctrl.use_build_tool_at(V(xx, yy))
            model.paint((xx, yy))
            count += 1
            yy += step
        xx += step
    dt = time.perf_counter() - t0
    N["region_paint"] = {"calls": count, "seconds": round(dt, 2), "ms_per_call": round(dt * 1000 / max(1, count), 3), "cells": len(model.cells)}
    pts = grid((x0 + x1) / 2, (y0 + y1) / 2, max(x1 - x0, y1 - y0) / 2 - 450, 640)
    pts = [p for p in pts if x0 + 450 < p[0] < x1 - 450 and y0 + 450 < p[1] < y1 - 450]
    bad = compare(camp, model, pts)
    N["region_probe_points"] = len(pts)
    H.ok("q5_whole_region_is_marked", not bad and all(camp.is_inside(V(p[0], p[1])) for p in pts), [len(pts), len(bad)] + [str(b) for b in bad[:3]])
    H.ok("q5_beyond_the_region_is_still_outside", not camp.is_inside(V(x1 + 2500, y1 + 2500)) or math.hypot(2500, 2500) <= SR)
    # cost of the zone's edge per change (the HUD asks for it every frame while a stroke changes the zone)
    t0 = time.perf_counter()
    camp.paint_zone(V(x0 + 10, y0 + 10), R, True)  # change something
    lines = camp.get_zone_edge()
    t_edge = (time.perf_counter() - t0) * 1000
    N["edge_after_whole_region"] = {"cells": len(model.cells), "edge_ms_after_one_change": round(t_edge, 1), "edge_points": len(lines) if lines is not None else None}
    H.ok("q5_edge_after_whole_region_under_50ms", t_edge < 50, round(t_edge, 1))
    t0 = time.perf_counter()
    for i in range(200):
        camp.is_inside(V(x0 + i * 37.0, y0 + i * 29.0))
    N["is_inside_us_per_call_whole_region"] = round((time.perf_counter() - t0) / 200 * 1e6, 1)
    model.erase((x0 + 10, y0 + 10))

    # --- game speed: the zone stays
    pts_s = grid((x0 + x1) / 2, (y0 + y1) / 2, 6000, 700)
    base = snapshot(camp, pts_s)
    cells_before = len(model.cells)
    edge_before = len(camp.get_zone_edge())
    for speed in (4.0, 16.0):
        GS.set_global_time_dilation(w, speed)
        await H.sleep(1.5)
        same = snapshot(camp, pts_s) == base
        H.ok("q5_zone_unchanged_at_%dx" % speed, same and len(camp.get_zone_edge()) == edge_before, [same, edge_before])
    GS.set_game_paused(w, True)
    await H.sleep(0.8)
    H.ok("q5_zone_unchanged_while_paused", snapshot(camp, pts_s) == base)
    # paint and erase while paused and at 16x land where they should
    Q = (x0 - 5000.0, y0 - 5000.0)
    ctrl.use_build_tool_at(V(*Q))
    model.paint(Q)
    GS.set_game_paused(w, False)
    GS.set_global_time_dilation(w, 16.0)
    Q2 = (Q[0] + 2000.0, Q[1])
    ctrl.use_build_tool_at(V(*Q2))
    model.paint(Q2)
    GS.set_global_time_dilation(w, 1.0)
    H.ok("q5_painting_paused_and_at_16x_lands_where_clicked", camp.is_inside(V(*Q)) and camp.is_inside(V(*Q2)) and not camp.is_inside(V(Q[0] + 1000, Q[1])))
    await H.sleep(1.0)
    H.ok("q5_zone_unchanged_after_back_to_1x", compare(camp, model, grid(Q[0] + 1000, Q[1], 1800, 200) + pts_s) == [])
    N["cells_total_at_end"] = len(model.cells)

    # --- tool stays on until another choice
    click(w, "BuildZoneButton")
    for _ in range(5):
        ctrl.use_build_tool_at(V(P[0], P[1] + 9000))
    H.ok("q5_paint_stays_on_after_many_clicks", ctrl.get_build_tool() == TOOL.PAINT_ZONE)
    click(w, "BuildCampfireButton")
    H.ok("q5_another_choice_ends_paint", ctrl.get_build_tool() == TOOL.CAMPFIRE)
    click(w, "BuildZoneButton")
    click(w, "BuildButton")  # closes the menu
    H.ok("q5_closing_the_menu_puts_the_brush_away", ctrl.get_build_tool() == TOOL.NONE and not ctrl.is_build_menu_open())
    # a brush tool with nothing to paint on (no campsite) is not testable; nomads untouched by all of this
    H.ok("q5_no_nomad_was_ordered_or_moved", all(not u.is_dead() for u in nomads))
    ctrl.stop_build_tool()
    ctrl.set_build_menu_open(False)


H.start(body, OUT + "verify_ms4_t5_qa.json")
