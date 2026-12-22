"""Environment import comparison in Lvl_Gym (env-import-1, 2026-12-21). See Notes/env-import.md.

place(confirm=True)  re-creates the ENVDISPLAY_ display copies and the ENVLIVE_ live grass test cluster
                     (deletes earlier copies first). Live Gym resources are never modified.
revert(confirm=True) deletes every ENVDISPLAY_/ENVLIVE_/ENVTMP_ actor. Then save Lvl_Gym, or
                     `git checkout nomads_v1/Content/Maps/Lvl_Gym.umap`.
check()              readback receipt: bounds, collision, click trace, collision extents of placed actors.
reimport_basin(confirm=True)  re-imports SM_Water_Basin over itself (Advisor UCX fix) + readback; saves nothing.
nav_compare()        navmesh points/paths vs the baseline taken before placement.
Importing this module changes nothing.
"""
import unreal as ue

ENV = "/Game/Nomads/Environment/"
GRASS_BP = "/Game/Nomads/Blueprints/Resources/BP_Grass"
PREFIXES = ("ENVDISPLAY_", "ENVLIVE_", "ENVTMP_")

GRASS_SCALE = 2.0  # batch 3 (2026-12-22, designer): all grass is 2x bigger, everywhere grass is defined

# Display copies: label, new mesh (None = copy of the live look), location (cm), scale.
# Area A (environment-plan.md): front row x -1450 (low items), back row x -900 (tall items), old left of new along +Y.
FRONT, BACK = -1450, -900
NEW_DISPLAY = [
    ("Campfire_Small", "Campfire/SM_Campfire_Small", (FRONT, -4300, 0)),
    ("Campfire_Medium", "Campfire/SM_Campfire_Medium", (FRONT, -3900, 0)),
    ("Campfire_Large", "Campfire/SM_Campfire_Large", (FRONT, -3450, 0)),
    ("Stockpile_Dirt_New", "Stockpile/SM_Stockpile_Dirt", (FRONT, -1900, 2)),  # Advisor: XY scale radius/310 = 1, base Z 2
    ("Tree_Small_New", "Resources/Tree/SM_Tree_Small", (BACK, -4050, 0)),
    ("Tree_Medium_New", "Resources/Tree/SM_Tree_Medium", (BACK, -3350, 0)),
    ("Tree_Large_New", "Resources/Tree/SM_Tree_Large", (BACK, -2500, 0)),
    ("Grass_Small_New", "Resources/Grass/SM_Grass_Small", (BACK, -1780, 0)),
    ("Grass_Large_New", "Resources/Grass/SM_Grass_Large", (BACK, -1480, 0)),
    ("Water_Bend", "Resources/Water/SM_Water_Bend", (2500, -1000, -69)),      # Area B, Advisor placement
    ("Water_Basin", "Resources/Water/SM_Water_Basin", (-5200, 1800, -98)),    # Advisor -100, +2 cm over live water (no z-fight)
]
# Current-look copies beside the new ones: label, live actor to copy mesh/material from, location, scale (None = copy).
OLD_DISPLAY = [
    ("Tree_Small_Old", "GYM_Tree_01", (BACK, -4300, 0), None),
    ("Tree_Medium_Old", "GYM_Tree_02", (BACK, -3650, 0), None),
    ("Tree_Large_Old", "GYM_Tree_00", (BACK, -2850, 0), None),
    ("Grass_Small_Old", "GYM_Grass_000", (BACK, -1900, 0), (0.35 * GRASS_SCALE, 0.35 * GRASS_SCALE, 0.35 * GRASS_SCALE)),
    ("Grass_Large_Old", "GYM_Grass_000", (BACK, -1600, 0), (0.35 * GRASS_SCALE, 0.35 * GRASS_SCALE, 0.59 * GRASS_SCALE)),
]
# Live grass test cluster (BP_Grass, walk-through + clickable profile kept): label, mesh (None = BP default), Amount, y.
LIVE_GRASS = [("Grass_Old", None, 3, -1250), ("Grass_Small", "Resources/Grass/SM_Grass_Small", 3, -850),
              ("Grass_Large", "Resources/Grass/SM_Grass_Large", 6, -450)]
LIVE_X = (-1600, -1450, -1300)


def _eas():
    return ue.get_editor_subsystem(ue.EditorActorSubsystem)


def _actors():
    return {a.get_actor_label(): a for a in _eas().get_all_level_actors()}


def _guard():
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world() is not None:
        raise RuntimeError("PIE is running: stop it first")


def revert(confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    _guard()
    gone = [a for l, a in _actors().items() if l.startswith(PREFIXES)]
    for a in gone:
        _eas().destroy_actor(a)
    left = [l for l in _actors() if l.startswith(PREFIXES)]
    return {"removed": len(gone), "left": left}


def _display(label, mesh, loc, scale=(1, 1, 1), mat=None):
    a = _eas().spawn_actor_from_object(mesh, ue.Vector(*loc), ue.Rotator(roll=0, pitch=0, yaw=0))
    a.set_actor_label("ENVDISPLAY_" + label)
    a.set_folder_path("ENVDISPLAY")
    a.set_actor_scale3d(ue.Vector(*scale))
    c = a.static_mesh_component
    c.set_collision_profile_name("NoCollision")  # profile, not the flag (unreal-mcp-lessons 3)
    c.set_editor_property("can_ever_affect_navigation", False)
    if mat:
        c.set_material(0, mat)
    return a


def _patch_disc(patch):
    comps = patch.get_components_by_class(ue.StaticMeshComponent)
    disc = max(comps, key=lambda c: c.get_world_scale().x)
    mat = disc.get_material(0)
    note = ""
    if isinstance(mat, ue.MaterialInstanceDynamic):
        mat, note = mat.get_base_material(), "runtime MID: base material used, tint not copied"
    return disc, mat, note


def place(confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    _guard()
    receipt = {"reverted": revert(confirm=True)["removed"], "notes": []}
    live = _actors()
    for label, path, loc in NEW_DISPLAY:
        g = (GRASS_SCALE,) * 3 if label.startswith("Grass_") else (1, 1, 1)
        _display(label, ue.load_asset(ENV + path), loc, g)
    for label, src, loc, scale in OLD_DISPLAY:
        c = live[src].root_component
        _display(label, c.get_editor_property("static_mesh"), loc,
                 scale or tuple(live[src].get_actor_scale3d().to_tuple()), c.get_material(0))
    disc, mat, note = _patch_disc(live["Res_Patch_1"])
    z = disc.get_world_location().z
    _display("Stockpile_Disc_Old", disc.get_editor_property("static_mesh"), (FRONT, -2700, z),
             tuple(disc.get_world_scale().to_tuple()), mat)
    if note:
        receipt["notes"].append("Stockpile_Disc_Old: " + note)
    cls = ue.EditorAssetLibrary.load_blueprint_class(GRASS_BP)
    for label, path, amount, y in LIVE_GRASS:
        for i, x in enumerate(LIVE_X):
            a = _eas().spawn_actor_from_class(cls, ue.Vector(x, y, 0), ue.Rotator(roll=0, pitch=0, yaw=0))
            a.set_actor_label("ENVLIVE_%s_%02d" % (label, i + 1))
            a.set_folder_path("ENVLIVE")
            a.set_editor_property("amount", amount)
            if path:
                c = a.root_component
                c.set_static_mesh(ue.load_asset(ENV + path))
                a.set_actor_scale3d(ue.Vector(GRASS_SCALE, GRASS_SCALE, GRASS_SCALE))
                c.set_material(0, None)  # clear the BP override so the mesh's M_Env_VertexColor shows
            else:
                a.set_actor_scale3d(ue.Vector(GRASS_SCALE, GRASS_SCALE, GRASS_SCALE))
    receipt["placed"] = sorted(l for l in _actors() if l.startswith(("ENVDISPLAY_", "ENVLIVE_")))
    return receipt


def _hit_actor(r):
    for part in (r if isinstance(r, tuple) else (r,)):
        if isinstance(part, ue.HitResult):
            for v in part.to_tuple():
                if isinstance(v, ue.Actor):
                    return v
    return None


def _col_extents(c, loc, zq):
    """Collision extent (cm) towards +X, -X, +Y, -Y, from the closest point on simple collision."""
    fn = getattr(c, "get_closest_point_on_collision", None) or getattr(c, "k2_get_closest_point_on_collision")
    out = []
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        r = fn(ue.Vector(loc.x + dx * 3000, loc.y + dy * 3000, zq))
        q = next((v for v in (r if isinstance(r, tuple) else (r,)) if isinstance(v, ue.Vector)), None)
        out.append(None if q is None else round(abs(q.x - loc.x) if dx else abs(q.y - loc.y), 1))
    return out


def check():
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    rows = {}
    for label, a in sorted(_actors().items()):
        if not label.startswith(("ENVDISPLAY_", "ENVLIVE_")):
            continue
        c = a.root_component
        o, e, _ = ue.SystemLibrary.get_component_bounds(c)
        loc = a.get_actor_location()
        row = {"loc": [round(loc.x), round(loc.y), round(loc.z)], "size": [round(2 * e.x), round(2 * e.y), round(2 * e.z)],
               "z": [round(o.z - e.z, 1), round(o.z + e.z, 1)], "prof": str(c.get_collision_profile_name()),
               "mesh": c.get_editor_property("static_mesh").get_name(), "mat0": c.get_material(0).get_name()}
        if label.startswith("ENVLIVE_"):
            row["amount"] = a.get_editor_property("amount")
            row["footprint"] = round(a.get_footprint_radius(), 1) if hasattr(a, "get_footprint_radius") else "n/a"
            hit = _hit_actor(ue.SystemLibrary.line_trace_single(world, ue.Vector(loc.x, loc.y, 3000), ue.Vector(loc.x, loc.y, -500),
                             ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True))
            row["click"] = hit.get_actor_label() if hit else None
            row["col_ext"] = _col_extents(c, loc, loc.z + 15)
        rows[label] = row
    return rows


def collision_probe(paths, z=50):
    """Spawn each mesh on a temporary BlockAll actor far below the Gym, measure its collision extents, delete it.
    Marks the level dirty with no content change (safe to discard on close)."""
    out = {}
    for p in paths:
        a = _eas().spawn_actor_from_object(ue.load_asset(ENV + p), ue.Vector(0, 0, -20000), ue.Rotator(roll=0, pitch=0, yaw=0))
        a.set_actor_label("ENVTMP_probe")
        c = a.static_mesh_component
        c.set_collision_profile_name("BlockAll")
        out[p.rsplit("/", 1)[-1]] = _col_extents(c, a.get_actor_location(), -20000 + z)
        _eas().destroy_actor(a)
    out["tmp_left"] = [l for l in _actors() if l.startswith("ENVTMP_")]
    return out


# ---- Basin collision fix (Advisor re-export with UCX_SM_Water_Basin_00) ----
BASIN = ENV + "Resources/Water/SM_Water_Basin"
BASIN_FBX = "F:/3D Modelling/Projects/Nomads/Environment/Resources/Water/SM_Water_Basin.fbx"
VERTEX_MAT = ENV + "Resources/M_Env_VertexColor"
INTERCHANGE_FBX = "Interchange.FeatureFlags.Import.FBX"


def _fbx_static_options():
    """Same settings as the first import (sizes came in exact): legacy importer, scale 1, unit conversion off."""
    ui = ue.FbxImportUI()
    ui.set_editor_properties(dict(
        import_mesh=True, import_as_skeletal=False, import_animations=False, import_materials=False, import_textures=False,
        automated_import_should_detect_type=False, mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH))
    d = ue.FbxStaticMeshImportData()
    d.set_editor_properties(dict(
        combine_meshes=True, auto_generate_collision=False, one_convex_hull_per_ucx=True, generate_lightmap_u_vs=False,
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        vertex_color_import_option=ue.VertexColorImportOption.REPLACE, convert_scene=True, force_front_x_axis=False,
        convert_scene_unit=False, import_uniform_scale=1.0, build_nanite=False))
    ui.set_editor_property("static_mesh_import_data", d)
    return ui


def _mesh_facts(m):
    bb = m.get_bounding_box()
    ag = m.get_editor_property("body_setup").get_editor_property("agg_geom")
    col = {k.split("_")[0]: len(ag.get_editor_property(k))
           for k in ("box_elems", "sphere_elems", "sphyl_elems", "convex_elems") if len(ag.get_editor_property(k))}

    def lod0(name):
        fn = getattr(m, name, None)
        try:
            return fn(0) if fn else None
        except Exception:
            return None
    mat = m.get_material(0)
    return {"min": [round(v, 1) for v in bb.min.to_tuple()], "max": [round(v, 1) for v in bb.max.to_tuple()],
            "verts": lod0("get_num_vertices"), "tris": lod0("get_num_triangles"), "col": col,
            "slots": len(m.get_editor_property("static_materials")), "slot0": mat.get_name() if mat else None}


def _probe_box(path):
    """Collision extents of a mesh on a temporary BlockAll actor: +-X/+-Y at mid height, top and bottom at centre.
    The spawn + delete marks the level dirty with no content change (safe to discard on close)."""
    a = _eas().spawn_actor_from_object(ue.load_asset(path), ue.Vector(0, 0, -20000), ue.Rotator(roll=0, pitch=0, yaw=0))
    a.set_actor_label("ENVTMP_probe")
    c = a.static_mesh_component
    c.set_collision_profile_name("BlockAll")
    loc = a.get_actor_location()
    xy = _col_extents(c, loc, loc.z + 35)
    fn = getattr(c, "get_closest_point_on_collision", None) or getattr(c, "k2_get_closest_point_on_collision")

    def z_at(zq):
        r = fn(ue.Vector(loc.x, loc.y, zq))
        q = next((v for v in (r if isinstance(r, tuple) else (r,)) if isinstance(v, ue.Vector)), None)
        return None if q is None else round(q.z - loc.z, 1)
    out = {"+x": xy[0], "-x": xy[1], "+y": xy[2], "-y": xy[3], "top": z_at(loc.z + 3000), "bottom": z_at(loc.z - 3000)}
    _eas().destroy_actor(a)
    out["tmp_left"] = [l for l in _actors() if l.startswith("ENVTMP_")]
    return out


def _where(a):
    if not a:
        return None
    l, s, c = a.get_actor_location(), a.get_actor_scale3d(), a.root_component
    return {"loc": [round(l.x), round(l.y), round(l.z)], "scale": [round(s.x, 2), round(s.y, 2), round(s.z, 2)],
            "mesh": c.get_editor_property("static_mesh").get_name(), "prof": str(c.get_collision_profile_name()),
            "nav": c.get_editor_property("can_ever_affect_navigation")}


def reimport_basin(confirm=False):
    """Re-import SM_Water_Basin over the existing asset (references kept). Saves nothing: save_asset(BASIN) after checks."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    _guard()
    before = _mesh_facts(ue.load_asset(BASIN))
    old = ue.SystemLibrary.get_console_variable_bool_value(INTERCHANGE_FBX)
    ue.SystemLibrary.execute_console_command(None, INTERCHANGE_FBX + " 0")
    try:
        t = ue.AssetImportTask()
        t.set_editor_properties(dict(
            filename=BASIN_FBX, destination_path=BASIN.rsplit("/", 1)[0], destination_name=BASIN.rsplit("/", 1)[1],
            replace_existing=True, replace_existing_settings=True, automated=True, save=False, options=_fbx_static_options()))
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        imported = [str(p) for p in t.get_editor_property("imported_object_paths")]
    finally:
        ue.SystemLibrary.execute_console_command(None, INTERCHANGE_FBX + (" 1" if old else " 0"))
    m = ue.load_asset(BASIN)
    if (m.get_material(0).get_name() if m.get_material(0) else None) != "M_Env_VertexColor":
        m.set_material(0, ue.load_asset(VERTEX_MAT))
    acts = _actors()
    return {"imported": imported, "before": before, "after": _mesh_facts(m), "probe": _probe_box(BASIN),
            "display": _where(acts.get("ENVDISPLAY_Water_Basin")), "live_water": _where(acts.get("GYM_Water_Surface")),
            "interchange_restored": ue.SystemLibrary.get_console_variable_bool_value(INTERCHANGE_FBX) == old}


def nav_compare():
    """Re-sample the navmesh points/paths saved before placement (Saved/envimport_nav_before.json)."""
    import json
    import os
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    ns = ue.NavigationSystemV1
    proj = getattr(ns, "k2_project_point_to_navigation", None) or getattr(ns, "project_point_to_navigation")

    def hit(x, y):
        r = proj(world, ue.Vector(x, y, 50), None, None, ue.Vector(20, 20, 300))
        loc = r[1] if isinstance(r, tuple) else r
        if loc is None or abs(loc.x - x) > 5 or abs(loc.y - y) > 5:
            return None
        return round(loc.z, 1)
    with open(os.path.join(ue.Paths.project_saved_dir(), "envimport_nav_before.json")) as f:
        before = json.load(f)
    diff = []
    for k, v in before["pts"].items():
        _, x, y = k.split("_")
        if hit(int(x), int(y)) != v:
            diff.append(k)
    paths = {}
    for k, a, b in (("A", (-1700, -4500), (-700, 500)), ("B", (1700, -1700), (3300, -300)), ("pondN", (-6200, 1000), (-4200, 2600))):
        p = ns.find_path_to_location_synchronously(world, ue.Vector(a[0], a[1], 50), ue.Vector(b[0], b[1], 50))
        pp = p.get_editor_property("path_points") if p else []
        paths[k] = [len(pp), round(sum((pp[i + 1] - pp[i]).length() for i in range(len(pp) - 1)), 1) if len(pp) > 1 else 0]
    return {"pts_diff": len(diff), "first": diff[:5], "paths": paths, "paths_before": before["paths"]}
