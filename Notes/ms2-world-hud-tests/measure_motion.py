# T1, "flicker while panning": what a player really does, frame by frame. (a) pan into the camp from the dark for 1.6 s at normal speed, through the
# camera's own Pan(), which the keys call. (b) click the name of a nomad far away: 0.5 s glide. Both at midday and 06:00, clear, fog on.
# "auto" = the held exposure switched off, highlight off too: the comparison. It must fail, otherwise the test proves nothing.
# Still twins: for some pictures the camera is parked at exactly the same spot and settled. Moving against twin = real change of light, without the view angle.
# (c) camera still, cursor on a tree near the camp: the outline of a hovered object must not change the brightness of the ground.
# Game time advances exactly 1/60 s per picture (t.OverrideFPS), however long saving takes. Fixed points on the ground are followed from frame to frame.
# Run:  bash run.sh measure_motion motion/index.json "MS2 T1 flicker in motion" 600     then:  bash analyse_motion.sh        Pass limit: analyse_motion.py.
import glob, math, os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
import game_driver as D
import unreal as ue
W = ue.NomadsWeather
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/motion/"
N = D.R["numbers"]
CASES, TWINS, HOVER = N.setdefault("cases", []), N.setdefault("twins", []), N.setdefault("hover", [])
FPS, ARM, PAN_FRAMES = 60, 2500, 96


async def frames(n):
    for _ in range(n): await D.sleep(0)


def trace(x, y, z):
    hit = ue.SystemLibrary.line_trace_single(D.C["w"], ue.Vector(x, y, z + 3000), ue.Vector(x, y, z - 1000), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
    t = hit.to_tuple() if hit else None  # 5 = impact point, 7 = its normal, 9 = actor
    return (t[5], t[7], t[9]) if t and t[0] and t[9] else None


def ground_points(centre, floor=None, radius=1200, step=150):
    """Points of flat floor around a place, without trees, rocks or nomads on them. floor = the actor most points hit."""
    hits, r = [], range(-radius, radius + 1, step)
    for dx in r:
        for dy in r:
            if math.hypot(dx, dy) > radius: continue
            h = trace(centre.x + dx, centre.y + dy, centre.z)
            if h and h[1].z > 0.99: hits.append(h)
    names = [h[2].get_path_name() for h in hits]
    if not names: return [], floor
    floor = floor or max(set(names), key=names.count)
    return [h[0] for h, n in zip(hits, names) if n == floor], floor


def screen(points):
    out = []
    for p in points:
        s = D.C["pc"].project_world_location_to_screen(p, True)
        if isinstance(s, tuple): s = s[-1] if s[0] else None
        out.append([round(s.x), round(s.y)] if s else None)
    return out


def row_button(name):
    for row in ue.ObjectIterator(ue.NomadsListRowWidget):
        for sep in (".", ":"):
            t = ue.find_object(None, row.get_path_name() + sep + "WidgetTree.NameText")
            if t and str(t.get_text()) == name: return ue.find_object(None, row.get_path_name() + sep + "WidgetTree.RowButton")
    return None


def game_view_only():
    """The Editor's own window answered a few picture requests (3 of 768 on 2026-12-23): it must not draw while the game is filmed."""
    les = D._editor()
    if les: les.editor_set_viewport_realtime(False)


def in_sun(points):
    """Share of the points with nothing between them and the sun, at the hour set now."""
    sun = max(D.GS.get_all_actors_of_class(D.C["w"], ue.DirectionalLight), key=lambda a: a.light_component.get_editor_property("intensity"))
    f, lit = sun.get_actor_forward_vector(), 0
    for p in points:
        a = p + ue.Vector(0, 0, 10)
        h = ue.SystemLibrary.line_trace_single(D.C["w"], a, a - f * 10000.0, ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
        lit += not (h and h.to_tuple()[0])
    return lit / len(points)


async def film(name, points, count, act):
    """count pictures; act(i) moves the camera before picture i. The camera is read after the picture is drawn, so both belong to one frame."""
    pawn, rec, dts = D.C["pawn"], [], []
    a = pawn.get_actor_location()
    for i in range(count):
        act(i)
        f = "%s_%03d.png" % (name, i)
        D.cmd('Shot filename="%s%s" -nosuffix' % (OUT, f))
        await D.sleep(0)
        c = D.C["pc"].player_camera_manager.get_camera_location()
        rec.append(dict(file=f, px=screen(points), cam=[c.x, c.y, c.z]))
        dts.append(D.GS.get_world_delta_seconds(D.C["w"]))
    b = pawn.get_actor_location()
    await D.until(lambda: all(os.path.exists(OUT + r["file"]) and os.path.getsize(OUT + r["file"]) > 0 for r in rec), 60.0)
    lost = [r["file"] for r in rec if not os.path.exists(OUT + r["file"])]
    if lost: D.R["errors"].append("%s: %d pictures missing, first %s" % (name, len(lost), lost[0]))
    if max(abs(t - 1.0 / FPS) for t in dts) > 0.001: D.R["errors"].append("%s: a frame isn't 1/60 s: %.4f to %.4f" % (name, min(dts), max(dts)))
    CASES.append(dict(name=name, frames=rec, metres=round(math.hypot(b.x - a.x, b.y - a.y) / 100, 1)))


async def picture(f, points):
    D.cmd('Shot filename="%s%s" -nosuffix' % (OUT, f))
    await D.sleep(0)
    return dict(file=f, px=screen(points))


async def twins(name, points, every, settle=45):
    """Parks the camera where it was in every n-th picture of a film. settle: frames, twice."""
    pawn, cam = D.C["pawn"], D.C["pc"].player_camera_manager
    film = [c for c in CASES if c["name"] == name][0]["frames"]
    for k in range(3, len(film), every):
        for _ in range(2):  # the second pass takes out what is left of the camera's lag
            c, p, want = cam.get_camera_location(), pawn.get_actor_location(), film[k]["cam"]
            pawn.set_actor_location(ue.Vector(p.x + want[0] - c.x, p.y + want[1] - c.y, p.z), False, True)
            await frames(settle)
        c = cam.get_camera_location()
        TWINS.append(dict(film=name, k=k, off_cm=round(max(abs(c.x - want[0]), abs(c.y - want[1])), 1), **await picture("twin_%s_%03d.png" % (name, k), points)))


def hovered(actor):
    return any(c.get_editor_property("render_custom_depth") and c.get_editor_property("custom_depth_stencil_value") == 250
               for c in actor.get_components_by_class(ue.PrimitiveComponent))


async def hover(label, home, points):
    """Still camera, cursor (middle of the view) on a tree, rock or bush near the camp: outline on, off, on."""
    pawn = D.C["pawn"]
    near = lambda a: math.hypot(a.get_actor_location().x - home.x, a.get_actor_location().y - home.y)
    for r in sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource), key=near)[:12]:
        l = r.get_actor_location(); pawn.focus_on_location(ue.Vector(l.x, l.y, home.z), 0.0); await frames(60)
        if hovered(r): break
    else:
        D.R["errors"].append("hover %s: no object under the cursor" % label); return
    await frames(480)  # the light still drifts for some seconds after the hour was set: 3.6 % over the three pictures with 1 s
    for on in (1, 0, 1):
        D.cmd("nomads.Highlight %d" % on); await frames(60)
        HOVER.append(dict(hour=label, on=on, outlined=hovered(r), object=r.get_name(), **await picture("hover_%s_%d.png" % (label, len(HOVER)), points)))


async def prepare():
    """Camera, sun, far nomad. Returns what both scripts need, or None."""
    pc, pawn, tw = D.C["pc"], D.C["pawn"], D.C["tw"]
    os.makedirs(OUT, exist_ok=True)
    for f in glob.glob(OUT + "*.png"): os.remove(f)
    D.calm(); D.reveal(False); D.cmd("DisableAllScreenMessages")
    D.cmd("t.OverrideFPS %d" % FPS)
    s = D.C["cam"].get_editor_property("post_process_settings")  # the lens darkens the corners: a point crossing the screen would seem to change
    s.set_editor_property("override_vignette_intensity", True); s.set_editor_property("vignette_intensity", 0.0)
    D.C["cam"].set_editor_property("post_process_settings", s)
    held = [c for c in tw.get_components_by_class(ue.PostProcessComponent) if "HeldExposure" in c.get_name()][0]

    units = sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_nomad_number())
    home = D.camp(); home.z = units[0].get_actor_location().z
    camp_points, floor = ground_points(home)
    game_view_only(); await D.state(6, W.CLEAR, 0.5)  # the lowest sun: the far nomad must not stand in a shadow then
    spot = None
    for dist in (4500, 4000, 3500, 3000):  # flat, empty floor for the far nomad, as far as the map allows
        for k in range(16):
            c = home + ue.Vector(dist * math.cos(k * math.pi / 8), dist * math.sin(k * math.pi / 8), 0)
            pts, _ = ground_points(c, floor)
            if len(pts) >= 0.8 * math.pi * 8 ** 2 and max(p.z for p in pts) - min(p.z for p in pts) < 20:
                share = in_sun(pts)
                if not spot or share > spot[3] + 0.05: spot = (c, pts, dist, share)
        if spot and spot[3] >= 0.9: break
    if not spot: D.R["errors"].append("no flat floor for the far nomad"); return None
    far = units[-1]
    stand = far.get_actor_location().z - (trace(home.x, home.y, home.z) or [home])[0].z
    far.set_actor_location(ue.Vector(spot[0].x, spot[0].y, spot[1][0].z + max(stand, 90)), False, True)
    N["outline_fix_saved"] = ue.load_asset("/Game/Nomads/LookDev/M_ResourceHighlight").get_editor_property("disable_pre_exposure_scale")
    N.update(view=str(pc.get_viewport_size()), camp_points=len(camp_points), far_points=len(spot[1]), far_metres=spot[2] / 100, far_in_sun=round(spot[3], 2), far_nomad=str(far.get_nomad_name()))

    side = home + ue.Vector(0, 2500.0 * PAN_FRAMES / FPS, 0)
    yaw = math.radians(pc.player_camera_manager.get_camera_rotation().yaw)
    left = ue.Vector2D(-math.cos(yaw), -math.sin(yaw))  # world -Y in the camera's own right/up
    await D.aim(home, ARM)
    return dict(home=home, side=side, left=left, held=held, camp=camp_points, far=spot[1], nomad=far)


async def body():
    pc, pawn = D.C["pc"], D.C["pawn"]
    S = await prepare()
    if not S: return
    home, side, left, held, camp_points, far = (S[k] for k in ("home", "side", "left", "held", "camp", "nomad"))
    for hour, label in ((12, "midday"), (6, "morning")):
        for mode in ("held", "auto"):
            held.set_editor_property("blend_weight", 1.0 if mode == "held" else 0.0)
            D.cmd("nomads.Highlight %d" % (mode == "held"))
            every, settle = (12, 45) if mode == "held" else (24, 150)  # automatic exposure needs longer to settle
            await D.state(hour, W.CLEAR, 0.0)
            pc.clear_selection()
            pawn.focus_on_location(side, 0.0); await frames(300)
            await film("pan_%s_%s" % (label, mode), camp_points, 3 + PAN_FRAMES + 20,
                       lambda i: pawn.pan(left, 1.0 / FPS) if 3 <= i < 3 + PAN_FRAMES else None)
            await twins("pan_%s_%s" % (label, mode), camp_points, every, settle)
            pawn.focus_on_location(home, 0.0); await frames(300)
            button = row_button(str(far.get_nomad_name()))
            if not button: D.R["errors"].append("no list row for " + str(far.get_nomad_name())); continue
            await film("click_%s_%s" % (label, mode), camp_points + S["far"], 3 + 30 + 40, lambda i: button.on_clicked.broadcast() if i == 3 else None)
            await twins("click_%s_%s" % (label, mode), camp_points + S["far"], every, settle)
        held.set_editor_property("blend_weight", 1.0); D.cmd("nomads.Highlight 1"); pc.clear_selection()
        await hover(label, home, camp_points)
    held.set_editor_property("blend_weight", 1.0)
    D.cmd("t.OverrideFPS 0")
    await D.until(lambda: all(os.path.exists(OUT + x["file"]) for x in TWINS + HOVER), 30.0)

if not os.environ.get("MOTION_IMPORT"): D.start(body, OUT + "index.json")  # probe_motion.py uses the functions above
