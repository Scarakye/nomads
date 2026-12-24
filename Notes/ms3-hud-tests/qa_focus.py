# T8 side effect: does a name click (focus) near a corner land on screen? Per tilt, in whatever window this runs in.
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue


async def body():
    w = await H.start_pie(4.0, calm=True)
    ctrl = ue.GameplayStatics.get_player_controller(w, 0)
    pawn = ctrl.get_controlled_pawn()
    ctrl.set_editor_property("edge_pan_margin", 0.0)
    vx, vy = ctrl.get_viewport_size()
    H.R["numbers"]["window"] = [vx, vy, vx / vy]
    b = pawn.get_view_bounds()
    s = pawn.get_speed_scale()
    cx, cy = (b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2
    points = ((cx, cy), (b.min.x + 700, b.min.y + 700), (b.max.x - 700, b.max.y - 700), (b.min.x + 700, b.max.y - 700), (b.max.x - 700, b.min.y + 700))
    for tilt in (-55, -40, -30):
        missed = []
        for yaw in (0.0, 90.0, 180.0, 270.0):
            for x, y in points:
                pawn.reset_rotation()
                pawn.rotate(yaw / s, (tilt + 55.0) / s)
                pawn.zoom(100.0)
                pawn.zoom(-6.0 / s)  # about the starting distance
                point = ue.Vector(x, y, b.min.z + 90)
                pawn.focus_on_location(point, 0.0)
                await H.sleep(0.2)
                at = ctrl.project_world_location_to_screen(point)
                at = at[-1] if isinstance(at, tuple) else at
                if at is None or not (0 <= at.x <= vx and 0 <= at.y <= vy):
                    missed.append([yaw, round(x), round(y), None if at is None else [round(at.x), round(at.y)]])
        H.ok("focus_on_screen_at_tilt_%d" % -tilt, not missed, "%d of 20 off: %s" % (len(missed), missed[:3]))


H.start(body, ROOT + "/nomads_v1/Saved/QA/ms3-hud/qa_focus.json")
