# T1 + T7: which fixed exposure looks like today's automatic one, per hour, weather and place; and how white the ground gets around the fires at dawn.
# Pictures + index go to Saved/QA/ms2-world-hud/<tag>/; analyse_exposure.py reads them. EXPO_CASE = sweep | fires | steady | moon, or several with commas, or both (= all)
import json, os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
import game_driver as D
import unreal as ue
W = ue.NomadsWeather
TAG = os.environ.get("EXPO_TAG", "before")
CASE = os.environ.get("EXPO_CASE", "both")
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/%s/" % TAG
IDX = D.R["numbers"].setdefault("shots", [])
FIXED = (-5, -3, -1, 1)


def expose(ev=None, fast=True):
    """ev=None: the game's own exposure, adapting fast. A number: held at that EV100."""
    s = D.C["cam"].get_editor_property("post_process_settings")
    s.set_editor_property("override_auto_exposure_speed_up", fast); s.set_editor_property("auto_exposure_speed_up", 20.0)
    s.set_editor_property("override_auto_exposure_speed_down", fast); s.set_editor_property("auto_exposure_speed_down", 20.0)
    for k in ("min", "max"):
        s.set_editor_property("override_auto_exposure_%s_brightness" % k, ev is not None)
        s.set_editor_property("auto_exposure_%s_brightness" % k, float(ev or 0))
    D.C["cam"].set_editor_property("post_process_settings", s)


async def snap(name, **info):
    await D.shot(OUT + name + ".png")
    IDX.append(dict(file=name + ".png", **info))


async def sweep():
    home = D.camp()
    spots = {"home": home, "east": home + ue.Vector(0, 2500, 0), "north": home + ue.Vector(2500, 0, 0), "west": home + ue.Vector(0, -2500, 0)}
    states = [(h, W.CLEAR) for h in (3, 4, 5, 6, 8, 10, 12, 14, 16, 17.5, 18.5, 19.2)] + [(h, w) for w in (W.RAIN, W.SNOW, W.STORM, W.SAND) for h in (12, 6)]
    for h, w in states:
        for spot, p in spots.items():
            if spot != "home" and (h, w) not in ((12, W.CLEAR), (6, W.CLEAR), (12, W.STORM)): continue
            await D.aim(p, 2500)
            await D.state(h, w, 0.3)
            expose(None); await D.sleep(1.2)
            tag = "s_%s_%s_%s" % (h, str(w).split(".")[-1].split(":")[0].strip("<> "), spot)
            await snap(tag + "_auto", kind="sweep", hour=h, weather=tag.split("_")[2], spot=spot, ev=None)
            for ev in FIXED:
                expose(ev); await D.sleep(0.25)
                await snap(tag + "_ev%d" % ev, kind="sweep", hour=h, weather=tag.split("_")[2], spot=spot, ev=ev)
    expose(None)


async def fires():
    found, tw = {}, D.C["tw"]
    base = tw.get_editor_property("campfire_intensity")
    for a in D.GS.get_all_actors_of_class(D.C["w"], ue.Actor):
        n = a.get_class().get_name()
        if n.startswith("BP_Campfire_"): found[n.split("_")[2]] = a
    D.R["numbers"]["fires"] = sorted(found)
    expose(None)
    for size, a in found.items():
        for arm in (800, 2500, 6000):
            await D.aim(a.get_actor_location(), arm)
            for h in (0, 4, 5, 6, 7, 8):
                await D.state(h, W.CLEAR, 1.3)
                await snap("f_%s_%d_%s" % (size, arm, h), kind="fire", size=size, arm=arm, hour=h)
                if not h: continue
                tw.set_editor_property("campfire_intensity", 0.0); await D.sleep(0.7)  # the same view without fire light: pale things are bright too
                await snap("f_%s_%d_%s_off" % (size, arm, h), kind="fire", size=size, arm=arm, hour=-h)
                tw.set_editor_property("campfire_intensity", base)


async def moon():
    """T14: how strong moonlight must be. A little sun in the midnight key gives the same light as the moonlight switch."""
    tw = D.C["tw"]
    D.reveal(False)
    expose(None)
    far = max(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_actor_location().distance(D.camp()))
    u = far.get_actor_location() + ue.Vector(3000, 0, 0)  # away from the fires: one nomad alone in the dark
    far.set_actor_location(u, False, True)
    default = tw.get_editor_property("moon_strength")
    for spot, p, arm in (("alone", u, 1500), ("camp", D.camp(), 2500)):
        await D.aim(p, arm)
        for m in (0.0, 0.2, 0.3, 0.4, 0.6):
            tw.set_editor_property("moonlight", m > 0)
            tw.set_editor_property("moon_strength", m)
            await D.state(0, W.CLEAR, 1.5)
            await snap("m_%s_%s" % (spot, m), kind="moon", spot=spot, moon=m)
    tw.set_editor_property("moonlight", False); tw.set_editor_property("moon_strength", default)


async def steady():
    """T1: does the brightness change while the camera pans or stands still? "auto" = the hold switched off: the control, it must show the flicker."""
    D.reveal(False)
    expose(None, False)
    pp = [c for c in D.C["tw"].get_components_by_class(ue.PostProcessComponent) if "HeldExposure" in c.get_name()][0]
    home = D.camp()
    edge = home + ue.Vector(0, 4500, 0)  # mostly dark, unexplored map
    for mode in ("held", "auto"):
        pp.set_editor_property("blend_weight", 1.0 if mode == "held" else 0.0)
        for name, h, w in (("midday", 12, W.CLEAR), ("morning", 6, W.CLEAR), ("night_moon", 0, W.CLEAR)):
            if os.environ.get("EXPO_STEADY", name) != name: continue
            D.C["tw"].set_editor_property("moonlight", name == "night_moon")
            await D.aim(edge, 2500); await D.state(h, w, 5.0)
            D.C["pawn"].focus_on_location(home, 0.0); await D.sleep(0.15)
            for i in range(8):  # the same view, right after a jump from the dark edge
                await snap("p_%s_%s_%d" % (mode, name, i), kind="steady", mode=mode, case=name, i=i, ev=D.C["tw"].get_held_ev100())
    pp.set_editor_property("blend_weight", 1.0); D.C["tw"].set_editor_property("moonlight", False)


async def body():
    D.calm(); D.reveal(True)
    D.cmd("DisableAllScreenMessages")
    if CASE == "both" or "sweep" in CASE.split(","): await sweep()
    if CASE == "both" or "fires" in CASE.split(","): await fires()
    if CASE == "both" or "steady" in CASE.split(","): await steady()
    if CASE == "both" or "moon" in CASE.split(","): await moon()

D.start(body, OUT + "index.json")
