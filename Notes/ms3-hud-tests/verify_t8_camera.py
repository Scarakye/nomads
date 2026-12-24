# MS3 T8 (lane B): the edge of the map never comes into view; all camera movement x SpeedScale. PIE on Lvl_Gym, saves nothing.
# bash run.sh verify_t8_camera copy "T8 camera"
# Two independent measures at every zoom, turn, tilt and map corner: the pawn's own footprint, and the four screen corners
# deprojected through the real camera. Both must land inside the view bounds.
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

OUT = ROOT + "/nomads_v1/Saved/QA/ms3-hud/"
ZOOMS = [800.0, 1500.0, 2500.0, 3100.0, 3600.0]
YAWS = [i * 30.0 for i in range(12)]
PITCHES = [-22.0, -30.0, -40.0, -55.0, -70.0, -85.0]
START_PITCH = -55.0


def hit_ground(ctrl, x, y, z):
    """Where the ray through screen pixel (x, y) meets height z. None = it goes up (horizon on screen)."""
    r = ctrl.deproject_screen_position_to_world(x, y)
    if r is None:
        return None
    origin, direction = r[-2], r[-1]
    if direction.z >= -0.0001:
        return None
    return origin + direction * ((z - origin.z) / direction.z)


def outside(p, b):
    """How far (cm) a point lies outside the bounds; 0 = inside."""
    return max(b.min.x - p.x, p.x - b.max.x, b.min.y - p.y, p.y - b.max.y, 0.0)


async def body():
    w = await H.start_pie(4.0, calm=True)
    ctrl = ue.GameplayStatics.get_player_controller(w, 0)
    pawn = ctrl.get_controlled_pawn()
    ctrl.set_editor_property("edge_pan_margin", 0.0)  # a headless cursor must not move the camera
    vx, vy = ctrl.get_viewport_size()
    H.R["numbers"]["viewport"] = [vx, vy]
    bounds = pawn.get_view_bounds()
    H.ok("bounds_valid", bounds.is_valid, str(bounds))
    H.R["numbers"]["bounds"] = [bounds.min.x, bounds.min.y, bounds.max.x, bounds.max.y, bounds.min.z]

    # Settings as shipped.
    H.ok("lens_is_60", abs(pawn.get_editor_property("field_of_view") - 60.0) < 0.1)
    H.ok("max_zoom_is_36m", abs(pawn.get_editor_property("max_arm_length") - 3600.0) < 1.0)
    H.ok("flattest_tilt_is_22", abs(pawn.get_editor_property("max_pitch") + 22.0) < 0.1)
    H.ok("speed_is_07", abs(pawn.get_speed_scale() - 0.7) < 0.001)

    # Speed: the same pan moves 0.7 as far at 0.7 as at 1.0.
    start = pawn.get_actor_location()
    moved = {}
    for s in (1.0, 0.7):
        pawn.set_speed_scale(s)
        pawn.focus_on_location(ue.Vector(0, 0, 0), 0.0)
        a = pawn.get_actor_location()
        pawn.pan(ue.Vector2D(1.0, 0.0), 0.05)
        moved[s] = (pawn.get_actor_location() - a).length()
    H.ok("pan_is_30_percent_slower", moved[1.0] > 1.0 and abs(moved[0.7] / moved[1.0] - 0.7) < 0.02, moved)

    # The sweep, without easing so each setting is measured after one frame.
    pawn.set_speed_scale(1.0)
    pawn.set_editor_property("follow_speed", 0.0)
    pawn.set_editor_property("zoom_interp_speed", 0.0)
    cx, cy = (bounds.min.x + bounds.max.x) / 2, (bounds.min.y + bounds.max.y) / 2
    places = [(x, y) for x in (bounds.min.x - 500, cx, bounds.max.x + 500) for y in (bounds.min.y - 500, cy, bounds.max.y + 500)]
    worst_own, worst_real, horizon, count, shown = 0.0, 0.0, 0, 0, {}
    worst_at = None
    z = start.z
    for zoom in ZOOMS:
        for pitch in PITCHES:
            for yaw in YAWS:
                pawn.reset_rotation()
                pawn.rotate(yaw, pitch - START_PITCH)
                pawn.zoom(100.0)  # closest
                pawn.zoom(-(zoom - 800.0) / 300.0)
                for i, (x, y) in enumerate(places):
                    pawn.set_actor_location(ue.Vector(x, y, z), False, False)
                    await H.sleep(0.001)
                    await H.sleep(0.001)  # one frame for the pawn, one for the camera
                    count += 1
                    own = max(outside(p, bounds) for p in pawn.get_view_footprint())
                    worst_own = max(worst_own, own)
                    for px, py in ((0, 0), (vx - 1, 0), (vx - 1, vy - 1), (0, vy - 1)):
                        p = hit_ground(ctrl, px, py, bounds.min.z)
                        if p is None:
                            horizon += 1
                            continue
                        d = outside(p, bounds)
                        if d > worst_real:
                            worst_real, worst_at = d, [zoom, pitch, yaw, x, y]
                    if i == 4:
                        arm = pawn.get_component_by_class(ue.SpringArmComponent).get_editor_property("target_arm_length")
                        shown.setdefault("%d@%d" % (zoom, -pitch), []).append(round(arm / 1.7320508))
    H.R["numbers"]["settings_tried"] = count
    H.R["numbers"]["shown_arm_min_max_at_centre"] = {k: [min(v), max(v)] for k, v in shown.items()}
    H.R["numbers"]["worst_at"] = worst_at
    H.ok("own_footprint_inside", worst_own <= 2.0, "%.1f cm" % worst_own)
    H.ok("screen_corners_inside", worst_real <= 50.0, "%.1f cm" % worst_real)
    H.ok("no_horizon", horizon == 0, horizon)

    # A nomad-sized point right in each corner: a focus there puts it on screen (or at the closest zoom, as near as allowed).
    for n, (x, y) in enumerate(((bounds.min.x, bounds.min.y), (bounds.min.x, bounds.max.y), (bounds.max.x, bounds.min.y), (bounds.max.x, bounds.max.y))):
        inward = ue.Vector(x + (600 if x < cx else -600), y + (600 if y < cy else -600), bounds.min.z)
        pawn.reset_rotation()
        pawn.zoom(-100.0)
        pawn.focus_on_location(inward, 0.0)
        await H.sleep(0.05)
        s = ctrl.project_world_location_to_screen(inward)
        s = s[-1] if isinstance(s, tuple) else s
        H.ok("focus_near_corner_%d_on_screen" % n, s is not None and 0 <= s.x <= vx and 0 <= s.y <= vy,
             [round(s.x), round(s.y)] if s else None)

    # Pictures for the eye: the worst cases with the whole map revealed (start_pie reveals it).
    for name, x, y, yaw, pitch in (("corner_sw", bounds.min.x, bounds.min.y, 0, -55), ("corner_ne_flat", bounds.max.x, bounds.max.y, 45, -22),
                                   ("edge_w_top", bounds.min.x, cy, 270, -30), ("centre_far", cx, cy, 0, -55)):
        pawn.reset_rotation()
        pawn.rotate(yaw, pitch - START_PITCH)
        pawn.zoom(-100.0)
        pawn.set_actor_location(ue.Vector(x, y, z), False, False)
        await H.sleep(1.5)
        ue.AutomationLibrary.take_high_res_screenshot(1920, 1080, OUT + "t8_" + name + ".png")
        await H.sleep(1.5)

    # The pit at the Gym's edge: find the lowest ground along the bounds and take pictures looking out over it.
    lowest = None
    xs = [bounds.min.x + i * (bounds.max.x - bounds.min.x) / 24 for i in range(25)]
    ys = [bounds.min.y + i * (bounds.max.y - bounds.min.y) / 24 for i in range(25)]
    for x in xs:
        for y in ys:
            hit = ue.SystemLibrary.line_trace_single(w, ue.Vector(x, y, 3000), ue.Vector(x, y, -3000),
                                                     ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
            if hit:
                t = hit.to_tuple()
                point = t[4]
                if lowest is None or point.z < lowest[0]:
                    lowest = (point.z, x, y)
    H.R["numbers"]["lowest_ground_z_x_y"] = lowest
    if lowest:
        for k, (yaw, pitch) in enumerate(((0, -55), (90, -30), (180, -55), (270, -30))):
            pawn.reset_rotation()
            pawn.rotate(yaw, pitch - START_PITCH)
            pawn.zoom(-100.0)
            pawn.set_actor_location(ue.Vector(lowest[1], lowest[2], z), False, False)
            await H.sleep(1.5)
            ue.AutomationLibrary.take_high_res_screenshot(1920, 1080, OUT + "t8_pit_%d.png" % k)
            await H.sleep(1.5)


H.start(body, OUT + "verify_t8_camera.json")
