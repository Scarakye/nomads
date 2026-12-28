# MS4 T11 art in play. Headless, Lvl_Gym, saves no asset. Run with run.ps1 -Name verify_art. Result: verify_art_result.json.
# Pictures: nomads_v1/Saved/MS4Art/InGame/.
import os, sys
ROOT = "F:/UnrealProjects/Nomads"
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
SHOTS = ROOT + "/nomads_v1/Saved/MS4Art/InGame/"
KIND = ue.NomadsSiteKind
FIRE, STORE = KIND.CAMPFIRE, KIND.STOCKPILE
TYPES = (RT.PLANTS, RT.WOOD, RT.ROCK, RT.WATER)
SPOT = {}


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def pc(): return GS.get_player_controller(C["w"], 0)
def actors(cls): return list(GS.get_all_actors_of_class(C["w"], cls))


def comps(actor, cls=ue.StaticMeshComponent):
    return [c for c in actor.get_components_by_class(cls) if c.is_visible()]


def meshes(actor):
    return [c.static_mesh.get_name() for c in comps(actor) if c.static_mesh]


def bad_materials(actor):
    out = []
    for c in comps(actor):
        for i in range(c.get_num_materials()):
            m = c.get_material(i)
            if c.static_mesh and (m is None or "WorldGrid" in m.get_name()):
                out.append("%s slot %d %s" % (c.static_mesh.get_name(), i, m and m.get_name()))
    return out


def clean():
    speed(1)
    for s in list(camp().get_sites()): camp().remove_site(s)
    for r in actors(ue.NomadsLooseResource): r.destroy_actor()


def places(kind, centre, radius=3000, step=200):
    offs = range(-radius, radius + 1, step)
    for _, x, y in sorted((x * x + y * y, x, y) for x in offs for y in offs):
        p = ue.Vector(centre.x + x, centre.y + y, centre.z)
        if pc().can_place_site_at(kind, p): yield p


def put_site(kind, centre, finished):
    for p in places(kind, centre):
        g = ground(p)
        if g: return camp().cheat_place_site(kind, g, finished)
    raise RuntimeError("no room for a site")


async def shot(name, at, hour):
    C["sky"].set_hour(hour)
    pawn = GS.get_player_pawn(C["w"], 0)
    vx, vy = pc().get_viewport_size()
    pc().set_mouse_location(int(vx / 2), int(vy / 2))
    pawn.focus_on_location(at, 0.0)
    await H.sleep(2.5)  # exposure settles
    path = SHOTS + name + ".png"
    os.makedirs(SHOTS, exist_ok=True)
    if os.path.exists(path): os.remove(path)
    ue.SystemLibrary.execute_console_command(C["w"], 'HighResShot 1600x900 filename="%s"' % path, pc())
    H.ok("shot_" + name, await H.until(lambda: os.path.exists(path) and os.path.getsize(path) > 0, 20), path)
    await H.sleep(0.5)


# ---- zone edge ----

def ribbons():
    out = []
    for c in ue.ObjectIterator(ue.InstancedStaticMeshComponent):
        if c.get_world() == C["w"]:
            m = c.get_material(0)
            if m and m.get_name() == "M_ZoneEdge": out.append(c)
    return out


def edge():
    r = ribbons()
    return (len(r), r[0].is_visible() if r else False, r[0].get_instance_count() if r else 0)


def want_segments(): return len(camp().get_zone_edge()) // 2


async def zone():
    clean()
    await reset()
    base = SPOT["base"]
    put_site(FIRE, base, True)
    store = put_site(STORE, ue.Vector(base.x + 900, base.y, base.z), True)
    H.ok("edge_hidden_before_menu", not edge()[1], edge())

    def follows(name, before=None):
        r = ribbons()
        n = r[0].get_instance_count() if r else 0
        H.ok(name, len(r) == 1 and r[0].is_visible() and n == want_segments() and n > 0 and n != before,
             "shown %d, wanted %d, before %s" % (n, want_segments(), before))
        return n

    pc().set_build_menu_open(True)
    await H.sleep(0.5)
    n0 = follows("edge_shown_with_menu")
    await shot("zone_edge_day", base, 12.0)
    await shot("zone_edge_night", base, 0.0)
    C["sky"].set_hour(12.0)
    spot = ue.Vector(base.x - 1900, base.y, base.z)
    camp().paint_zone(spot, 500.0, False)
    await H.sleep(0.3)
    n1 = follows("edge_follows_painting", n0)
    camp().paint_zone(spot, 250.0, True)
    await H.sleep(0.3)
    n2 = follows("edge_follows_erasing", n1)
    camp().remove_site(store)
    await H.sleep(0.3)
    follows("edge_follows_removing_a_site", n2)
    pc().set_build_menu_open(False)
    await H.sleep(0.3)
    H.ok("edge_hidden_after_menu_closed", not edge()[1], edge())


# ---- building stages ----

def work_to(site, share):
    for t in (RT.ROCK, RT.WOOD): site.deliver(t, site.get_missing(t))
    for _ in range(2000):
        if site.is_finished() or site.get_progress() >= share: break
        site.add_work(1.0)


async def stages():
    clean()
    await reset()
    base = SPOT["base"]
    for kind, name in ((FIRE, "Campfire"), (STORE, "Stockpile")):
        a = put_site(kind, base, False)
        b = put_site(kind, ue.Vector(base.x, base.y + 800, base.z), False)
        await H.sleep(0.3)
        H.ok("%s_starts_as_preview" % name, not any(m.endswith(("_01", "_02")) for m in meshes(a)) and
             any("PreviewSite" in c.get_material(0).get_name() for c in comps(a) if c.static_mesh and c.get_material(0)),
             [meshes(a), [c.get_material(0).get_name() for c in comps(a) if c.get_material(0)]])
        work_to(a, 0.01)
        work_to(b, 0.6)
        await H.sleep(0.5)
        for site, n in ((a, 1), (b, 2)):
            want = "SM_Site%s_0%d" % (name, n)
            H.ok("%s_stage_%d" % (name, n), want in meshes(site) and not bad_materials(site),
                 [meshes(site), round(site.get_progress(), 2), bad_materials(site)])
        if kind == STORE:
            got = [c.get_editor_property("relative_scale3d") for c in comps(a) if c.static_mesh and "SiteStockpile" in c.static_mesh.get_name()]
            want = a.get_footprint_radius() / 310.0
            H.ok("stockpile_stage_has_the_size_of_its_site", bool(got) and abs(got[0].x - want) < 0.01 and abs(got[0].z - 1) < 0.01,
                 [got and round(got[0].x, 3), round(want, 3)])
        SPOT[name] = (a, b)
    await shot("building_stages", ue.Vector(base.x, base.y + 400, base.z), 12.0)
    for name in ("Campfire", "Stockpile"):
        a = SPOT[name][0]
        work_to(a, 1.0)
        await H.sleep(0.5)
        fin = a.get_finished_actor()
        H.ok("%s_finished_replaces_the_stage" % name, a.is_finished() and fin is not None and not any("SM_Site" in m for m in meshes(a))
             and not bad_materials(fin), [meshes(a), fin and meshes(fin), fin and bad_materials(fin)])


# ---- campfire states ----

def hearth(site): return [m for m in meshes(site.get_finished_actor()) if m.startswith("SM_Campfire_")]


def flames(site):
    return [c.is_visible() for c in site.get_finished_actor().get_components_by_class(ue.FXSystemComponent)]


async def fire():
    clean()
    await reset()
    C["sky"].set_hour(12.0)
    base = SPOT["base"]
    low = put_site(FIRE, base, True)
    out = put_site(FIRE, ue.Vector(base.x, base.y + 800, base.z), True)

    async def state_is(site, fuel, mesh, burning, name):
        if fuel is not None: site.set_fuel(fuel)
        await H.sleep(1.0)
        h, f = hearth(site), flames(site)
        H.ok(name, len(h) == 1 and h[0] == mesh and bool(f) and all(x == burning for x in f) and not bad_materials(site.get_finished_actor()),
             [h, "flames", f, round(site.get_fuel(), 2), bad_materials(site.get_finished_actor())])

    await state_is(low, 3.0, "SM_Campfire_Medium", True, "fire_full")
    await state_is(low, 0.3, "SM_Campfire_Medium_Low", True, "fire_low")
    await state_is(low, 0.0, "SM_Campfire_Medium_Out", False, "fire_out_flame_hidden")
    took = low.deliver(RT.WOOD, 1)
    await state_is(low, None, "SM_Campfire_Medium", True, "fire_full_again_when_wood_arrives")
    H.R["numbers"]["wood_taken_by_the_out_fire"] = took
    low.set_fuel(0.3)
    out.set_fuel(0.0)
    await shot("fire_low_and_out", ue.Vector(base.x, base.y + 400, base.z), 19.5)


# ---- loose resources ----

async def loose():
    clean()
    await reset()
    base = SPOT["base"]
    store = put_site(STORE, base, True)
    patch = store.get_finished_actor()
    for t in TYPES: patch.deposit(t, 8)
    camp().remove_site(store)
    await H.sleep(1.0)
    found = {}
    for r in actors(ue.NomadsLooseResource):
        found[r.get_resource_type().name] = [meshes(r), bad_materials(r)]
    for t in TYPES:
        got = found.get(t.name)
        H.ok("loose_%s_mesh" % t.name.lower(), bool(got) and "SM_Loose_" + t.name.title() in got[0] and not got[1], got)
    await shot("loose_resources", base, 12.0)


# ---- animations ----

def anim(u):
    for c in u.get_components_by_class(ue.SkeletalMeshComponent):
        i = c.get_anim_instance()
        if i and i.get_class().get_name() == "NomadBipedAnimInstance":
            a = i.get_animation_asset()
            return a.get_name() if a else None
    return None


def moving(u): return u.get_velocity().length()


async def builder():
    clean()
    await reset()
    C["sky"].set_hour(12.0)
    base = SPOT["base"]
    u = next(x for x in C["U"] if anim(x) is not None or x.get_components_by_class(ue.NomadBipedAppearanceComponent))
    place(u, ground(near(base, 450, 0)))
    site = put_site(STORE, base, False)
    u.set_held_still(False)
    site.add_nomad(u, True)
    seen = await until(lambda: u.is_working_on_site() and anim(u) == "A_Biped_Build", 60)
    H.ok("builder_plays_build", seen, [state(u), anim(u), lines(u, 4)])
    speed(8)
    done = await until(site.is_finished, 300)
    speed(1)
    await H.sleep(1.5)
    H.ok("builder_stops_afterwards", done and anim(u) != "A_Biped_Build", [done, state(u), anim(u)])


async def sleeper():
    clean()
    await reset()
    base = SPOT["base"]
    fire_site = put_site(FIRE, base, True)
    fire_site.set_fuel(5.0)
    u = next(x for x in C["U"] if x.get_components_by_class(ue.NomadBipedAppearanceComponent))

    async def to_sleep():
        u.set_held_still(True)
        fire_site.set_fuel(5.0)
        C["sky"].set_hour(23.0)
        place(u, ground(near(base, 700, 0)))
        u.add_stamina(15.0 - u.get_stamina(), True)
        u.set_held_still(False)
        ok = await until(lambda: state(u) == "Sleeping" and anim(u) == "A_Biped_Sleep", 60)
        await H.sleep(3.0)
        return ok

    H.ok("sleeper_plays_sleep", await to_sleep(), [state(u), anim(u), lines(u, 4)])
    start, odd = pos(u), []
    end = now() + 10
    while now() < end:
        if anim(u) != "A_Biped_Sleep" or state(u) != "Sleeping": odd.append((state(u), anim(u)))
        await H.sleep(0.25)
    H.ok("sleeper_stays_down", not odd and d2(start, pos(u)) < 5, [odd[:3], round(d2(start, pos(u)), 1)])
    await shot("sleeping_nomad", pos(u), 23.0)

    async def got_up(name, how):
        how()
        samples, end = [], now() + 12
        while now() < end:
            samples.append((state(u), anim(u), moving(u)))
            await H.sleep(0.05)
        slid = [s for s in samples if s[1] == "A_Biped_Sleep" and s[2] > 10]
        woke = next((i for i, s in enumerate(samples) if s[0] != "Sleeping"), None)
        after = [s for s in samples[woke:] if s[1] == "A_Biped_Sleep"] if woke is not None else []
        H.ok(name + "_gets_up", woke is not None and samples[-1][1] != "A_Biped_Sleep", [state(u), anim(u), lines(u, 3)])
        H.ok(name + "_does_not_slide_in_the_pose", not slid, [len(slid), slid[:2]])
        H.R["numbers"][name + "_samples_in_pose_after_waking"] = len(after)

    await got_up("morning", lambda: C["sky"].set_hour(8.0))
    H.ok("sleeper_down_again", await to_sleep(), [state(u), anim(u), lines(u, 4)])
    await got_up("order", lambda: u.move_to_location(SPOT["spots"][20]))


async def pics():
    """Retakes, and two measurements the first pictures raised."""
    clean()
    await reset()
    base = SPOT["base"]
    low = put_site(FIRE, base, True)
    out = put_site(FIRE, ue.Vector(base.x, base.y + 800, base.z), True)
    C["sky"].set_hour(19.0)
    await H.sleep(0.5)
    low.set_fuel(0.3)  # after the clock: a jump in time burns fuel
    out.set_fuel(0.0)
    await H.sleep(1.0)
    H.ok("picture_fires_low_and_out", hearth(low) == ["SM_Campfire_Medium_Low"] and hearth(out) == ["SM_Campfire_Medium_Out"], [hearth(low), hearth(out)])
    await shot("fire_low_and_out", ue.Vector(base.x, base.y + 400, base.z), 19.0)

    clean()
    await reset()
    C["sky"].set_hour(12.0)
    store = put_site(STORE, SPOT["spots"][20], True)
    at = pos(store)
    for t in TYPES: store.get_finished_actor().deposit(t, 8)
    camp().remove_site(store)
    await shot("loose_resources", at, 12.0)

    clean()
    await reset()
    fire_site = put_site(FIRE, base, True)
    u = next(x for x in C["U"] if x.get_components_by_class(ue.NomadBipedAppearanceComponent))
    nights = []
    for i, x in enumerate(v for v in C["U"] if v != u):  # out of the picture
        put(x, near(SPOT["other"], 200 + 60 * (i % 4), i * 40))
    free = [a for a in range(0, 360, 30) if ground(near(base, 700, a))]
    for n, angle in enumerate([free[0], free[len(free) // 3], free[2 * len(free) // 3]]):
        u.set_held_still(True)
        fire_site.set_fuel(5.0)
        C["sky"].set_hour(23.0)
        fire_site.set_fuel(5.0)
        place(u, ground(near(base, 700, angle)))
        u.add_stamina(15.0 - u.get_stamina(), True)
        u.set_held_still(False)
        await until(lambda: state(u) == "Sleeping" and anim(u) == "A_Biped_Sleep", 60)
        await H.sleep(4.0)
        body_mesh = next(c for c in u.get_components_by_class(ue.SkeletalMeshComponent)
                         if c.get_anim_instance() and c.get_anim_instance().get_class().get_name() == "NomadBipedAnimInstance")
        bones = [body_mesh.get_socket_location(body_mesh.get_bone_name(i)) for i in range(body_mesh.get_num_bones())]
        floor = ground(pos(u)).z
        high = lambda: round(max(body_mesh.get_socket_location(body_mesh.get_bone_name(i)).z for i in range(body_mesh.get_num_bones())) - floor)
        sc = pc().project_world_location_to_screen(pos(u))
        vx, vy = pc().get_viewport_size()
        nights.append({"highest_bone_above_ground_cm": high(), "screen_at_1600": sc and [round(sc.x * 1600 / vx), round(sc.y * 900 / vy)],
                       "from_deg": angle, "state": state(u), "nomad_to_fire_cm": round(dist(u, fire_site)),
                       "closest_bone_to_fire_cm": round(min(d2(b, pos(fire_site)) for b in bones))})
        if n == 0:
            await shot("sleeping_nomad", pos(fire_site), 23.0)
            sc = pc().project_world_location_to_screen(pos(u))
            nights[-1]["screen_at_1600"] = sc and [round(sc.x * 1600 / vx), round(sc.y * 900 / vy)]
    H.R["numbers"]["sleepers"] = nights
    H.R["numbers"]["fire_radius_cm"] = 91

    put_site(STORE, ue.Vector(base.x + 900, base.y, base.z), True)
    pts = camp().get_zone_edge()
    ponds = []
    for w in res(RT.WATER):
        o, e = w.get_actor_bounds(False)
        under = [p for p in pts if abs(p.x - o.x) < e.x and abs(p.y - o.y) < e.y]
        if under:
            ponds.append({"pond": w.get_name(), "edge_points_inside": len(under), "edge_z": round(max(p.z for p in under), 1), "surface_z": round(o.z + e.z, 1)})
    H.R["numbers"]["edge_over_water"] = ponds


async def body():
    await fresh()
    C["sky"].set_weather_instant(ue.NomadsWeather.CLEAR, 1.0)
    C["sky"].set_editor_property("hold_clock", True)
    spot = find_place()
    H.ok("place_found", bool(spot))
    if not spot: return
    SPOT.update(spot)
    only = os.environ.get("NOMADS_MODE")  # "zone" = that part alone
    parts = (zone, stages, fire, loose, builder, sleeper)
    if only == "pics": parts = (pics,)
    for part in [p for p in parts if p.__name__ == only] or parts:
        try:
            await part()
        except Exception as e:
            import traceback
            H.R["errors"].append(part.__name__ + ": " + repr(e)[:200] + " | " + traceback.format_exc()[-400:])

H.start(body, HERE + "/verify_art_%s.json" % {"zone": "zone", "pics": "pics"}.get(os.environ.get("NOMADS_MODE"), "result"))
