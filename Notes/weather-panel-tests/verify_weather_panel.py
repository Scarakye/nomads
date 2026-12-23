# weather-panel-1: PIE check of the Time & weather cheat panel (Notes/weather-panel.md).
# Runs in a SECOND, windowless Editor (not through MCP): see Notes/unreal-mcp-lessons.md "Headless Editor tests".
# It is driven by a Slate tick callback (no top-level await), writes its JSON receipt to RESULT_PATH, then quits the Editor.
# PIE only, nothing is saved.
# Headless-safe: nothing here needs a visible screen (widgets still build and tick with no renderer). Only the eye-check list in
# Notes/weather-panel.md (does it LOOK right: overlap, colours, ground, campfire glow) needs a visible Editor/game window.
# Modelled on Notes/timescale-tests/verify_timescale.py (named widgets found by object path, buttons "clicked" by broadcast).
import json
import sys
import time
import types
import unreal as ue

LES = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
S = sys.modules.setdefault("weatherpanel_verify_state", types.ModuleType("weatherpanel_verify_state"))
RESULT_PATH = "F:/UnrealProjects/Nomads/nomads_v1/Saved/WeatherPanelTest/result.json"
SLIDERS = ["Hour", "DayLength", "ClockRate", "NightEV", "Intensity", "WindStrength", "WindDirection", "Dry", "Melt", "CampRadius", "CampIntensity"]
NAMES = (["WeatherPanel", "WeatherPanelToggleButton", "WeatherContent", "WeatherMissingText", "WeatherNowText",
          "WPDawn", "WPNoon", "WPDusk", "WPMidnight", "WPHoldButton", "WPReducedButton", "WPFunnel", "WPReset",
          "TimePanelToggleButton", "WPClear", "WPRain", "WPSnow", "WPStorm", "WPSand"] + ["WPSlider" + str(i) for i in range(len(SLIDERS))])


class _Sleep:
    """Awaitable that hands control back to the tick driver for t real seconds."""
    def __init__(self, t):
        self.t = t

    def __await__(self):
        yield self.t


async def sleep(t):
    await _Sleep(t)


def ok(name, cond, detail=""):
    S.R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")


def near(a, b, tol=0.02):
    return a is not None and abs(a - b) <= tol


def visible(w):
    return w.get_visibility() != ue.SlateVisibility.COLLAPSED


def caption(btn):
    try:
        return str(btn.get_child_at(0).get_text())
    except Exception as e:
        return "?" + str(e)[:40]


def click(name):
    try:
        S.w_[name].on_clicked.broadcast()
    except Exception:
        S.hud.call_method("Handle" + name)


def slide(i, value):
    """Move slider i like the player would: set the value, then fire its change event."""
    sl = S.w_["WPSlider" + str(i)]
    sl.set_value(value)
    sl.on_value_changed.broadcast(value)


def wfn(name):
    hp = S.hud.get_path_name()
    for sep in (".", ":"):
        try:
            o = ue.find_object(None, hp + sep + "WidgetTree." + name)
        except Exception:
            o = None
        if o:
            return o
    for o in ue.ObjectIterator(ue.Widget):  # fallback: any widget with this name under the HUD
        p = o.get_path_name()
        if o.get_name() == name and p.startswith(hp):
            return o
    return None


def tw():
    for a in ue.GameplayStatics.get_all_actors_of_class(S.w, ue.NomadsTimeWeather):
        return a
    return None


def prop(a, name):
    try:
        return a.get_editor_property(name)
    except Exception:
        return a.get_editor_property("b_" + name)


async def run():
    R = S.R
    await sleep(3.0)
    lib = getattr(ue, "WidgetLibrary", None) or ue.WidgetBlueprintLibrary
    huds = lib.get_all_widgets_of_class(S.w, ue.NomadsHudWidget, True)
    if len(huds) != 1:
        R["errors"].append("expected 1 HUD widget, found " + str(len(huds)))
        return
    S.hud = huds[0]
    R["numbers"]["hud_path"] = S.hud.get_path_name()
    S.w_ = {n: wfn(n) for n in NAMES}
    missing = [n for n, v in S.w_.items() if v is None]
    ok("named_widgets", not missing, missing or "all " + str(len(NAMES)))
    if missing:
        return
    a = tw()
    ok("actor_found", a is not None)
    if a is None:
        return

    # 1. starts closed; the toggle opens it
    ok("start_closed", not visible(S.w_["WeatherPanel"]) and caption(S.w_["WeatherPanelToggleButton"]) == "Time & weather panel: OFF",
       caption(S.w_["WeatherPanelToggleButton"]))
    start = {k: prop(a, k) for k in ["day_seconds", "clock_rate", "night_ev100", "wind", "dry_seconds", "melt_seconds",
                                       "campfire_radius", "campfire_intensity", "hold_clock", "reduced_effects"]}
    click("WeatherPanelToggleButton")
    await sleep(0.4)
    ok("opens", visible(S.w_["WeatherPanel"]) and caption(S.w_["WeatherPanelToggleButton"]).endswith("ON"))
    R["numbers"]["start_hour"] = prop(a, "hour")

    # 2. live hour: sliders follow the running clock
    h0 = S.w_["WPSlider0"].get_value()
    await sleep(1.5)
    ok("hour_slider_follows_clock", S.w_["WPSlider0"].get_value() != h0 or prop(a, "hold_clock"), [h0, S.w_["WPSlider0"].get_value()])

    # 3. time controls
    click("WPHoldButton")
    await sleep(0.3)
    ok("hold_on", prop(a, "hold_clock") is True and caption(S.w_["WPHoldButton"]) == "Hold clock: ON", caption(S.w_["WPHoldButton"]))
    slide(0, 3.5)
    ok("hour_slider", near(prop(a, "hour"), 3.5, 0.05), prop(a, "hour"))
    click("WPDusk"); await sleep(0.3)
    ok("quick_dusk", near(prop(a, "hour"), 18.0, 0.05), prop(a, "hour"))
    click("WPNoon"); click("WPDawn"); click("WPMidnight"); await sleep(0.3)
    ok("quick_midnight", near(prop(a, "hour"), 0.0, 0.05) or near(prop(a, "hour"), 24.0, 0.05), prop(a, "hour"))
    slide(1, 120);  ok("day_length", near(prop(a, "day_seconds"), 120, 0.5), prop(a, "day_seconds"))
    slide(2, 4.0);  ok("clock_rate", near(prop(a, "clock_rate"), 4.0), prop(a, "clock_rate"))
    slide(3, 3.0);  ok("night_ev", near(prop(a, "night_ev100"), 3.0), prop(a, "night_ev100"))

    # 4. weather: instant, ground jumps at once, clear removes it at once
    click("WPSnow"); await sleep(0.3)
    ok("snow_instant", near(prop(a, "settled_snow"), 1.0, 0.05), prop(a, "settled_snow"))
    ok("snow_button_green", S.w_["WPSnow"].get_editor_property("background_color").g > 0.4)
    click("WPRain"); await sleep(0.3)
    ok("rain_instant", prop(a, "wetness") > 0.7, prop(a, "wetness"))
    click("WPStorm"); await sleep(0.3)
    ok("storm_wet", prop(a, "wetness") > 0.9, prop(a, "wetness"))
    click("WPClear"); await sleep(0.3)
    ok("clear_dries_at_once", prop(a, "wetness") < 0.05 and prop(a, "settled_snow") < 0.05, [prop(a, "wetness"), prop(a, "settled_snow")])
    click("WPSand"); await sleep(0.3)
    slide(4, 0.5);  # intensity re-applies the active weather
    await sleep(0.3)
    ok("intensity_slider", near(a.get_weather_intensity(), 0.5), a.get_weather_intensity())
    slide(5, 400);  slide(6, 90)
    w = prop(a, "wind")
    ok("wind_strength_dir", near(w.x, 0.0, 2) and near(w.y, 400, 2), [w.x, w.y])
    click("WPReducedButton"); await sleep(0.3)
    ok("reduced_on", prop(a, "reduced_effects") is True)
    click("WPFunnel"); await sleep(0.3)
    ok("funnel_switches_to_sand", a.get_weather_target() == ue.NomadsWeather.SAND)
    slide(7, 5);  ok("dry_time", near(prop(a, "dry_seconds"), 5, 0.1), prop(a, "dry_seconds"))
    slide(8, 9);  ok("melt_time", near(prop(a, "melt_seconds"), 9, 0.1), prop(a, "melt_seconds"))

    # 4b. normal SetWeather still blends (no jump): snow over 8 s must NOT show full ground snow after 0.5 s
    a.set_weather(ue.NomadsWeather.CLEAR, 1.0, 0.0)
    a.set_weather_instant(ue.NomadsWeather.CLEAR, 1.0)
    a.set_weather(ue.NomadsWeather.SNOW, 1.0, 8.0)
    samples = []
    for _ in range(5):
        await sleep(0.1)
        samples.append([round(prop(a, "settled_snow"), 4), round(a.get_weather_intensity(), 3), round(S.w_["WPSlider4"].get_value(), 3)])
    R["numbers"]["blend_samples_snow_intensity_slider"] = samples
    ok("normal_weather_still_blends", prop(a, "settled_snow") < 0.3, prop(a, "settled_snow"))
    a.set_weather_instant(ue.NomadsWeather.CLEAR, 1.0)

    # 4c. QA break attempts (added by QA 2026-12-22)
    # panel opened/closed/opened: 21 toggles from "open" must end closed, 20 more open again, never stuck
    for _ in range(21):
        click("WeatherPanelToggleButton")
    await sleep(0.3)
    ok("qa_toggle_spam_odd_closed", not visible(S.w_["WeatherPanel"]) and caption(S.w_["WeatherPanelToggleButton"]).endswith("OFF"), caption(S.w_["WeatherPanelToggleButton"]))
    click("WeatherPanelToggleButton"); await sleep(0.3)
    ok("qa_toggle_reopens", visible(S.w_["WeatherPanel"]))
    # same button many times, then a different one
    for _ in range(30):
        click("WPStorm")
    await sleep(0.3)
    ok("qa_storm_spam", a.get_weather_target() == ue.NomadsWeather.STORM and prop(a, "wetness") > 0.9, [prop(a, "wetness")])
    # new order halfway through a blend: normal 8 s snow blend, then Clear button mid-way must clear at once
    a.set_weather(ue.NomadsWeather.SNOW, 1.0, 8.0)
    await sleep(0.5)
    click("WPClear"); await sleep(0.3)
    ok("qa_clear_mid_blend", a.get_weather_target() == ue.NomadsWeather.CLEAR and prop(a, "settled_snow") < 0.05 and prop(a, "wetness") < 0.05,
       [prop(a, "settled_snow"), prop(a, "wetness")])
    # night + storm, clock held
    click("WPHoldButton") if not prop(a, "hold_clock") else None
    click("WPMidnight"); click("WPStorm"); await sleep(0.4)
    ok("qa_night_storm", (near(prop(a, "hour"), 0.0, 0.1) or near(prop(a, "hour"), 24.0, 0.1)) and a.get_weather_target() == ue.NomadsWeather.STORM
       and prop(a, "wetness") > 0.9, [prop(a, "hour"), prop(a, "wetness")])
    # fast clock (16x) with clock running: Dusk button still lands on dusk (clock released)
    if prop(a, "hold_clock"):
        click("WPHoldButton")
    slide(2, 16.0); click("WPDusk"); await sleep(0.05)
    ok("qa_dusk_at_16x", abs(((prop(a, "hour") - 18.0) + 12) % 24 - 12) < 2.0 and near(prop(a, "clock_rate"), 16.0, 0.5), [prop(a, "hour"), prop(a, "clock_rate")])
    # paused game: panel clicks must still apply
    ue.GameplayStatics.set_game_paused(S.w, True)
    await sleep(0.3)
    click("WPSnow"); await sleep(0.3)
    ok("qa_snow_while_paused", a.get_weather_target() == ue.NomadsWeather.SNOW and prop(a, "settled_snow") > 0.9, [prop(a, "settled_snow")])
    click("WPClear"); await sleep(0.3)
    ok("qa_clear_while_paused", prop(a, "settled_snow") < 0.05, prop(a, "settled_snow"))
    ue.GameplayStatics.set_game_paused(S.w, False)
    slide(2, 1.0)
    # intensity 0 then weather click: A3 says full intensity again
    slide(4, 0.0); click("WPRain"); await sleep(0.3)
    ok("qa_rain_after_zero_intensity", a.get_weather_intensity() > 0.5, a.get_weather_intensity())

    # 5. campfire hook (only counts when the level has a campfire light created by the actor)
    pl = ue.PointLightComponent
    def fires():
        out = []
        for act in ue.GameplayStatics.get_all_actors_of_class(S.w, ue.Actor):
            for c in act.get_components_by_class(pl):
                if str(c.get_name()).startswith("PointLightComponent") and abs(c.get_editor_property("attenuation_radius") - start["campfire_radius"]) < 1:
                    out.append(c)
        return out
    before = fires()
    R["numbers"]["campfire_lights_at_default"] = len(before)
    slide(9, 1500); slide(10, 2500)
    ok("campfire_values", near(prop(a, "campfire_radius"), 1500, 1) and near(prop(a, "campfire_intensity"), 2500, 1))
    if before:
        ok("campfire_lights_updated", all(near(c.get_editor_property("attenuation_radius"), 1500, 1) and near(c.get_editor_property("intensity"), 2500 * a.get_campfire_exposure_scale(), 1) for c in before),
           [(c.get_editor_property("attenuation_radius"), c.get_editor_property("intensity")) for c in before][:3])
    else:
        R["numbers"]["campfire_note"] = "no actor-made campfire light found in the level: lights check NOT done"

    # 6. closing leaves settings; reset restores the start values
    slide(2, 4.0)  # QA: 4c leaves the rate at 1.0, so set a non-default value before closing
    click("WeatherPanelToggleButton"); await sleep(0.3)
    ok("close_keeps_settings", not visible(S.w_["WeatherPanel"]) and near(prop(a, "clock_rate"), 4.0), [visible(S.w_["WeatherPanel"]), prop(a, "clock_rate")])
    click("WeatherPanelToggleButton"); await sleep(0.3)
    click("WPReset"); await sleep(0.5)
    back = {k: prop(a, k) for k in start}
    ok("reset_restores", all(near(float(back[k]) if not hasattr(back[k], "x") else back[k].x,
                                  float(start[k]) if not hasattr(start[k], "x") else start[k].x, 0.5) for k in start), [back, start])
    ok("reset_weather", a.get_weather_target() == prop(a, "start_weather"), a.get_weather_target())

    # 6b. overlap check by geometry (HighResShot does not draw UMG): weather panel + time-scale panel + cheat column + log + lists open
    if "TimePanelToggleButton" in S.w_:
        click("TimePanelToggleButton")
    click("WPSnow")
    await sleep(1.0)
    vp = ue.WidgetLayoutLibrary.get_viewport_size(S.w)
    R["numbers"]["viewport"] = [vp.x, vp.y]
    rects = {}
    for n in ["WeatherPanel", "TimeScalePanel", "CheatColumn", "LogPanel", "NomadListPanel", "InfoPanel", "StatusPanel"]:
        w = wfn(n)
        if w is None or not visible(w):
            continue
        g = w.get_cached_geometry()
        lib = getattr(ue, "SlateLibrary", None) or ue.SlateBlueprintLibrary  # UE 5.9 Python drops "Blueprint" from the name
        size = lib.get_local_size(g)
        p0 = lib.local_to_absolute(g, ue.Vector2D(0, 0))
        p1 = lib.local_to_absolute(g, size)
        top = p0
        size = ue.Vector2D(p1.x - p0.x, p1.y - p0.y)  # absolute (screen) size
        rects[n] = [round(top.x), round(top.y), round(top.x + size.x), round(top.y + size.y)]
    R["numbers"]["rects_x0y0x1y1"] = rects
    hits = []
    names = list(rects)
    for i in range(len(names)):
        for j in range(i + 1, len(names)):
            A, B = rects[names[i]], rects[names[j]]
            if A[0] < B[2] and B[0] < A[2] and A[1] < B[3] and B[1] < A[3] and "WeatherPanel" in (names[i], names[j]):
                hits.append([names[i], names[j]])
    if any(r[2] - r[0] > 1 for r in rects.values()):
        ok("weather_panel_no_overlap", "WeatherPanel" in rects and not hits, hits or "none")
    else:  # headless offscreen: widgets have no painted geometry (all zero) and the viewport is not 1920x1080
        R["numbers"]["overlap_note"] = "NOT CHECKED headless: cached geometry is empty. Eye-check at 1080p."

    # 7. missing actor: destroy it, panel must show the message and not crash
    a.destroy_actor()
    await sleep(0.6)
    R["numbers"]["hud_ticks_headless_note"] = "if hour_slider_follows_clock / missing_actor_message fail with -nullrhi, widgets are not ticked without a renderer: use -RenderOffscreen"
    ok("missing_actor_message", visible(S.w_["WeatherMissingText"]) and not visible(S.w_["WeatherContent"]))
    click("WPRain")  # must be a safe no-op


async def main():
    S.R = {"checks": {}, "numbers": {}, "errors": []}
    if UES.get_game_world():
        S.R["errors"].append("PIE already running: not touched")
        return
    if UES.get_editor_world().get_name() != "Lvl_Gym":
        S.R["errors"].append("open level is " + UES.get_editor_world().get_name() + ", expected Lvl_Gym")
        return
    LES.editor_request_begin_play()
    t = 0.0
    while UES.get_game_world() is None and t < 60.0:
        await sleep(0.5)
        t += 0.5
    S.w = UES.get_game_world()
    if not S.w:
        S.R["errors"].append("PIE did not start")
        return
    try:
        try:
            ue.GameplayStatics.get_all_actors_of_class(S.w, ue.NomadsDiscovery)[0].set_reveal_all(True)  # fog of war is on since 05:42 UTC 2026-12-23
        except Exception as e:
            S.R["errors"].append("reveal_all: " + repr(e)[:100])
        await run()
    except Exception as e:
        import traceback
        S.R["errors"].append("exception: " + repr(e)[:200] + " | " + traceback.format_exc()[-400:])
    finally:
        LES.editor_request_end_play()
    await sleep(2.0)
    passed = sum(1 for v in S.R["checks"].values() if v.startswith("PASS"))
    S.R["summary"] = str(passed) + "/" + str(len(S.R["checks"])) + " checks passed (PIE stopped)"


# ---- tick driver: advances the coroutine whenever its sleep has elapsed, writes the receipt, quits the Editor ----
import os
_co = main()
_wake = [time.time() + 5.0]  # let the Editor finish loading first
_handle = [None]


def _finish():
    try:
        os.makedirs(os.path.dirname(RESULT_PATH), exist_ok=True)
        open(RESULT_PATH, "w").write(json.dumps(S.R, indent=1))
    finally:
        ue.unregister_slate_post_tick_callback(_handle[0])
        ue.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")


def _tick(dt):
    if time.time() < _wake[0]:
        return
    try:
        _wake[0] = time.time() + float(_co.send(None))
    except StopIteration:
        _finish()
    except Exception as e:
        S.R.setdefault("errors", []).append("driver: " + repr(e)[:200])
        _finish()


S.R = {"checks": {}, "numbers": {}, "errors": []}
_handle[0] = ue.register_slate_post_tick_callback(_tick)
