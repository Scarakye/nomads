# T1, fix round 1: what moves when the ground "drifts" during a pan or a name click? One run, exposure held. Read by analyse_probe.py.
#  A. Films (pan, click; midday, 06:00) and for every 6th picture its still twin: the camera parked at exactly the same spot, settled for 1.5 s.
#     Moving minus twin = real change of light. Twin against twin = only the place on the screen (view angle).
#  B. Still camera, one effect off at a time: which one makes the ground darker towards one side of the screen?
#     And the films with automatic exposure: the new measure must see that one fail.
#  C. If there is time (before 420 s): the films again without motion blur, and without bounced light: what does the rest come from?
# Run:  bash run.sh probe_motion probe_motion/index.json "MS2 T1 cause of the drift" 600     then:  bash analyse_motion.sh probe_motion
import os, sys, time
os.environ["MOTION_IMPORT"] = "1"
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
for m in ("measure_motion", "game_driver"): sys.modules.pop(m, None)
import measure_motion as M
import unreal as ue
D, W, frames = M.D, M.W, M.frames
OUT = M.OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/probe_motion/"
N = D.R["numbers"]
TWINS, STILLS, EV = M.TWINS, N.setdefault("stills", []), N.setdefault("held_ev", {})
OFF = [("nothing", [], []), ("shine", ["ShowFlag.Specular 0"], ["ShowFlag.Specular 2"]), ("reflections", ["r.Lumen.Reflections.Allow 0"], ["r.Lumen.Reflections.Allow 1"]),
       ("bounced light", ["r.Lumen.DiffuseIndirect.Allow 0"], ["r.Lumen.DiffuseIndirect.Allow 1"]), ("sky light", ["ShowFlag.SkyLighting 0"], ["ShowFlag.SkyLighting 2"]),
       ("bloom", ["ShowFlag.Bloom 0"], ["ShowFlag.Bloom 2"]), ("local exposure", ["ShowFlag.LocalExposure 0"], ["ShowFlag.LocalExposure 2"]),
       ("vignette", ["ShowFlag.Vignette 0"], ["ShowFlag.Vignette 2"]), ("nothing again", [], [])]


async def body():
    t0 = time.time()
    pawn, pc, tw = D.C["pawn"], D.C["pc"], D.C["tw"]
    S = await M.prepare()
    if not S: return
    button = M.row_button(str(S["nomad"].get_nomad_name()))
    pan = lambda i: pawn.pan(S["left"], 1.0 / M.FPS) if 3 <= i < 3 + M.PAN_FRAMES else None
    click = lambda i: button.on_clicked.broadcast() if i == 3 else None

    async def both(label, tag, every):
        pc.clear_selection(); pawn.focus_on_location(S["side"], 0.0); await frames(240)
        n = "pan_%s%s" % (label, tag)
        await M.film(n, S["camp"], 3 + M.PAN_FRAMES + 20, pan); await M.twins(n, S["camp"], every)
        pawn.focus_on_location(S["home"], 0.0); await frames(240)
        n = "click_%s%s" % (label, tag)
        await M.film(n, S["camp"] + S["far"], 73, click); await M.twins(n, S["camp"] + S["far"], every)

    for hour, label in ((12, "midday"), (6, "morning")):
        await D.state(hour, W.CLEAR, 0.0)
        EV[label] = [round(tw.get_held_ev100(), 4), round(tw.get_editor_property("hour"), 4)]
        await both(label, "_all", 6)
        S["held"].set_editor_property("blend_weight", 0.0); await both(label, "_auto", 12); S["held"].set_editor_property("blend_weight", 1.0)
        pc.clear_selection(); pawn.focus_on_location(S["home"], 0.0); await frames(120)
        for what, on, back in OFF:
            for c in on: D.cmd(c)
            await frames(90)
            STILLS.append(dict(hour=label, off=what, **await M.picture("still_%s_%s.png" % (label, what.replace(" ", "")), S["camp"])))
            for c in back: D.cmd(c)
        EV[label] += [round(tw.get_held_ev100(), 4), round(tw.get_editor_property("hour"), 4)]
    skipped = N.setdefault("skipped", [])
    for hour, label in ((6, "morning"), (12, "midday")):
        await D.state(hour, W.CLEAR, 0.0)
        for tag, on, back in (("_nobounce", "r.Lumen.DiffuseIndirect.Allow 0", "r.Lumen.DiffuseIndirect.Allow 1"), ("_noblur", "ShowFlag.MotionBlur 0", "ShowFlag.MotionBlur 2")):
            if time.time() - t0 > 420: skipped.append(label + tag); continue
            D.cmd(on); await both(label, tag, 12); D.cmd(back)
    N["seconds"] = round(time.time() - t0)
    D.cmd("t.OverrideFPS 0")
    await D.until(lambda: all(os.path.exists(OUT + x["file"]) for x in TWINS + STILLS), 30.0)

D.start(body, OUT + "index.json")
