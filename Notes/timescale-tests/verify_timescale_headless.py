# Time scale panel (compact one-row version, MS1 T10), headless. Replaces verify_timescale.py (Editor-tool version, old cells).
# Ported + extended by QA, 2026-12-23. User's words: "Make this panel way more compact by only showing the buttons for left arrow,
# current speed scale, right arrow." and "time panel should show session time and the in-game clock".
# Standalone: Notes/qa-harness/run_headless.ps1 -Script <this> -Result nomads_v1/Saved/QA/timescale/result.json
# Also called by Notes/ms1-lane-b-tests/verify_lane_b.py (sets sys._lane_b_import) so both run in one Editor start.
import re
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms1-lane-b-tests")
from common import *  # noqa: F401,F403  (H, ue, GS, ok, C, near, click, caption, wid, ...)
import common as K

STEPS = [0.25, 0.5, 1.0, 1.5, 2.0, 4.0, 8.0, 16.0]
NAMES = ["TimeScalePanel", "SpeedBar", "SpeedDownButton", "PauseButton", "SpeedUpButton", "SessionTimeText", "ClockText",
         "TimePanelToggleButton"]


def P(n):
    return "ts_" + n


def speed_caption():
    return K.caption(K.wid("PauseButton"))


def shown_speed():
    m = re.match(r"^([0-9.]+)x", speed_caption())
    return float(m.group(1)) if m else None


def set_speed(v):
    """Click the arrows until the speed button shows v."""
    for _ in range(len(STEPS) + 2):
        cur = shown_speed()
        if cur is None or abs(cur - v) < 1e-6:
            return cur is not None
        K.click("SpeedUpButton" if cur < v else "SpeedDownButton")
    return shown_speed() == v


def customs():
    pc = K.C.ctrl
    pawn = pc.get_controlled_pawn() if pc else None
    return (pc.get_editor_property("custom_time_dilation") if pc else None,
            pawn.get_editor_property("custom_time_dilation") if pawn else None)


def session_seconds():
    m = re.search(r"Session (\d+):(\d\d)(?::(\d\d))?$", str(K.wid("SessionTimeText").get_text()))
    if not m:
        return None
    a, b, c = m.group(1), m.group(2), m.group(3)
    return int(a) * 3600 + int(b) * 60 + int(c) if c else int(a) * 60 + int(b)


async def game_ratio(real_seconds):
    g0, r0 = GS.get_time_seconds(K.C.w), GS.get_real_time_seconds(K.C.w)
    await H.sleep(real_seconds)
    g1, r1 = GS.get_time_seconds(K.C.w), GS.get_real_time_seconds(K.C.w)
    return (g1 - g0) / max(r1 - r0, 1e-6)


async def run(w, skip_setup=False):
    if not skip_setup:
        err = await K.setup(w)
        if err:
            H.R["errors"].append(err)
            return
    wd = {n: K.wid(n) for n in NAMES}
    missing = [n for n, v in wd.items() if v is None]
    ok(P("named_widgets"), not missing, missing or "all " + str(len(NAMES)))
    if missing:
        return
    old_cells = [n for n in ["SpeedCell0", "SpeedCell7", "PauseLabel", "SessionLabel"] if K.wid(n) is not None]
    ok(P("old_speed_cells_gone"), not old_cells, old_cells or "none of the old cells")
    tw = K.C.tw
    calm([])

    # ---- defaults: hidden, OFF, speed 1x, nothing compensated
    ok(P("start_hidden_off"), not K.visible(wd["TimeScalePanel"]) and K.caption(wd["TimePanelToggleButton"]) == "Time scale panel: OFF",
       K.caption(wd["TimePanelToggleButton"]))
    ok(P("start_speed_1"), near(K.dil(), 1.0, 0.001) and customs() == (1.0, 1.0), [round(K.dil(), 4), customs()])
    steps = [round(x, 3) for x in K.C.hud.get_editor_property("time_scale_steps")]
    ok(P("steps_default"), steps == STEPS, steps)

    # ---- open: one row: [<] [1x] [>] Session m:ss  HH:MM
    K.click("TimePanelToggleButton")
    await H.sleep(0.5)
    ok(P("open"), K.visible(wd["TimeScalePanel"]) and K.caption(wd["TimePanelToggleButton"]) == "Time scale panel: ON" and near(K.dil(), 1.0, 0.001),
       [K.caption(wd["TimePanelToggleButton"]), round(K.dil(), 4)])
    ok(P("speed_button_shows_1x"), speed_caption() == "1x", speed_caption())
    ok(P("arrows_both_enabled_at_1x"), K.enabled(wd["SpeedDownButton"]) and K.enabled(wd["SpeedUpButton"]))
    ok(P("arrow_captions"), K.caption(wd["SpeedDownButton"]) == "<" and K.caption(wd["SpeedUpButton"]) == ">",
       [K.caption(wd["SpeedDownButton"]), K.caption(wd["SpeedUpButton"])])
    ok(P("session_text"), session_seconds() is not None, str(wd["SessionTimeText"].get_text()))
    clock = str(wd["ClockText"].get_text())
    ok(P("clock_text_format"), re.match(r"^\d\d:\d\d$", clock) is not None, clock)
    # the clock shows the weather panel's hour
    h = K.hour()
    exp = int((h % 24) * 60 + 0.5) % 1440
    m = re.match(r"^(\d\d):(\d\d)$", str(wd["ClockText"].get_text()))
    got = int(m.group(1)) * 60 + int(m.group(2)) if m else -999
    diff = min(abs(got - exp), 1440 - abs(got - exp))
    ok(P("clock_matches_game_hour"), diff <= 2, [clock, round(h, 3)])
    # clock follows SetHour (hold the clock so it doesn't move while we read)
    held = K.prop(tw, "hold_clock")
    tw.set_editor_property("hold_clock", True)
    for hh, want in [(7.5, "07:30"), (0.0, "00:00"), (23.75, "23:45")]:
        tw.set_hour(hh)
        await H.sleep(0.4)
        ok(P("clock_text_%s" % want.replace(":", "")), str(wd["ClockText"].get_text()) == want, str(wd["ClockText"].get_text()))
    tw.set_hour(12.0)
    tw.set_editor_property("hold_clock", held)

    # ---- the clock runs at the day length: 4x speed -> hour advances 4x as fast
    rate0 = K.prop(tw, "clock_rate")
    ok(P("set_4x"), set_speed(4.0), speed_caption())
    await H.sleep(0.3)
    ok(P("speed_4"), near(K.dil(), 4.0, 0.01), round(K.dil(), 3))
    tw.set_editor_property("hold_clock", False)
    tw.set_hour(6.0)
    g0 = GS.get_time_seconds(w)
    await H.sleep(4.0)
    g1 = GS.get_time_seconds(w)
    adv = K.hour() - 6.0
    per_game_s = adv / max(g1 - g0, 1e-6)
    ok(P("hour_rate_4x_matches_day_seconds"), near(per_game_s, 24.0 / K.prop(tw, "day_seconds"), 0.05),
       "%.4f h per game-s, expected %.4f (game %.1f s)" % (per_game_s, 24.0 / K.prop(tw, "day_seconds"), g1 - g0))
    tw.set_editor_property("hold_clock", held)
    tw.set_editor_property("clock_rate", rate0)

    # ---- 16x: top step
    ok(P("bar_to_16"), set_speed(16.0), speed_caption())
    await H.sleep(0.3)
    c = customs()
    ok(P("speed_16"), near(K.dil(), 16.0, 0.01), round(K.dil(), 3))
    ok(P("up_arrow_disabled_at_top"), not K.enabled(wd["SpeedUpButton"]))
    ok(P("camera_realtime_16"), all(x is not None and near(x * K.dil(), 1.0, 0.01) for x in c), c)
    s0 = session_seconds()
    ratio = await game_ratio(1.5)
    s1 = session_seconds()
    ok(P("game_ratio_16"), 10.0 <= ratio <= 17.0, round(ratio, 2))
    ok(P("session_runs_fast"), s0 is not None and s1 is not None and 12 <= s1 - s0 <= 36, [s0, s1])
    for _ in range(10):  # pressing > at the top does nothing
        K.click("SpeedUpButton")
    await H.sleep(0.2)
    ok(P("up_at_top_stays_16"), shown_speed() == 16.0 and near(K.dil(), 16.0, 0.01), [speed_caption(), round(K.dil(), 3)])

    # a nomad ordered to walk still arrives at 16x
    U = K.units()
    if len(U) >= 2:
        a = U[0]
        cands = sorted(U[1:], key=lambda u: abs(K.xy(u.get_actor_location(), a.get_actor_location()) - 1500.0))
        goal = cands[0].get_actor_location()
        a.set_held_still(False)
        a.add_stamina(1000.0, True)
        d0 = K.xy(a.get_actor_location(), goal)
        a.move_to_location(goal)
        best, t = d0, 0.0
        while t < 4.0 and best > 150.0:
            await H.sleep(0.1)
            t += 0.1
            best = min(best, K.xy(a.get_actor_location(), goal))
        a.set_held_still(True)
        ok(P("walk_arrives_16x"), best <= 150.0, "start %d cm, closest %d cm after %.1f s real" % (d0, best, t))

    # ---- 0.25x: bottom step
    ok(P("bar_to_025"), set_speed(0.25), speed_caption())
    ok(P("down_arrow_disabled_at_bottom"), not K.enabled(wd["SpeedDownButton"]))
    for _ in range(10):
        K.click("SpeedDownButton")
    await H.sleep(0.3)
    ok(P("down_at_bottom_stays_025"), shown_speed() == 0.25 and near(K.dil(), 0.25, 0.01), [speed_caption(), round(K.dil(), 4)])
    ratio = await game_ratio(1.5)
    ok(P("game_ratio_025"), 0.15 <= ratio <= 0.3, round(ratio, 3))
    ok(P("camera_realtime_025"), all(x is not None and near(x * K.dil(), 1.0, 0.01) for x in customs()), customs())

    # ---- every step the arrows reach (one at a time, up then down)
    ok(P("walk_all_steps_up"), True)
    seen = []
    for i in range(len(STEPS) - 1):
        K.click("SpeedUpButton")
        await H.sleep(0.15)
        seen.append(shown_speed())
        if not near(K.dil(), shown_speed() or -1, 0.01):
            ok(P("walk_all_steps_up"), False, [shown_speed(), round(K.dil(), 4)])
    ok(P("steps_in_order"), seen == STEPS[1:], seen)

    # ---- pause: the speed button pauses and resumes
    set_speed(1.0)
    await H.sleep(0.2)
    pause = wd["PauseButton"]
    K.click(pause)
    await H.sleep(0.2)
    ok(P("pause_on"), K.dil() < 0.001 and speed_caption() == "1x  II", [K.dil(), speed_caption()])
    ok(P("camera_realtime_paused"), all(x is not None and near(x * K.dil(), 1.0, 0.01) for x in customs()), customs())
    s0, g0 = session_seconds(), GS.get_time_seconds(w)
    hr0 = K.hour()
    await H.sleep(2.5)
    s1, g1 = session_seconds(), GS.get_time_seconds(w)
    ok(P("session_stopped"), s0 is not None and s0 == s1 and g1 - g0 < 0.01, [s0, s1, round(g1 - g0, 5)])
    ok(P("clock_stopped_while_paused"), abs(K.hour() - hr0) < 0.001, [hr0, K.hour()])
    # a speed change while paused waits for resume
    set_speed(2.0)
    await H.sleep(0.2)
    ok(P("speed_change_while_paused"), K.dil() < 0.001, K.dil())
    K.click(pause)
    await H.sleep(0.2)
    ok(P("pause_off_resumes"), near(K.dil(), 2.0, 0.01) and speed_caption() == "2x", [round(K.dil(), 3), speed_caption()])
    # many pause clicks in a row: even count = running
    for _ in range(20):
        K.click(pause)
    await H.sleep(0.2)
    ok(P("pause_clicks_even_is_running"), near(K.dil(), 2.0, 0.01) and speed_caption() == "2x", [round(K.dil(), 3), speed_caption()])
    for _ in range(7):
        K.click(pause)
    await H.sleep(0.2)
    ok(P("pause_clicks_odd_is_paused"), K.dil() < 0.001 and speed_caption() == "2x  II", [K.dil(), speed_caption()])
    K.click(pause)
    await H.sleep(0.2)

    # while paused: select a nomad; camera glides in real time; panels follow; portrait keeps capturing
    K.click(pause)
    await H.sleep(0.2)
    pc = K.C.ctrl
    pawn = pc.get_controlled_pawn()
    U = K.units()
    p0 = pawn.get_actor_location()
    far = max(U, key=lambda x: K.xy(x.get_actor_location(), p0))
    pc.select_and_focus_unit(far)
    await H.sleep(1.5)
    ok(P("camera_glides_paused"), K.xy(pawn.get_actor_location(), p0) > 100.0, "%d cm" % K.xy(pawn.get_actor_location(), p0))
    ok(P("hud_refresh_paused"), K.txt("PortraitNameText") == str(far.get_nomad_name()), [K.txt("PortraitNameText"), str(far.get_nomad_name())])
    studios = GS.get_all_actors_of_class(w, ue.NomadsPortraitStudio)
    cap = studios[0].get_components_by_class(ue.SceneCaptureComponent2D)[0] if studios else None
    img = K.wid("PortraitImage")
    try:
        brush = img.get_brush().get_editor_property("resource_object")
    except Exception:
        brush = img.get_editor_property("brush").get_editor_property("resource_object")
    ok(P("portrait_paused"), cap is not None and cap.get_editor_property("capture_every_frame") and brush == cap.get_editor_property("texture_target"),
       [len(studios), cap.get_editor_property("capture_every_frame") if cap else None])
    pc.clear_selection()
    K.click(pause)  # resume
    await H.sleep(0.2)

    # ---- panel OFF = normal speed, nothing compensated; reopening starts at 1x; open/close many times
    K.click("TimePanelToggleButton")
    await H.sleep(0.3)
    ok(P("close_resets"), near(K.dil(), 1.0, 0.001) and customs() == (1.0, 1.0) and not K.visible(wd["TimeScalePanel"])
       and K.caption(wd["TimePanelToggleButton"]) == "Time scale panel: OFF", [round(K.dil(), 4), customs()])
    K.click("TimePanelToggleButton")
    await H.sleep(0.3)
    ok(P("reopen_at_1"), speed_caption() == "1x" and near(K.dil(), 1.0, 0.001), [speed_caption(), round(K.dil(), 4)])
    for _ in range(10):
        K.click("TimePanelToggleButton")
    await H.sleep(0.4)
    ok(P("toggle_10x_consistent"), K.visible(wd["TimeScalePanel"]) == (K.caption(wd["TimePanelToggleButton"]).endswith("ON"))
       and near(K.dil(), 1.0, 0.001), [K.caption(wd["TimePanelToggleButton"]), round(K.dil(), 3)])
    if not K.visible(wd["TimeScalePanel"]):
        K.click("TimePanelToggleButton")
        await H.sleep(0.3)

    # leave it open at 4x AND paused, then PIE ends (harness): exercises the reset in teardown
    set_speed(4.0)
    K.click(pause)
    await H.sleep(0.2)
    H.R["numbers"]["ts_state_at_end"] = [round(K.dil(), 5), speed_caption()]


if not getattr(sys, "_lane_b_import", False):
    async def body():
        w = await H.start_pie(3.0)
        if not w:
            H.R["errors"].append("PIE did not start")
            return
        try:
            await run(w)
        finally:
            GS.set_global_time_dilation(w, 1.0)

    H.start(body, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/timescale/result.json")
