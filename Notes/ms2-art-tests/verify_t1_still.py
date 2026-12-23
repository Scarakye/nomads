# MS2 T1, the still-camera part. HEADLESS, QA 2026-12-23. Part 1 of 2 (pictures); part 2: analyse_t1.py.
# Done when (T1): "no flicker in a still camera at midday, clear, and at night in rain". (Lane B's own steadiness test covers a 45 m camera jump; the 14 ms GPU number is lane B's
# measure_perf.py, run alone: see Notes/qa.md.) Here: camera still, nothing moving, 10 pictures 0.4 s apart per case, whole-picture brightness must not wobble.
# Result: nomads_v1/Saved/QA/ms2-art/t1.json (+ t1_images.json). Run: bash Notes/qa-harness/run_ms2_art.sh t1_still
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import art_common as A
from art_common import H, N, V, ue, GS

# The campfire lights flicker on purpose (MS1 T14, CampfireFlicker 1 = 92..108 %). That is not the T1 flicker, so the judged cases switch it off; one night case keeps it on and is only recorded.
CASES = (("midday_clear", 12.0, ue.NomadsWeather.CLEAR, 0.0), ("night_rain", 0.0, ue.NomadsWeather.RAIN, 0.0), ("midday_rain", 12.0, ue.NomadsWeather.RAIN, 0.0),
         ("night_rain_with_fire_flicker", 0.0, ue.NomadsWeather.RAIN, 1.0))


async def body():
    w = await A.pie("t1", reveal=False, hour=12.0)  # fog ON: the fog pass is the last thing drawn and a flicker source (T8 note)
    if not w:
        H.ok("pie_started", False)
        return
    tw = A.C["tw"]
    A.hold_all_units(V(5200, -3800, 0))
    cp = next(a for a in A.actors(ue.Actor) if a.get_class().get_name().startswith("BP_Campfire_Medium")).get_actor_location()
    hero = sorted(A.actors(ue.NomadsUnit), key=lambda u: u.get_name())[0]
    hero.teleport(V(cp.x + 300, cp.y, cp.z + 100), hero.get_actor_rotation())  # near a fire so there is something lit to flicker, and a seen area
    await A.aim(V(cp.x, cp.y, 0), 2500)
    N["cases"] = {}
    for name, hour, wx, fl in CASES:
        tw.set_editor_property("campfire_flicker", fl)
        tw.set_hour(hour)
        tw.set_weather_instant(wx, 1.0)
        await H.sleep(2.0)
        tags = []
        for i in range(10):
            tags.append("%s_%d" % (name, i))
            await A.shot(tags[-1])
            await H.sleep(0.4)
        N["cases"][name] = dict(tags=tags, ev100=tw.get_held_ev100())
    tw.set_editor_property("campfire_flicker", 1.0)
    N["picture_dir"] = A.C["folder"]
    await H.end_pie()


H.start(body, A.OUT + "/t1.json")
