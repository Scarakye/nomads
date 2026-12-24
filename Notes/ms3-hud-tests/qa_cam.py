# Shared by qa_lane_b*.py: does the screen ever show past the map? Measured from outside the camera's own maths:
# rays through the screen corners, then a trace straight down for real ground under each hit.
import unreal as ue
import qa_harness as H

START_PITCH = -55.0
PITCHES = [-22.0, -35.0, -55.0, -85.0]
YAWS = [i * 30.0 for i in range(12)]


def camera(pawn):
    return pawn.get_component_by_class(ue.CameraComponent)


def screen_rect(ctrl, aspect=None):
    """The picture inside the viewport: all of it, or the letterboxed part when the camera holds an aspect."""
    vx, vy = ctrl.get_viewport_size()
    w, h = float(vx), float(vy)
    if aspect:
        if vx / vy < aspect:
            h = vx / aspect
        else:
            w = vy * aspect
    x0, y0 = (vx - w) / 2, (vy - h) / 2
    return [(x0 + 1, y0 + 1), (x0 + w - 2, y0 + 1), (x0 + w - 2, y0 + h - 2), (x0 + 1, y0 + h - 2)]


def look(world, ctrl, bounds, aspect=None):
    """(cm outside the bounds, corners without ground under them, corners that see the sky)."""
    worst, void, sky = 0.0, 0, 0
    for px, py in screen_rect(ctrl, aspect):
        r = ctrl.deproject_screen_position_to_world(px, py)
        if r is None or r[-1].z >= -0.0001:
            sky += 1
            continue
        origin, direction = r[-2], r[-1]
        p = origin + direction * ((bounds.min.z - origin.z) / direction.z)
        d = max(bounds.min.x - p.x, p.x - bounds.max.x, bounds.min.y - p.y, p.y - bounds.max.y, 0.0)
        worst = max(worst, d)
        hit = ue.SystemLibrary.line_trace_single(world, ue.Vector(p.x, p.y, 6000), ue.Vector(p.x, p.y, -6000),
                                                 ue.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], ue.DrawDebugTrace.NONE, True)
        if not hit:
            void += 1
    return worst, void, sky


def add(total, one, where):
    total["n"] += 1
    if isinstance(where[0], (int, float)):  # sweep: keep the worst per tilt and the settings that fail
        t = total.setdefault("by_tilt", {})
        t[str(where[2])] = round(max(t.get(str(where[2]), 0.0), one[0]))
        z = total.setdefault("by_zoom", {})
        z[str(where[1])] = round(max(z.get(str(where[1]), 0.0), one[0]))
        total["bad"] = total.get("bad", 0) + (one[0] > 50.0)
    if one[0] > total["out"]:
        total["out"], total["at"] = one[0], where
    total["void"] += one[1]
    total["sky"] += one[2]
    if one[1] and not total.get("void_at"):
        total["void_at"] = where


def fresh_total():
    return {"n": 0, "out": 0.0, "void": 0, "sky": 0, "at": None, "void_at": None}


async def frames(n=2):
    for _ in range(n):
        await H.sleep(0.001)


def tilt_of(world):
    return ue.GameplayStatics.get_player_camera_manager(world, 0).get_camera_rotation().pitch


async def tilt_and_focus(tag, world, ctrl, pawn):
    """Ask for the flattest tilt: what is shown; does tilting react at once; does a focus (name click) land on screen."""
    b = pawn.get_view_bounds()
    s = pawn.get_speed_scale()
    z0 = pawn.get_actor_location().z - pawn.get_height_offset()
    cx, cy = (b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2
    pawn.reset_rotation()
    pawn.zoom(100.0)
    pawn.set_actor_location(ue.Vector(cx, cy, z0), False, False)
    pawn.rotate(0.0, 100.0)  # as flat as allowed
    await H.sleep(1.5)
    flat = tilt_of(world)
    H.R["numbers"][tag + "_flattest_shown_tilt"] = flat
    pawn.rotate(0.0, -5.0 / s)
    await H.sleep(0.5)
    down = tilt_of(world)
    H.ok(tag + "_tilting_down_reacts_at_once", -5.5 < down - flat < -4.5, (flat, down))
    pawn.rotate(0.0, 5.0 / s)
    await H.sleep(0.5)
    H.ok(tag + "_tilting_up_comes_back", abs(tilt_of(world) - flat) < 0.6, (flat, tilt_of(world)))
    vx, vy = ctrl.get_viewport_size()
    missed = []
    for yaw in (0.0, 90.0, 180.0):
        for x, y in ((cx, cy), (b.min.x + 700, b.min.y + 700), (b.max.x - 700, b.max.y - 700), (b.min.x + 700, b.max.y - 700), (b.max.x - 700, b.min.y + 700)):
            pawn.reset_rotation()
            pawn.rotate(yaw / s, 0.0)
            pawn.rotate(0.0, 100.0)
            pawn.zoom(-100.0)
            point = ue.Vector(x, y, b.min.z + 90)
            pawn.focus_on_location(point, 0.0)
            await H.sleep(0.2)
            at = ctrl.project_world_location_to_screen(point)
            at = at[-1] if isinstance(at, tuple) else at
            if at is None or not (0 <= at.x <= vx and 0 <= at.y <= vy):
                missed.append([yaw, round(x), round(y), None if at is None else [round(at.x), round(at.y)]])
    H.ok(tag + "_focus_lands_on_screen", not missed, "%d of 15 off screen: %s" % (len(missed), missed[:4]))


async def sweep(tag, world, ctrl, pawn, zooms, heights, aspect=None):
    """Every corner x zoom x tilt x turn x camera height, settled. heights: -1 lowest, 0 start, 1 highest."""
    b = pawn.get_view_bounds()
    speed, follow, zoom_speed = pawn.get_speed_scale(), pawn.get_editor_property("follow_speed"), pawn.get_editor_property("zoom_interp_speed")
    pawn.set_speed_scale(1.0)
    pawn.set_editor_property("follow_speed", 0.0)
    pawn.set_editor_property("zoom_interp_speed", 0.0)
    total = fresh_total()
    z = pawn.get_actor_location().z - pawn.get_height_offset()
    corners = [(x, y) for x in (b.min.x - 800, b.max.x + 800) for y in (b.min.y - 800, b.max.y + 800)]
    for h in heights:
        for zoom in zooms:
            for pitch in PITCHES:
                for yaw in YAWS:
                    pawn.reset_rotation()
                    pawn.rotate(yaw, pitch - START_PITCH)
                    pawn.zoom(100.0)
                    pawn.zoom(-(zoom - 800.0) / 300.0)
                    for x, y in corners:
                        pawn.set_actor_location(ue.Vector(x, y, z), False, False)
                        if h:
                            pawn.elevate(h, 100.0)
                        await frames()
                        add(total, look(world, ctrl, b, aspect), [h, zoom, pitch, yaw, round(x), round(y)])
    pawn.set_speed_scale(speed)
    pawn.set_editor_property("follow_speed", follow)
    pawn.set_editor_property("zoom_interp_speed", zoom_speed)
    H.R["numbers"][tag] = total
    H.ok(tag + "_never_past_bounds", total["out"] <= 50.0, "%.1f cm at %s (%d settings)" % (total["out"], total["at"], total["n"]))
    H.ok(tag + "_ground_under_every_corner", total["void"] == 0, "%d without ground, first %s" % (total["void"], total["void_at"]))
    H.ok(tag + "_no_sky", total["sky"] == 0, total["sky"])


async def in_motion(tag, world, ctrl, pawn, aspect=None):
    """Easing on (as shipped): look at every frame while the player pans, turns, tilts, zooms, raises and glides into corners."""
    b = pawn.get_view_bounds()
    total = fresh_total()
    pawn.reset_rotation()
    for i in range(600):
        k = (i // 75) % 8
        d = ue.Vector2D((-1.0, 1.0)[(k >> 0) & 1], (-1.0, 1.0)[(k >> 1) & 1])
        pawn.pan(d, 0.2)
        pawn.rotate(7.0 if k < 4 else -11.0, 4.0 if (i // 40) % 2 else -4.0)
        pawn.zoom(1.0 if (i // 60) % 2 else -1.0)
        pawn.elevate(1.0 if (i // 90) % 2 else -1.0, 0.2)
        await frames(1)
        add(total, look(world, ctrl, b, aspect), ["move", i])
    pawn.zoom(-100.0)
    for n, (x, y) in enumerate(((b.min.x, b.min.y), (b.max.x, b.max.y), (b.min.x, b.max.y), (b.max.x, b.min.y))):
        pawn.focus_on_location(ue.Vector(x, y, b.min.z), 0.5)
        for i in range(40):
            await frames(1)
            add(total, look(world, ctrl, b, aspect), ["glide", n, i])
    H.R["numbers"][tag] = total
    H.ok(tag + "_never_past_bounds", total["out"] <= 50.0, "%.1f cm at %s (%d frames)" % (total["out"], total["at"], total["n"]))
    H.ok(tag + "_ground_under_every_corner", total["void"] == 0, "%d, first %s" % (total["void"], total["void_at"]))
    H.ok(tag + "_no_sky", total["sky"] == 0, total["sky"])
