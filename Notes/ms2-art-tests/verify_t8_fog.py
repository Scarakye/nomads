# MS2 T8 softer fog. HEADLESS, QA 2026-12-23. Part 1 of 2: the Editor part (numbers + pictures). Part 2: analyse_t8.py (Blender Python) judges the pictures.
# User's words (M2-second-milestone.md, T8): "sight fades out gradually instead of ending at a line. Edges are smooth and still, not pixelated or
# shaking, and beyond the map it is not a blue that looks black." Done when: "no hard step or visible pixels at any camera distance; what can
# be clicked stays as it is." Your eye (user): "does it feel like the end of sight?" -> Left for the user.
# Checks here: published defaults, the sight rules unchanged (what is seen / clickable / remembered), reveal-all, held exposure equal fogged vs revealed,
# and the pictures + projected sample points the analyser needs. Result: nomads_v1/Saved/QA/ms2-art/t8.json (+ t8_images.json from the analyser).
# Run: bash Notes/qa-harness/run_ms2_art.sh t8_fog  (caller holds editor.lock)
import math, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import art_common as A
from art_common import H, N, V, ue, GS

EDGE_AT = V(-5000, -4750, 0)  # west map edge per Codex's receipt (MS2Fog/plane_reload): void (blue) to the west, fogged map to the east
CLUSTER = V(5200, -3800, 0)   # far from the rock and from the edge: Codex's parking place
ARMS = (800, 2500, 6000)


def ray_points(hero, radius):
    """Projected screen points of 8 rays (every 45 deg) from the hero, 0..1.6 x radius every 20 cm, plus a ring set for the stillness check."""
    rays = {}
    for deg in range(0, 360, 45):
        a = math.radians(deg)
        rays[str(deg)] = [A.pixel(V(hero.x + d * math.cos(a), hero.y + d * math.sin(a), 0)) for d in range(0, int(radius * 1.6) + 1, 20)]
    ring = []
    for deg in range(0, 360, 5):
        a = math.radians(deg)
        for f in (0.65, 0.75, 0.85, 0.95, 1.0, 1.05):
            ring.append(A.pixel(V(hero.x + radius * f * math.cos(a), hero.y + radius * f * math.sin(a), 0)))
    return rays, ring


async def body():
    w = await A.pie("t8", reveal=False, hour=12.0)
    if not w:
        H.ok("pie_started", False)
        return
    tw, pc, pawn = A.C["tw"], A.C["pc"], A.C["pawn"]
    fog = ue.NomadsDiscovery.get(w)
    units = sorted(A.actors(ue.NomadsUnit), key=lambda u: u.get_name())
    A.hold_all_units(CLUSTER)
    hero = units[0]
    rocks = [r for r in A.actors(ue.NomadsResource) if r.get_actor_label() == "Res_Rock_2"]
    H.ok("t8_scene_has_rock_Res_Rock_2", bool(rocks))
    if not rocks:
        return
    rock = rocks[0]
    rp = rock.get_actor_location()
    point = V(rp.x, rp.y, 0)
    await H.sleep(0.6)
    for u in units:
        u.get_memory().forget_everything()

    # --- 1. what the player was promised, in numbers: defaults and the unchanged rules --------------------------------
    cell, soft = fog.get_editor_property("cell_size"), fog.get_editor_property("edge_softness")
    mat = fog.get_editor_property("fog_material")
    N["cell_size"], N["edge_softness"], N["fog_material"] = cell, soft, mat.get_path_name() if mat else None
    H.ok("t8_defaults_cell_32_softness_710_T9", cell == 32 and soft == 710, [cell, soft])  # MS3 T9 (Charcoal): fade 710 (was 500)
    H.ok("t8_fog_material_is_M_FogOfWar", bool(mat) and "M_FogOfWar" in mat.get_path_name(), N["fog_material"])
    H.ok("t8_fog_is_on_not_reveal_all", not fog.is_reveal_all())

    hero.teleport(V(point.x + 800, point.y, 100), hero.get_actor_rotation())
    await H.sleep(1.0)
    p = hero.get_actor_location()
    c = V(p.x, p.y, 0)
    r = fog.get_vision_radius(hero)
    N["day_radius"] = r
    N["hero"] = [p.x, p.y, p.z]
    # Sight and click rules are NOT part of T8 ("what can be clicked stays as it is"): inside the radius seen, just outside not.
    H.ok("t8_inside_radius_is_seen_0_5r", fog.is_seen_now(V(c.x + 0.5 * r, c.y, 0)))
    H.ok("t8_dark_outer_rim_still_seen_r_minus_50", fog.is_seen_now(V(c.x + r - 50, c.y, 0)), r)
    H.ok("t8_just_outside_radius_not_seen_r_plus_50", not fog.is_seen_now(V(c.x + r + 50, c.y, 0)), r)
    H.ok("t8_rock_800_cm_away_is_seen", ue.NomadsDiscovery.can_see_actor(w, rock))
    rim = [[ue.NomadsDiscovery.can_see_point(w, V(c.x + d * math.cos(math.radians(a)), c.y + d * math.sin(math.radians(a)), 0)) for d in (r - 100, r + 100)] for a in range(0, 360, 45)]
    N["rim_can_see_point_8_rays"] = rim
    # a campfire or another nomad can also light the ground, so "outside" is only required where nothing else sees it (at least 4 of 8 sides)
    H.ok("t8_just_inside_radius_is_seen_on_all_8_sides_r_minus_100", all(x[0] for x in rim), rim)
    H.ok("t8_just_outside_radius_is_not_seen_on_at_least_4_of_8_sides_r_plus_100", sum(1 for x in rim if not x[1]) >= 4, rim)

    # --- 2. pictures: hidden rock, seen rock, 3 camera distances x 5 still frames, the whole map revealed ------------------
    frames = {}
    await A.aim(point, 2500)
    N["day_ev100_fogged"] = tw.get_held_ev100()
    await A.shot("hidden_before")  # hero is 800 cm from the rock, so the rock is seen: this frame is the 'seen' reference at 2500
    for arm in ARMS:
        # at 800 cm the sight circle (r 1500) does not fit on the screen: look at its east edge instead of its centre
        await A.aim(V(c.x + 0.9 * r, c.y, 0) if arm == 800 else c, arm)
        rays, ring = ray_points(c, r)
        px = A.pixel(c)
        scale = None
        q = A.pixel(V(c.x + 500, c.y, 0))
        if px and q:
            scale = math.hypot(q[0] - px[0], q[1] - px[1]) / 500.0
        tags = []
        for i in range(5):
            tags.append("arm%d_still%d" % (arm, i))
            await A.shot(tags[-1])
        frames["arm%d" % arm] = dict(tags=tags, hero_px=px, px_per_cm=scale, radius_cm=r, rays=rays, ring=ring)
    N["frames"] = frames
    fog.set_reveal_all(True)
    await H.sleep(1.2)
    N["day_ev100_revealed"] = tw.get_held_ev100()
    H.ok("t8_exposure_same_fogged_and_revealed", abs(N["day_ev100_fogged"] - N["day_ev100_revealed"]) < 0.01, [N["day_ev100_fogged"], N["day_ev100_revealed"]])
    H.ok("t8_reveal_all_sees_far_point", ue.NomadsDiscovery.can_see_point(w, V(c.x + 4 * r, c.y, 0)))
    await A.aim(c, 2500)
    await A.shot("revealed")
    fog.set_reveal_all(False)
    await H.sleep(1.0)
    H.ok("t8_fog_back_after_reveal", not ue.NomadsDiscovery.can_see_point(w, V(c.x + 4 * r, c.y, 0)))

    # --- 3. remembered ground: leave, the rock stays known but is not seen now --------------------------------------
    hero.teleport(V(CLUSTER.x, CLUSTER.y, 100), hero.get_actor_rotation())
    await H.sleep(0.9)
    H.ok("t8_remembered_rock_known_but_not_seen_now", ue.NomadsDiscovery.can_see_actor(w, rock) and not fog.is_seen_now(point))
    await A.aim(point, 2500)
    await A.shot("memory")

    # --- 4. map edge: void colour, day and night, 3 distances, 3 frames each --------------------------------------------
    for u in units:
        u.get_memory().forget_everything()
    edges = {}
    for label, hour in (("day", 12.0), ("night", 0.0)):
        tw.set_hour(hour)
        await H.sleep(0.8)
        for arm in ARMS:
            await A.aim(EDGE_AT, arm)
            tags = []
            for i in range(3):
                tags.append("edge_%s_%d_%d" % (label, arm, i))
                await A.shot(tags[-1])
            edges["%s_%d" % (label, arm)] = dict(tags=tags)
    N["edges"] = edges
    tw.set_hour(12.0)

    # --- 5. a camera pan must not leave the fog behind (frames while the camera moves) ------------------------------------
    pawn.focus_on_location(V(CLUSTER.x - 2000, CLUSTER.y, 0), 0.0)
    await H.sleep(1.0)
    pawn.focus_on_location(V(CLUSTER.x + 1500, CLUSTER.y + 1500, 0), 1.2)
    ptags = []
    for i in range(6):
        await H.sleep(0.12)
        ptags.append("pan%d" % i)
        await A.shot(ptags[-1])
    N["pan_tags"] = ptags
    N["viewport"] = list(pc.get_viewport_size())
    N["picture_dir"] = A.C["folder"]
    await H.end_pie()


H.start(body, A.OUT + "/t8.json")
