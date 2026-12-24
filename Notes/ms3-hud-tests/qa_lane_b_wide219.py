# T8 on a wide screen: run in a wide window (bash run_qa.sh qa_lane_b_wide "'-ResX=3440', '-ResY=1000'").
# First measures the real window; then forces 21:9 on the camera to see whether the pawn notices that.
import math
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms3-hud-tests")
import qa_harness as H
import unreal as ue
import qa_cam as cam

OUT = ROOT + "/nomads_v1/Saved/QA/ms3-hud/"


def widths(ctrl, pawn, rect):
    """Far edge of the view on the ground, cm: what the pawn believes, and what the screen corners really hit."""
    b = pawn.get_view_bounds()
    believed = pawn.get_view_footprint()
    real = []
    for px, py in rect[:2]:
        r = ctrl.deproject_screen_position_to_world(px, py)
        o, d = r[-2], r[-1]
        real.append(o + d * ((b.min.z - o.z) / d.z))
    return [(believed[1] - believed[0]).length(), (real[1] - real[0]).length()]


async def body():
    w = await H.start_pie(4.0, calm=True)
    ctrl = ue.GameplayStatics.get_player_controller(w, 0)
    pawn = ctrl.get_controlled_pawn()
    ctrl.set_editor_property("edge_pan_margin", 0.0)
    vx, vy = ctrl.get_viewport_size()
    H.R["numbers"]["window"] = [vx, vy, vx / vy]
    H.ok("window_is_wide", vx / vy > 2.2, "%d x %d = %.2f" % (vx, vy, vx / vy))
    pawn.zoom(-100.0)
    await H.sleep(1.0)
    real = widths(ctrl, pawn, cam.screen_rect(ctrl))
    H.R["numbers"]["believed_vs_real_far_edge_window"] = real
    H.ok("pawn_knows_the_window_shape", abs(real[0] - real[1]) < 0.02 * real[1], real)
    await cam.sweep("t8_wide", w, ctrl, pawn, [800.0, 1500.0, 2500.0, 3600.0], [-1, 0, 1])
    await cam.in_motion("t8_wide_moving", w, ctrl, pawn)
    await cam.tilt_and_focus("t8_wide", w, ctrl, pawn)
    # picture of the worst setting found
    z0 = pawn.get_actor_location().z - pawn.get_height_offset()
    worst = H.R["numbers"]["t8_wide"]["at"]
    if worst:
        _, zoom, pitch, yaw, x, y = worst
        pawn.reset_rotation()
        pawn.rotate(yaw / pawn.get_speed_scale(), (pitch - cam.START_PITCH) / pawn.get_speed_scale())
        pawn.zoom(100.0)
        pawn.zoom(-(zoom - 800.0) / 300.0 / pawn.get_speed_scale())
        pawn.set_actor_location(ue.Vector(x, y, z0), False, False)
    await H.sleep(2.0)
    ue.SystemLibrary.execute_console_command(w, 'shot filename="%sqa_wide219_corner.png"' % OUT)
    await H.sleep(2.0)

    lens = cam.camera(pawn)
    aspect = max(32.0 / 9.0, vx / vy)
    fov = lens.get_editor_property("field_of_view")
    lens.set_editor_property("aspect_ratio", aspect)
    lens.set_editor_property("constrain_aspect_ratio", True)
    lens.set_editor_property("field_of_view", math.degrees(2 * math.atan(math.tan(math.radians(fov / 2)) * aspect / (vx / vy))))
    await H.sleep(1.0)
    H.R["numbers"]["believed_vs_real_far_edge_forced"] = widths(ctrl, pawn, cam.screen_rect(ctrl, aspect))


H.start(body, OUT + "qa_lane_b_wide219.json")
