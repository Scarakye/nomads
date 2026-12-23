# T1, fix round 1: proves the cause of the flash (an outlined object changes the brightness of the whole picture) and tries the fix WITHOUT saving it.
#  1. as built   2. with the engine's pre-exposure held at 1: the flash must go if the cause is right   3. the fix on M_ResourceHighlight, in memory only.
# Run:  bash run.sh probe_hover probe_hover/index.json "MS2 T1 cause and fix of the flash" 300     then:  bash analyse_motion.sh probe_hover
# Read the "T1 hover_..." lines only: there are no films in it, so its RESULT line is always RED.
import os, sys
os.environ["MOTION_IMPORT"] = "1"
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
for m in ("measure_motion", "game_driver"): sys.modules.pop(m, None)
import measure_motion as M
import unreal as ue
D = M.D
OUT = M.OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/probe_hover/"


async def both(tag):
    for hour, label in ((12, "midday"), (6, "morning"), (0, "night")):
        await D.state(hour, M.W.CLEAR, 0.5)
        await M.hover(label + tag, S["home"], S["camp"])


async def body():
    global S
    S = await M.prepare()
    if not S: return
    await both("")
    D.cmd("r.EyeAdaptation.PreExposureOverride 1"); await both("_cause"); D.cmd("r.EyeAdaptation.PreExposureOverride 0")
    mat = ue.load_asset("/Game/Nomads/LookDev/M_ResourceHighlight")
    mat.set_editor_property("disable_pre_exposure_scale", True)
    ue.MaterialEditingLibrary.recompile_material(mat)  # never saved: this Editor closes at the end
    await D.sleep(20.0)
    await both("_fixed")
    D.cmd("t.OverrideFPS 0")
    await D.until(lambda: all(os.path.exists(OUT + x["file"]) for x in M.HOVER), 30.0)

D.start(body, OUT + "index.json")
