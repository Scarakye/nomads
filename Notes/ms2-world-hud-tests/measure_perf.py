# T1: GPU time per frame at 1920x1080 by day, night and in rain, and what each setting costs. PERF_CASE=base only measures the states.
import json, os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
import game_driver as D
import unreal as ue
W = ue.NomadsWeather
N = D.R["numbers"]
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/Agent/"
TAG = os.environ.get("PERF_TAG", "before")


async def perf(name, seconds=3.0):
    f = OUT + "t1_" + name + ".perf.json"
    if os.path.exists(f): os.remove(f)
    D.cmd("Agent.PerfCapture %s t1_%s" % (seconds, name))
    await D.until(lambda: os.path.exists(f), seconds + 10)
    await D.sleep(0.3)
    try:
        j = json.load(open(f))
        N[name] = {k: [j[k]["p50"], j[k]["p95"]] for k in ("frame_ms", "game_ms", "render_ms", "gpu_ms")}
        N.setdefault("context", j["context"])
    except Exception as e: D.R["errors"].append(name + ": " + repr(e)[:100])


TRY = [  # name, commands on, commands back
    ("tsr_history_100", ["r.TSR.History.ScreenPercentage 100"], ["r.TSR.History.ScreenPercentage 200"]),
    ("aa_high", ["sg.AntiAliasingQuality 2"], ["sg.AntiAliasingQuality 3"]),
    ("shadow_high", ["sg.ShadowQuality 2"], ["sg.ShadowQuality 3"]),
    ("gi_high", ["sg.GlobalIlluminationQuality 2"], ["sg.GlobalIlluminationQuality 3"]),
    ("reflection_high", ["sg.ReflectionQuality 2"], ["sg.ReflectionQuality 3"]),
    ("post_high", ["sg.PostProcessQuality 2"], ["sg.PostProcessQuality 3"]),
    ("effects_high", ["sg.EffectsQuality 2"], ["sg.EffectsQuality 3"]),
    ("lumen_software", ["r.Lumen.HardwareRayTracing 0"], ["r.Lumen.HardwareRayTracing 1"]),
    ("screen_85", ["r.ScreenPercentage 85"], ["r.ScreenPercentage 0"]),
]


async def body():
    N["vsync_in_game"] = ue.SystemLibrary.get_console_variable_int_value("r.VSync")  # T1: 1. Off below, to measure
    D.cmd("t.MaxFPS 0"); D.cmd("r.VSync 0"); D.cmd("r.GPUCsvStatsEnabled 1")
    N["scale"] = str(D.C["pc"].get_viewport_size())
    home = D.camp()
    for arm in (2500, 6000):
        await D.aim(home, arm)
        for name, h, w in (("day", 12, W.CLEAR), ("night", 0, W.CLEAR), ("rain", 12, W.RAIN), ("night_rain", 0, W.RAIN)):
            await D.state(h, w, 2.0)
            await perf("%s_%s_%d" % (TAG, name, arm))
            if arm == 2500:
                D.cmd("csvprofile frames=100"); await D.sleep(3.0)
    if os.environ.get("PERF_CASE") == "base": return
    await D.aim(home, 2500)
    await D.state(12, W.CLEAR, 2.0)
    await perf("try_none")
    for name, on, off in TRY:
        for c in on: D.cmd(c)
        await D.sleep(1.5)
        await perf("try_" + name)
        for c in off: D.cmd(c)
        await D.sleep(0.5)
    await perf("try_none_again")

D.start(body, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/perf_%s.json" % TAG)
