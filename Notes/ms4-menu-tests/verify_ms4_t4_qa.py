# QA's own checks for MS4 T4 (the campsite zone), written from the user's words:
#   "When I place a campfire or a stockpile, a zone appears around it."
#   Done when: a circle around each (radius 15 m); circles that touch become one zone; every site has its own from the moment it is
#   designated, however many there are; the edge shows while the Build menu is open. Don't: the zone is never a wall.
# The judge is an independent model in Python (zone = union of circles of the site radius round every site) compared with the game's
# is_inside on grids of probe points. Sites are made through the real Build tool (start_build_tool + use_build_tool_at).
# Run (test copy): see Notes/qa.md "MS4 T4". Saves nothing.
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
GS = ue.GameplayStatics


def V(x, y, z=0.0):
    return ue.Vector(x, y, z)


def actors(w, cls):
    return GS.get_all_actors_of_class(w, cls)


def widget_of(w, cls, name):
    found = ue.WidgetLibrary.get_all_widgets_of_class(w, cls, False)
    return H.widget_named(found[0], name) if found else None


def grid(cx, cy, half, step):
    n = int(half // step)
    return [(cx + i * step + 7.0, cy + j * step + 3.0) for i in range(-n, n + 1) for j in range(-n, n + 1)]


class Model:
    def __init__(self, radius):
        self.SR = radius
        self.sites = []

    def has_zone(self):
        return bool(self.sites)

    def inside(self, p):
        if not self.sites:
            return True
        return any(math.hypot(p[0] - s[0], p[1] - s[1]) <= self.SR for s in self.sites)


def compare(camp, model, pts):
    return [(p, model.inside(p)) for p in pts if bool(camp.is_inside(V(p[0], p[1]))) != model.inside(p)]


def edge_points(camp):
    pts = camp.get_zone_edge()
    return [(p.x, p.y, p.z) for p in pts]


async def body():
    w = await H.start_pie(4.0, calm=True)
    ctrl = GS.get_player_controller(w, 0)
    ctrl.set_editor_property("edge_pan_margin", 0.0)
    nomads = actors(w, ue.NomadsUnit)
    camp = ue.NomadsCampsite.get(w)
    settings = ue.load_asset("/Game/Nomads/Data/DA_NomadsCamp")
    SR = float(settings.get_editor_property("site_radius"))
    N["site_radius_cm"] = SR
    s0 = nomads[0].get_actor_location()
    Z = s0.z
    model = Model(SR)
    made = []  # sites made by this script, in order

    def spot_ok(kind, x, y):
        return bool(ctrl.can_place_site_at(kind, V(x, y, Z)))

    def find_spot(kind, x, y, max_r=1600, step=100):
        """The nearest allowed spot to (x, y), searched in rings."""
        for r in range(0, max_r, step):
            n = 1 if r == 0 else max(8, int(2 * math.pi * r / 200))
            for i in range(n):
                a = 2 * math.pi * i / n
                px, py = x + r * math.cos(a), y + r * math.sin(a)
                if spot_ok(kind, px, py):
                    return (px, py)
        return None

    def designate(kind, x, y):
        """Place a site with the real Build tool. Returns the new site or None."""
        before = set(a.get_name() for a in actors(w, ue.NomadsSite))
        ctrl.set_build_menu_open(True)
        ctrl.start_build_tool(TOOL.CAMPFIRE if kind == KIND.CAMPFIRE else TOOL.STOCKPILE)
        ctrl.use_build_tool_at(V(x, y, Z))
        new = [a for a in actors(w, ue.NomadsSite) if a.get_name() not in before]
        if len(new) != 1:
            return None
        loc = new[0].get_actor_location()
        model.sites.append((loc.x, loc.y))
        made.append(new[0])
        return new[0]

    # Work area east of the tribe, away from them.
    A0 = (s0.x + 6000.0, s0.y + 4000.0)
    N["work_area_origin"] = [round(A0[0]), round(A0[1])]

    # --- 0. before anything is placed
    H.ok("q4_the_setting_is_15_m", abs(SR - 1500.0) < 0.5, SR)
    H.ok("q4_no_site_no_zone_no_edge", not camp.has_zone() and len(actors(w, ue.NomadsSite)) == 0 and len(edge_points(camp)) == 0,
         [camp.has_zone(), len(edge_points(camp))])
    H.ok("q4_gym_fires_and_stockpiles_make_no_zone", not camp.has_zone())

    # --- 1. one campfire: its zone is there the moment it is designated
    p1 = None
    for ox, oy in ((6000, 4000), (-6000, 4000), (6000, -4000), (-6000, -4000), (0, 8000), (0, -8000), (9000, 0), (-9000, 0)):  # the tribe starts in a different place each run
        A0 = (s0.x + ox, s0.y + oy)
        p1 = find_spot(KIND.CAMPFIRE, *A0, max_r=1200)
        if p1: break
    N["work_area_origin"] = [round(A0[0]), round(A0[1])]
    H.ok("q4_found_a_spot_for_the_first_campfire", p1 is not None, p1)
    a = designate(KIND.CAMPFIRE, *p1)
    H.ok("q4_designating_a_campfire_makes_a_site", a is not None and not a.is_finished(), a is not None)
    ac = (model.sites[0][0], model.sites[0][1])
    H.ok("q4_zone_exists_at_once", camp.has_zone())
    probes = grid(ac[0], ac[1], SR + 1000, 200)
    N["probes_one_circle"] = len(probes)
    bad = compare(camp, model, probes)
    H.ok("q4_one_site_is_a_circle_of_15_m", not bad, [len(bad)] + [str(b) for b in bad[:3]])
    ring_in = all(camp.is_inside(V(ac[0] + (SR - 60) * math.cos(t / 8 * 2 * math.pi), ac[1] + (SR - 60) * math.sin(t / 8 * 2 * math.pi))) for t in range(8))
    ring_out = all(not camp.is_inside(V(ac[0] + (SR + 60) * math.cos(t / 8 * 2 * math.pi), ac[1] + (SR + 60) * math.sin(t / 8 * 2 * math.pi))) for t in range(8))
    H.ok("q4_all_round_the_rim_inside_at_14_4_m_outside_at_15_6_m", ring_in and ring_out, [ring_in, ring_out])
    H.ok("q4_the_centre_and_beyond_the_zone", camp.is_inside(V(ac[0], ac[1])) and not camp.is_inside(V(ac[0] + 3 * SR, ac[1])))
    # the edge
    e = edge_points(camp)
    d = [math.hypot(p[0] - ac[0], p[1] - ac[1]) for p in e]
    H.ok("q4_edge_exists_for_one_circle", len(e) >= 40 and len(e) % 2 == 0, len(e))
    H.ok("q4_every_edge_point_is_on_the_rim", d and max(abs(x - SR) for x in d) < 60, [round(min(d)), round(max(d))] if d else None)
    ang = sorted(math.degrees(math.atan2(p[1] - ac[1], p[0] - ac[0])) % 360 for p in e)
    gap = max([(ang[i + 1] - ang[i]) for i in range(len(ang) - 1)] + [360 - ang[-1] + ang[0]]) if ang else 360
    H.ok("q4_edge_goes_all_the_way_round_one_circle", gap < 15, round(gap, 1))
    zs = [p[2] for p in e]
    N["edge_z_spread_one_circle_cm"] = [round(min(zs) - Z), round(max(zs) - Z)] if zs else None
    # The Gym has hills: the line follows the ground, so judge it by steps between neighbours (a draped line is smooth), not by height above the site.
    step = max([abs(zs[i + 1] - zs[i]) for i in range(0, len(zs) - 1, 2)] + [0]) if zs else 9999  # the points come in pairs (one segment each)
    N["edge_biggest_z_step_cm"] = round(step)
    H.ok("q4_edge_follows_the_ground_no_jumps", bool(zs) and step < 300 and max(zs) - min(zs) < 600, [N["edge_z_spread_one_circle_cm"], round(step)])

    # --- 2. finishing the site does not change the zone
    snap_before = tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in probes)
    a.finish()
    await H.sleep(0.5)
    snap_after = tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in probes)
    H.ok("q4_a_finished_campfire_has_the_same_zone", a.is_finished() and snap_before == snap_after)
    H.ok("q4_zone_stays_when_nothing_is_left_to_build", not compare(camp, model, probes))

    # --- 3. a stockpile 27 m away: the circles overlap and are one zone
    p2 = find_spot(KIND.STOCKPILE, ac[0] + 2700.0, ac[1])
    b = designate(KIND.STOCKPILE, *p2) if p2 else None
    H.ok("q4_designating_a_stockpile_makes_its_own_circle", b is not None and not b.is_finished(), p2)
    bc = model.sites[1]
    dist_ab = math.hypot(bc[0] - ac[0], bc[1] - ac[1])
    N["distance_between_first_two_cm"] = round(dist_ab)
    probes2 = grid((ac[0] + bc[0]) / 2, (ac[1] + bc[1]) / 2, SR + dist_ab / 2 + 800, 200)
    N["probes_two_circles"] = len(probes2)
    bad = compare(camp, model, probes2)
    H.ok("q4_two_touching_circles_match_the_union", not bad, [len(bad)] + [str(x) for x in bad[:3]])
    ok_line = all(camp.is_inside(V(ac[0] + (bc[0] - ac[0]) * t / 40, ac[1] + (bc[1] - ac[1]) * t / 40)) for t in range(41))
    H.ok("q4_you_can_walk_from_one_site_to_the_other_inside_the_zone", ok_line and dist_ab < 2 * SR, round(dist_ab))
    mid_x, mid_y = (ac[0] + bc[0]) / 2, (ac[1] + bc[1]) / 2
    # the lens where they overlap: a point that is in both circles
    e = edge_points(camp)
    inside_other = [p for p in e if (math.hypot(p[0] - ac[0], p[1] - ac[1]) < SR - 80) or (math.hypot(p[0] - bc[0], p[1] - bc[1]) < SR - 80)]
    on_a_rim = [p for p in e if min(abs(math.hypot(p[0] - s[0], p[1] - s[1]) - SR) for s in model.sites) < 60]
    H.ok("q4_one_outline_round_both_no_line_across_the_overlap", e and not inside_other and len(on_a_rim) == len(e), [len(e), len(inside_other), len(on_a_rim)])

    # --- 4. a site just too far to touch stays its own zone; a site in the gap joins them
    far = None
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):  # one direction may be the map's end
        far = find_spot(KIND.CAMPFIRE, bc[0] + dx * (2 * SR + 300.0), bc[1] + dy * (2 * SR + 300.0), max_r=300)
        if far and min(math.hypot(far[0] - q[0], far[1] - q[1]) for q in model.sites) > 2 * SR: break
    c = designate(KIND.CAMPFIRE, *far) if far else None
    H.ok("q4_a_third_site_further_away_is_placed", c is not None, far)
    if len(model.sites) < 3:
        H.ok("q4_third_site_exists_for_the_rest", False, [far, len(model.sites)])
        await H.end_pie(); return
    cc = model.sites[2]
    dist_bc = math.hypot(cc[0] - bc[0], cc[1] - bc[1])
    N["distance_second_third_cm"] = round(dist_bc)
    mid = ((bc[0] + cc[0]) / 2, (bc[1] + cc[1]) / 2)
    probes3 = grid(mid[0], mid[1], dist_bc / 2 + SR + 800, 250)
    bad = compare(camp, model, probes3)
    H.ok("q4_a_site_that_does_not_touch_is_a_separate_zone", not bad and (dist_bc > 2 * SR) == (not camp.is_inside(V(*mid))), [len(bad), round(dist_bc)])
    H.ok("q4_the_gap_between_them_is_outside", dist_bc <= 2 * SR or not camp.is_inside(V(*mid)), round(dist_bc))
    gapsite = find_spot(KIND.CAMPFIRE, mid[0], mid[1], max_r=400)
    g = designate(KIND.CAMPFIRE, *gapsite) if gapsite else None
    H.ok("q4_a_site_in_the_gap_is_placed", g is not None, gapsite)
    bad = compare(camp, model, probes3)
    H.ok("q4_the_gap_site_joins_all_three_into_one", not bad and camp.is_inside(V(*mid)), [len(bad)])
    ok_line = all(camp.is_inside(V(p0[0] + (p1[0] - p0[0]) * t / 80, p0[1] + (p1[1] - p0[1]) * t / 80)) for p0, p1 in ((ac, bc), (bc, cc)) for t in range(81))
    H.ok("q4_the_line_from_the_first_to_the_last_site_is_all_inside", ok_line)

    # --- 5. a refused click makes no site and no circle
    snap = tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in probes3)
    n_sites = len(actors(w, ue.NomadsSite))
    res_all = actors(w, ue.NomadsResource)
    refused = None
    if res_all:
        rl = res_all[0].get_actor_location()
        ctrl.start_build_tool(TOOL.CAMPFIRE)
        ctrl.use_build_tool_at(V(rl.x, rl.y, rl.z))
        refused = len(actors(w, ue.NomadsSite)) == n_sites
    H.ok("q4_a_refused_click_adds_no_site_and_no_circle", refused is True and snap == tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in probes3), refused)

    # --- 6. many sites: each has its circle at once
    ctrl.set_build_menu_open(True)
    count0 = len(model.sites)
    rows = []
    placed_each = []
    gx, gy = A0[0], A0[1] + 6000.0
    for ox, oy in ((0, 6000), (0, -6000), (6000, 0), (-6000, 0), (5000, 5000), (-5000, 5000), (5000, -5000), (-5000, -5000), (0, 9000), (0, -9000)):
        if find_spot(KIND.CAMPFIRE, A0[0] + ox, A0[1] + oy, max_r=800):  # a block of ground the map really has
            gx, gy = A0[0] + ox, A0[1] + oy
            break
    for i in range(24):
        want = (gx + (i % 6) * 700.0, gy + (i // 6) * 700.0)
        sp = find_spot(KIND.CAMPFIRE if i % 2 == 0 else KIND.STOCKPILE, *want, max_r=800)
        if sp is None:
            rows.append(("no spot", i))
            continue
        s = designate(KIND.CAMPFIRE if i % 2 == 0 else KIND.STOCKPILE, *sp)
        if s is None:
            rows.append(("not made", i))
            continue
        loc = s.get_actor_location()
        # at once: its own circle, edge to edge, round the new site
        at_once = camp.is_inside(V(loc.x + SR - 100, loc.y)) and camp.is_inside(V(loc.x - SR + 100, loc.y)) and camp.is_inside(V(loc.x, loc.y + SR - 100)) \
            and camp.is_inside(V(loc.x, loc.y - SR + 100))
        placed_each.append(at_once)
    N["many_sites_not_made"] = rows
    n_all = len(actors(w, ue.NomadsSite))
    H.ok("q4_24_more_sites_were_made", len(placed_each) == 24 and not rows, [len(placed_each), rows[:3]])
    H.ok("q4_each_new_site_had_its_circle_the_moment_it_was_designated", placed_each and all(placed_each), [sum(placed_each), len(placed_each)])
    H.ok("q4_28_sites_are_counted_by_the_campsite", len(camp.get_sites()) == len(model.sites) == n_all, [len(camp.get_sites()), len(model.sites), n_all])
    xs = [s[0] for s in model.sites]
    ys = [s[1] for s in model.sites]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    half = max(max(xs) - min(xs), max(ys) - min(ys)) / 2 + SR + 600
    big = grid(cx, cy, half, 500)
    N["probes_many"] = len(big)
    bad = compare(camp, model, big)
    H.ok("q4_many_sites_match_the_union_everywhere", not bad, [len(bad)] + [str(x) for x in bad[:3]])
    # each site's own circle, every rim direction
    own = []
    for s in model.sites:
        own.append(all(camp.is_inside(V(s[0] + (SR - 80) * math.cos(t * math.pi / 4), s[1] + (SR - 80) * math.sin(t * math.pi / 4))) for t in range(8)))
    H.ok("q4_every_single_site_has_its_full_circle", all(own), [sum(own), len(own)])
    t0 = time.perf_counter()
    e = edge_points(camp)
    t_edge = (time.perf_counter() - t0) * 1000
    N["edge_28_sites_ms"] = round(t_edge, 1)
    N["edge_28_sites_points"] = len(e)
    stray = [p for p in e if min(abs(math.hypot(p[0] - s[0], p[1] - s[1]) - SR) for s in model.sites) >= 60]
    inside_any = [p for p in e if sum(1 for s in model.sites if math.hypot(p[0] - s[0], p[1] - s[1]) < SR - 80) > 0]
    H.ok("q4_edge_of_28_sites_is_only_the_outer_rim", e and not stray and not inside_any, [len(e), len(stray), len(inside_any)])
    t0 = time.perf_counter()
    for i in range(300):
        camp.is_inside(V(cx + i * 41.0, cy + i * 23.0))
    N["is_inside_us_28_sites"] = round((time.perf_counter() - t0) / 300 * 1e6, 1)
    H.ok("q4_zone_check_is_cheap_with_28_sites", N["is_inside_us_28_sites"] < 500, N["is_inside_us_28_sites"])
    # the edge costs nothing when asked again with nothing changed, and is made again on a change
    t0 = time.perf_counter()
    camp.get_zone_edge()
    N["edge_again_unchanged_ms"] = round((time.perf_counter() - t0) * 1000, 1)

    # --- 7. speed, pause, night: the zone is just there
    snap = tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in big)
    sky = None
    try:
        sky = GS.get_actor_of_class(w, ue.NomadsTimeWeather)
    except Exception:
        sky = None
    for speed in (4.0, 16.0):
        GS.set_global_time_dilation(w, speed)
        await H.sleep(1.5)
        H.ok("q4_zone_unchanged_at_%dx" % speed, snap == tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in big))
    GS.set_game_paused(w, True)
    await H.sleep(0.5)
    H.ok("q4_zone_unchanged_while_paused", snap == tuple(bool(camp.is_inside(V(p[0], p[1]))) for p in big))
    # designating while paused and at 16x: circle at once
    def lone_spot(kind):
        """A place at least 2 circles away from every site (so its own rim is judged alone), anywhere the map has ground."""
        for dist in (4000.0, 5500.0, 7000.0, 9000.0):
            for k in range(16):
                a_ = k * math.pi / 8
                sp = find_spot(kind, model.sites[0][0] + dist * math.cos(a_), model.sites[0][1] + dist * math.sin(a_), max_r=400)
                if sp and min(math.hypot(sp[0] - q[0], sp[1] - q[1]) for q in model.sites) > 2 * SR + 400:
                    return sp
        return None
    ps = lone_spot(KIND.CAMPFIRE)
    s = designate(KIND.CAMPFIRE, *ps) if ps else None
    GS.set_game_paused(w, False)
    H.ok("q4_a_site_designated_while_paused_has_its_circle", s is not None and camp.is_inside(V(model.sites[-1][0] + SR - 100, model.sites[-1][1])) and not camp.is_inside(V(model.sites[-1][0] + SR + 300, model.sites[-1][1])))
    GS.set_global_time_dilation(w, 16.0)
    ps = lone_spot(KIND.STOCKPILE)
    s = designate(KIND.STOCKPILE, *ps) if ps else None
    H.ok("q4_a_site_designated_at_16x_has_its_circle", s is not None and camp.is_inside(V(model.sites[-1][0] + SR - 100, model.sites[-1][1])) and not camp.is_inside(V(model.sites[-1][0] + SR + 300, model.sites[-1][1])))
    GS.set_global_time_dilation(w, 1.0)
    night_ok = None
    if sky is not None:
        for hr in (0.0, 12.0):
            try:
                sky.set_hour(hr)
            except Exception:
                night_ok = "no set_hour"
                break
            await H.sleep(0.6)
            night_ok = (night_ok is not False) and not compare(camp, model, big)
    H.ok("q4_zone_the_same_at_midnight_and_noon", night_ok is True, night_ok)
    bad = compare(camp, model, big)
    H.ok("q4_zone_still_the_union_at_the_end", not bad, len(bad))

    # --- 8. the zone is never a wall: an ordered nomad walks out through the rim and arrives
    ctrl.set_build_menu_open(True)  # the edge is shown while it walks
    u = nomads[0]
    u.set_held_still(False)
    # put it inside the first circle, order it to a spot well outside every circle
    inside_pt = V(ac[0] - 300, ac[1] - 300, Z)
    goal = None
    for t in range(36):
        ang = t * math.pi / 18
        for dist in (6000.0, 8000.0):
            gxp, gyp = ac[0] + dist * math.cos(ang), ac[1] + dist * math.sin(ang)
            if not model.inside((gxp, gyp)) and min(math.hypot(gxp - s2[0], gyp - s2[1]) for s2 in model.sites) > SR + 1200:
                goal = (gxp, gyp)
                break
        if goal:
            break
    N["wall_test_goal"] = goal
    if goal:
        goal_v = None
        # The goal must be walkable ground with a whole path from the start: an unchecked goal makes the walk fail at once.
        NAVS = ue.NavigationSystemV1
        cands = [goal] + [(ac[0] + d_ * math.cos(a_ * math.pi / 18), ac[1] + d_ * math.sin(a_ * math.pi / 18)) for d_ in (5000.0, 6000.0, 7000.0) for a_ in range(36)]
        for cx_, cy_ in cands:
            if model.inside((cx_, cy_)) or min(math.hypot(cx_ - s2[0], cy_ - s2[1]) for s2 in model.sites) < SR + 800:
                continue
            try:
                g = NAVS.project_point_to_navigation(w, V(cx_, cy_, Z), None, None, V(60, 60, 400))
                if isinstance(g, tuple):
                    g = next((x for x in g if isinstance(x, ue.Vector)), None)
                if not isinstance(g, ue.Vector):
                    continue
                path = NAVS.find_path_to_location_synchronously(w, inside_pt, g, None, None)
                if path and path.is_valid() and not path.is_partial():
                    goal_v = g
                    break
            except Exception:
                continue
        N["wall_test_goal_checked"] = None if goal_v is None else [round(goal_v.x), round(goal_v.y)]
        H.ok("q4_wall_test_goal_is_walkable_ground_with_a_full_path", goal_v is not None, N["wall_test_goal_checked"])
        if goal_v is None:
            await H.end_pie(); return
        u.set_actor_location(inside_pt, False, True)
        await H.sleep(0.5)
        u.move_to_location(goal_v)
        crossed = False
        samples = []
        t0 = time.perf_counter()
        arrived = False
        while time.perf_counter() - t0 < 40:
            await H.sleep(0.5)
            loc = u.get_actor_location()
            ins = bool(camp.is_inside(loc))
            samples.append(ins)
            if not ins:
                crossed = True
            if math.hypot(loc.x - goal_v.x, loc.y - goal_v.y) < 300:
                arrived = True
                break
        N["wall_test_seconds"] = round(time.perf_counter() - t0, 1)
        N["wall_test_nomad"] = [str(u.get_nomad_name()), state(u) if "state" in globals() else str(u.get_unit_state()), str(u.get_active_order()), [round(u.get_actor_location().x), round(u.get_actor_location().y)], [round(goal_v.x), round(goal_v.y)], [str(x) for x in list(u.get_activity_log().get_lines())[:4]]]
        H.ok("q4_an_ordered_nomad_walks_out_through_the_edge", crossed, samples[-6:])
        H.ok("q4_it_reaches_a_spot_outside_the_zone_and_is_not_stopped", arrived and not camp.is_inside(u.get_actor_location()), [arrived, bool(camp.is_inside(u.get_actor_location()))])
    else:
        H.ok("q4_an_ordered_nomad_walks_out_through_the_edge", False, "no goal found")
    # no site or the edge adds anything solid: the edge calls make no actor
    n_a = len(actors(w, ue.Actor))
    for _ in range(5):
        camp.get_zone_edge()
    H.ok("q4_asking_for_the_edge_makes_no_actors", n_a == len(actors(w, ue.Actor)))

    ctrl.stop_build_tool()
    ctrl.set_build_menu_open(False)
    N["sites_made_by_the_script"] = len(made)


H.start(body, OUT + "verify_ms4_t4_qa.json")
