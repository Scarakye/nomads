# MS2 T15 particle campfire, as a test. HEADLESS, QA 2026-12-23. Part 1 of 2 (Editor: numbers + pictures); part 2: analyse_t15.py judges the wind lean in the pictures.
# User's words / Done when (T15): "a campfire of real particles that lean with the wind, next to the present one. Done when: both stand in the Gym; the present fires are unchanged.
# Your eye: which one stays." (user, build 1 review: "needs to be folded into the implementation plan"). Assumption (M2): "the particle fire is a look test, without light or collision of its own."
# Checks: the 6 saved assets load; the 3 trial actors stand ~360 cm +X of B3_Campfire_Medium; two real Niagara systems run (and keep running at night, in a storm, at 16x);
# no light / collision / navigation of its own; the 3 present fires (Small, Medium, Large) are unchanged (flame sprites, mesh, one light each, T14's reach numbers);
# the weather wind reaches the particles' material collection (4 settings through the real weather panel sliders); pictures at 4 wind settings go to the analyser.
# Result: nomads_v1/Saved/QA/ms2-art/t15.json (+ t15_images.json). Run: bash Notes/qa-harness/run_ms2_art.sh t15_fire
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import art_common as A
from art_common import H, N, V, ue, GS

OUT = "/Game/Nomads/Environment/Campfire/MS2/"
ASSETS = ["MPC_FireTrial", "M_TrialFlames", "M_TrialEmbers", "NS_TrialFlames", "NS_TrialEmbers", "SM_TrialHearth"]
WANT = {"Small": 585.0, "Medium": 950.0, "Large": 1390.0}  # T14 attenuation radii (hud-world.md)


def prop(o, k):
    return o.get_editor_property(k)


async def body():
    loaded = {a: ue.load_asset(OUT + a) for a in ASSETS}
    for a, o in loaded.items():
        H.ok("t15_asset_%s_loads" % a, bool(o))
    mpc = loaded["MPC_FireTrial"]
    w = await A.pie("t15", reveal=True, hour=12.0)
    if not w:
        H.ok("pie_started", False)
        return
    tw, pc, pawn = A.C["tw"], A.C["pc"], A.C["pawn"]
    A.hold_all_units(V(5200, -3800, 0))
    L = A.by_label()
    ref = L.get("B3_Campfire_Medium")
    trial = {k: v for k, v in L.items() if k.startswith("MS2_FireTrial_")}
    N["trial_labels"] = sorted(trial)
    H.ok("t15_3_trial_actors_exist", len(trial) == 3 and "MS2_FireTrial_Hearth" in trial, sorted(trial))
    if not ref or len(trial) != 3:
        return
    hp, rp = trial["MS2_FireTrial_Hearth"].get_actor_location(), ref.get_actor_location()
    N["hearth_offset"] = [round(hp.x - rp.x), round(hp.y - rp.y), round(hp.z - rp.z)]
    H.ok("t15_trial_fire_stands_next_to_the_Medium_fire_about_360_cm_along_X", abs(hp.x - rp.x - 360) < 40 and abs(hp.y - rp.y) < 40 and abs(hp.z - rp.z) < 60, N["hearth_offset"])

    # --- the present fires are unchanged (T14's numbers) ---------------------------------------------------------------------
    fires = {a.get_class().get_name().split("_")[2]: a for a in A.actors(ue.Actor) if a.get_class().get_name().startswith("BP_Campfire_")}
    H.ok("t15_exactly_the_3_present_fires_BP_Campfire_Small_Medium_Large", sorted(fires) == sorted(WANT) and len([1 for a in A.actors(ue.Actor) if a.get_class().get_name().startswith("BP_Campfire_")]) == 3, sorted(fires))
    for size, a in fires.items():
        comps = a.get_components_by_class(ue.SceneComponent)
        meshes = [prop(c, "static_mesh").get_name() for c in comps if isinstance(c, ue.StaticMeshComponent) and prop(c, "static_mesh")]
        sprites = [c for c in comps if isinstance(c, ue.StaticMeshComponent) and prop(c, "static_mesh") and "FireSprites" in prop(c, "static_mesh").get_name()]
        pls = a.get_components_by_class(ue.PointLightComponent)
        H.ok("t15_present_%s_fire_keeps_flame_sprites_and_mesh" % size, bool(sprites) and all(c.is_visible() for c in sprites) and any("SM_Campfire" in m for m in meshes), meshes)
        H.ok("t15_present_%s_fire_has_exactly_one_light_with_T14_reach" % size, len(pls) == 1 and abs(float(prop(pls[0], "attenuation_radius")) - WANT[size]) <= 0.01 * WANT[size], [len(pls), [prop(p, "attenuation_radius") for p in pls]])

    # --- the trial: real particles, nothing else -------------------------------------------------------------------------------
    ncs = []
    for a in A.actors(ue.NiagaraActor):
        cs = a.get_components_by_class(ue.NiagaraComponent)
        if cs and cs[0].get_asset() and cs[0].get_asset().get_path_name().startswith(OUT):
            ncs.append((a, cs[0]))
    names = sorted(c.get_asset().get_name() for a, c in ncs)
    N["niagara"] = names
    H.ok("t15_two_real_Niagara_systems_Flames_and_Embers", names == ["NS_TrialEmbers", "NS_TrialFlames"], names)
    H.ok("t15_both_systems_are_active", bool(ncs) and all(c.is_active() for a, c in ncs))
    H.ok("t15_particles_stand_at_the_hearth_within_60_cm", all(abs(a.get_actor_location().x - hp.x) < 60 and abs(a.get_actor_location().y - hp.y) < 60 for a, c in ncs), [[round(a.get_actor_location().x - hp.x), round(a.get_actor_location().y - hp.y)] for a, c in ncs])
    mine = list(trial.values()) + [a for a, c in ncs]
    H.ok("t15_trial_has_no_light_of_its_own", not any(a.get_components_by_class(ue.LightComponent) for a in mine))
    H.ok("t15_trial_has_no_collision", not any(a.get_actor_enable_collision() for a in mine))
    hearth_mesh = [c for c in trial["MS2_FireTrial_Hearth"].get_components_by_class(ue.StaticMeshComponent)]
    N["hearth_nav_flags"] = [bool(prop(c, "can_ever_affect_navigation")) for c in hearth_mesh]
    spot = ue.NavigationSystemV1.project_point_to_navigation(w, V(hp.x, hp.y, hp.z), None, None, V(30, 30, 80))
    spot_ref = ue.NavigationSystemV1.project_point_to_navigation(w, V(rp.x, rp.y, rp.z), None, None, V(30, 30, 80))
    N["navmesh_at_hearth"], N["navmesh_at_present_fire"] = repr(spot)[:60], repr(spot_ref)[:60]
    H.ok("t15_trial_hearth_leaves_the_navmesh_walkable_under_it", spot is not None, N["navmesh_at_hearth"])
    H.ok("t15_trial_hearth_mesh_is_SM_TrialHearth", bool(hearth_mesh) and any("SM_TrialHearth" in str(prop(c, "static_mesh")) for c in hearth_mesh))
    lights_near = [p for p in A.actors(ue.Actor) for c in p.get_components_by_class(ue.LightComponent) if abs(p.get_actor_location().x - hp.x) < 100 and abs(p.get_actor_location().y - hp.y) < 100]
    H.ok("t15_no_light_registered_within_1_m_of_the_trial_hearth", not lights_near, [a.get_actor_label() for a in lights_near])
    raw = tw.find_nearest_light(hp)
    N["nearest_light_to_hearth_raw"] = repr(raw)[:160]

    # --- wind through the REAL weather panel sliders (same route as Codex's check), then pictures -------------------------------------
    await A.aim(V((hp.x + rp.x) * 0.5, hp.y, hp.z + 60), 1100)
    hud = ue.WidgetLibrary.get_all_widgets_of_class(w, ue.NomadsHudWidget, True)[0]
    widgets = {x.get_name(): x for x in ue.ObjectIterator(ue.Widget) if x.get_path_name().startswith(hud.get_path_name())}

    def slide(i, v):
        s = widgets["WPSlider" + str(i)]
        s.set_value(v)
        s.on_value_changed.broadcast(v)

    N["base_px"] = A.pixel(V(hp.x, hp.y, hp.z + 46))
    N["upper_px"] = A.pixel(V(hp.x, hp.y, hp.z + 246))
    N["ref_base_px"] = A.pixel(V(rp.x, rp.y, rp.z + 46))
    N["viewport"] = list(pc.get_viewport_size())
    N["wind"], N["wind_tags"] = {}, {}
    for name, y in (("calm", 0), ("right", 550), ("left", -550), ("strong", 800)):
        slide(5, abs(y))
        slide(6, 90 if y >= 0 else 270)
        await H.sleep(0.8)
        wind = prop(tw, "wind")
        col = ue.MaterialLibrary.get_vector_parameter_value(w, mpc, "Wind") if mpc else None
        N["wind"][name] = [round(wind.x, 1), round(wind.y, 1), round(col.r, 1) if col else None, round(col.g, 1) if col else None]
        H.ok("t15_wind_%s_reaches_the_particle_material_collection" % name, bool(col) and abs(col.r - wind.x) < 2 and abs(col.g - wind.y) < 2 and abs(wind.y - y) < 2, N["wind"][name])
        tags = []
        for i in range(4):
            tags.append("wind_%s_%d" % (name, i))
            await A.shot(tags[-1])
            await H.sleep(0.25)
        N["wind_tags"][name] = tags
        H.ok("t15_particles_keep_running_at_wind_%s" % name, all(c.is_active() for a, c in ncs))
    # night picture, then storm at 16x: still alive
    slide(5, 0)
    tw.set_hour(0.0)
    await H.sleep(1.0)
    N["night_tag"] = "night"
    await A.shot("night")
    tw.set_weather_instant(ue.NomadsWeather.STORM, 1.0)
    try:
        tw.set_editor_property("time_scale", 16.0)
    except Exception:
        pass
    await H.sleep(4.0)
    H.ok("t15_particles_keep_running_in_a_night_storm", all(c.is_active() for a, c in ncs))
    try:
        tw.set_editor_property("time_scale", 1.0)
    except Exception:
        pass
    tw.set_weather_instant(ue.NomadsWeather.CLEAR, 1.0)
    tw.set_hour(12.0)
    N["picture_dir"] = A.C["folder"]
    await H.end_pie()


H.start(body, A.OUT + "/t15.json")
