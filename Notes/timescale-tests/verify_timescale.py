# timescale-cheat-1: PIE check of the time scale cheat panel (Notes/timescale-cheat.md, "Verification plan").
# Run: Editor on Lvl_Gym, PIE NOT running, Editor slot held. Two calls to PythonScriptingTools.execute_python, each returns
# a JSON receipt (state is kept in sys.modules between them):
#   1. this whole file (ends in `await main("speed")`: starts PIE, bar defaults, open, 16x (top step), 0.25x (bottom step));
#   2. `import sys` + `await sys.modules["timescale_verify_state"].main("pause")` (pause, close/reopen, stops PIE).
# PIE only, nothing is saved. Buttons are "clicked" by broadcasting their OnClicked (falls back to call_method).
import asyncio
import json
import math
import re
import sys
import types
import unreal as ue

GS = ue.GameplayStatics
LES = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
S = sys.modules.setdefault("timescale_verify_state", types.ModuleType("timescale_verify_state"))
STEPS = [0.25, 0.5, 1.0, 1.5, 2.0, 4.0, 8.0, 16.0]  # the bar's default steps (HUD|Time Scale > Time Scale Steps)
NAMES = (["TimeScalePanel", "SpeedBar", "SpeedDownButton", "SpeedUpButton", "PauseButton", "SessionTimeText", "TimePanelToggleButton"]
         + ["SpeedCell" + str(i) for i in range(len(STEPS))])


def ok(name, cond, detail=""):
    S.R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")


def near(a, b, rel):
    return a is not None and abs(a - b) <= rel * max(abs(b), 1e-6)


def caption(btn):
    try:
        return str(btn.get_child_at(0).get_text())
    except Exception as e:
        return "?" + str(e)[:40]


def visible(widget):
    return widget.get_visibility() != ue.SlateVisibility.COLLAPSED


def click(btn, handler):
    try:
        btn.on_clicked.broadcast()
        S.R["numbers"].setdefault("click_path", "broadcast")
    except Exception as e:
        S.hud.call_method(handler)
        S.R["numbers"]["click_path"] = "call_method (" + str(e)[:60] + ")"


def cell_index():
    """Index of the highlighted (green) cell on the speed bar, or None."""
    for i in range(len(STEPS)):
        c = S.w_["SpeedCell" + str(i)].get_editor_property("brush_color")
        if c.g > 0.4 and c.r < 0.3:
            return i
    return None


def enabled(btn):
    try:
        return bool(btn.get_editor_property("is_enabled"))
    except Exception:
        return bool(btn.get_is_enabled())


def set_speed(v):
    """Click the arrows until the highlighted step is v (one of STEPS)."""
    target = STEPS.index(v)
    for _ in range(len(STEPS) + 2):
        cur = cell_index()
        if cur is None or cur == target:
            return cur == target
        if cur < target:
            click(S.w_["SpeedUpButton"], "HandleSpeedUp")
        else:
            click(S.w_["SpeedDownButton"], "HandleSpeedDown")
    return cell_index() == target


def dil():
    return GS.get_global_time_dilation(S.w)


def customs():
    pc = GS.get_player_controller(S.w, 0)
    pawn = pc.get_controlled_pawn() if pc else None
    return (pc.get_editor_property("custom_time_dilation") if pc else None,
            pawn.get_editor_property("custom_time_dilation") if pawn else None)


def session_seconds():
    m = re.search(r"Session time: (\d+):(\d\d)(?::(\d\d))?$", str(S.w_["SessionTimeText"].get_text()))
    if not m:
        return None
    a, b, c = m.group(1), m.group(2), m.group(3)
    return int(a) * 3600 + int(b) * 60 + int(c) if c else int(a) * 60 + int(b)


async def game_ratio(real_seconds):
    g0, r0 = GS.get_time_seconds(S.w), GS.get_real_time_seconds(S.w)
    await asyncio.sleep(real_seconds)
    g1, r1 = GS.get_time_seconds(S.w), GS.get_real_time_seconds(S.w)
    return (g1 - g0) / max(r1 - r0, 1e-6)


def xy_dist(a, b):
    return math.hypot(a.x - b.x, a.y - b.y)


def wfn(name):
    # UUserWidget::GetWidgetFromName is C++-only, so find the HUD's named child by object path (<hud>.WidgetTree.<Name>).
    hp = S.hud.get_path_name()
    for sep in (".", ":"):
        try:
            o = ue.find_object(None, hp + sep + "WidgetTree." + name)
        except Exception:
            o = None
        if o:
            return o
    for o in ue.ObjectIterator(ue.Widget):
        p = o.get_path_name()
        if o.get_name() == name and p.startswith(hp) and p[len(hp):len(hp) + 1] in (".", ":"):
            return o
    return None


async def speed_stage():
    R = S.R
    await asyncio.sleep(3.0)  # spawn + BeginPlay + first HUD refresh
    lib = getattr(ue, "WidgetLibrary", None) or ue.WidgetBlueprintLibrary  # UE 5.9 Python name: WidgetLibrary
    huds = lib.get_all_widgets_of_class(S.w, ue.NomadsHudWidget, True)
    R["numbers"]["huds"] = len(huds)
    if len(huds) != 1:
        R["errors"].append("expected 1 HUD widget")
        return False
    S.hud = huds[0]
    S.w_ = {n: wfn(n) for n in NAMES}
    missing = [n for n, v in S.w_.items() if v is None]
    ok("named_widgets", not missing, missing or "all " + str(len(NAMES)))
    if missing:
        return False

    # Defaults: panel hidden, toggle OFF, normal speed, nothing compensated.
    c = customs()
    ok("start_hidden_off", not visible(S.w_["TimeScalePanel"]) and caption(S.w_["TimePanelToggleButton"]) == "Time scale panel: OFF",
       caption(S.w_["TimePanelToggleButton"]))
    ok("start_speed_1", near(dil(), 1.0, 0.001) and c == (1.0, 1.0), [round(dil(), 4), c])
    ok("bar_default_1x", cell_index() == STEPS.index(1.0) and enabled(S.w_["SpeedDownButton"]) and enabled(S.w_["SpeedUpButton"]),
       [cell_index(), enabled(S.w_["SpeedDownButton"]), enabled(S.w_["SpeedUpButton"])])
    ok("bar_labels", [str(S.w_["SpeedCell" + str(i)].get_child_at(0).get_text()) for i in range(len(STEPS))] == ["0.25x", "0.5x", "1x", "1.5x", "2x", "4x", "8x", "16x"],
       [str(S.w_["SpeedCell" + str(i)].get_child_at(0).get_text()) for i in range(len(STEPS))])

    # Open the panel.
    click(S.w_["TimePanelToggleButton"], "HandleTimePanelToggle")
    await asyncio.sleep(0.3)
    ok("open", visible(S.w_["TimeScalePanel"]) and caption(S.w_["TimePanelToggleButton"]) == "Time scale panel: ON"
       and near(dil(), 1.0, 0.001), [caption(S.w_["TimePanelToggleButton"]), round(dil(), 4)])
    ok("session_text", session_seconds() is not None, str(S.w_["SessionTimeText"].get_text()))

    # 16x (top step): world dilation, player compensation, game/real ratio, session clock speed.
    ok("bar_to_16", set_speed(16.0), cell_index())
    await asyncio.sleep(0.2)
    c = customs()
    ok("speed_16", near(dil(), 16.0, 0.01), round(dil(), 3))
    ok("up_arrow_disabled_at_top", not enabled(S.w_["SpeedUpButton"]), enabled(S.w_["SpeedUpButton"]))
    ok("camera_realtime_16", all(x is not None and near(x * dil(), 1.0, 0.01) for x in c), c)
    s0 = session_seconds()
    ratio = await game_ratio(1.0)
    s1 = session_seconds()
    ok("game_ratio_16", 10.0 <= ratio <= 17.0, round(ratio, 2))
    ok("session_runs_fast", s0 is not None and s1 is not None and 8 <= s1 - s0 <= 20, [s0, s1])

    # A nomad ordered to walk still arrives at 16x (status frozen so stamina/needs can't interrupt the walk).
    units = sorted(GS.get_all_actors_of_class(S.w, ue.NomadsUnit), key=lambda u: u.get_name())
    R["numbers"]["nomads"] = len(units)
    if len(units) >= 2:
        a = units[0]
        cands = sorted(units[1:], key=lambda u: abs(xy_dist(u.get_actor_location(), a.get_actor_location()) - 1500.0))
        goal = cands[0].get_actor_location()
        a.get_status().set_frozen(True)
        a.add_stamina(1000.0, True)
        d0 = xy_dist(a.get_actor_location(), goal)
        a.move_to_location(goal)
        best, t = d0, 0.0
        while t < 3.0 and best > 150.0:
            await asyncio.sleep(0.1)
            t += 0.1
            best = min(best, xy_dist(a.get_actor_location(), goal))
        a.get_status().set_frozen(False)
        ok("walk_arrives_16x", best <= 150.0, "start " + str(round(d0)) + " cm, closest " + str(round(best)) + " cm after " + str(round(t, 1)) + " s real")

    # Slow motion.
    ok("bar_to_025", set_speed(0.25), cell_index())
    ok("down_arrow_disabled_at_bottom", not enabled(S.w_["SpeedDownButton"]), enabled(S.w_["SpeedDownButton"]))
    await asyncio.sleep(0.2)
    ok("speed_025", near(dil(), 0.25, 0.01), round(dil(), 4))
    ratio = await game_ratio(1.0)
    ok("game_ratio_025", 0.15 <= ratio <= 0.3, round(ratio, 3))
    ok("camera_realtime_025", all(x is not None and near(x * dil(), 1.0, 0.01) for x in customs()), customs())
    return True


async def pause_stage():
    pause = S.w_["PauseButton"]
    click(pause, "HandlePauseToggle")
    await asyncio.sleep(0.2)
    ok("pause_on", dil() < 0.001 and caption(pause) == "Pause: ON", [dil(), caption(pause)])
    ok("camera_realtime_paused", all(x is not None and near(x * dil(), 1.0, 0.01) for x in customs()), customs())
    s0, g0 = session_seconds(), GS.get_time_seconds(S.w)
    await asyncio.sleep(2.0)
    s1, g1 = session_seconds(), GS.get_time_seconds(S.w)
    ok("session_stopped", s0 is not None and s0 == s1 and g1 - g0 < 0.01, [s0, s1, round(g1 - g0, 5)])

    # While paused: select the nomad farthest from the camera. Camera glides (real time), panel + portrait follow it.
    pc = GS.get_player_controller(S.w, 0)
    pawn = pc.get_controlled_pawn()
    units = GS.get_all_actors_of_class(S.w, ue.NomadsUnit)
    p0 = pawn.get_actor_location()
    u = max(units, key=lambda x: xy_dist(x.get_actor_location(), p0))
    pc.select_and_focus_unit(u)
    await asyncio.sleep(1.5)
    ok("camera_glides_paused", xy_dist(pawn.get_actor_location(), p0) > 100.0, str(round(xy_dist(pawn.get_actor_location(), p0))) + " cm")
    name_text = str(wfn("PortraitNameText").get_text())
    ok("hud_refresh_paused", name_text == str(u.get_nomad_name()), [name_text, str(u.get_nomad_name())])
    studios = GS.get_all_actors_of_class(S.w, ue.NomadsPortraitStudio)
    cap = studios[0].get_components_by_class(ue.SceneCaptureComponent2D)[0] if studios else None
    image = wfn("PortraitImage")
    try:
        brush = image.get_brush().get_editor_property("resource_object")
    except Exception:
        brush = image.get_editor_property("brush").get_editor_property("resource_object")
    ok("portrait_paused", cap is not None and cap.get_editor_property("capture_every_frame") and brush == cap.get_editor_property("texture_target"),
       [len(studios), cap.get_editor_property("capture_every_frame") if cap else None])

    # Bar moved while paused waits for Pause OFF.
    set_speed(2.0)
    await asyncio.sleep(0.2)
    ok("speed_change_while_paused", dil() < 0.001, dil())
    click(pause, "HandlePauseToggle")
    await asyncio.sleep(0.2)
    ok("pause_off_resumes", near(dil(), 2.0, 0.01) and caption(pause) == "Pause: OFF", [round(dil(), 3), caption(pause)])

    # Panel OFF = normal speed, nothing compensated; reopening starts at 1x.
    click(S.w_["TimePanelToggleButton"], "HandleTimePanelToggle")
    await asyncio.sleep(0.2)
    ok("close_resets", near(dil(), 1.0, 0.001) and customs() == (1.0, 1.0) and not visible(S.w_["TimeScalePanel"])
       and caption(S.w_["TimePanelToggleButton"]) == "Time scale panel: OFF", [round(dil(), 4), customs()])
    click(S.w_["TimePanelToggleButton"], "HandleTimePanelToggle")
    await asyncio.sleep(0.2)
    ok("reopen_at_1", cell_index() == STEPS.index(1.0) and near(dil(), 1.0, 0.001) and caption(pause) == "Pause: OFF",
       [cell_index(), round(dil(), 4)])

    # Leave it open at 4x AND paused, then end PIE: exercises the reset in NativeDestruct during teardown.
    set_speed(4.0)
    click(pause, "HandlePauseToggle")
    await asyncio.sleep(0.2)
    S.R["numbers"]["state_at_end_play"] = [round(dil(), 5), caption(pause)]


async def main(stage):
    if stage == "speed":
        S.R = {"checks": {}, "numbers": {}, "errors": []}
        if UES.get_game_world():
            S.R["errors"].append("PIE already running: not touched")
            return json.dumps(S.R)
        level = UES.get_editor_world().get_name()
        if level != "Lvl_Gym":
            S.R["errors"].append("open level is " + level + ", expected Lvl_Gym")
            return json.dumps(S.R)
        LES.editor_request_begin_play()
        t = 0.0
        while UES.get_game_world() is None and t < 30.0:
            await asyncio.sleep(0.5)
            t += 0.5
        S.w = UES.get_game_world()
        if not S.w:
            S.R["errors"].append("PIE did not start")
            return json.dumps(S.R)
        try:
            ready = await speed_stage()
        except Exception as e:
            S.R["errors"].append("exception: " + repr(e)[:200])
            ready = False
        if not ready:
            LES.editor_request_end_play()
        S.R["stage"] = "speed done, run pause next" if ready else "speed FAILED, PIE stopped"
        return json.dumps(S.R)

    if not hasattr(S, "hud") or not UES.get_game_world():
        return json.dumps({"errors": ["run the speed stage first (PIE must be running)"]})
    S.w = UES.get_game_world()
    try:
        await pause_stage()
    except Exception as e:
        S.R["errors"].append("exception: " + repr(e)[:200])
    finally:
        LES.editor_request_end_play()
    for _ in range(20):
        if UES.get_game_world() is None:
            break
        await asyncio.sleep(0.5)
    S.R["numbers"]["pie_stopped"] = UES.get_game_world() is None
    passed = sum(1 for v in S.R["checks"].values() if v.startswith("PASS"))
    S.R["summary"] = str(passed) + "/" + str(len(S.R["checks"])) + " checks passed (PIE stopped)"
    return json.dumps(S.R)


S.main = main  # 2nd call: import sys / await sys.modules["timescale_verify_state"].main("pause")
RESULT = await main("speed")
