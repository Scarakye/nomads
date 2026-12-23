# MS1 T14 campfire effects. HEADLESS, written by QA 2026-12-23.
# User's words: "Campfire light footprint should grow with asset dimensions" / "actual particle effects that move, glow, emit light in a radius".
# Done when: flames/sparks/glow on all 3 sizes; light flickers; bigger fire = bigger circle (Small < Medium < Large); nomads count as lit in that
# same circle; the flicker doesn't change the radius. Assumed radii (hud-world.md): attenuation ~585 / 950 / 1390, lit = x0.7 (409 / 665 / 973).
# Run: Notes/qa-harness/run_headless.ps1 (hold editor.lock). PIE only. Result: nomads_v1/Saved/QA/ms1-t14/result.json
import math, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = ue.GameplayStatics
ok = H.ok
RESULT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t14/result.json"
N = H.R["numbers"]
WANT = {"Small": 585.0, "Medium": 950.0, "Large": 1390.0}


def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)


def nl_radius(sky, p):
    """FindNearestLight shape differs between UE builds: (bool, Vector, radius) or (Vector, radius)."""
    r = sky.find_nearest_light(p)
    N.setdefault("nearest_light_raw", repr(r)[:120])
    if isinstance(r, tuple):
        if len(r) == 3: return r[2] if r[0] else None
        if len(r) == 2: return r[1] if r[1] and r[1] > 0 else None
    return None


def near(a, b, rel): return abs(a - b) <= rel * abs(b)


async def body():
    w = await H.start_pie(3.0)
    if not w:
        ok("pie_started", False); return
    try:
        sky = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)[0]
        sky.set_editor_property("hold_clock", True); sky.set_hour(0.0)
        for u in GS.get_all_actors_of_class(w, ue.NomadsUnit):
            u.set_held_still(True); u.get_status().set_frozen(True)
        fires = {}
        for a in GS.get_all_actors_of_class(w, ue.Actor):
            n = a.get_class().get_name()
            if n.startswith("BP_Campfire_"):
                fires[n.split("_")[2]] = a
        ok("three_campfire_sizes_in_level", all(k in fires for k in WANT), sorted(fires))
        lit_r, att, light_of = {}, {}, {}
        scale = float(sky.get_editor_property("lit_radius_scale"))
        for size, a in fires.items():
            comps = []
            for c in a.get_components_by_class(ue.SceneComponent):
                m = ""
                if isinstance(c, ue.StaticMeshComponent):
                    sm = c.get_editor_property("static_mesh"); m = sm.get_name() if sm else ""
                comps.append([c.get_name(), c.get_class().get_name(), m, bool(c.is_visible())])
            N["components_" + size] = comps
            sprites = [c for c in comps if "FireSprites" in c[2] or "FireSprites" in c[0]]
            ok("t14_%s_has_visible_flame_sprites" % size, bool(sprites) and all(c[3] for c in sprites), sprites)
            ok("t14_%s_keeps_campfire_mesh" % size, any("SM_Campfire" in c[2] for c in comps), [c[2] for c in comps if c[2]])
            pls = a.get_components_by_class(ue.PointLightComponent)
            ok("t14_%s_has_point_light" % size, len(pls) >= 1, len(pls))
            if not pls: continue
            light_of[size] = pls[0]
            att[size] = float(pls[0].get_editor_property("attenuation_radius"))
            loc = a.get_actor_location()
            lit_r[size] = nl_radius(sky, loc)
        N["attenuation"] = att; N["lit_radius"] = lit_r
        for size, want in WANT.items():
            if size in att:
                ok("t14_%s_light_reach_about_%d" % (size, want), near(att[size], want, 0.08), "%.0f cm" % att[size])
                ok("t14_%s_lit_circle_is_reach_x_scale" % size, lit_r.get(size) and near(lit_r[size], att[size] * scale, 0.02), "%s vs %.0f" % (lit_r.get(size), att[size] * scale))
        if all(k in lit_r and lit_r[k] for k in WANT):
            ok("t14_circle_grows_small_medium_large", lit_r["Small"] < lit_r["Medium"] < lit_r["Large"], lit_r)
        # nomads count as lit in that same circle
        us = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
        for i, size in enumerate(WANT):
            if size not in fires or not lit_r.get(size): continue
            f = fires[size].get_actor_location(); R = lit_r[size]
            for tag, k in (("inside", 0.85), ("outside", 1.15)):
                p = ue.Vector(f.x + k * R, f.y, f.z)
                # test the world question at the point a nomad would stand there; not near another fire
                others = [d2(p, fires[o].get_actor_location()) for o in fires if o != size]
                near_other = any(d < (lit_r.get(o) or 0) * 1.05 for o, d in zip([o for o in fires if o != size], others))
                if near_other:
                    p = ue.Vector(f.x - k * R, f.y, f.z)
                    near_other = any(d2(p, fires[o].get_actor_location()) < (lit_r.get(o) or 0) * 1.05 for o in fires if o != size)
                if near_other:
                    N["lit_%s_%s" % (size, tag)] = "another fire covers the spot: not testable"; continue
                ok("t14_%s_point_%s_circle_is_%s" % (size, tag, "lit" if tag == "inside" else "dark"), bool(sky.is_lit(p)) == (tag == "inside"), "%.0f of %.0f cm" % (d2(p, f), R))
        # flicker: brightness moves, reach and lit circle do not
        for size, c in light_of.items():
            vals, rads = [], []
            t0 = GS.get_time_seconds(w)
            for _ in range(60):
                vals.append(float(c.get_editor_property("intensity"))); rads.append(float(c.get_editor_property("attenuation_radius")))
                await H.sleep(0.1)
            spread = (max(vals) - min(vals)) / max(sum(vals) / len(vals), 1e-6)
            r2 = [0, 0, nl_radius(sky, fires[size].get_actor_location())]
            ok("t14_%s_light_flickers" % size, spread > 0.02, "%.1f %% spread" % (100 * spread))
            ok("t14_%s_flicker_keeps_radius" % size, max(rads) - min(rads) < 0.01 and near(r2[2], lit_r[size], 0.001), "%.2f..%.2f, lit %.1f" % (min(rads), max(rads), r2[2]))
    finally:
        sky.set_hour(12.0)
        await H.end_pie()


H.start(body, RESULT)
