"""Re-import biped part FBXs over the existing assets (outline normals, Notes/outline-normals.md).
Legacy FBX importer (Interchange gives a wrong-scale skeleton, see Notes/biped.md). Importing this module changes nothing.
  snap(path)            - readback of one mesh (slots, sockets, tangent settings)
  reimport(species, part, confirm=True)  - one part, same asset path, shared skeleton, NORMALS AND TANGENTS imported
"""
import unreal as ue

SRC = "F:/3D Modelling/Projects/Nomads/Biped/Exports"
DEST = "/Game/Nomads/Biped"
SKELETON = DEST + "/Cat/SK_Biped_Cat_Torso_Skeleton"
sub = None


def _sub():
    global sub
    sub = sub or ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    return sub


def snap(path):
    m = ue.load_asset(path)
    bs = _sub().get_lod_build_settings(m, 0)
    g = lambda k: bs.get_editor_property(k)
    return dict(
        slots=[str(s.get_editor_property("material_slot_name")) + "=" +
               (s.get_editor_property("material_interface").get_name() if s.get_editor_property("material_interface") else "None")
               for s in m.get_editor_property("materials")],
        sockets=len(m.get_editor_property("socket_array")) if "socket_array" in dir(m) else len(_sub().list_sockets(m)),
        skeleton=m.get_editor_property("skeleton").get_name(),
        lods=_sub().get_lod_count(m),
        recompute_tangents=g("recompute_tangents"), recompute_normals=g("recompute_normals"),
        mikk=g("use_mikk_t_space"), hp_tangent=g("use_high_precision_tangent_basis"),
        full_uv=g("use_full_precision_u_vs"), sec_recompute=_sub().get_section_recompute_tangent(m, 0, 0),
        extent=str(m.get_bounds().box_extent))


def reimport(species, part, *, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    name = "SK_Biped_%s_%s" % (species, part)
    folder = "%s/%s" % (DEST, species)
    if not ue.EditorAssetLibrary.does_asset_exist(folder + "/" + name):
        raise RuntimeError("Only re-imports over an existing asset: " + name)
    ui = ue.FbxImportUI()
    ui.set_editor_properties(dict(
        import_mesh=True, import_as_skeletal=True, import_animations=False, import_materials=False,
        import_textures=False, create_physics_asset=False, automated_import_should_detect_type=False,
        mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH,
        skeleton=ue.load_asset(SKELETON)))
    data = ue.FbxSkeletalMeshImportData()
    data.set_editor_properties(dict(
        import_meshes_in_bone_hierarchy=True, import_morph_targets=False, import_mesh_lo_ds=False,
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS,
        normal_generation_method=ue.FBXNormalGenerationMethod.MIKK_T_SPACE,
        vertex_color_import_option=ue.VertexColorImportOption.REPLACE,
        convert_scene=True, force_front_x_axis=False, convert_scene_unit=False,
        import_uniform_scale=1.0, update_skeleton_reference_pose=False, preserve_smoothing_groups=True))
    ui.set_editor_property("skeletal_mesh_import_data", data)
    task = ue.AssetImportTask()
    task.set_editor_properties(dict(
        filename="%s/%s/%s.fbx" % (SRC, species, name), destination_path=folder, destination_name=name,
        replace_existing=True, replace_existing_settings=True, automated=True, save=False, options=ui))
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.get_editor_property("imported_object_paths")]


def uv_report(path, sample=4000):
    """UV channel parity: set count, UV0/UV1 bounds, and UV1 decoded as an oct direction (z should mostly point along the normal)."""
    import math
    m = ue.load_asset(path)
    dm = ue.DynamicMesh()
    lod = ue.GeometryScriptMeshReadLOD(lod_type=ue.GeometryScriptLODType.SOURCE_MODEL, lod_index=0)
    ue.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(m, dm, ue.GeometryScriptCopyMeshFromAssetOptions(), lod)
    q = ue.GeometryScript_MeshQueries
    sets = q.get_num_uv_sets(dm)
    out = dict(uv_sets=sets, triangles=dm.get_triangle_count() if hasattr(dm, "get_triangle_count") else None)
    for i in range(min(sets, 2)):
        r = q.get_uv_set_bounding_box(dm, i)
        box = next(x for x in (r if isinstance(r, tuple) else (r,)) if hasattr(x, 'min'))
        out["uv%d_box" % i] = "%.3f..%.3f, %.3f..%.3f" % (box.min.x, box.max.x, box.min.y, box.max.y)
    if sets > 1:
        r = ue.GeometryScript_UVs.get_mesh_per_vertex_u_vs(dm, 1)
        out['uv1_split_uvs'] = r[-1]
        uvs = r[1].convert_uv_list_to_array()
        up = tot = 0
        for p in list(uvs)[:sample * 10]:
            if p.x == 0 and p.y == 0:
                continue  # unused vertex ids come back as (0,0)
            x, y = p.x * 2 - 1, p.y * 2 - 1
            z = 1 - abs(x) - abs(y)
            up += z >= 0
            tot += 1
        out["uv1_oct_upper_hemisphere_fraction"] = round(up / max(tot, 1), 3)
    return out


PARTS = ("Torso", "Head", "Arm_L", "Arm_R", "Leg_L", "Leg_R", "Tail")


def set_tangent_build(path):
    """Imported tangents must be kept: no recompute, high-precision basis (Notes/outline-normals.md)."""
    m = ue.load_asset(path)
    bs = _sub().get_lod_build_settings(m, 0)
    bs.set_editor_property("recompute_tangents", False)
    bs.set_editor_property("recompute_normals", False)
    bs.set_editor_property("use_high_precision_tangent_basis", True)
    _sub().set_lod_build_settings(m, 0, bs)


def rollout(species, *, confirm=False):
    """Re-import all 7 parts of one species, set tangent build settings, return a compact per-part check."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    rows = []
    for part in PARTS:
        path = "%s/%s/SK_Biped_%s_%s" % (DEST, species, species, part)
        before = snap(path)
        reimport(species, part, confirm=True)
        set_tangent_build(path)
        after, uv = snap(path), uv_report(path)
        same = all(before[k] == after[k] for k in ("slots", "sockets", "skeleton", "lods"))
        rows.append("%s: same_setup=%s uv_sets=%s uv1_up=%s rt=%s hp=%s" % (
            part, same, uv["uv_sets"], uv.get("uv1_oct_upper_hemisphere_fraction"),
            after["recompute_tangents"], after["hp_tangent"]))
    return rows
