# MS1 T15 water, T16 rocks, T17 terrain (Codex's level work), tested by hud-world-1. 2026-12-23.
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script <this> -Result <json> -Log <log>
# Play mode only, saves nothing. Result: nomads_v1/Saved/QA/ms1-art/result.json, screenshots beside it.
import json
import math
import os
import sys
import time
import traceback
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-art/"
GS = ue.GameplayStatics
ok = H.ok
N = H.R["numbers"]
W = {}
TERRAIN = {"Desert": "Hot", "Wetlands": "Wet", "Bog": "Poisoned", "Snow": "Cold"}


def actors(cls):
    return list(GS.get_all_actors_of_class(W["w"], cls))


def units():
    return sorted(actors(ue.NomadsUnit), key=lambda u: u.get_name())


def by_label():
    return {a.get_actor_label(): a for a in actors(ue.Actor)}


def bounds(a):
    o, e = a.get_actor_bounds(False)
    return o, e


def surface(x, y, top=3000.0):
    """Floor point under (x, y): line trace down, then onto the navmesh. None when there is none."""
    h = ue.SystemLibrary.line_trace_single(W["w"], ue.Vector(x, y, top), ue.Vector(x, y, -3000),
                                           ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    if h is None:
        return None
    ip = h.to_tuple()[5]
    p = ue.NavigationSystemV1.project_point_to_navigation(W["w"], ue.Vector(x, y, ip.z), None, None, ue.Vector(150, 150, 200))
    return p


def reachable(a, b):
    pth = ue.NavigationSystemV1.find_path_to_location_synchronously(W["w"], a, b, None, None)
    return bool(pth) and pth.is_valid() and not pth.is_partial()


def stand(u, p):
    g = ue.Vector(p.x, p.y, p.z + 95.0)
    u.teleport(g, u.get_actor_rotation())


def xy(a, b):
    return math.hypot(a.x - b.x, a.y - b.y)


def visible_meshes(a):
    out = []
    for c in a.get_components_by_class(ue.StaticMeshComponent):
        m = c.get_editor_property("static_mesh")
        if m and c.is_visible():
            mats = [c.get_material(i).get_name() for i in range(c.get_num_materials()) if c.get_material(i)]
            o, e, r = ue.SystemLibrary.get_component_bounds(c)
            out.append({"comp": c.get_name(), "mesh": m.get_path_name().split(".")[-1], "materials": mats,
                        "size": [round(e.x * 2), round(e.y * 2), round(e.z * 2)]})
    return out


def width(a):
    v = visible_meshes(a)
    return max([m["size"][0] for m in v] or [0])


def calm():
    for u in units():
        for p in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            u.set_editor_property(p, 0.0)
        u.get_status().set_frozen(True)
        u.set_held_still(True)


def rest_up(u):
    u.add_stamina(u.get_max_stamina(), True)


async def section(name, coro):
    try:
        await coro
    except Exception:
        ok(name + "_script_ran", False, traceback.format_exc()[-600:])


# ------------------------------------------------------------------ screenshots
async def shot(name, point, arm, settle=2.5):
    pawn = W["pc"].get_controlled_pawn()
    pawn.focus_on_location(point, 0.05)
    await H.sleep(0.6)
    sa = pawn.get_components_by_class(ue.SpringArmComponent)[0]
    for _ in range(3):  # zoom towards the wanted arm length (ZoomStep 300)
        cur = sa.get_editor_property("target_arm_length")
        if abs(cur - arm) < 200:
            break
        pawn.zoom(W["zoom_sign"] * (arm - cur) / 300.0)
        await H.sleep(1.0)
    await H.sleep(settle)
    path = OUT + name + ".png"
    if os.path.exists(path):
        os.remove(path)
    ue.SystemLibrary.execute_console_command(W["w"], 'HighResShot 1920x1080 filename="%s"' % path, W["pc"])
    await H.until(lambda: os.path.exists(path), 20.0)
    await H.sleep(0.5)
    ok("shot_" + name, os.path.exists(path), "arm %.0f" % sa.get_editor_property("target_arm_length"))


async def find_zoom_sign():
    pawn = W["pc"].get_controlled_pawn()
    sa = pawn.get_components_by_class(ue.SpringArmComponent)[0]
    before = sa.get_editor_property("target_arm_length")
    pawn.zoom(2.0)
    await H.sleep(1.0)
    after = sa.get_editor_property("target_arm_length")
    W["zoom_sign"] = 1.0 if after > before else -1.0
    N["zoom"] = [before, after]


# ------------------------------------------------------------------ looks
async def screenshots(labels, rocks, water):
    await find_zoom_sign()
    await shot("1_terrains_overview", ue.Vector(-3900, 900, 0), 6000)
    if water:
        p = water[0].get_actor_location()
        await shot("2_pond", p, 1500)
        await shot("2b_pond_later", p, 1500, settle=1.5)
    mid = [labels.get("Res_Rock_3"), labels.get("Res_Rock_4")]
    mid = [a for a in mid if a]
    if mid:
        await shot("3_rocks", mid[0].get_actor_location(), 1800)
    if "Res_Rock_2" in labels:
        await shot("4_res_rock_2", labels["Res_Rock_2"].get_actor_location(), 1100)
    await shot("5_snow_desert", ue.Vector(-2900, -800, 0), 2600)
    fires = [a for a in actors(ue.Actor) if "Campfire" in a.get_class().get_name()]
    if fires:
        c = ue.Vector(0, 0, 0)
        for f in fires:
            c = c + f.get_actor_location()
        c = c * (1.0 / len(fires))
        W["tw"].set_hour(0.0)
        await H.sleep(1.5)
        N["fires"] = [[f.get_actor_label(), round(f.get_actor_location().x), round(f.get_actor_location().y)] for f in fires]
        far = max(xy(c, f.get_actor_location()) for f in fires)
        await shot("6_night_campfires", c, max(3000, min(6000, far * 2.4)))
        W["tw"].set_hour(12.0)
        await H.sleep(1.0)


async def looks(labels, rocks, water):
    basin = labels.get("ENVDISPLAY_Water_Basin")
    if basin:
        ok("t15_basin_hidden", len(visible_meshes(basin)) == 0 or basin.get_editor_property("hidden"),
           "visible meshes %s hidden %s" % (len(visible_meshes(basin)), basin.get_editor_property("hidden")))
    else:
        ok("t15_basin_hidden", True, "no basin actor in play")
    N["water"] = [[r.get_actor_label(), visible_meshes(r)] for r in water]
    ok("t15_pond_has_one_visible_surface", bool(water) and all(visible_meshes(r) for r in water), str(N["water"])[:300])
    N["rocks"] = [[r.get_actor_label(), r.get_amount(), visible_meshes(r)] for r in rocks]
    for r in rocks:
        vm = visible_meshes(r)
        ok("t16_%s_no_placeholder" % r.get_actor_label(), bool(vm) and not any("Sphere" in m["mesh"] for m in vm), str(vm)[:250])
    # T17: the surfaces the art pass set (its own readback in MS1Terrain/final.jsonl) still carry those materials in play.
    want = {}
    for line in open("F:/UnrealProjects/Nomads/nomads_v1/Saved/MS1Terrain/final.jsonl", encoding="utf-8-sig"):
        try:
            name, path = json.loads(line)
        except Exception:
            continue
        if str(name).startswith("GYM_") and isinstance(path, str):
            want[name] = path
    wrong = []
    for name, path in want.items():
        a = labels.get(name)
        c = a.get_components_by_class(ue.StaticMeshComponent)[0] if a else None
        m = c.get_material(0) if c else None
        if isinstance(m, ue.MaterialInstanceDynamic):
            m = m.get_editor_property("parent")
        got = m.get_path_name() if m else None
        if got != path:
            wrong.append([name, got])
    ok("t17_gym_surfaces_have_their_materials", len(want) >= 10 and not wrong, "%d checked, wrong: %s" % (len(want), wrong))


def selectable(prefix, r):
    ctrl = W["pc"]
    ctrl.clear_selection()
    ctrl.select_environment_actor(r)
    ok(prefix + "_selects", ctrl.get_selected_environment_actor() == r, r.get_actor_label())
    o, e = bounds(r)
    p = o
    h = ue.SystemLibrary.line_trace_single(W["w"], ue.Vector(p.x, p.y, p.z + 1500), ue.Vector(p.x, p.y, p.z - 300),
                                           ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    hit = h.to_tuple()[9] if h else None
    ok(prefix + "_click_trace_hits_it", hit == r, "hit %s" % (hit.get_actor_label() if hit else None))


# ------------------------------------------------------------------ gather + shrink
async def gather(rocks, water):
    targets = rocks + water
    us = units()
    jobs = []
    for i, r in enumerate(targets[:len(us)]):
        pre = ("t15_" if r in water else "t16_") + r.get_actor_label()
        selectable(pre, r)
        u = us[i]
        p = r.get_actor_location()
        spot = None
        for extra in (120, 220, 350):
            for deg in range(0, 360, 30):
                d = r.get_footprint_radius() + extra
                s = surface(p.x + d * math.cos(math.radians(deg)), p.y + d * math.sin(math.radians(deg)), p.z + 150)
                if s is not None:
                    spot = s
                    break
            if spot is not None:
                break
        if spot is None:
            ok(pre + "_gathered", False, "no floor beside it")
            continue
        stand(u, spot)
        u.set_held_still(False)
        rest_up(u)
        u.gather_resource(r)
        jobs.append((pre, u, r, r.get_amount()))
    GS.set_global_time_dilation(W["w"], 16.0)
    seen = {}

    def poll():
        for pre, u, r, a0 in jobs:
            if pre not in seen and r.get_amount() < a0:
                t = u.get_gather_target()
                seen[pre] = "amount %d -> %d by %s (its target %s)" % (a0, r.get_amount(), u.get_name(), t.get_actor_label() if t else None)
        return len(seen) == len(jobs)

    await H.until(poll, 60.0)
    GS.set_global_time_dilation(W["w"], 1.0)
    for pre, u, r, a0 in jobs:
        t = u.get_gather_target()
        ok(pre + "_gathered", pre in seen, seen.get(pre, "amount stayed %d, target %s, state %s, %.0f cm away" % (
            a0, t.get_actor_label() if t else None, u.get_unit_state(), xy(u.get_actor_location(), r.get_actor_location()))))
        u.set_held_still(True)


async def shrink(rocks):
    for r in rocks:
        pre = "t16_" + r.get_actor_label()
        w0, a0 = width(r), r.get_amount()
        r.take_units(a0 // 2)
        await H.sleep(0.4)
        w1, a1 = width(r), r.get_amount()
        r.take_units(max(0, a1 - 1))
        await H.sleep(0.4)
        w2 = width(r)
        ok(pre + "_shrinks", w0 > w1 > w2 > 0, "width cm %s -> %s -> %s (amount %d -> %d -> %d)" % (w0, w1, w2, a0, a1, r.get_amount()))


# ------------------------------------------------------------------ terrain
async def terrain(labels):
    areas = {a.get_actor_label(): a for a in actors(ue.NomadsStatusArea)}
    us = units()
    test = []
    for i, (terr, eff) in enumerate(TERRAIN.items()):
        a = areas.get("Status_Area_" + eff)
        plane = labels.get("T17_" + terr)
        ok("t17_%s_plane_under_area" % terr, bool(a and plane) and xy(a.get_actor_location(), plane.get_actor_location()) < 5,
           "area %s plane %s" % (bool(a), bool(plane)))
        if not a:
            continue
        mult, bonus = a.get_time_multiplier(), a.get_bonus_chance()
        ok("t17_%s_area_numbers_unchanged" % eff, abs(mult - 1.0) < 1e-4 and abs(bonus) < 1e-4, "x%.2f +%.2f" % (mult, bonus))
        c = a.get_actor_location()
        spot = surface(c.x, c.y, c.z - 49)
        if spot is None:
            ok("t17_%s_builds_up" % eff, False, "no floor at area centre")
            continue
        u = us[i]
        stand(u, spot)
        test.append((eff, u, getattr(ue.NomadsStatusEffect, eff.upper())))
    await H.sleep(1.0)
    start = {}
    for eff, u, e in test:
        s = u.get_status()
        s.set_frozen(False)
        s.set_amount(e, 10.0)
        start[eff] = (s.get_amount(e), GS.get_time_seconds(W["w"]))
    await H.sleep(6.0)
    for eff, u, e in test:
        s = u.get_status()
        a0, t0 = start[eff]
        rate = (s.get_amount(e) - a0) / max(0.001, GS.get_time_seconds(W["w"]) - t0)
        cfg = s.get_editor_property("effect_configs")
        want = cfg[e].get_editor_property("build_per_second") if e in cfg else None
        ok("t17_%s_builds_up" % eff, want is not None and abs(rate - want) <= 0.1 * want,
           "measured %.2f %%/s, tuned %s %%/s" % (rate, want))
        s.set_frozen(True)


async def walking(labels):
    dests = {}
    for n, a in labels.items():
        low = n.lower()
        is_area = n.startswith("Status_Area_") or n.startswith("T17_")
        is_way = any(k in low for k in ("stair", "path", "ramp", "tier", "bridge")) and "toosteep" not in low
        if not (is_area or is_way) or n.startswith("T17_"):
            continue
        o, e = bounds(a)
        p = surface(o.x, o.y, o.z - 49 if n.startswith("Status_Area_") else o.z + e.z + 20)
        if p is None:
            N.setdefault("no_floor_at", []).append(n)
        else:
            dests[n] = p
    N["destinations"] = {n: [round(p.x), round(p.y), round(p.z)] for n, p in dests.items()}
    for terr in TERRAIN:
        a = labels.get("T17_" + terr)
        if a:
            o, e = bounds(a)
            got = sum(1 for dx in (-0.8, 0, 0.8) for dy in (-0.8, 0, 0.8) if surface(o.x + dx * e.x, o.y + dy * e.y, o.z + 100) is not None)
            ok("t17_%s_walkable_piece" % terr, got == 9, "%d of 9 spots on the navmesh, piece %.0fx%.0f cm" % (got, e.x * 2, e.y * 2))
    us = units()
    home = surface(-1500, 0) or us[0].get_actor_location()
    for i, u in enumerate(us):
        p = surface(home.x + (i % 4) * 150, home.y + (i // 4) * 150, home.z + 300) or home
        stand(u, p)
        u.set_held_still(False)
    await H.sleep(2.0)
    ok("t17_twelve_nomads", len(us) == 12, str(len(us)))
    GS.set_global_time_dilation(W["w"], 8.0)
    for name, p in dests.items():
        N.setdefault("path_ok", {})[name] = sum(1 for u in us if reachable(u.get_actor_location(), p))
        for u in us:
            rest_up(u)
            u.move_to_location(p)
        best = {u.get_name(): 1e9 for u in us}

        def arrived():
            for u in us:
                l = u.get_actor_location()
                if abs(l.z - 95 - p.z) < 160:
                    best[u.get_name()] = min(best[u.get_name()], xy(l, p))
            return all(d < 450 for d in best.values())

        await H.until(arrived, 25.0)
        late = {k: (round(d) if d < 1e8 else "other level") for k, d in best.items() if d >= 450}
        ok("t17_all_walk_to_" + name, not late, "not there: %s" % late if late else "12 of 12")
    GS.set_global_time_dilation(W["w"], 1.0)


async def night_shot(labels):
    fires = [a for a in actors(ue.Actor) if "Campfire" in a.get_class().get_name()]
    N["fires"] = [[f.get_actor_label(), round(f.get_actor_location().x), round(f.get_actor_location().y)] for f in fires]
    ok("found_three_campfires", len(fires) == 3, str(N["fires"]))
    c = ue.Vector(0, 0, 0)
    for f in fires:
        c = c + f.get_actor_location()
    c = c * (1.0 / max(1, len(fires)))
    W["tw"].set_hour(0.0)
    await H.sleep(1.5)
    await shot("6_night_campfires", c, 3000)
    W["tw"].set_hour(12.0)


async def fix_up(labels, rocks, water):
    await find_zoom_sign()
    await section("night", night_shot(labels))
    await section("looks", looks(labels, rocks, water))
    for r in water:
        selectable("t15_" + r.get_actor_label(), r)
    # what are the discs in the pond and the dark posts on the areas? (for the review page)
    near = []
    for a in actors(ue.Actor):
        l = a.get_actor_location()
        for n, b in labels.items():
            if (n.startswith("Status_Area_") or n == "GYM_Water_Surface") and a != b and visible_meshes(a):
                o, e = bounds(b)
                if abs(l.x - o.x) < e.x and abs(l.y - o.y) < e.y and not a.get_actor_label().startswith(("T17_", "GYM_Ground", "BP_Nomads")):
                    near.append([n, a.get_actor_label(), a.get_class().get_name(), [m["mesh"] for m in visible_meshes(a)]])
    N["things_on_areas"] = near
    await section("terrain", terrain(labels))
    await section("walking", walking(labels))


def top_hit(x, y):
    h = ue.SystemLibrary.line_trace_single(W["w"], ue.Vector(x, y, 3000), ue.Vector(x, y, -3000),
                                           ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    t = h.to_tuple() if h else None
    return (round(t[5].z), t[9].get_actor_label() if t[9] else None) if t else None


async def rewalk(labels):
    """The walks that were red: aim at spots that are really open ground on top, and say where each late nomad ends up."""
    us = units()
    home = surface(-1500, 0, 300)
    for i, u in enumerate(us):
        stand(u, surface(home.x + (i % 4) * 150, home.y + (i // 4) * 150, home.z + 300) or home)
        u.set_held_still(False)
    await H.sleep(2.0)
    home = us[0].get_actor_location()
    home = surface(home.x, home.y, home.z)
    dests = {}
    for name in ("GYM_Tier1_Plateau", "GYM_B_Tier1", "Status_Area_Hot", "Status_Area_Thirsty"):
        o, e = bounds(labels[name])
        c = surface(o.x, o.y, o.z - 49 if name.startswith("Status") else o.z + e.z + 20)
        N.setdefault("old_target", {})[name] = [c and [round(c.x), round(c.y), round(c.z)], "open sky hit there", top_hit(o.x, o.y)]
        spots = []
        for fx in (0, -0.6, 0.6, -0.3, 0.3):
            for fy in (0, -0.6, 0.6, -0.3, 0.3):
                x, y = o.x + fx * e.x, o.y + fy * e.y
                if name.startswith("Status"):  # under the area's label and box top
                    p = surface(x, y, o.z - 49)
                    h = (p.z, None) if p is not None else None
                else:
                    h = top_hit(x, y)
                    p = surface(x, y, h[0] + 30) if h else None
                if p is not None and abs(p.z - h[0]) < 40 and reachable(home, p):
                    spots.append(p)
        ok("t17_reachable_spots_on_" + name, bool(spots), "%d of 25" % len(spots))
        if spots:
            dests[name] = spots[0]
        elif c is not None:
            dests[name] = c
    GS.set_global_time_dilation(W["w"], 8.0)
    for name, p in dests.items():
        for u in us:
            rest_up(u)
            u.move_to_location(p)
        best = {u.get_name(): 1e9 for u in us}

        def arrived():
            for u in us:
                l = u.get_actor_location()
                if abs(l.z - 95 - p.z) < 160:
                    best[u.get_name()] = min(best[u.get_name()], xy(l, p))
            return all(d < 450 for d in best.values())

        await H.until(arrived, 45.0)
        late = {u.get_name()[-4:]: [round(xy(u.get_actor_location(), p)), str(u.get_unit_state().tag_name), order(u)] for u in us if best[u.get_name()] >= 450}
        ok("t17_all_walk_to_" + name, not late, "not there: %s" % late if late else "12 of 12 (spot %d, %d, %d)" % (p.x, p.y, p.z))
    GS.set_global_time_dilation(W["w"], 1.0)


def order(u):
    return str(u.get_active_order().name)


async def body():
    os.makedirs(OUT, exist_ok=True)
    w = await H.start_pie(4.0)
    if not w:
        ok("pie_started", False, "")
        return
    W["w"] = w
    W["pc"] = GS.get_player_controller(w, 0)
    W["tw"] = actors(ue.NomadsTimeWeather)[0]
    W["tw"].set_editor_property("hold_clock", True)
    W["tw"].set_hour(12.0)
    for d in actors(ue.NomadsDiscovery):
        d.set_reveal_all(True)
    calm()
    labels = by_label()
    res = [r for r in actors(ue.NomadsResource) if not r.is_work_site()]
    N["resource_types"] = [[r.get_actor_label(), str(r.get_resource_type().name)] for r in res]
    rocks = sorted([r for r in res if str(r.get_resource_type().name) in ("ROCK", "STONE")], key=lambda r: r.get_actor_label())
    water = [r for r in res if str(r.get_resource_type().name) == "WATER"]
    ok("found_rocks_and_water", len(rocks) >= 5 and len(water) >= 1, "%d rocks, %d water" % (len(rocks), len(water)))
    if os.environ.get("QA_CASE") == "walk":
        await section("rewalk", rewalk(labels))
        await H.end_pie()
        return
    if os.environ.get("QA_CASE") == "fix":
        await section("fix", fix_up(labels, rocks, water))
        await H.end_pie()
        return
    await section("shots", screenshots(labels, rocks, water))
    await section("looks", looks(labels, rocks, water))
    await section("gather", gather(rocks, water))
    await section("shrink", shrink(rocks))
    await section("terrain", terrain(labels))
    await section("walking", walking(labels))
    await H.end_pie()


H.start(body, OUT + {"fix": "result_fix.json", "walk": "result_walk.json"}.get(os.environ.get("QA_CASE"), "result.json"))
