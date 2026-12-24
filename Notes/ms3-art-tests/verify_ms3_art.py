# QA, MS3 art batch: T26 materials + trees, T23 remains meshes, T9 sight, T19 outline ink, T13 Gen Tool slot, T10 particle campfires, T11 reeds.
# HEADLESS (Notes/qa-harness/run_headless.ps1), PIE only, saves nothing. Written by QA 2026-12-24, never run yet (see Notes/qa.md "MS3 art batch").
# Result: nomads_v1/Saved/QA/ms3-art/result.json. Pictures: nomads_v1/Saved/QA/ms3-art/<fog|objects>/*.png (judged by analyse_ms3_t10.py after the Editor closes).
# Parts (env QA_CASE=assets,t13,fog,objects runs only those; default = all, ~6 min):
#   assets  no PIE: T26 materials + world data + tree canopy slots, T23 meshes, T9 fog material, T19 ink colours, T10 + T11 assets
#   t13     no PIE: Gen Tool Ears/Horns slot (Codex's check_session.py, every assert its own check)
#   fog     PIE 1, FOG ON, noon: T9 numbers and look switches, fog states (seen now / remembered / unknown / reveal), night sight in and outside each fire's circle
#   objects PIE 2, map revealed: T26 trees (select, gather, shrink), T10 fires (Niagara, sprites hidden, light, reach, blocker, pick, wind pictures), T11 reeds
# Every section is guarded: an exception makes ONE red check (`<section>_ran`) with the traceback, and the run goes on.
# Changes against the MS1/MS2 tests, on purpose (T10): the three legacy fire sprites are now HIDDEN and two Niagara systems per fire are active
# (old checks in verify_ms1_t14.py / verify_t15_fire.py that want visible sprites go red; T9: fade 710 cm and moonlight on by default, old
# verify_t8_fog.py / verify_ms2_hud.py expect 500 / off; T11: verify_t16_markers.py expects the 4 pond reed groups MS2_Reeds_* and the 4 GYM_Water_POI_* cylinders: both are gone).
import os, sys, traceback
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
from ms2_common import *          # H, ue, GS, RT, SE, C (world, units), pos, d2, dist, res, near, put, place, ground, walk, until, need, setneed, empty_stockpiles ...
import art_common as A            # A.C (pc, pawn, tw, folder), A.aim, A.pixel, A.shot, A.pie, A.hold_all_units, A.actors, A.by_label

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms3-art"
RESULT = os.environ.get("QA_RESULT", OUT + "/result.json")
A.OUT = OUT
G = "/Game/Nomads/"
N = H.R["numbers"]
V = ue.Vector
WANT = {"Small": 585.0, "Medium": 950.0, "Large": 1390.0}        # light reach (Codex saw 584.6 / 950 / 1388.5)
WIDTH = {"Small": 112.0, "Medium": 182.0, "Large": 266.0}        # hearth widths (Codex's fire_sizes.py)
BLOCKER = {"Small": 56.0, "Medium": 91.0, "Large": 133.0}        # blocker capsule radius = width / 2 + margin (Codex's reload numbers)
PARK = V(5200, -3800, 0)                                         # the T15 test's parking place: floor, 6 m+ from every fire
CAMP = V(-4000, 0, 0)                                            # where the nomads start (Codex's probe): remembered at once, so not "unknown"
REEDS_AT = {"MS3_Reeds_0": (-5600, 1090), "MS3_Reeds_1": (-4960, 1090), "MS3_Reeds_2": (-4290, 2080), "MS3_Reeds_3": (-5440, 2510)}   # art-ms3.md, T11 Gym placement
PARK_PARK = (5200, -3800)


# ----------------------------------------------------------------------------------------------------------------- helpers
def load(p): return ue.load_asset(p)


def pr(o, n):
    try: return o.get_editor_property(n)
    except Exception: return None


def path_of(o): return o.get_path_name().split(".")[0] if o else None


async def section(name, fn, top=True):
    """Run one part; an exception becomes one red check and does not stop the others. QA_CASE only gates the top-level parts."""
    want = os.environ.get("QA_CASE", "")
    if top and want and name not in want.split(","):
        return
    try:
        r = fn()
        if hasattr(r, "__await__"):
            await r
    except Exception as e:
        H.ok(name + "_ran", False, repr(e)[:160] + " | " + traceback.format_exc()[-400:])
        if UES_world():
            try: await H.end_pie()
            except Exception: pass


def UES_world():
    try: return H.UES.get_game_world() is not None
    except Exception: return False


def nl_radius(sky, p):
    r = sky.find_nearest_light(p)
    if isinstance(r, tuple):
        if len(r) == 3: return r[2] if r[0] else None
        if len(r) == 2: return r[1] if r[1] and r[1] > 0 else None
    return None


def fires_by_size():
    out = {}
    for a in A.actors(ue.Actor):
        n = a.get_class().get_name()
        if n.startswith("BP_Campfire_"):
            out[n.split("_")[2]] = a
    return out


def grid_spots():
    out = []
    for x in range(-9000, 9001, 1500):
        for y in range(-9000, 9001, 1500):
            g = ground(V(x, y, 100))
            if g: out.append(g)
    return out


def hovered_stencil(actor):
    """The soft white outline of a hovered object = custom depth stencil 250 (T1, measure_motion.py)."""
    return any(pr(c, "render_custom_depth") and pr(c, "custom_depth_stencil_value") == 250 for c in actor.get_components_by_class(ue.PrimitiveComponent))


async def hover_on(actor, dz=40.0, arm=900.0, at=None):
    """Real cursor on the actor; returns what the game says is hovered (None = nothing, "off screen" = the camera could not bring it into the picture)."""
    p = pos(actor)
    tgt = at if at is not None else V(p.x, p.y, p.z + dz)
    vp = A.C["pc"].get_viewport_size()
    px = None
    for _ in range(3):   # the camera glides: aim again if the point is not on screen yet
        await A.aim(tgt, arm)
        px = A.pixel(tgt)
        if px and 0 <= px[0] < vp[0] and 0 <= px[1] < vp[1]:
            break
    N.setdefault("hover_px_and_viewport", {})[actor.get_actor_label()] = [px, list(vp)]
    if not px or not (0 <= px[0] < vp[0] and 0 <= px[1] < vp[1]): return "off screen"
    A.C["pc"].set_mouse_location(int(px[0]), int(px[1]))
    await H.sleep(0.5)
    got = A.C["pc"].get_hovered_environment_actor()
    if got is None:   # diagnostic: what does the cursor trace hit here (visibility channel), so a red can be told from a bad aim
        try:
            hit = A.C["pc"].get_hit_result_under_cursor(ue.CollisionChannel.ECC_VISIBILITY, True)
            hh = hit[-1] if isinstance(hit, tuple) else hit
            tup = hh.to_tuple()
            N.setdefault("hover_diag", {})[actor.get_actor_label()] = {"px": px, "hit_actor": str(tup[9].get_actor_label()) if tup[9] else None, "hit_component": str(tup[10].get_name()) if tup[10] else None, "dz": dz, "arm": arm}
        except Exception as e:
            N.setdefault("hover_diag", {})[actor.get_actor_label()] = {"px": px, "error": repr(e)[:100]}
    return got


def lab(a): return a if isinstance(a, str) or a is None else a.get_actor_label()


def studio_mesh_names(w):
    st = GS.get_all_actors_of_class(w, ue.NomadsPortraitStudio)
    names = []
    if st:
        for c in st[0].get_components_by_class(ue.StaticMeshComponent):
            try:
                if c.is_visible() and c.static_mesh and "Backdrop" not in c.get_name():
                    names.append(c.static_mesh.get_name())
            except Exception: pass
    return names


def visible_meshes(a):
    names = []
    for c in a.get_components_by_class(ue.StaticMeshComponent):
        try:
            if c.is_visible() and c.static_mesh: names.append(c.static_mesh.get_name())
        except Exception: pass
    return names


def standing_spot(target, gap, avoid=()):
    """A floor spot `gap` cm from the target's edge that has a walkable path to the first nomad's start (partial = unreachable)."""
    for deg in range(0, 360, 30):
        s = ground(near(pos(target), target.get_footprint_radius() + gap, deg))
        if s is None: continue
        if all(d2(s, a) > 150 for a in avoid): return s
    return None


# ----------------------------------------------------------------------------------------------------------------- no PIE: assets
def meshinfo(m):
    """(simple shapes, collision profile). Only an int 0 and 'NoCollision' pass: a failed read is a red check, not a green one."""
    shapes, prof, flag = None, None, None
    try:
        bs = pr(m, "body_setup")
        g = bs.get_editor_property("agg_geom")
        shapes = sum(len(g.get_editor_property(k)) for k in ("convex_elems", "box_elems", "sphere_elems", "sphyl_elems"))
        prof = str(bs.get_editor_property("default_instance").get_editor_property("collision_profile_name"))
        flag = str(bs.get_editor_property("collision_trace_flag"))
    except Exception as e:
        shapes = "read failed: " + str(e)[:60]
    return shapes, prof, flag


def assets():
    wd = load(G + "Data/DA_NomadsWorld")
    H.ok("world_data_loads", wd is not None)
    # --- T26 materials
    mats = {}
    for n in ("M_MS3_Ground", "M_MS3_Cliff", "M_MS3_Canopy"):
        mats[n] = load(G + "Environment/MS3/Materials/" + n)
        H.ok("t26_material_loads_" + n, mats[n] is not None)
    H.ok("t26_fallback_texture", load(G + "Environment/MS3/Materials/T_MS3_GrassFallback") is not None)
    for prop, n in (("ground_material", "M_MS3_Ground"), ("cliff_material", "M_MS3_Cliff")):
        v = pr(wd, prop)
        H.ok("t26_world_%s_is_%s" % (prop, n), v is not None and v.get_name().startswith(n), v and v.get_name())
    # parameters Codex's receipt lists: D's generator and the weather drive them, so a rename would silently stop the look
    want = {"M_MS3_Ground": ["PatchAmount", "SnowCover", "WetAmount", "RainDarkening"], "M_MS3_Cliff": ["BandAmount", "BandScale"], "M_MS3_Canopy": ["GradAmount", "GradBottom", "GradTop"]}
    for n, ps in want.items():
        try:
            names = [str(x) for x in ue.MaterialEditingLibrary.get_scalar_parameter_names(mats[n])]
            H.ok("t26_%s_has_its_tuning_parameters" % n, all(p in names for p in ps), [p for p in ps if p not in names])
        except Exception as e:
            N["t26_param_read_" + n] = "not readable from Python: " + str(e)[:60]
    # --- T23 remains
    for n, key in (("SM_Skeleton", "skeleton_mesh"), ("SM_Dust", "dust_mesh")):
        m, w = load(G + "Environment/MS3/Remains/" + n), pr(wd, key)
        H.ok("t23_world_%s_is_%s" % (key, n), m is not None and w is not None and w.get_name() == n, w and w.get_name())
        if not m: continue
        shapes, prof, flag = meshinfo(m)
        b = m.get_bounding_box()
        size = [round(b.max.x - b.min.x), round(b.max.y - b.min.y), round(b.max.z - b.min.z)]
        N[n] = dict(shapes=shapes, profile=prof, trace_flag=flag, size_cm=size, materials=len(pr(m, "static_materials") or []))
        H.ok("t23_no_collision_%s" % n, shapes == 0 and prof == "NoCollision", (shapes, prof))
        H.ok("t23_size_fits_a_nomad_%s" % n, 20 < size[0] < 400 and 20 < size[1] < 400 and 2 < size[2] < 200, size)
        H.ok("t23_one_material_%s" % n, N[n]["materials"] == 1, N[n]["materials"])
    sk, du = load(G + "Environment/MS3/Remains/SM_Skeleton"), load(G + "Environment/MS3/Remains/SM_Dust")
    if sk and du:
        H.ok("t23_skeleton_and_dust_are_two_different_meshes", sk != du)
    # --- T26 trees keep the canopy slot and their gameplay
    for k in ("Small", "Medium", "Big"):
        bp = load(G + "Blueprints/Resources/BP_Wood_" + k)
        d = ue.get_default_object(bp.generated_class())
        vis = pr(d, "display_visual")
        slots = [path_of(o) for o in (pr(vis, "override_materials") or []) if o]
        H.ok("t26_tree_canopy_slot_%s" % k, slots == [G + "Environment/MS3/Materials/M_MS3_Canopy"], slots)
        H.ok("t26_tree_gameplay_%s" % k, "WOOD" in str(pr(d, "resource_type")) and bool(pr(d, "blocks_movement")) and bool(pr(d, "shrink_when_depleted")), (pr(d, "resource_type"), pr(d, "blocks_movement"), pr(d, "shrink_when_depleted")))
    # --- T9 / T19 materials
    fm = load(G + "Discovery/M_FogOfWar")
    H.ok("t9_fog_material_loads", fm is not None)
    try:
        names = [str(x) for x in ue.MaterialEditingLibrary.get_scalar_parameter_names(fm)] + [str(x) for x in ue.MaterialEditingLibrary.get_vector_parameter_names(fm)] + [str(x) for x in ue.MaterialEditingLibrary.get_texture_parameter_names(fm)]
        H.ok("t9_fog_material_has_the_charcoal_parameters", all(p in names for p in ("RememberedBrightness", "RememberedGrey", "MapMin", "MapSize")), names)
    except Exception as e:
        N["t9_fog_params"] = "not readable from Python: " + str(e)[:60]
    H.ok("t19_outline_material_loads", load(G + "LookDev/M_OutlineBand") is not None)
    for n in ("MI_NomadBand", "MI_NomadBand_CoolSlate"):
        mi = load(G + "LookDev/" + n)
        try:
            c = ue.MaterialEditingLibrary.get_material_instance_vector_parameter_value(mi, "InkColor")
            lum = 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b
            H.ok("t19_%s_ink_is_dark_and_opaque_enough" % n, lum < 0.15 and abs(ue.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(mi, "Opacity") - 0.75) < 0.01, [round(lum, 3), c.r, c.g, c.b])
        except Exception as e:
            N["t19_ink_" + n] = "not readable from Python: " + str(e)[:60]
    # --- T10 assets: Codex's 15 packages
    for size in WANT:
        H.ok("t10_BP_Campfire_%s_loads" % size, load(G + "Blueprints/Resources/BP_Campfire_" + size) is not None)
        for kind in ("Flames", "Embers"):
            H.ok("t10_NS_Campfire%s_%s_loads" % (kind, size), load(G + "Environment/Campfire/MS3/NS_Campfire%s_%s" % (kind, size)) is not None)
            H.ok("t10_M_Campfire%s_%s_loads" % (kind, size), load(G + "Environment/Campfire/MS3/M_Campfire%s_%s" % (kind, size)) is not None)
    H.ok("t10_wind_collection_loads", load(G + "Environment/Campfire/MS2/MPC_FireTrial") is not None)
    # --- T11 assets: the world data holds the class, its defaults are a plants resource
    cls = pr(wd, "reeds_class")
    H.ok("t11_world_data_has_ReedsClass", cls is not None and "Reeds" in cls.get_name(), cls and cls.get_name())
    if cls:
        d = ue.get_default_object(cls)
        N["t11_defaults"] = dict(type=str(pr(d, "resource_type")), amount=pr(d, "amount"), blocks=pr(d, "blocks_movement"), shrink=pr(d, "shrink_when_depleted"), work_site=d.is_work_site())
        H.ok("t11_reeds_give_plants", "PLANTS" in str(pr(d, "resource_type")), pr(d, "resource_type"))
        H.ok("t11_reeds_hold_units_and_are_not_a_work_site", (pr(d, "amount") or 0) > 0 and not d.is_work_site(), N["t11_defaults"])
        grass = load(G + "Blueprints/Resources/BP_Grass")
        try:
            sup = cls.get_super_class()
            H.ok("t11_reeds_inherit_from_BP_Grass", grass is not None and sup == grass.generated_class(), sup.get_name())
        except Exception as e:
            N["t11_parent_class"] = "not readable from Python: " + str(e)[:60]


# ----------------------------------------------------------------------------------------------------------------- no PIE: T13
def t13():
    p = ue.NomadBodyPart
    a = p.HEAD_ACCESSORY
    s = ue.new_object(ue.NomadGenSession)
    cfg = load(G + "Data/DA_NomadGeneticsProof")
    if not (cfg and s.initialize(cfg)):
        H.ok("t13_session_starts", False)
        return
    H.ok("t13_session_starts", True)

    def row():
        rows = [r for r in s.get_slot_views() if r.body_part == a]
        return rows[0] if len(rows) == 1 else None

    def request():
        heads = [g for g in s.get_editor_property("genes") if g.body_part == p.HEAD]
        return str(heads[0].head_accessory_id) if len(heads) == 1 else "?"

    r = row()
    H.ok("t13_exactly_one_row_one_default_slot_100_percent", r is not None and r.slot_index == 0 and r.default and r.fill_chance_percent == 100, r is not None and (r.slot_index, r.default, r.fill_chance_percent))
    if r is None: return
    H.ok("t13_counts_are_1_and_1", s.get_slot_count(a) == 1 and s.get_default_count(a) == 1, (s.get_slot_count(a), s.get_default_count(a)))
    H.ok("t13_empty_without_head", not r.filled and not s.get_pool_views(a, 0))
    H.ok("t13_count_cannot_change", (not s.set_slot_counts(a, 2, 0)) and not s.has_unsaved_changes())
    s.randomise_genes_seeded(42)
    r = row()
    H.ok("t13_reroll_fills_the_slot_with_the_request", r.filled and str(r.trait_id) == request(), (r.filled, str(r.trait_id), request()))
    H.ok("t13_no_second_slot", not s.get_pool_views(a, 1))
    for fam in ("Cat", "Dog", "Rabbit"):
        s.try_pick_trait(p.HEAD, 0, fam)
        opts = {str(v.trait_id): v.weight for v in s.get_pool_views(a, 0)}
        H.ok("t13_pool_%s" % fam, opts == {"Legacy": 0, "Bare": 1, fam + "_Native": 1, "Crescent": 1, "LeafCrescent": 1}, opts)
        good, why = True, []
        for c in opts:
            s.try_pick_trait(a, 0, c)
            e = "None" if c == "Legacy" else c
            if request() != e or str(row().trait_id) != c or [str(v.trait_id) for v in s.get_pool_views(a, 0) if v.selected] != [c] or list(s.validate_nomad()):
                good = False; why.append((c, request(), list(s.validate_nomad())))
        H.ok("t13_every_choice_works_%s" % fam, good, why)
        s.try_pick_trait(a, 0, "Bare"); s.try_pick_trait(a, 1, "Crescent"); s.try_pick_trait(a, 0, "BadSet")
        H.ok("t13_bad_picks_ignored_%s" % fam, request() == "Bare", request())
        s.try_pick_trait(a, 0, fam + "_Native")
        s.try_pick_trait(p.HEAD, 0, "Dog" if fam == "Cat" else "Cat")
        H.ok("t13_family_switch_drops_the_set_%s" % fam, request() == fam + "_Native" and not any(v.selected for v in s.get_pool_views(a, 0)), request())
        s.clear_slot(a, 0)
        H.ok("t13_clear_means_Legacy_%s" % fam, request() == "None" and str(row().trait_id) == "Legacy", (request(), str(row().trait_id)))
    s.clear_slot(p.HEAD, 0)
    H.ok("t13_head_cleared_slot_empty_nothing_unsaved", not row().filled and not s.get_pool_views(a, 0) and not s.has_unsaved_changes())
    N["t13_widget"] = "the Gen Tool widget (combo box, labels, save/load) is Slate: not callable from Python, see Notes/qa.md"


# ----------------------------------------------------------------------------------------------------------------- PIE 1: fog on
async def fog_part():
    w = await A.pie("fog", reveal=False, hour=12.0)
    C["w"] = w
    sky, pc = A.C["tw"], A.C["pc"]
    disc = A.actors(ue.NomadsDiscovery)[0]
    U = sorted(A.actors(ue.NomadsUnit), key=lambda x: x.get_name())
    H.ok("pie_12_nomads", len(U) == 12, len(U))
    A.hold_all_units(PARK)
    await H.sleep(1.0)
    u = U[0]
    # --- T9 numbers
    H.ok("t9_sight_numbers_unchanged_15m_4m", (pr(disc, "vision_radius"), pr(disc, "night_vision_radius")) == (1500.0, 400.0), (pr(disc, "vision_radius"), pr(disc, "night_vision_radius")))
    H.ok("t9_fade_is_710", abs((pr(disc, "edge_softness") or 0) - 710.0) < 0.5, pr(disc, "edge_softness"))
    H.ok("t9_moon_strength_is_015", abs((pr(sky, "moon_strength") or 0) - 0.15) < 1e-4, pr(sky, "moon_strength"))
    H.ok("t9_moonlight_starts_on", pr(sky, "moonlight") is True, pr(sky, "moonlight"))
    H.ok("t9_fog_is_on_not_revealed", not disc.is_reveal_all())
    # --- sight radius by the clock
    radii = {}
    for h in (12.0, 0.0, 3.0, 6.0, 8.0, 20.0, 12.0):
        sky.set_hour(h); await H.sleep(0.6)
        radii[h] = round(disc.get_vision_radius(u))
    N["vision_by_hour"] = radii
    H.ok("t9_parking_place_is_dark_so_the_night_numbers_mean_something", not sky.is_lit(pos(u)), pos(u).to_tuple())
    H.ok("t9_day_sight_15m", radii[12.0] == 1500, radii[12.0])
    H.ok("t9_night_sight_4m_in_the_dark", radii[0.0] == 400 and radii[3.0] == 400, (radii[0.0], radii[3.0]))
    # --- fog states: seen now / remembered / unknown / reveal cheat. Spots far from the camp, the park and the fires.
    fires = fires_by_size()
    fire_pos = [pos(a) for a in fires.values()]
    spots = [g for g in grid_spots() if d2(g, CAMP) > 3500 and d2(g, PARK) > 2500 and all(d2(g, f) > 2500 for f in fire_pos)]
    N["fog_spots_found"] = len(spots)
    Sa = spots[0] if spots else None
    Sb = next((g for g in spots if Sa and d2(g, Sa) > 4000), None)
    Sc = next((g for g in spots if Sa and Sb and d2(g, Sa) > 4000 and d2(g, Sb) > 4000), None)
    H.ok("t9_three_far_floor_spots_found_for_the_fog_states", bool(Sa and Sb and Sc), [x and x.to_tuple() for x in (Sa, Sb, Sc)])
    if Sa and Sb and Sc:
        sky.set_hour(12.0)
        place(u, Sa); await H.sleep(1.3)
        H.ok("t9_spot_A_seen_now_by_day", disc.is_seen_now(Sa) and ue.NomadsDiscovery.can_see_point(w, Sa))
        place(u, Sb); await H.sleep(1.6)
        H.ok("t9_spot_A_is_remembered_not_seen_now", (not disc.is_seen_now(Sa)) and ue.NomadsDiscovery.can_see_point(w, Sa), (disc.is_seen_now(Sa), ue.NomadsDiscovery.can_see_point(w, Sa)))
        H.ok("t9_spot_C_never_visited_is_unknown", (not disc.is_seen_now(Sc)) and not ue.NomadsDiscovery.can_see_point(w, Sc))
        disc.set_reveal_all(True); await H.sleep(0.6)
        H.ok("t9_reveal_cheat_shows_unknown_but_is_not_seen_now", ue.NomadsDiscovery.can_see_point(w, Sc) and not disc.is_seen_now(Sc))
        disc.set_reveal_all(False); await H.sleep(0.6)
        H.ok("t9_reveal_off_hides_the_unknown_again", not ue.NomadsDiscovery.can_see_point(w, Sc) and ue.NomadsDiscovery.can_see_point(w, Sa))
        # distances measured along the line away from the park so that no other nomad is near the test points
        dx, dy = Sb.x - PARK.x, Sb.y - PARK.y
        L = max(1.0, (dx * dx + dy * dy) ** 0.5); ux, uy = dx / L, dy / L
        def off(m): return V(Sb.x + ux * m, Sb.y + uy * m, Sb.z)
        sky.set_hour(12.0); await H.sleep(0.8)
        H.ok("t9_day_14m_seen_17m_not", disc.is_seen_now(off(1400)) and not disc.is_seen_now(off(1700)), (disc.is_seen_now(off(1400)), disc.is_seen_now(off(1700))))
        sky.set_hour(0.0); await H.sleep(0.8)
        H.ok("t9_night_3m_seen_6m_not", disc.is_seen_now(off(300)) and not disc.is_seen_now(off(600)), (disc.is_seen_now(off(300)), disc.is_seen_now(off(600))))
        # moonlight switch, both directions: gameplay sight does not move
        sky.set_editor_property("moonlight", False); await H.sleep(0.8)
        H.ok("t9_moon_off_keeps_sight_numbers", disc.is_seen_now(off(300)) and not disc.is_seen_now(off(600)) and round(disc.get_vision_radius(u)) == 400, round(disc.get_vision_radius(u)))
        sky.set_editor_property("moonlight", True); await H.sleep(0.8)
        H.ok("t9_moon_on_again", pr(sky, "moonlight") is True and round(disc.get_vision_radius(u)) == 400)
    # --- T10: real night sight at each fire, normal fog, no reveal: inside the lit circle 15 m, outside it 4 m
    sky.set_hour(0.0); await H.sleep(0.8)
    for size, f in fires.items():
        fp = pos(f); R = nl_radius(sky, fp)
        if not R:
            H.ok("t10_%s_lit_radius_readable" % size, False, R); continue
        inside = next((g for g in (ground(near(fp, 0.6 * R, deg)) for deg in range(0, 360, 30)) if g and sky.is_lit(g)), None)
        outside = next((g for g in (ground(near(fp, 1.25 * R, deg)) for deg in range(0, 360, 30)) if g and not sky.is_lit(g)), None)
        if inside:
            place(u, inside); await H.sleep(0.9)
            H.ok("t10_%s_night_sight_15m_inside_the_lit_circle" % size, round(disc.get_vision_radius(u)) == 1500 and disc.is_seen_now(fp), (round(disc.get_vision_radius(u)), disc.is_seen_now(fp)))
        else:
            H.ok("t10_%s_inside_spot_found" % size, False, "no floor spot inside the circle")
        if outside:
            place(u, outside); await H.sleep(0.9)
            H.ok("t10_%s_night_sight_4m_outside_the_lit_circle" % size, round(disc.get_vision_radius(u)) == 400 and not disc.is_seen_now(fp), (round(disc.get_vision_radius(u)), disc.is_seen_now(fp), round(d2(outside, fp))))
        else:
            H.ok("t10_%s_outside_spot_found" % size, False, "no floor spot outside the circle")
    # --- pictures for the eye and for Codex's C_day / C_night: park block at 06:00, 08:00, noon, night, night with the moon switched off
    put(u, V(PARK.x, PARK.y + 3 * 140 + 140, PARK.z + 100)); await H.sleep(0.5)
    pics = {}
    for tag, hour, moon in (("dawn_0600", 6.0, True), ("morning_0800", 8.0, True), ("noon", 12.0, True), ("night_moon", 0.0, True), ("night_no_moon", 0.0, False)):
        sky.set_hour(hour); sky.set_editor_property("moonlight", moon); await H.sleep(0.9)
        await A.aim(V(PARK.x + 210, PARK.y + 140, 40), 1100)
        pics[tag] = await A.shot(tag)
    sky.set_editor_property("moonlight", True); sky.set_hour(12.0)
    N["fog_pictures"] = pics
    await H.end_pie()


# ----------------------------------------------------------------------------------------------------------------- PIE 2: map revealed
async def gather_check(prefix, r, rtype, u, seconds=60.0):
    """A real player order: select the nomad, RMB-style gather order on the resource. Gathering sped up (2 s a unit), game time x3."""
    pc = A.C["pc"]
    spot = standing_spot(r, 200)
    if spot is None:
        H.ok(prefix + "_has_a_floor_spot_beside_it", False); return
    u.set_held_still(False); u.get_status().set_frozen(True); full(u)
    u.set_editor_property("gather_seconds_per_unit", 2.0)
    place(u, spot); await H.sleep(0.4)
    a0, c0 = r.get_amount(), u.get_carried_amount(rtype)
    pc.clear_selection(); pc.select_unit(u, False)
    gave = pc.issue_gather_order(r)
    H.ok(prefix + "_gather_order_accepted", bool(gave))
    GS.set_global_time_dilation(C["w"], 3.0)
    got = await until(lambda: u.get_carried_amount(rtype) > c0, seconds)   # first run: the resource drops first and the bag fills later, for grass as well as reeds
    GS.set_global_time_dilation(C["w"], 1.0)
    now = (r.get_amount(), u.get_carried_amount(rtype))
    await H.sleep(1.5)   # the bag can be filled a moment after the resource drops: read both again
    N[prefix + "_gather_amount_and_bag_now_then_1.5_s_later"] = [now, (r.get_amount(), u.get_carried_amount(rtype))]
    H.ok(prefix + "_gathered_units_come_off_the_resource_into_the_bag", got and r.get_amount() < a0 and u.get_carried_amount(rtype) > c0, (a0, r.get_amount(), c0, u.get_carried_amount(rtype), now, str(u.get_unit_state())[-30:]))
    u.clear_gather_target(); u.set_held_still(True)
    pc.clear_selection()


def full(u): u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)


async def trees_part(U):
    pc = A.C["pc"]
    trees = [r for r in res(RT.WOOD)]
    N["wood_actors"] = [r.get_name() for r in trees][:12]
    H.ok("t26_wood_resources_exist", len(trees) > 0, len(trees))
    if not trees: return
    tr = max(trees, key=lambda r: r.get_amount())
    full_amt = tr.get_amount()
    pc.clear_selection(); pc.select_environment_actor(tr)
    H.ok("t26_tree_can_be_selected", pc.get_selected_environment_actor() == tr, lab(pc.get_selected_environment_actor()))
    pc.clear_selection()
    # hover on the tree nearest the middle of the map: the tallest one stands at the edge, where the camera cannot be centred on it (first run: off screen)
    th = min(trees, key=lambda r: d2(pos(r), V(0, 0, 0)))
    hov = await hover_on(th, dz=120.0, arm=1100.0)
    N["tree_hovered"] = [th.get_actor_label(), lab(hov)]
    H.ok("t26_tree_can_be_hovered_visibility_channel_blocked", hov == th, lab(hov))
    def height(a): return a.get_actor_bounds(False)[1].z * 2
    h0 = height(tr)
    tr.take_units(max(1, int(full_amt * 0.7)))
    await H.sleep(0.8)
    h1 = height(tr)
    N["tree_height"] = (round(h0), round(h1), full_amt, tr.get_amount())
    H.ok("t26_tree_shrinks_when_gathered", h1 < h0 - 1, (h0, h1))
    tr.set_amount_left(full_amt); await H.sleep(0.5)
    H.ok("t26_tree_regrows_on_refill", abs(height(tr) - h0) < 2, (h0, height(tr)))
    H.ok("t26_tree_still_wood", tr.get_resource_type() == RT.WOOD)
    # a real gather order on a tree (shrinks while a nomad takes it)
    small = min([r for r in res(RT.WOOD) if r.get_amount() > 0], key=lambda r: r.get_amount())
    await gather_check("t26_tree", small, RT.WOOD, U[1])


async def fire_part(U):
    pc, sky, w = A.C["pc"], A.C["tw"], C["w"]
    fires = fires_by_size()
    H.ok("t10_three_campfire_sizes_in_the_level", sorted(fires) == sorted(WANT), sorted(fires))
    if sorted(fires) != sorted(WANT): return
    for u in U: u.set_held_still(True)
    scale = float(pr(sky, "lit_radius_scale"))
    lights, lit = {}, {}
    ncs = []
    for size in ("Small", "Medium", "Large"):
        a = fires[size]
        comps = a.get_components_by_class(ue.SceneComponent)
        nc = list(a.get_components_by_class(ue.NiagaraComponent))
        assets_ = sorted(path_of(c.get_asset()) for c in nc if c.get_asset())
        want = sorted(G + "Environment/Campfire/MS3/NS_Campfire%s_%s" % (k, size) for k in ("Flames", "Embers"))
        H.ok("t10_%s_exactly_its_own_two_Niagara_systems" % size, assets_ == want, assets_)
        H.ok("t10_%s_both_systems_active_visible_no_collision_no_navmesh" % size, len(nc) == 2 and all(c.is_active() and c.is_visible() and not pr(c, "can_ever_affect_navigation") and c.get_collision_enabled() == ue.CollisionEnabled.NO_COLLISION for c in nc))
        ncs += nc
        sprites = [c for c in comps if isinstance(c, ue.StaticMeshComponent) and pr(c, "static_mesh") and "FireSprites" in pr(c, "static_mesh").get_name()]
        H.ok("t10_%s_legacy_sprites_kept_but_hidden" % size, len(sprites) == 1 and not sprites[0].is_visible() and bool(pr(sprites[0], "hidden_in_game")), [(c.get_name(), c.is_visible()) for c in sprites])
        H.ok("t10_%s_hearth_mesh_still_visible" % size, any("SM_Campfire" in m for m in visible_meshes(a)), visible_meshes(a))
        pls = a.get_components_by_class(ue.LightComponent)
        H.ok("t10_%s_exactly_one_light" % size, len(pls) == 1 and isinstance(pls[0], ue.PointLightComponent), [c.get_class().get_name() for c in pls])
        if len(pls) != 1: continue
        lights[size] = pls[0]
        reach = float(pr(pls[0], "attenuation_radius"))
        H.ok("t10_%s_light_reach_%d" % (size, WANT[size]), abs(reach - WANT[size]) <= 0.015 * WANT[size], round(reach, 1))
        lit[size] = nl_radius(sky, pos(a))
        H.ok("t10_%s_lit_circle_is_reach_x_0_7" % size, bool(lit[size]) and abs(lit[size] - reach * scale) < 2, (lit[size], round(reach * scale, 1)))
        # blocker: the capsule is still there and still blocks pawns and the navmesh
        bl = pr(a, "blocker")
        H.ok("t10_%s_blocker_unchanged" % size, bl is not None and abs(bl.get_scaled_capsule_radius() - BLOCKER[size]) < 1.5 and bool(pr(bl, "can_ever_affect_navigation")) and bl.get_collision_response_to_channel(ue.CollisionChannel.ECC_PAWN) == ue.CollisionResponseType.ECR_BLOCK, bl and round(bl.get_scaled_capsule_radius(), 1))
    H.ok("t10_circle_grows_small_medium_large", all(k in lit and lit[k] for k in WANT) and lit["Small"] < lit["Medium"] < lit["Large"], lit)
    try:
        ext = {s: max(ue.SystemLibrary.get_component_bounds(c)[2] for c in fires[s].get_components_by_class(ue.NiagaraComponent)) for s in WANT}
        N["niagara_bounds_radius"] = {k: round(v) for k, v in ext.items()}
        H.ok("t10_flames_grow_small_medium_large", ext["Small"] < ext["Medium"] < ext["Large"], N["niagara_bounds_radius"])
    except Exception as e:
        N["niagara_bounds_radius"] = "not readable: " + str(e)[:60]
    # --- flicker: brightness moves, reach does not, still one light (a second light would show as a count change)
    vals, rads = {s: [] for s in lights}, {s: [] for s in lights}
    for _ in range(60):
        for s, c in lights.items():
            vals[s].append(float(pr(c, "intensity"))); rads[s].append(float(pr(c, "attenuation_radius")))
        await H.sleep(0.1)
    for s in lights:
        spread = (max(vals[s]) - min(vals[s])) / max(sum(vals[s]) / len(vals[s]), 1e-6)
        H.ok("t10_%s_light_flickers_with_fixed_reach" % s, spread > 0.02 and max(rads[s]) - min(rads[s]) < 0.01 and len(fires[s].get_components_by_class(ue.LightComponent)) == 1, (round(100 * spread, 1), round(max(rads[s]) - min(rads[s]), 3)))
    # --- picking: hover (outline) and select work on the hearth; the particles never take the click
    for size, a in fires.items():
        pc.clear_selection()
        hov = await hover_on(a, dz=30.0, arm=1000.0)
        H.ok("t10_%s_hover_picks_the_fire" % size, hov == a, lab(hov))
        H.ok("t10_%s_hover_outline_on" % size, hov == a and hovered_stencil(a))
        pc.select_environment_actor(a)
        H.ok("t10_%s_can_be_selected" % size, pc.get_selected_environment_actor() == a, lab(pc.get_selected_environment_actor()))
        pc.clear_selection()
    # --- the nomads still walk around the fire (path detours), and a move order onto it ends beside it
    for size, a in fires.items():
        fp, r = pos(a), BLOCKER[size]
        pair = None
        for deg in range(0, 180, 30):
            p1, p2 = ground(near(fp, 6 * r + 200, deg)), ground(near(fp, 6 * r + 200, deg + 180))
            if p1 and p2: pair = (p1, p2); break
        if not pair:
            N["t10_%s_path_pair" % size] = "no two floor spots opposite each other: not testable"; continue
        path = ue.NavigationSystemV1.find_path_to_location_synchronously(w, pair[0], pair[1], None, None)
        straight = d2(pair[0], pair[1])
        ok_path = bool(path) and path.is_valid() and not path.is_partial()
        plen = path.get_path_length() if ok_path else None
        pts = list(path.get_editor_property("path_points")) if ok_path else []
        def seg_d(a_, b_, c_):   # distance from point c_ to segment a_-b_ in the floor plane
            vx, vy, wx, wy = b_.x - a_.x, b_.y - a_.y, c_.x - a_.x, c_.y - a_.y
            L2 = vx * vx + vy * vy
            t = 0.0 if L2 == 0 else max(0.0, min(1.0, (wx * vx + wy * vy) / L2))
            return ((a_.x + t * vx - c_.x) ** 2 + (a_.y + t * vy - c_.y) ** 2) ** 0.5
        nearest = min((seg_d(pts[i], pts[i + 1], fp) for i in range(len(pts) - 1)), default=None)
        # a detour around a 1 m disc on a 10 m walk adds only about 20 cm, so "longer by half a radius" was the wrong test: the path must keep out of the blocker and bend
        H.ok("t10_%s_walk_across_goes_around_the_blocker" % size, ok_path and nearest is not None and nearest >= r - 3 and plen > straight + 2, [plen and round(plen), round(straight), r, nearest and round(nearest)])
    a, size = fires["Medium"], "Medium"
    start = ground(near(pos(a), 600, 0)) or ground(near(pos(a), 600, 90)) or ground(near(pos(a), 600, 180)) or ground(near(pos(a), 600, 270))
    if start:
        u = U[2]; u.set_held_still(False); u.get_status().set_frozen(True)
        place(u, start); await H.sleep(0.4)
        pc.clear_selection(); pc.select_unit(u, False)
        pc.issue_move_order_to(pos(a))
        GS.set_global_time_dilation(w, 3.0)
        trail = []
        for _ in range(10):          # 30 game seconds: 6 m at 175 cm/s takes about 4
            await H.sleep(1.0)
            trail.append(round(d2(pos(u), pos(a))))
        GS.set_global_time_dilation(w, 1.0)
        N["t10_move_order_distance_to_fire_each_real_second"] = trail
        N["t10_move_order_unit_state"] = str(u.get_unit_state())[-40:]
        dd = d2(pos(u), pos(a))
        # the nomad reaches the fire (first samples), then its own behaviour walks it away (needs are frozen but it still wanders): judge the closest approach
        near_d = min(trail)
        H.ok("t10_move_order_onto_the_Medium_fire_ends_beside_it_not_on_it", BLOCKER[size] - 5 <= near_d < 250, [near_d, trail[:4]])
        u.set_held_still(True); pc.clear_selection()
    # --- wind: the lean is the particle material's job; here the weather sliders reach the collection, and pictures go to analyse_ms3_t10.py
    mpc = load(G + "Environment/Campfire/MS2/MPC_FireTrial")
    hud = ue.WidgetLibrary.get_all_widgets_of_class(w, ue.NomadsHudWidget, True)[0]
    widgets = {x.get_name(): x for x in ue.ObjectIterator(ue.Widget) if x.get_path_name().startswith(hud.get_path_name())}
    def slide(i, v):
        s = widgets["WPSlider" + str(i)]; s.set_value(v); s.on_value_changed.broadcast(v)
    pics = {}
    for size, a in fires.items():
        p, k = pos(a), WIDTH[size] / WIDTH["Medium"]
        await A.aim(V(p.x, p.y, p.z + 60 * k), {"Small": 650, "Medium": 900, "Large": 1250}[size])
        rec = pics[size] = dict(base_px=A.pixel(V(p.x, p.y, p.z + 46 * k)), upper_px=A.pixel(V(p.x, p.y, p.z + 246 * k)), wind_tags={})
        for name, y in (("calm", 0), ("right", 550), ("left", -550), ("strong", 800)):
            slide(5, abs(y)); slide(6, 90 if y >= 0 else 270)
            await H.sleep(0.8)
            wind = pr(sky, "wind")
            col = ue.MaterialLibrary.get_vector_parameter_value(w, mpc, "Wind") if mpc else None
            if size == "Medium":
                H.ok("t10_wind_%s_reaches_the_collection_the_fires_read" % name, bool(col) and abs(col.r - wind.x) < 2 and abs(col.g - wind.y) < 2 and abs(wind.y - y) < 2, [round(wind.x, 1), round(wind.y, 1), col and round(col.r, 1), col and round(col.g, 1)])
            tags = []
            for i in range(3):
                tags.append("wind_%s_%s_%d" % (size, name, i)); await A.shot(tags[-1]); await H.sleep(0.25)
            rec["wind_tags"][name] = tags
        H.ok("t10_%s_particles_still_running_after_the_wind_sweep" % size, all(c.is_active() for c in fires[size].get_components_by_class(ue.NiagaraComponent)))
        slide(5, 0)
        sky.set_hour(0.0); await H.sleep(1.0)
        rec["night_tag"] = "night_" + size; await A.shot(rec["night_tag"])
        sky.set_hour(12.0); await H.sleep(0.5)
    slide(5, 0)
    N["fire_pictures"] = pics; N["picture_dir"] = A.C["folder"]
    sky.set_weather_instant(ue.NomadsWeather.STORM, 1.0); sky.set_hour(0.0)
    try: sky.set_editor_property("time_scale", 16.0)
    except Exception: pass
    await H.sleep(4.0)
    H.ok("t10_all_six_systems_run_in_a_night_storm_at_16x", all(c.is_active() for c in ncs) and len(ncs) == 6, len(ncs))
    try: sky.set_editor_property("time_scale", 1.0)
    except Exception: pass
    sky.set_weather_instant(ue.NomadsWeather.CLEAR, 1.0); sky.set_hour(12.0)


async def reeds_part(U, start):
    pc, w = A.C["pc"], C["w"]
    L = A.by_label()
    reeds = sorted([a for a in A.actors(ue.NomadsResource) if "Reeds" in a.get_class().get_name()], key=lambda a: a.get_actor_label())
    N["reeds_found"] = [(a.get_actor_label(), a.get_class().get_name(), a.get_amount()) for a in reeds]
    H.ok("t11_four_reed_resources_in_the_Gym", len(reeds) == 4, len(reeds))
    H.ok("t11_old_markers_and_cylinders_are_gone", not [k for k in L if k.startswith("MS2_Reeds_") or k.startswith("GYM_Water_POI_")], [k for k in L if k.startswith("MS2_Reeds_") or k.startswith("GYM_Water_POI_")])
    pond = L.get("GYM_Water_Surface")
    H.ok("t11_pond_surface_still_there", pond is not None)
    if not reeds: return
    for a in reeds:
        want = REEDS_AT.get(a.get_actor_label())
        p = pos(a)
        H.ok("t11_%s_stands_where_Codex_put_it" % a.get_actor_label(), want is not None and abs(p.x - want[0]) < 3 and abs(p.y - want[1]) < 3, [round(p.x), round(p.y), want])
        H.ok("t11_%s_is_plants_not_a_work_site_not_depleted" % a.get_actor_label(), a.get_resource_type() == RT.PLANTS and not a.is_work_site() and not a.is_depleted() and a.get_amount() > 0, (str(a.get_resource_type()), a.get_amount()))
    # --- reachable: a path from the camp to a floor spot beside each one, not partial
    for a in reeds:
        s = standing_spot(a, 150)
        pth = ue.NavigationSystemV1.find_path_to_location_synchronously(w, start, s, None, None) if s else None
        H.ok("t11_%s_reachable_from_the_camp" % a.get_actor_label(), bool(s) and bool(pth) and pth.is_valid() and not pth.is_partial(), s and (round(pth.get_path_length()) if pth else None))
    # --- the pond is still clickable and the reeds do not steal its clicks
    if pond:
        # the pond is wide and its centre sits where the camera cannot centre it (headless picture is 1093 x 624): use the point of its surface nearest the map middle
        po, pe, _ = ue.SystemLibrary.get_component_bounds(pond.root_component)
        cands = [V(po.x + sx * pe.x * 0.6, po.y + sy * pe.y * 0.6, po.z) for sx in (-1, 0, 1) for sy in (-1, 0, 1)]
        h = await hover_on(pond, arm=1500.0, at=min(cands, key=lambda c: c.x * c.x + c.y * c.y))
        N["pond_hover"] = lab(h)
        H.ok("t11_pond_can_still_be_hovered", h == pond or lab(h) == "GYM_Water_Surface", lab(h))
    # --- hover, select, panel per reed (the panel lines are compared with a grass resource's)
    grass = next((g for g in res(RT.PLANTS) if "Reeds" not in g.get_class().get_name() and not g.is_depleted()), None)
    def txt(n):
        o = H.widget_named(hud_of(), n)
        try: return str(o.get_text()) if o else None
        except Exception as e: return "?" + str(e)[:40]
    def shown():
        o = H.widget_named(hud_of(), "StatusPanel")
        return bool(o) and o.get_visibility() != ue.SlateVisibility.COLLAPSED
    async def panel_of(r):
        pc.clear_selection(); pc.select_environment_actor(r); await H.sleep(0.5)
        return shown(), txt("PortraitNameText"), txt("TaskText"), txt("InventoryText")
    gp = await panel_of(grass) if grass else None
    N["panel_of_grass"] = gp
    control = await hover_on(grass, dz=30.0, arm=900.0) if grass else None
    H.ok("t11_control_cursor_works_on_a_grass_resource", grass is not None and control == grass, lab(control))
    for a in reeds:
        n = a.get_actor_label()
        pc.clear_selection()
        h = await hover_on(a, dz=60.0, arm=800.0)
        H.ok("t11_%s_hover_picks_it_with_outline" % n, h == a and hovered_stencil(a), (lab(h), h == a and hovered_stencil(a)))
        pc.select_environment_actor(a)
        H.ok("t11_%s_can_be_selected" % n, pc.get_selected_environment_actor() == a, lab(pc.get_selected_environment_actor()))
        pc.clear_selection()
    r0 = reeds[0]
    sh, name, task, inv = await panel_of(r0)
    N["panel_of_reeds"] = (sh, name, task, inv)
    H.ok("t11_reed_panel_shows", sh and bool(name))
    H.ok("t11_reed_panel_says_plants_with_the_amount", "plants" in (task or "").lower() and ("Amount: %d" % r0.get_amount()) in (inv or ""), (task, inv))
    H.ok("t11_reed_panel_has_the_knowledge_line_like_grass", "Knowledge" in (inv or "") and "per minute" in (inv or "") and "Gathering Plants" in (inv or ""), inv)
    if gp:
        H.ok("t11_reed_panel_has_the_same_lines_as_grass", [ln.split(":")[0] for ln in (inv or "").split("\n")] == [ln.split(":")[0] for ln in (gp[3] or "").split("\n")], (inv, gp[3]))
    st, sm = set(visible_meshes(r0)), set(studio_mesh_names(w))
    H.ok("t11_reed_panel_portrait_holds_the_reed_meshes", bool(st) and st <= sm, [sorted(st), sorted(sm)])
    pc.clear_selection(); pc.select_environment_actor(None)
    # --- remember: a nomad 8 m from a reed remembers it (memory works under the reveal cheat too: it only fills from the nomad's own sight)
    u = U[3]
    s8 = standing_spot(r0, 800)
    if s8:
        place(u, s8); await H.sleep(1.8)
        mem = list(u.get_memory().get_memories())
        N["memory_sample"] = [(m.name, round(m.location.x), round(m.location.y), m.amount) for m in mem if d2(V(m.location.x, m.location.y, 0), pos(r0)) < 400][:3]
        hit = [m for m in mem if d2(V(m.location.x, m.location.y, 0), pos(r0)) < 250]
        H.ok("t11_a_nomad_in_sight_remembers_the_reed", bool(hit), N["memory_sample"])
        H.ok("t11_memory_holds_the_amount_left", bool(hit) and hit[0].amount == r0.get_amount(), (hit and hit[0].amount, r0.get_amount()))
    else:
        H.ok("t11_memory_spot_found", False)
    # --- gather by a real order, and deplete / restore
    await gather_check("t11_reeds", r0, RT.PLANTS, U[4])
    if grass:   # control: the same order on an ordinary grass; if it is red too the expectation is wrong, not the reeds
        await gather_check("t11_grass_control", grass, RT.PLANTS, U[6])
    gc = next((g for g in res(RT.PLANTS) if "Reeds" not in g.get_class().get_name() and g is not grass and g.get_amount() > 0), None)
    if gc:   # control: the same take-all and restore on an ordinary grass, so a reed red can be told from the game's own rule
        ga = gc.get_amount(); gc.take_units(ga); await H.sleep(0.6)
        c1 = (gc.is_depleted(), gc.get_amount())
        gc.set_amount_left(ga); await H.sleep(0.6)
        N["grass_control_take_all_then_restore"] = [ga, c1, (gc.is_depleted(), gc.get_amount())]
    r1 = reeds[1]
    full_amt = r1.get_amount()
    r1.take_units(full_amt); await H.sleep(0.6)
    after_take = (r1.is_depleted(), r1.get_amount())
    r1.set_amount_left(full_amt); await H.sleep(0.6)
    after_restore = (r1.is_depleted(), r1.get_amount())
    N["reed_take_all_then_restore"] = [full_amt, after_take, after_restore]
    gcn = N.get("grass_control_take_all_then_restore")
    H.ok("t11_reed_take_all_reaches_0", after_take[1] == 0, after_take)
    # the grass control showed (first run) that this build keeps a plant at 0 with is_depleted False and set_amount_left does not bring it back: reeds must act the same
    H.ok("t11_reed_take_all_and_restore_behave_like_grass", gcn is not None and tuple(gcn[1]) == after_take and tuple(gcn[2]) == after_restore, [N["reed_take_all_then_restore"], gcn])
    # --- eat: a hungry nomad with no other plants on the map eats from the reeds (same recipe as verify_t3_needs.py: nothing in the stockpile or the bag)
    others = [g for g in res(RT.PLANTS) if "Reeds" not in g.get_class().get_name()]
    for g in others: g.set_amount_left(0)
    empty_stockpiles()
    e = U[5]
    se = standing_spot(reeds[2], 250)
    if se:
        e.set_held_still(False); e.get_status().set_frozen(False); full(e); empty_hands(e)   # needs must run, or it never gets hungry-to-eat
        for ne in (SE.THIRSTY,): setneed(e, ne, 0.0)
        place(e, se); await H.sleep(0.4)
        def total():
            t = 0
            for a_ in reeds:
                try: t += a_.get_amount()
                except Exception: pass     # an eaten-out clump is destroyed
            return t
        before = total()
        # MS2's recipe (verify_t3_needs.py): a nomad decides to eat at a delivery to the stockpile, not while wandering (first runs: it wandered 120 s and never ate)
        e.add_carried(RT.ROCK, 3)
        setneed(e, SE.HUNGRY, 70.0)
        e.order_deliver_to_stockpile(patches()[0])
        low = [70.0]
        def fed(): low[0] = min(low[0], need(e, RT.PLANTS)); return low[0] < 30
        GS.set_global_time_dilation(w, 3.0)
        ate = await until(fed, 120.0)
        GS.set_global_time_dilation(w, 1.0)
        used = before - total()
        H.ok("t11_hungry_nomad_with_only_reeds_around_eats_from_them", ate and used >= 1, (ate, used, low[0], lines(e, 4)))
    else:
        H.ok("t11_eat_spot_found", False)


def hud_of():
    return ue.WidgetLibrary.get_all_widgets_of_class(C["w"], ue.NomadsHudWidget, True)[0]


async def objects_part():
    w = await A.pie("objects", reveal=True, hour=12.0)
    C["w"] = w
    U = sorted(A.actors(ue.NomadsUnit), key=lambda x: x.get_name())
    H.ok("pie2_12_nomads", len(U) == 12, len(U))
    start = ground(pos(U[0])) or pos(U[0])
    A.hold_all_units(PARK)
    await H.sleep(1.0)
    for u in U: u.set_editor_property("gather_seconds_per_unit", 2.0)
    try:
        await section("trees", lambda: trees_part(U), top=False)
        await section("fires", lambda: fire_part(U), top=False)
        await section("reeds", lambda: reeds_part(U, start), top=False)
    finally:
        GS.set_global_time_dilation(w, 1.0)
        await H.end_pie()


async def body():
    await section("assets", assets)
    await section("t13", t13)
    await section("fog", fog_part)
    await section("objects", objects_part)

H.start(body, RESULT)
