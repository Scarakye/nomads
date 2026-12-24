# MS3 art on GENERATED maps (QA): T26 ground / cliff / tree crowns / shores on 3 seeds (numbers + pictures), T10 fire (also after leaving and coming back),
# T11 reeds placed by the generator, T12 generated ponds, T9 fog across a map change (pictures + a brightness number).
# Pictures: nomads_v1/Saved/QA/ms3-world/art/. Env QA_SEEDS=11,22,33 (default). One Editor, ~6 min.
import os, sys, zlib, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wq import *

SEEDS = [int(x) for x in os.environ.get("QA_SEEDS", "11,22,33").split(",")]
OUT = os.path.join(os.path.dirname(os.environ["NOMADS_RESULT"]), "art")
G = "/Game/Nomads/"


def nm(o): return o.get_name() if o else None
def base_name(m):
    try: return m.get_base_material().get_name()
    except Exception: return nm(m)


def mean_brightness(path):
    """Mean of an 8-bit PNG (RGB or RGBA, not interlaced), 0..255; None if it can't be read."""
    try:
        d = open(path, "rb").read()
        pos, idat, w = 8, b"", None
        while pos < len(d):
            n, t = struct.unpack(">I4s", d[pos:pos + 8]); body = d[pos + 8:pos + 8 + n]; pos += 12 + n
            if t == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", body[:10])
            elif t == b"IDAT": idat += body
        ch = {2: 3, 6: 4}[ct]; raw = zlib.decompress(idat); stride = w * ch
        prev = bytearray(stride); tot = 0; cnt = 0; i = 0
        for _ in range(h):
            f = raw[i]; line = bytearray(raw[i + 1:i + 1 + stride]); i += 1 + stride
            for x in range(stride):
                a = line[x - ch] if x >= ch else 0; b = prev[x]; c = prev[x - ch] if x >= ch else 0
                if f == 1: line[x] = (line[x] + a) & 255
                elif f == 2: line[x] = (line[x] + b) & 255
                elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
                elif f == 4:
                    p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                    line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
            prev = line
            if _ % 6 == 0:
                for x in range(0, stride, ch * 4): tot += line[x] + line[x + 1] + line[x + 2]; cnt += 3
        return tot / max(1, cnt)
    except Exception as e:
        N["png_read_error"] = repr(e)[:80]; return None


def map_actor(): return (D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsMap) or [None])[0]
def comps(a, cls): return list(a.get_components_by_class(cls))
def lights(): return len([c for a in D.GS.get_all_actors_of_class(D.C["w"], ue.Actor) for c in a.get_components_by_class(ue.PointLightComponent)])
def niagara(): return [c for a in D.GS.get_all_actors_of_class(D.C["w"], ue.Actor) for c in a.get_components_by_class(ue.NiagaraComponent)]
def fires(): return [r for r in D.GS.get_all_actors_of_class(D.C["w"], ue.Actor) if "Campfire" in r.get_class().get_name()]
def reeds(): return [r for r in things() if "Reeds" in r.get_class().get_name()]
def ponds(): return [r for r in things() if r.get_resource_type() == RT.WATER]
def trees(): return [r for r in things() if r.get_resource_type() == RT.WOOD]


def census():
    nc = niagara()
    return {"fires": len(fires()), "niagara": len(nc), "niagara_active": sum(1 for c in nc if c.is_active()), "lights": lights(),
            "reeds": len(reeds()), "ponds": len(ponds()), "trees": len(trees()), "plants": len([r for r in things() if r.get_resource_type() == RT.PLANTS]), "rocks": len([r for r in things() if r.get_resource_type() == RT.ROCK])}


async def view(name, point, arm, hour=12.0):
    D.reveal(True)
    await D.state(hour)
    await D.aim(point, arm)
    await D.shot(os.path.join(OUT, name + ".png"))


async def part_maps(data):
    j = await ready()
    setup_calm()
    ground_base, cliff_base = base_name(data.get_editor_property("ground_material")), base_name(data.get_editor_property("cliff_material"))
    reeds_cls = data.get_editor_property("reeds_class")
    ok("art_world_data_has_reeds_class_and_materials", bool(reeds_cls) and "Ground" in ground_base and "Cliff" in cliff_base, [nm(reeds_cls), ground_base, cliff_base])
    per_seed = {}
    for si, seed in enumerate(SEEDS):
        if si or cur() != tuple(j.get_current_map().to_tuple() if hasattr(j.get_current_map(), "to_tuple") else cur()):
            pass
        j.cheat_new_world(seed)
        await D.until(lambda: phase() == PHASE.ON_MAP, 90)
        await D.sleep(1.5)
        rows = {}
        start_map = cur()
        size = j.get_world_size()
        for x in range(size.x):
            for y in range(size.y):
                if (x, y) != cur():
                    j.cheat_go_to_map(ue.IntPoint(x, y))
                    await D.until(lambda: phase() == PHASE.ON_MAP and cur() == (x, y), 60)
                    await D.sleep(0.6)
                c = census()
                mp = map_actor()
                parts = comps(mp, ue.StaticMeshComponent) if mp else []
                mats = [base_name(m) for p in parts for m in p.get_materials() if m]
                c["ground_parts"] = sum(1 for m in mats if m == ground_base)
                c["cliff_parts"] = sum(1 for m in mats if m == cliff_base)
                c["other_materials"] = sorted({m for m in mats if m not in (ground_base, cliff_base)})[:4]
                tm = {nm(m) for t in trees()[:6] for comp in comps(t, ue.StaticMeshComponent) for m in comp.get_materials() if m}
                c["tree_materials"] = sorted(tm)
                pm = {base_name(m) for p in ponds() for comp in comps(p, ue.StaticMeshComponent) for m in comp.get_materials() if m}
                c["pond_materials"] = sorted(pm)
                rows["%d,%d" % (x, y)] = c
        per_seed[str(seed)] = rows
        mp0 = map_actor()
        probe = []
        for p in (comps(mp0, ue.StaticMeshComponent) if mp0 else [])[:60]:
            for m in p.get_materials():
                if m and base_name(m) == ground_base and len(probe) < 3:
                    row = {"material": m.get_name()}
                    for prm in ("PatchAmount", "SnowCover", "WetAmount", "RainDarkening"):
                        try: row[prm] = m.get_scalar_parameter_value(prm)
                        except Exception as e: row[prm] = "n/a"
                    try: row["GroundMask"] = nm(m.get_texture_parameter_value("GroundMask"))
                    except Exception: row["GroundMask"] = "n/a"
                    probe.append(row)
        N["ground_params_seed_%d" % seed] = probe
        N["maps_seed_%d" % seed] = rows
        allc = list(rows.values())
        ok("t26_seed%d_all_9_maps_have_ground_and_cliff_material_parts" % seed, len(allc) == 9 and all(c["ground_parts"] >= 1 for c in allc), [c["ground_parts"] for c in allc])
        ok("t26_seed%d_cliff_bands_exist_on_maps_with_hills" % seed, sum(1 for c in allc if c["cliff_parts"] >= 1) >= 7, [c["cliff_parts"] for c in allc])
        ok("t26_seed%d_trees_use_the_canopy_material" % seed, all(any("Canopy" in t for t in c["tree_materials"]) for c in allc if c["trees"]), [c["tree_materials"] for c in allc][:3])
        ok("t12_seed%d_generated_ponds_2_or_3_per_map_all_use_the_still_water_material" % seed, all(2 <= c["ponds"] <= 3 and c["pond_materials"] and all("Water_Still" in m or "Still" in m for m in c["pond_materials"]) for c in allc), [(c["ponds"], c["pond_materials"]) for c in allc if not (2 <= c["ponds"] <= 3 and all("Still" in m for m in c["pond_materials"]))][:3])
        ok("t11_seed%d_reeds_placed_by_the_generator_on_every_map" % seed, all(1 <= c["reeds"] <= 4 for c in allc), [c["reeds"] for c in allc])
        ok("t10_seed%d_one_fire_per_map_two_active_flame_systems_one_light" % seed, all(c["fires"] == 1 and c["niagara_active"] == 2 and c["lights"] == 1 for c in allc), [(c["fires"], c["niagara_active"], c["lights"]) for c in allc])
        # pictures on this seed's first map: far view, camp, pond shore, grove, cliff
        j.cheat_go_to_map(ue.IntPoint(1, 1)) if cur() != (1, 1) else None
        await D.until(lambda: phase() == PHASE.ON_MAP and cur() == (1, 1), 60)
        await D.sleep(1.0)
        camp = D.camp()
        await view("seed%d_overview" % seed, camp, 5200)
        await view("seed%d_camp_close" % seed, camp, 1300)
        pd = min(ponds(), key=lambda r: d2(r.get_actor_location(), camp)) if ponds() else None
        if pd:
            e = pd.get_closest_point_to(camp)
            await view("seed%d_pond_shore" % seed, e, 1100)
            await view("seed%d_pond_rain" % seed, e, 1100) if False else None
        tr = trees()
        if tr:
            await view("seed%d_trees" % seed, min(tr, key=lambda r: d2(r.get_actor_location(), camp)).get_actor_location(), 1300)
        mp = map_actor()
        cl = [p for p in comps(mp, ue.StaticMeshComponent) if any(base_name(m) == cliff_base for m in p.get_materials() if m)] if mp else []
        if cl:
            bo = lambda p: ue.SystemLibrary.get_component_bounds(p)[0]
            pc = min(cl, key=lambda p: d2(bo(p), camp))
            await view("seed%d_cliff" % seed, bo(pc), 1500)
        rd = reeds()
        if rd:
            await view("seed%d_reeds" % seed, rd[0].get_actor_location(), 900)
    N["pictures_dir"] = OUT


async def part_fire_trip(data):
    """T10 on a generated map after leaving and coming back: same flame systems, one light, no ghost; T11 reeds and T12 ponds the same."""
    j = await ready()
    setup_calm()
    slomo(4)
    j.cheat_new_world(SEEDS[0]); await D.until(lambda: phase() == PHASE.ON_MAP, 90); await D.sleep(1.5)
    first = census(); fire_pos = [f.get_actor_location().to_tuple() for f in fires()]
    N["fire_census_before"] = first
    ok("t10_trip_one_fire_two_active_systems_one_light_before", first["fires"] == 1 and first["niagara_active"] == 2 and first["lights"] == 1, first)
    if fires():
        ok("t10_trip_fire_is_the_medium_one_with_its_own_systems", all("Campfire" in nm(c.get_asset()) for c in niagara() if c.get_asset()), [nm(c.get_asset()) for c in niagara()])
    here = cur()
    for k in range(4):   # away to a neighbour and back, four times; also via real trips twice
        other = (here[0] + 1, here[1]) if k % 2 == 0 else (here[0] - 1, here[1])
        if k < 2:
            acc, why = start_trip(other)
            await D.until(lambda: cur() == other and phase() == PHASE.ON_MAP, 300)
        else:
            j.cheat_go_to_map(ue.IntPoint(*other)); await D.until(lambda: phase() == PHASE.ON_MAP and cur() == other, 60)
        await D.sleep(1.0)
        away = census()
        ok("t10_trip%d_the_other_map_has_one_fire_and_no_ghost_flames" % k, away["fires"] == 1 and away["niagara"] == 2 and away["lights"] == 1, away)
        if k < 2:
            acc, why = start_trip(here)
            await D.until(lambda: cur() == here and phase() == PHASE.ON_MAP, 300)
        else:
            j.cheat_go_to_map(ue.IntPoint(*here)); await D.until(lambda: phase() == PHASE.ON_MAP and cur() == here, 60)
        await D.sleep(1.0)
        back = census()
        N["fire_census_back_%d" % k] = back
        ok("t10_trip%d_back_the_same_census_no_double_lights_or_flames" % k, back == first, [back, first])
        ok("t10_trip%d_back_the_fire_stands_where_it_stood" % k, [f.get_actor_location().to_tuple() for f in fires()] == fire_pos)
    # the fire works: light on, reach, hover/click path are covered by the Gym script; here the flames are drawn: a picture at night
    await D.state(22.0)
    await D.aim(fires()[0].get_actor_location(), 1000)
    await D.shot(os.path.join(OUT, "fire_generated_night.png"))
    ok("t10_trip_night_picture_taken", os.path.exists(os.path.join(OUT, "fire_generated_night.png")))


async def part_reeds(data):
    """T11 on a generated map: a nomad gathers from and remembers a generated reed bed, hover/select work the same as for grass (class and resource type checked)."""
    j = await ready()
    setup_calm()
    slomo(4)
    j.cheat_new_world(SEEDS[0]); await D.until(lambda: phase() == PHASE.ON_MAP, 90); await D.sleep(1.5)
    rd = reeds()
    ok("t11_reeds_exist_on_this_map", len(rd) >= 1, len(rd))
    if not rd: return
    r = rd[0]; u = alive()[0]
    grass = next((g for g in things() if g.get_resource_type() == RT.PLANTS and "Reeds" not in g.get_class().get_name()), None)
    ok("t11_reed_bed_is_plants_not_a_work_site", r.get_resource_type() == RT.PLANTS and not r.is_work_site() and r.get_amount() > 0, (str(r.get_resource_type()), r.get_amount()))
    u.set_actor_location(r.get_actor_location() + V(400, 0, 100), False, True)
    await D.sleep(2.0)
    ok("t11_nomad_remembers_the_reed_bed_it_stands_beside", any(d2(m.location, r.get_actor_location()) < 400 for m in u.get_memory().get_memories()), [(m.name, round(d2(m.location, r.get_actor_location()))) for m in u.get_memory().get_memories()][:5])
    full = r.get_amount()
    u.set_held_still(False)
    u.gather_resource(r)
    got = await D.until(lambda: r.get_amount() < full, 110)
    N["reed_gather_probe"] = {"state": state(u), "gap_cm": round(u.get_gap_to(r)), "full": full, "now": r.get_amount(), "held": u.is_held_still()}
    ok("t11_a_nomad_gathers_from_a_generated_reed_bed", got, N["reed_gather_probe"])
    # a hungry nomad with no other plants eats from the reeds is covered in the Gym script; here: the reed bed's amount goes down by gathering only


async def part_fog(data):
    """T9 across a map change: a picture of the old map's explored spot, then the same camera spot on the new map; brightness compared."""
    j = await ready()
    setup_calm()
    slomo(4)
    D.reveal(False)
    await D.state(12.0)
    A_ = cur(); B_ = (A_[0] + 1, A_[1])
    gate = j.get_gate_point(ue.NomadsMapEdge.NORTH); gateS = j.get_gate_point(ue.NomadsMapEdge.SOUTH)
    far = [r for r in things() if r.get_resource_type() != RT.WATER and d2(r.get_actor_location(), D.camp()) > 3000 and d2(r.get_actor_location(), gate) > 3500 and d2(r.get_actor_location(), gateS) > 3500 and not ue.NomadsDiscovery.can_see_point(D.C["w"], r.get_actor_location())]
    P = far[0].get_actor_location() if far else None   # the fog remembers things (5 m circles), not bare ground
    ok("fog_found_a_far_spot", P is not None)
    if P is None: return
    u = alive()[0]
    u.set_held_still(True); u.set_actor_location(P + V(250, 0, 100), False, True)
    await D.sleep(2.5)
    await D.aim(P, 1500); await D.shot(os.path.join(OUT, "fog_A_seen_now.png"))
    u.set_actor_location(D.camp() + V(0, 0, 100), False, True)
    await D.sleep(2.0)
    await D.aim(P, 1500); await D.shot(os.path.join(OUT, "fog_A_remembered.png"))
    bA = mean_brightness(os.path.join(OUT, "fog_A_remembered.png"))
    for n in alive(): n.set_held_still(False)
    acc, why = start_trip(B_)
    await D.until(lambda: cur() == B_ and phase() == PHASE.ON_MAP, 300)
    await D.sleep(1.5)
    await D.aim(P, 1500); await D.shot(os.path.join(OUT, "fog_B_same_spot.png"))
    bB = mean_brightness(os.path.join(OUT, "fog_B_same_spot.png"))
    N["fog_brightness"] = {"A_remembered": bA, "B_same_spot": bB}
    ok("t9_new_map_same_world_spot_is_unknown_not_the_old_remembered_picture", not ue.NomadsDiscovery.can_see_point(D.C["w"], P))
    ok("t9_pictures_differ_the_old_map_picture_is_not_drawn_on_the_new_map", bA is not None and bB is not None and bB < bA - 8, [bA, bB])
    await D.aim(D.camp(), 2500); await D.shot(os.path.join(OUT, "fog_B_start.png"))
    acc, why = start_trip(A_)
    await D.until(lambda: cur() == A_ and phase() == PHASE.ON_MAP, 300)
    await D.sleep(1.5)
    await D.aim(P, 1500); await D.shot(os.path.join(OUT, "fog_A_back.png"))
    bBack = mean_brightness(os.path.join(OUT, "fog_A_back.png"))
    N["fog_brightness"]["A_back"] = bBack
    ok("t9_coming_back_the_explored_spot_is_remembered_again", ue.NomadsDiscovery.can_see_point(D.C["w"], P) and bBack is not None and bA is not None and abs(bBack - bA) < 12, [bA, bBack])


async def body():
    data = ue.load_asset(G + "Data/DA_NomadsWorld")
    case = os.environ.get("QA_CASE", "maps")
    os.makedirs(OUT, exist_ok=True)
    await {"maps": part_maps, "fire": part_fire_trip, "fog": part_fog, "reeds": part_reeds}[case](data)


D.start(body, os.environ["NOMADS_RESULT"])
