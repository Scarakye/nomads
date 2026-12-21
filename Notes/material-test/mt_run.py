"""Material test captures in PIE (material-test-1). Matrix: Notes/art-material-test-matrix.md. Plan: mt_plan.py.
Note: Notes/material-test.md. Needs the parents from mt_build.build(confirm=True) (PIE stopped) first.

In the Editor's Python, in short steps (each returns a small receipt):
    import sys; sys.dont_write_bytecode = True
    sys.path.insert(0, r"F:/UnrealProjects/Nomads/Notes/material-test")
    import importlib, mt_plan, mt_run; importlib.reload(mt_plan); importlib.reload(mt_run)
    await mt_run.start_pie()              # fresh single-player Lvl_Gym PIE (refuses if one is running)
    await mt_run.begin()                  # hold nomads, record conditions, calibrate + lock exposure
    await mt_run.capture(["ground"])      # one or two groups per call (mt_plan.ORDER)
    mt_run.finish()                       # restore + verify, write manifest.json/.md (+ Notes copy)
    mt_run.stop_pie()
Later calls only need `import mt_run` (STATE survives a reload too, so a mid-run hot fix keeps the session).
Every change is PIE-only (materials, camera post-process, nomad holds/positions, rock copies) and restored after
each option, each group and at finish(); ending PIE discards the rest. Nothing is saved to the project.
Output: Saved/NomadsLook/material_tests/<run>/ (+ _calib/, _debug/, gpu/).
"""
import asyncio
import json
import math
from datetime import datetime
from pathlib import Path
import unreal as ue
import mt_plan as P
import NomadsLook as look
try:
    import NomadsLook.framing as framing  # env-import-1's camera helper: used as-is, entries added in memory only
except Exception:
    framing = None

GS = ue.GameplayStatics
STATE = globals().get("STATE", {})  # kept across importlib.reload
HERE = Path(__file__).resolve().parent
NOTES_MD = HERE.parent / "material-test-manifest.md"
RECEIPT = HERE / "build_receipt.json"
ROCK_MESH = "/Game/Nomads/Environment/Resources/SM_Rock_Medium"
MESHES = {"rock": ("SM_Rock_Medium",), "grass": ("SM_Grass_Small", "SM_Grass_Large"),
          "tree": ("SM_Tree_Small", "SM_Tree_Medium", "SM_Tree_Large"),
          "water_basin": ("SM_Water_Basin",), "water_bend": ("SM_Water_Bend",)}
WALK = ("GYM_Ground_", "GYM_Ramp")
BLOCK = ("GYM_Tier", "GYM_Wall", "GYM_TallWall", "GYM_Pillar", "GYM_Overhang", "GYM_Canyon", "GYM_UTrap")
PP_KEYS = ("auto_exposure_min_brightness", "auto_exposure_max_brightness", "color_saturation")
CVARS_INT = ("r.AntiAliasingMethod", "r.DynamicGlobalIlluminationMethod", "r.ReflectionMethod",
             "r.Shadow.Virtual.Enable", "r.Substrate", "r.CustomDepth", "nomads.OutlineBand",
             "nomads.OutlineBandShared", "sg.ShadowQuality", "sg.GlobalIlluminationQuality", "sg.ReflectionQuality",
             "sg.PostProcessQuality", "sg.ShadingQuality", "sg.FoliageQuality", "sg.ViewDistanceQuality")
CVARS_FLOAT = ("r.ScreenPercentage",)


def _ues():
    return ue.get_editor_subsystem(ue.UnrealEditorSubsystem)


def _cmd(text):
    ue.SystemLibrary.execute_console_command(STATE["w"], text)


# ---- PIE --------------------------------------------------------------------------------------------------
async def start_pie(timeout=40.0):
    ues = _ues()
    if ues.get_game_world():
        raise RuntimeError("PIE already running: not touched")
    if ues.get_editor_world().get_name() != "Lvl_Gym":
        raise RuntimeError("Open level is not Lvl_Gym")
    ue.get_editor_subsystem(ue.LevelEditorSubsystem).editor_request_begin_play()
    waited = 0.0
    while waited < timeout:
        await asyncio.sleep(0.5)
        waited += 0.5
        w = ues.get_game_world()
        if w and GS.get_player_pawn(w, 0):
            await asyncio.sleep(3.0)  # spawns + appearance settle
            return dict(pie=w.get_path_name(), units=len(GS.get_all_actors_of_class(w, ue.NomadsUnit)))
    raise RuntimeError("PIE did not start in %.0f s" % timeout)


def stop_pie():
    if _ues().get_game_world():
        ue.get_editor_subsystem(ue.LevelEditorSubsystem).editor_request_end_play()
        return "end requested"
    return "no PIE"


async def _wait(seconds):
    await asyncio.sleep(seconds)
    if _ues().get_game_world() != STATE.get("w"):
        raise RuntimeError("PIE session changed")


# ---- camera post-process ----------------------------------------------------------------------------------
def _pp_set(**values):
    """values: key -> value, or None to clear that override (falls back to the level's LOOK_Grade/defaults)."""
    cam = STATE["cam"]
    s = cam.get_editor_property("post_process_settings")
    for k, v in values.items():
        s.set_editor_property("override_" + k, v is not None)
        if v is not None:
            s.set_editor_property(k, v)
    cam.set_editor_property("post_process_settings", s)
    cam.set_post_process_blend_weight(1.0)


def _lock_ev(ev):
    # Min == Max brightness forces a fixed exposure (engine: PostProcessEyeAdaptation.cpp, "!bValidRange").
    _pp_set(auto_exposure_min_brightness=float(ev), auto_exposure_max_brightness=float(ev))


def _grey(on):
    _pp_set(color_saturation=ue.Vector4(1.0, 1.0, 1.0, 0.0) if on else None)


# ---- capture ----------------------------------------------------------------------------------------------
async def _shot(path, settle):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists():
        path.unlink()  # else the size check could see the old file as "finished"
    await _wait(settle)
    _cmd('Shot -NoSuffix filename="%s"' % path.as_posix())
    last = -1
    for _ in range(150):
        await _wait(0.1)
        size = path.stat().st_size if path.exists() else 0
        if size and size == last:
            dims = tuple(P.png_size(path) or (0, 0))
            STATE.setdefault("sizes", set()).add(dims)
            return list(dims)
        last = size
    raise RuntimeError("No PNG at " + str(path))


def _actors():
    return GS.get_all_actors_of_class(STATE["w"], ue.Actor)


def _actor(label):
    return next((a for a in _actors() if a.get_actor_label() == label), None)


def _focus(spec):
    if isinstance(spec, str):
        a = _actor(spec)
        if not a:
            raise KeyError("No actor labelled " + spec)
        loc = a.get_actor_location()
        return (round(loc.x, 1), round(loc.y, 1), 0.0)
    return tuple(float(v) for v in spec)


async def _frame(fr, yaw):
    """Camera pose. Unfrozen: the arm length eases with game time."""
    pawn, focus = STATE["pawn"], _focus(fr["focus"])
    readback = None
    if framing is not None:
        framing.FRAMES["_mt_tmp"] = (focus, fr["arm"], fr["pitch"])
        try:
            readback = await framing.pie("_mt_tmp", yaw=yaw, settle=1.0)
        finally:
            framing.FRAMES.pop("_mt_tmp", None)
        if _ues().get_game_world() != STATE["w"]:
            raise RuntimeError("PIE session changed")
    else:  # same steps as framing.pie
        pawn.reset_rotation()
        pawn.rotate(yaw, fr["pitch"] - pawn.get_editor_property("pitch"))
        step, far = pawn.get_editor_property("zoom_step"), pawn.get_editor_property("max_arm_length")
        pawn.zoom(-far / step)
        pawn.zoom((far - fr["arm"]) / step)
        await _wait(1.0)
        pawn.focus_on_location(ue.Vector(*focus), 0.0)
        await _wait(1.0)
    loc = pawn.get_actor_location()
    info = dict(pitch=fr["pitch"], yaw=yaw, yaw_spec=fr["yaw"], arm_cm=fr["arm"], focus=list(focus),
                pawn=[round(loc.x, 1), round(loc.y, 1), round(loc.z, 1)], fov=STATE["fov"],
                helper="NomadsLook.framing.pie" if framing is not None else "mt_run", readback=readback)
    if readback and readback.get("arm") is not None and abs(readback["arm"] - fr["arm"]) > 5:
        STATE["m"]["notes"].append("%s/%s: arm readback %s vs %s" % (fr["group"], fr["frame"], readback["arm"],
                                                                     fr["arm"]))
    return info


# ---- targets ----------------------------------------------------------------------------------------------
def _scan():
    found = {g: [] for g in MESHES}
    walk, block = [], []
    for a in _actors():
        label = a.get_actor_label()
        comps = a.get_components_by_class(ue.StaticMeshComponent)
        for c in comps:
            mesh = c.get_editor_property("static_mesh")
            if mesh is None or not c.is_visible():
                continue
            for g, names in MESHES.items():
                if mesh.get_name() in names:
                    found[g].append(dict(actor=label, comp=c, mesh=mesh.get_name()))
        if isinstance(a, ue.StaticMeshActor) and comps and "POI" not in label:
            mesh = comps[0].get_editor_property("static_mesh")
            t = dict(actor=label, comp=comps[0], mesh=mesh.get_name() if mesh else None)
            if label.startswith(WALK):
                walk.append(t)
            elif label.startswith(BLOCK):
                block.append(t)
    found["ground"] = [t for t in walk if t["actor"].startswith("GYM_Ground_")]
    found["walk"], found["block"] = walk, block
    return found


def _bounds(targets):
    mins, maxs = [], []
    for t in targets:
        o, e, _ = ue.SystemLibrary.get_component_bounds(t["comp"])
        mins.append((o.x - e.x, o.y - e.y))
        maxs.append((o.x + e.x, o.y + e.y))
    return (min(p[0] for p in mins), max(p[0] for p in maxs), min(p[1] for p in mins), max(p[1] for p in maxs))


def _species(unit):
    """Cat / Dog / Rabbit from the part materials (MI_Nomad_<Species>), else the part mesh names."""
    names = []
    for p in unit.get_components_by_class(ue.SkeletalMeshComponent):
        m, asset = p.get_material(0), p.get_skeletal_mesh_asset()
        names += [m.get_name() if m else "", asset.get_name() if asset else ""]
    for s in ("Cat", "Dog", "Rabbit"):
        if any(s in n for n in names):
            return s
    return None


def _tint(mat):
    """Species tint of the current part material (MI constant or a runtime dynamic instance)."""
    try:
        if isinstance(mat, ue.MaterialInstanceDynamic):
            c = mat.k2_get_vector_parameter_value("Tint")
        else:
            c = ue.MaterialEditingLibrary.get_material_instance_vector_parameter_value(mat, "Tint")
        return (round(c.r, 4), round(c.g, 4), round(c.b, 4))
    except Exception:
        STATE["m"]["notes"].append("Tint unreadable on %s: options use (1, 1, 1)" % (mat.get_name() if mat else None))
        return (1.0, 1.0, 1.0)


def _nomad_parts():
    out = []
    for u in GS.get_all_actors_of_class(STATE["w"], ue.NomadsUnit):
        for p in u.get_components_by_class(ue.SkeletalMeshComponent):
            asset = p.get_skeletal_mesh_asset()
            if asset:
                out.append(dict(actor=u.get_actor_label(), comp=p, mesh=asset.get_name(), tint=_tint(p.get_material(0))))
    return out


def _rock_fixture(R):
    """Rotated/scaled copies of the new rock, made from two existing PIE rocks (mesh swapped, moved beside
    Res_Rock_2). PIE-only; restored by R. Python cannot spawn actors in PIE (deferred spawn is not exported)."""
    r2, mesh = _actor("Res_Rock_2"), ue.load_asset(ROCK_MESH)
    if not r2 or not mesh:
        return None
    l2, s2 = r2.get_actor_location(), r2.get_actor_scale3d()
    bottom = l2.z - 50.0 * s2.z  # mesh bounds extent 50 cm, centred pivot (rock-proof.md)
    out = [dict(actor="Res_Rock_2", comp=r2.get_component_by_class(ue.StaticMeshComponent), mesh="SM_Rock_Medium",
                note="original, scale %.2f" % s2.z)]
    # Both copies on the -Y side: +Y of Res_Rock_2 is the pond (hole from y 1200).
    for label, dy, yaw, s in (("Res_Rock_1", -450.0, 0.0, 1.0), ("Res_Rock_3", -1050.0, 200.0, 2.4)):
        a = _actor(label)
        if not a:
            continue
        c = a.get_component_by_class(ue.StaticMeshComponent)
        root = a.get_editor_property("root_component")
        t0 = (a.get_actor_location(), a.get_actor_rotation(), a.get_actor_scale3d())
        m0, mob0, rmob0 = c.get_editor_property("static_mesh"), c.get_editor_property("mobility"), \
            root.get_editor_property("mobility")
        mats0 = [c.get_material(i) for i in range(c.get_num_materials())]

        def undo(a=a, c=c, root=root, t0=t0, m0=m0, mob0=mob0, rmob0=rmob0, mats0=mats0):
            a.set_actor_scale3d(t0[2])
            a.set_actor_location_and_rotation(t0[0], t0[1], False, True)
            c.set_static_mesh(m0)
            for i, m in enumerate(mats0):
                c.set_material(i, m)
            c.set_mobility(mob0)
            root.set_mobility(rmob0)

        R.push("rock copy " + label, undo)
        root.set_mobility(ue.ComponentMobility.MOVABLE)  # a Static root silently refuses moves in PIE
        c.set_mobility(ue.ComponentMobility.MOVABLE)
        c.set_static_mesh(mesh)
        a.set_actor_scale3d(ue.Vector(s, s, s))
        a.set_actor_location_and_rotation(ue.Vector(l2.x, l2.y + dy, bottom + 50.0 * s),
                                          ue.Rotator(roll=0.0, pitch=0.0, yaw=yaw), False, True)
        got = c.get_editor_property("static_mesh")
        out.append(dict(actor=label, comp=c, mesh=got.get_name() if got else None,
                        note="PIE copy: scale %.1f, yaw %.0f, bottom aligned" % (s, yaw)))
    return out if len(out) > 1 else None


def _targets(g, scan, R):
    if g in MESHES:
        return scan[g]
    if g in ("ground", "seam", "wetlands"):
        return scan["ground"]
    if g == "relief":
        return {"walk": scan["walk"], "block": scan["block"]} if scan["walk"] and scan["block"] else None
    if g == "nomad":
        return _nomad_parts()
    if g == "rock_repeat":
        return _rock_fixture(R)
    raise KeyError(g)


def _target_list(targets):
    if isinstance(targets, dict):
        return {k: _target_list(v) for k, v in targets.items()}
    if targets and "tint" in targets[0]:
        return dict(units=len({t["actor"] for t in targets}), parts=len(targets))
    rows = [dict(actor=t["actor"], component=t["comp"].get_name(), mesh=t["mesh"], **({"note": t["note"]}
                                                                                    if "note" in t else {}))
            for t in targets[:25]]
    return rows + ([{"more": len(targets) - 25}] if len(targets) > 25 else [])


# ---- nomads in frame --------------------------------------------------------------------------------------
def _pick_units(n, species_first=False):
    units = list(GS.get_all_actors_of_class(STATE["w"], ue.NomadsUnit))
    picked = []
    if species_first:
        for sp in ("Cat", "Dog", "Rabbit"):
            u = next((u for u in units if u not in picked and _species(u) == sp), None)
            if u:
                picked.append(u)
    picked += [u for u in units if u not in picked]
    return picked[:n]


def _place(units, spots, R):
    placed = []
    for u, (x, y) in zip(units, spots):
        loc0, rot0 = u.get_actor_location(), u.get_actor_rotation()
        R.push("unit " + u.get_actor_label(),
               lambda u=u, l=loc0, r=rot0: u.set_actor_location_and_rotation(l, r, False, True))
        mc = u.get_movement_component()
        if mc:
            mc.stop_movement_immediately()
        u.set_actor_location_and_rotation(ue.Vector(x, y, P.NOMAD_Z), ue.Rotator(roll=0.0, pitch=0.0, yaw=P.NOMAD_YAW),
                                          False, True)
        placed.append(dict(label=u.get_actor_label(), species=_species(u), loc=[x, y, P.NOMAD_Z], yaw=P.NOMAD_YAW,
                           unit=u))
    return placed


def _nomads_for(g, targets, R):
    spec = P.NOMAD_SPOTS.get(g)
    if not spec:
        return []
    if spec == "auto":  # two scale nomads in front of the targets near this group's focus point
        f = _focus(P.GROUP_FOCUS[g])
        near = [t for t in targets if math.hypot(*(ue.SystemLibrary.get_component_bounds(t["comp"])[0].x - f[0],
                                                   ue.SystemLibrary.get_component_bounds(t["comp"])[0].y - f[1]))
                < 1500.0]
        b = _bounds(near or targets)
        spots = [(x, y) for x, y, _ in P.crew_spots(b[0], (b[2] + b[3]) / 2.0)]
        return _place(_pick_units(len(spots)), spots, R)
    kind, spots = spec
    return _place(_pick_units(len(spots), species_first=(kind == "crew")), spots, R)


def _nomad_readback(nomads):
    out = []
    for n in nomads:
        loc = n["unit"].get_actor_location()
        row = {k: v for k, v in n.items() if k != "unit"}
        row["actual"] = [round(loc.x, 1), round(loc.y, 1), round(loc.z, 1)]
        if math.hypot(loc.x - n["loc"][0], loc.y - n["loc"][1]) > 30 or abs(loc.z - n["loc"][2]) > 40:
            STATE["m"]["notes"].append("nomad %s drifted to %s" % (n["label"], row["actual"]))
        out.append(row)
    return out


# ---- materials --------------------------------------------------------------------------------------------
def _exists(path):
    # EditorAssetLibrary refuses to work during PIE (returns False); a plain load works.
    return ue.load_asset(path) is not None


def _parent_path(key):
    rec = STATE.get("build", {}).get("parents", {})
    path = P.PARENTS[key]
    if rec.get(key, {}).get("ok", not rec) and _exists(path):
        return path
    fb = P.FALLBACK.get(key)
    if fb and rec.get(fb, {}).get("ok") and _exists(P.PARENTS[fb]):
        note = "%s unusable: options use the fallback %s" % (key, P.PARENTS[fb])
        if note not in STATE["m"]["notes"]:
            STATE["m"]["notes"].append(note)
        return P.PARENTS[fb]
    return None


def _mid(parent_path, params, extra=None):
    parent = ue.load_asset(parent_path)
    if parent is None:
        raise RuntimeError("Missing parent " + parent_path)
    mid = ue.MaterialLibrary.create_dynamic_material_instance(STATE["w"], parent)
    values = dict(params)
    values.update(extra or {})
    for k, v in values.items():
        if isinstance(v, bool):
            continue
        if isinstance(v, (int, float)):
            mid.set_scalar_parameter_value(k, float(v))
        elif isinstance(v, (list, tuple)):
            rgb = [float(x) for x in v] + [0.0] * (3 - len(v))
            mid.set_vector_parameter_value(k, ue.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    return mid


def _set(targets, mid_for, R):
    for t in targets:
        c = t["comp"]
        orig = [c.get_material(i) for i in range(c.get_num_materials())]
        R.push("material " + t["actor"], lambda c=c, o=orig: [c.set_material(i, m) for i, m in enumerate(o)])
        mat = mid_for(t)
        for i in range(len(orig)):
            c.set_material(i, mat)
    if targets and targets[0]["comp"].get_material(0) != mid_for(targets[0]):
        STATE["m"]["notes"].append("readback: material swap did not stick on " + targets[0]["actor"])


def _current(targets):
    flat = [t for v in targets.values() for t in v] if isinstance(targets, dict) else targets
    out = {}
    for t in flat[:12]:
        c = t["comp"]
        out[t["actor"] + "/" + c.get_name()] = [m.get_path_name() if m else None
                                                for m in (c.get_material(i) for i in range(c.get_num_materials()))]
    if len(flat) > 12:
        out["..."] = ["%d more" % (len(flat) - 12)]
    return out


def _apply(g, opt, targets, parent, R):
    """Returns (material info for the manifest, list of instances made)."""
    if parent is None:
        return dict(kind="current", current=_current(targets)), []
    params = opt["params"]
    if g == "relief":
        mids = {k: _mid(parent, params[k]) for k in ("walk", "block")}
        for k in ("walk", "block"):
            _set(targets[k], lambda t, m=mids[k]: m, R)
        return dict(kind="mid", parent=parent, params=params), list(mids.values())
    if g == "nomad":
        cache = {}

        def per_tint(t):
            if t["tint"] not in cache:
                cache[t["tint"]] = _mid(parent, params, {"Tint": t["tint"]})
            return cache[t["tint"]]
        _set(targets, per_tint, R)
        return dict(kind="mid", parent=parent, params=params, tints=[list(k) for k in cache]), list(cache.values())
    extra = STATE["pond"] if (g == "wetlands" and "WetAmount" in params and STATE.get("pond")) else {}
    mid = _mid(parent, params, extra)
    _set(targets, lambda t: mid, R)
    return dict(kind="mid", parent=parent, params=dict(params, **extra)), [mid]


# ---- GPU cost (ProfileGPU -> log) -------------------------------------------------------------------------
def _log_path():
    d = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_log_dir()))
    p = d / (ue.SystemLibrary.get_game_name() + ".log")
    if p.exists():
        return p
    logs = sorted(d.glob("*.log"), key=lambda q: q.stat().st_mtime)
    return logs[-1] if logs else None


async def _gpu(tag, samples=3):
    log = _log_path()
    if not log:
        return None
    gdir = STATE["dest"] / "gpu"
    gdir.mkdir(exist_ok=True)
    parsed, files = [], []
    for i in range(samples):
        start = log.stat().st_size
        _cmd("ProfileGPU")
        text, last = "", -1
        for _ in range(16):  # until the table is in the log and has stopped growing
            await _wait(0.5)
            _cmd("FlushLog")
            with open(log, "rb") as f:
                f.seek(start)
                text = f.read().decode("utf-8", "replace")
            if len(text) == last and len(P.parse_profilegpu(text)) > 1:
                break
            last = len(text)
        name = "%s_%d.txt" % (tag, i)
        (gdir / name).write_text(text, encoding="utf-8")
        files.append("gpu/" + name)
        parsed.append(P.parse_profilegpu(text))
    return dict(samples=samples, summary=P.summarise_gpu(parsed), raw=files,
                note="ProfileGPU in Editor PIE (not packaged): median of %d single-frame samples, ms" % samples)


# ---- frames -----------------------------------------------------------------------------------------------
async def _debug_masks(fr, mids):
    for m in mids:
        m.set_scalar_parameter_value("DebugMask", 1.0)
    try:
        p = STATE["dest"] / "_debug" / ("%s__%s__masks.png" % (fr["group"], fr["frame"]))
        await _shot(p, 1.0)
        STATE["m"]["debug"].append(dict(image=str(p), note="Translucent water masks from the vertex colours: red = "
                                        "foam (opaque), green = deep (more opaque). Expect red at the shore, green "
                                        "rising to the centre; ripple strokes read as shallow."))
    finally:
        for m in mids:
            m.set_scalar_parameter_value("DebugMask", 0.0)


async def _run_option(fr, opt, targets, framing_info, nomads):
    S, g = STATE, fr["group"]
    m = S["m"]
    parent = _parent_path(opt["parent"]) if opt["parent"] else None
    if opt["parent"] and not parent:
        m["skipped"].append("%s/%s/%s: parent %s not built" % (g, fr["frame"], opt["key"], opt["parent"]))
        return
    R = P.Restorer()
    try:
        info, mids = _apply(g, opt, targets, parent, R)
        tlist = _target_list(targets)
        name = P.capture_name(g, fr["frame"], opt["key"])
        size = await _shot(S["dest"] / name, fr["settle"])
        gpu = await _gpu("%s__%s" % (g, opt["key"])) if fr["gpu"] else None
        _add_row(P.make_row(fr, opt, "colour", S["dest"] / name, size, info, tlist, framing_info, nomads, gpu))
        if fr["grey"]:
            _grey(True)
            try:
                gname = P.capture_name(g, fr["frame"], opt["key"], "grey")
                gsize = await _shot(S["dest"] / gname, 1.0)
            finally:
                _grey(False)
            _add_row(P.make_row(fr, opt, "grey", S["dest"] / gname, gsize, info, tlist, framing_info, nomads))
        if g == "water_basin" and fr["frame"] == "gameplay" and opt["key"] == "B_translucent" and mids:
            await _debug_masks(fr, mids)
    finally:
        m["notes"] += ["restore %s/%s/%s: %s" % (g, fr["frame"], opt["key"], e) for e in R.run()]


def _add_row(row):
    m = STATE["m"]
    m["rows"] = [r for r in m["rows"] if r["id"] != row["id"]] + [row]  # a re-run replaces its row


async def _run_frame(fr, targets, nomads):
    S = STATE
    pre = "%s/%s/" % (fr["group"], fr["frame"])
    S["m"]["skipped"] = [s for s in S["m"]["skipped"] if not s.startswith(pre)]  # re-run: fresh skip list
    yaw = P.resolve_yaw(fr["yaw"], S["sun_forward"])
    GS.set_global_time_dilation(S["w"], S["normal"])
    info = await _frame(fr, yaw)
    rb = _nomad_readback(nomads)
    GS.set_global_time_dilation(S["w"], look.FROZEN)  # identical poses for every option of this view
    try:
        for opt in fr["options"]:
            await _run_option(fr, opt, targets, info, rb)
    finally:
        GS.set_global_time_dilation(S["w"], S["normal"])


# ---- conditions -------------------------------------------------------------------------------------------
def _v4(v):
    return [round(v.x, 3), round(v.y, 3), round(v.z, 3), round(v.w, 3)]


def _sun_info():
    suns = GS.get_all_actors_of_class(STATE["w"], ue.DirectionalLight)
    if not suns:
        return (0.0, 0.0, -1.0), {}
    a = suns[0]
    f = a.get_actor_forward_vector()
    c = a.get_component_by_class(ue.DirectionalLightComponent)
    col = c.get_editor_property("light_color")
    fwd = (f.x, f.y, f.z)
    return fwd, dict(actor=a.get_actor_label(), intensity=round(c.get_editor_property("intensity"), 3),
                     source_angle=round(c.get_editor_property("light_source_angle"), 3),
                     color=[col.r, col.g, col.b], forward=[round(v, 3) for v in fwd],
                     elevation_deg=round(math.degrees(math.asin(max(-1.0, min(1.0, -f.z)))), 1),
                     into_sun_yaw=P.resolve_yaw("into_sun", fwd), side_lit_yaw=P.resolve_yaw("side_lit", fwd))


def _conditions():
    w, cam, pawn = STATE["w"], STATE["cam"], STATE["pawn"]
    cv = {n: ue.SystemLibrary.get_console_variable_int_value(n) for n in CVARS_INT}
    cv.update({n: round(ue.SystemLibrary.get_console_variable_float_value(n), 3) for n in CVARS_FLOAT})
    sky = {}
    for a in GS.get_all_actors_of_class(w, ue.SkyLight)[:1]:
        c = a.get_component_by_class(ue.SkyLightComponent)
        col = c.get_editor_property("light_color")
        sky = dict(intensity=round(c.get_editor_property("intensity"), 3), color=[col.r, col.g, col.b])
    grade = {}
    for v in GS.get_all_actors_of_class(w, ue.PostProcessVolume):
        if v.get_actor_label() == "LOOK_Grade":
            s = v.get_editor_property("settings")
            blend = s.get_editor_property("weighted_blendables").get_editor_property("array")
            grade = dict(exposure_bias=round(s.get_editor_property("auto_exposure_bias"), 3),
                         contrast=_v4(s.get_editor_property("color_contrast")),
                         saturation=_v4(s.get_editor_property("color_saturation")),
                         gain=_v4(s.get_editor_property("color_gain")),
                         blendables=[b.get_editor_property("object").get_name() for b in blend
                                     if b.get_editor_property("object")])
    return dict(level="Lvl_Gym, single-player PIE, nothing saved",
                camera=dict(pitch_default=pawn.get_editor_property("pitch"), fov=STATE["fov"],
                            pawn_z=round(pawn.get_actor_location().z, 1),
                            note="arm = spring arm from the camera pawn pivot (game camera); framing via "
                                 "NomadsLook.framing.pie"),
                sun=STATE["sun"], sky=sky, look_grade=grade, cvars=cv,
                outline="outline band as saved (MI_NomadBand), not touched",
                time="global time dilation 0.0001 during each view's option loop (look-dev freeze); nomads held "
                     "still (SetHeldStill) and placed per group",
                md_copy=str(NOTES_MD))


async def _calibrate(fr):
    """Shots for matching a fixed EV100 to the auto-exposed Gym look (current materials): auto.png once the eye
    adaptation has settled, then the EV ladder. Lumas are measured offline (mt_images.ps1 + mt_plan.calib_ev)."""
    S = STATE
    GS.set_global_time_dilation(S["w"], S["normal"])
    await _frame(fr, P.resolve_yaw(fr["yaw"], S["sun_forward"]))
    await _wait(4.0)  # auto exposure settles (unfrozen)
    cdir = S["dest"] / "_calib"
    await _shot(cdir / "auto.png", 0.3)
    for ev in P.EV_LADDER:
        _lock_ev(ev)
        await _shot(cdir / P.ev_name(ev), 0.8)
    _pp_set(auto_exposure_min_brightness=None, auto_exposure_max_brightness=None)  # auto again until set_ev()
    return cdir


def set_ev(ev, calibration=None):
    """Lock the fixed exposure used by every capture of this run."""
    _lock_ev(ev)
    STATE["ev"] = float(ev)
    STATE["m"]["conditions"]["exposure"] = dict(
        method="fixed for every capture: camera post-process AutoExposure Min = Max Brightness (EV100), matched to "
               "the auto-exposed look on the ground gameplay view; LOOK_Grade bias and local exposure unchanged",
        ev100=round(float(ev), 3), calibration=calibration or {})
    _save()
    return STATE["m"]["conditions"]["exposure"]


def _save():
    S = STATE
    old = {tuple(s) for s in S["m"]["conditions"].get("viewport_sizes", [])}
    S["m"]["conditions"]["viewport_sizes"] = sorted(list(s) for s in old | S.get("sizes", set()))
    P.write_manifest(S["dest"], S["m"], md_copy=NOTES_MD)


# ---- public steps -----------------------------------------------------------------------------------------
async def begin(tag="", ev=None, calibrate_on="ground", into=None):
    """into: an earlier run folder whose manifest gets the re-shot rows (replaced by id); needs that run's ev."""
    w = look._world()
    pawn, cam = look._camera(w)
    if GS.is_game_paused(w):
        raise RuntimeError("Unpause PIE first")
    if into and (ev is None or not (Path(into) / "manifest.json").exists()):
        raise RuntimeError("into= needs an existing run folder and its fixed ev")
    STATE.clear()
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S") + ("_" + tag if tag else "")
    if into:
        dest = Path(into)
    else:
        dest = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / P.OUT_SUBDIR / stamp
        dest.mkdir(parents=True, exist_ok=False)
    R = P.Restorer()
    STATE.update(w=w, pawn=pawn, cam=cam, dest=dest, R=R, normal=GS.get_global_time_dilation(w),
                 fov=round(cam.get_editor_property("field_of_view"), 1),
                 build=json.loads(RECEIPT.read_text(encoding="utf-8")) if RECEIPT.exists() else {})
    s = cam.get_editor_property("post_process_settings")
    orig = {k: (s.get_editor_property("override_" + k), s.get_editor_property(k)) for k in PP_KEYS}
    weight = cam.get_editor_property("post_process_blend_weight")

    def undo_pp(cam=cam, orig=orig, weight=weight):
        st = cam.get_editor_property("post_process_settings")
        for k, (flag, val) in orig.items():
            st.set_editor_property("override_" + k, flag)
            st.set_editor_property(k, val)
        cam.set_editor_property("post_process_settings", st)
        cam.set_post_process_blend_weight(weight)

    R.push("camera post-process", undo_pp)
    STATE["pp_orig"] = {k: v[0] for k, v in orig.items()}
    R.push("time dilation", lambda n=STATE["normal"]: GS.set_global_time_dilation(w, n))
    units = list(GS.get_all_actors_of_class(w, ue.NomadsUnit))
    for u in units:
        R.push("hold " + u.get_actor_label(), lambda u=u, p=u.is_held_still(): u.set_held_still(p))
        u.set_held_still(True)
        mc = u.get_movement_component()
        if mc:
            mc.stop_movement_immediately()
    old_ui = ue.SystemLibrary.get_console_variable_int_value("r.ProfileGPU.ShowUI")
    R.push("r.ProfileGPU.ShowUI", lambda v=old_ui: ue.SystemLibrary.execute_console_command(w, "r.ProfileGPU.ShowUI %d"
                                                                                           % v))
    _cmd("r.ProfileGPU.ShowUI 0")  # no GPU visualiser window popping over the viewport
    STATE["sun_forward"], STATE["sun"] = _sun_info()
    if into:
        m = P.load_manifest(dest)
        m["notes"].append("Second PIE session %s: re-shot rows replace the earlier ones (same fixed EV100 %s, same "
                          "viewport and level state)" % (stamp, ev))
    else:
        m = P.new_manifest(stamp, _conditions())
        m["conditions"]["nomads_held"] = len(units)
        m["assets_created"] = [v["path"] for v in list(STATE["build"].get("toon", {}).values()) +
                               list(STATE["build"].get("parents", {}).values()) if v.get("ok")]
    STATE["m"] = m
    basin = _scan()["water_basin"]
    if basin:
        o, e, _ = ue.SystemLibrary.get_component_bounds(basin[0]["comp"])
        STATE["pond"] = {"WetCentre": (round(o.x, 1), round(o.y, 1)), "WetHalf": (round(e.x, 1), round(e.y, 1))}
    out = dict(run=str(dest), held=len(units), sun=STATE["sun"], pond=STATE.get("pond"),
               parents={k: v.get("ok") for k, v in STATE["build"].get("parents", {}).items()})
    STATE["ev"] = None
    if ev is None:
        fr = next(f for f in P.build_plan([calibrate_on]) if f["frame"] == "gameplay")
        out["calib"] = str(await _calibrate(fr))
        out["next"] = "mt_images.ps1 -Dir <calib>; mt_plan.py calib <calib>; then set_ev(ev, calibration)"
        _save()
    elif into:  # keep the first session's calibration record
        _lock_ev(ev)
        STATE["ev"] = float(ev)
        out["exposure"] = float(ev)
    else:
        out["exposure"] = set_ev(ev, {"given": ev})
    return out


async def capture(groups, frames=None):
    """frames: optional list of frame names (e.g. ["gameplay"]) to split a long group across calls."""
    S = STATE
    if not S.get("m"):
        raise RuntimeError("Run begin() first")
    if S.get("ev") is None:
        raise RuntimeError("Lock the exposure first: set_ev(ev, calibration)")
    if _ues().get_game_world() != S["w"]:
        raise RuntimeError("PIE session changed")
    groups = [groups] if isinstance(groups, str) else list(groups)
    plan, scan, done = P.build_plan(groups), _scan(), {}
    if frames:
        plan = [f for f in plan if f["frame"] in frames]
    for g in groups:
        RG = P.Restorer()
        n0 = len(S["m"]["rows"])
        try:
            targets = _targets(g, scan, RG)
            if not targets:
                S["m"]["skipped"].append("%s: no placed targets found" % g)
                continue
            nomads = _nomads_for(g, targets, RG)
            for fr in [f for f in plan if f["group"] == g]:
                await _run_frame(fr, targets, nomads)
        finally:
            S["m"]["notes"] += ["restore %s: %s" % (g, e) for e in RG.run()]
            GS.set_global_time_dilation(S["w"], S["normal"])
            _save()
        done[g] = len(S["m"]["rows"]) - n0
    return dict(rows=done, total=len(S["m"]["rows"]), sizes=sorted(list(s) for s in S.get("sizes", set())),
                skipped=S["m"]["skipped"][-4:], notes=S["m"]["notes"][-4:])


def finish():
    S = STATE
    if not S.get("m"):
        return "nothing to finish"
    errors = S["R"].run()
    m, cam = S["m"], S["cam"]
    pp = cam.get_editor_property("post_process_settings")
    sun_after = _sun_info()[1]
    check = dict(camera_overrides_as_before=all(pp.get_editor_property("override_" + k) == v
                                                for k, v in S["pp_orig"].items()),
                 time_dilation=round(GS.get_global_time_dilation(S["w"]), 4),
                 sun_unchanged=all(sun_after.get(k) == S["sun"].get(k)
                                   for k in ("intensity", "source_angle", "color", "forward")),
                 nomads_still_held=sum(1 for u in GS.get_all_actors_of_class(S["w"], ue.NomadsUnit)
                                       if u.is_held_still()))
    m["conditions"]["restored" if "restored" not in m["conditions"] else "restored_session2"] = check
    m["notes"] += ["restore (finish): " + e for e in errors]
    _save()
    out = dict(run=str(S["dest"]), rows=len(m["rows"]), restored=check, errors=errors[:5],
               manifest=str(S["dest"] / "manifest.json"), notes_md=str(NOTES_MD))
    STATE.clear()
    STATE["last"] = out
    return out
