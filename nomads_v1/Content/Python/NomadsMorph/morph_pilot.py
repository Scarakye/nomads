"""Coat morph pilot in Unreal (plan Notes/art-morph-implementation.md, decisions Notes/morph-pilot.md).

Importing this module changes nothing. Asset steps need confirm=True and refuse to run during PIE. Re-runnable.

    from NomadsMorph import morph_pilot as mp
    mp.setup(confirm=True)      # 21 painted meshes + 4 masks + M_Nomad_Morph + DA_NomadMorphs + lookup link (not saved)
    mp.check_assets()           # readback receipt (UV sets, lock codes, UV0/UV1 parity, textures, material, data)
    mp.save(confirm=True)       # saves only the pilot's own assets + DA_NomadBipedLookup
    await mp.pie_checks()       # running Lvl_Gym PIE: trio, sharing, swaps mid-walk, 54 pairings, fallbacks, switches
    await mp.stills()           # a few PNGs for the Advisor (paths in the receipt)

Sources (read only): MorphPilot/Exports (painted FBX copies, verified by MorphPilot/Scripts/verify_morph.py)
and MorphStudies/Masks (the proof's 4 packed masks).
"""
import asyncio
import json
import pathlib
import unreal as ue

SRC = "F:/3D Modelling/Projects/Nomads/MorphPilot/Exports"
MASKS = "F:/3D Modelling/Projects/Nomads/MorphStudies/Masks"
ORIG = "/Game/Nomads/Biped"
DEST = ORIG + "/Morph"
SKELETON = ORIG + "/Cat/SK_Biped_Cat_Torso_Skeleton"
MATERIAL = DEST + "/M_Nomad_Morph"
LIBRARY = DEST + "/DA_NomadMorphs"
LOOKUP = "/Game/Nomads/Data/DA_NomadBipedLookup"
PROOF_CONFIG = "/Game/Nomads/Data/DA_NomadGeneticsProof"

KITS = ("Cat", "Dog", "Rabbit")
PARTS = ("Torso", "Head", "Arm_L", "Arm_R", "Leg_L", "Leg_R", "Tail")
ENUM = dict(Torso="TORSO", Head="HEAD", Arm_L="LEFT_ARM", Arm_R="RIGHT_ARM", Leg_L="LEFT_LEG", Leg_R="RIGHT_LEG", Tail="TAIL")
MARKS = ("Plain", "Star", "Bloom", "Tide")
ATLAS = "CoatAtlas_7a7ea596"  # the proof's input mesh revision (sha256 prefix of Biped_Export.blend)
INK, GLINT = "282038", "FFFCF3"
PALETTES = dict(  # sRGB swatches from the plan: Coat, Light, Deep, Accent
    Lagoon=("23C8C7", "FFF4D1", "3E419B", "FFB634"),
    Orchid=("B27AF8", "FFEEDA", "60348D", "7FFFD4"),
    Ember=("FF7460", "FFF1BD", "A22B61", "FFCB40"),
    Dusk=("5265C6", "FFE5EB", "302354", "FF7998"))
# The proof's trio: together they use all 21 meshes once (plan table; left/right = the nomad's own sides).
TRIO = (
    ("Lagoon", "Star", dict(Head="Cat", Torso="Dog", Arm_L="Rabbit", Arm_R="Cat", Leg_L="Dog", Leg_R="Dog", Tail="Rabbit")),
    ("Orchid", "Bloom", dict(Head="Rabbit", Torso="Cat", Arm_L="Dog", Arm_R="Dog", Leg_L="Rabbit", Leg_R="Rabbit", Tail="Cat")),
    ("Ember", "Tide", dict(Head="Dog", Torso="Rabbit", Arm_L="Cat", Arm_R="Rabbit", Leg_L="Cat", Leg_R="Cat", Tail="Dog")))

# Coat shader (one Custom node). Engine DDX/DDY return 0 outside pixel shaders, so ray-tracing permutations still compile.
HLSL = r"""
// Coat morph (Notes/morph-pilot.md). Mask on UV2: red = Light, green = Deep, blue = Accent, black = Coat.
// The mask mip is clamped: the proof atlas gives every triangle its own 32 px cell, which blurs into neighbours below mip 3.
uint W, H;
Mask.GetDimensions(W, H);
float2 Px = CoatUV * float2(W, H);
float2 Dx = DDX(Px);
float2 Dy = DDY(Px);
float Lod = clamp(0.5 * log2(max(max(dot(Dx, Dx), dot(Dy, Dy)), 1e-8)), 0.0, MaxMip);
float3 R = Texture2DSampleLevel(Mask, MaskSampler, CoatUV, Lod).rgb;
float Sum = R.r + R.g + R.b;
if (Sum > 1.0) { R /= Sum; Sum = 1.0; }
float3 Paint = Coat * (1.0 - Sum) + Light * R.r + Deep * R.g + Accent * R.b;
// Lock code on UV3, U per face: 0.125 paintable, 0.5 ink, 0.875 eye glint (thresholds halfway between codes).
if (LockUV.x >= 0.6875) return Glint;
if (LockUV.x >= 0.3125) return Ink;
return Paint;
"""


# ---------------------------------------------------------------- helpers
def _game_world():
    return ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world()


def _confirm(confirm):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if _game_world():
        raise RuntimeError("Stop PIE first: asset steps run in the editor world only")


def _lin(hexrgb):
    """sRGB hex -> linear colour (material defaults only; C++ converts the palettes itself)."""
    def c(x):
        x = int(x, 16) / 255.0
        return x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4
    return ue.LinearColor(r=c(hexrgb[0:2]), g=c(hexrgb[2:4]), b=c(hexrgb[4:6]), a=1.0)


def _color(hexrgb):
    """sRGB FColor. Keywords on purpose: unreal.Color's positional order is (B, G, R, A)."""
    return ue.Color(r=int(hexrgb[0:2], 16), g=int(hexrgb[2:4], 16), b=int(hexrgb[4:6], 16), a=255)


def mesh_path(kit, part):
    return "%s/%s/SK_Biped_%s_%s_Morph" % (DEST, kit, kit, part)


def orig_path(kit, part):
    return "%s/%s/SK_Biped_%s_%s" % (ORIG, kit, kit, part)


def _sub():
    return ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)


# ---------------------------------------------------------------- assets
def import_meshes(*, confirm=False, replace=False):
    """21 painted copies, legacy FBX importer, shared skeleton, normals AND tangents imported (same as the originals)."""
    _confirm(confirm)
    ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")  # Notes/biped.md: Interchange breaks the skeleton scale
    skeleton = ue.load_asset(SKELETON)
    if not skeleton:
        raise RuntimeError("Shared skeleton missing: " + SKELETON)
    names = []
    for kit in KITS:
        for part in PARTS:
            path = mesh_path(kit, part)
            name = path.split("/")[-1]
            if ue.EditorAssetLibrary.does_asset_exist(path) and not replace:
                continue
            ui = ue.FbxImportUI()
            ui.set_editor_properties(dict(
                import_mesh=True, import_as_skeletal=True, import_animations=False, import_materials=False,
                import_textures=False, create_physics_asset=False, automated_import_should_detect_type=False,
                mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH, skeleton=skeleton))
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
                filename="%s/%s/%s.fbx" % (SRC, kit, name), destination_path=DEST + "/" + kit, destination_name=name,
                replace_existing=True, replace_existing_settings=True, automated=True, save=False, options=ui))
            ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            finish_mesh(kit, part)
            names.append(name)
    extra = [p for p in ue.EditorAssetLibrary.list_assets(DEST, recursive=True)
             if "/SK_Biped_" not in p and "/T_NomadMorph_" not in p and "/M_Nomad_Morph" not in p and "/DA_NomadMorphs" not in p]
    return dict(imported=len(names), unexpected_assets=extra[:10])


def finish_mesh(kit, part):
    """Build settings as the originals (imported tangents kept: Notes/look-dev.md) + full-precision UVs; slot 0 = the original's material."""
    m = ue.load_asset(mesh_path(kit, part))
    bs = _sub().get_lod_build_settings(m, 0)
    bs.set_editor_property("recompute_tangents", False)
    bs.set_editor_property("recompute_normals", False)
    bs.set_editor_property("use_high_precision_tangent_basis", True)
    bs.set_editor_property("use_full_precision_u_vs", True)  # CoatUV at 3328 px: half floats would be ~1.6 texels off
    _sub().set_lod_build_settings(m, 0, bs)
    src = ue.load_asset(orig_path(kit, part)).get_editor_property("materials")[0].get_editor_property("material_interface")
    mats = m.get_editor_property("materials")
    slot = mats[0]
    slot.set_editor_property("material_interface", src)
    mats[0] = slot
    m.set_editor_property("materials", mats)


def import_masks(*, confirm=False, replace=False):
    """The proof's 4 packed masks. Data, not colour: sRGB off, BC7, 2x2-average mips (cell aligned), clamp."""
    _confirm(confirm)
    out = []
    for mark in MARKS:
        path = "%s/T_NomadMorph_%s" % (DEST, mark)
        if replace or not ue.EditorAssetLibrary.does_asset_exist(path):
            task = ue.AssetImportTask()
            task.set_editor_properties(dict(filename="%s/%s.png" % (MASKS, mark), destination_path=DEST,
                                            destination_name="T_NomadMorph_" + mark, replace_existing=True, automated=True, save=False))
            ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        t = ue.load_asset(path)
        t.set_editor_properties(dict(
            srgb=False, compression_settings=ue.TextureCompressionSettings.TC_BC7,
            mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
            address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP))
        out.append(path.split("/")[-1])
    return out


def create_material(*, confirm=False, replace=False):
    """M_Nomad_Morph: lit, opaque, skeletal. Base colour = the Custom node above; Roughness 0.8 like M_Nomad_VertexColor."""
    _confirm(confirm)
    lib = ue.MaterialEditingLibrary
    if ue.EditorAssetLibrary.does_asset_exist(MATERIAL):
        if not replace:
            return "exists"
        mat = ue.load_asset(MATERIAL)
        lib.delete_all_material_expressions(mat)
    else:
        mat = ue.AssetToolsHelpers.get_asset_tools().create_asset("M_Nomad_Morph", DEST, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)

    def node(kind, x, y, **props):
        e = lib.create_material_expression(mat, kind, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(src, dst, pin):
        if not lib.connect_material_expressions(src, "", dst, pin):
            raise RuntimeError("link failed: %s -> %s" % (src.get_name(), pin))

    custom = node(ue.MaterialExpressionCustom, -350, 0, description="NomadMorphCoat", code=HLSL,
                  output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = ["CoatUV", "LockUV", "Mask", "MaxMip", "Coat", "Light", "Deep", "Accent", "Ink", "Glint"]
    inputs = []
    for name in pins:
        arg = ue.CustomInput()
        arg.set_editor_property("input_name", name)
        inputs.append(arg)
    custom.set_editor_property("inputs", inputs)
    link(node(ue.MaterialExpressionTextureCoordinate, -950, -320, coordinate_index=2), custom, "CoatUV")
    link(node(ue.MaterialExpressionTextureCoordinate, -950, -220, coordinate_index=3), custom, "LockUV")
    link(node(ue.MaterialExpressionTextureObjectParameter, -950, -120, parameter_name="Mask",
              texture=ue.load_asset(DEST + "/T_NomadMorph_Plain"), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
         custom, "Mask")
    link(node(ue.MaterialExpressionScalarParameter, -950, -10, parameter_name="MaskMaxMip", default_value=3.0), custom, "MaxMip")
    lagoon = PALETTES["Lagoon"]
    vectors = (("Coat", "Coat", lagoon[0]), ("Light", "Light", lagoon[1]), ("Deep", "Deep", lagoon[2]),
               ("Accent", "Accent", lagoon[3]), ("Ink", "InkColor", INK), ("Glint", "GlintColor", GLINT))
    for i, (pin, param, hexrgb) in enumerate(vectors):
        link(node(ue.MaterialExpressionVectorParameter, -950, 90 + 110 * i, parameter_name=param, default_value=_lin(hexrgb)), custom, pin)
    rough = node(ue.MaterialExpressionScalarParameter, -350, 320, parameter_name="Roughness", default_value=0.8)
    if not lib.connect_material_property(custom, "", ue.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("base colour link failed")
    if not lib.connect_material_property(rough, "", ue.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError("roughness link failed")
    lib.recompile_material(mat)
    return "built"


def fill_library(data, skip_palettes=(), no_mask=(), skip_profiles=(), unsupported=None):
    """Writes the library's three arrays from the constants above, built fresh every time. No arguments = the canonical
    contents (what create_library saves). The tweaks exist for the fallback test: get_editor_property returns LIVE views of
    an asset's arrays, so "save a copy, edit, restore the copy" silently edits the copy too. Rebuilding avoids that."""
    palettes = []
    for pid, (coat, light, deep, accent) in PALETTES.items():
        if pid in skip_palettes:
            continue
        p = ue.NomadMorphPalette()
        p.set_editor_properties(dict(id=pid, label=pid, revision=1, coat=_color(coat), light=_color(light),
                                     deep=_color(deep), accent=_color(accent)))
        palettes.append(p)
    markings = []
    for mid in MARKS:
        m = ue.NomadMorphMarking()
        mask = None if mid in no_mask else ue.load_asset("%s/T_NomadMorph_%s" % (DEST, mid))
        m.set_editor_properties(dict(id=mid, label=mid, atlas_id=ATLAS, mask=mask))
        markings.append(m)
    profiles = []
    for kit in KITS:
        for part in PARTS:
            if (kit, part) in skip_profiles:
                continue
            drop = (unsupported or {}).get((kit, part))
            r = ue.NomadMorphMeshProfile()
            r.set_editor_properties(dict(
                body_part=getattr(ue.NomadBodyPart, ENUM[part]), trait_id=kit, mesh=ue.load_asset(mesh_path(kit, part)),
                atlas_id=ATLAS, coat_uv_index=2, lock_uv_index=3, lock_encoding_version=1,
                supported_markings=[x for x in MARKS if x != drop], validated_lod_count=1))
            profiles.append(r)
    data.set_editor_properties(dict(palettes=palettes, markings=markings, profiles=profiles))
    return dict(palettes=len(palettes), markings=len(markings), profiles=len(profiles))


def _hexc(c):
    return "%02X%02X%02X%02X" % (c.r, c.g, c.b, c.a)


def library_digest(data):
    """One string covering every field the resolver reads: equal digests = identical library contents.
    Values only: str() of an unreal struct includes its memory address, so rebuilt-but-equal structs would differ."""
    rows = ["%s %s %s %s|%s %s %s %s" % (data.get_editor_property("atlas_id"), data.get_editor_property("coat_uv_index"),
                                       data.get_editor_property("lock_uv_index"), data.get_editor_property("lock_encoding_version"),
                                       data.get_editor_property("plain_marking_id"), data.get_editor_property("base_material").get_name(),
                                       _hexc(data.get_editor_property("ink_color")), _hexc(data.get_editor_property("glint_color")))]
    for p in data.get_editor_property("palettes"):
        rows.append("P %s %d %s %s %s %s" % (p.get_editor_property("id"), p.get_editor_property("revision"),
                                            _hexc(p.get_editor_property("coat")), _hexc(p.get_editor_property("light")),
                                            _hexc(p.get_editor_property("deep")), _hexc(p.get_editor_property("accent"))))
    for m in data.get_editor_property("markings"):
        mask = m.get_editor_property("mask")
        rows.append("M %s %s %s" % (m.get_editor_property("id"), m.get_editor_property("atlas_id"), mask.get_name() if mask else None))
    for r in data.get_editor_property("profiles"):
        mesh = r.get_editor_property("mesh")
        rows.append("R %s %s %s %s %s %s %s %s %s" % (
            r.get_editor_property("body_part"), r.get_editor_property("trait_id"), mesh.get_name() if mesh else None,
            r.get_editor_property("atlas_id"), r.get_editor_property("coat_uv_index"), r.get_editor_property("lock_uv_index"),
            r.get_editor_property("lock_encoding_version"), ",".join(str(x) for x in r.get_editor_property("supported_markings")),
            r.get_editor_property("validated_lod_count")))
    return "\n".join(rows)


def create_library(*, confirm=False):
    """DA_NomadMorphs: 4 palettes, 4 markings, 21 part profiles; then DA_NomadBipedLookup > Morph Library = it."""
    _confirm(confirm)
    if ue.EditorAssetLibrary.does_asset_exist(LIBRARY):
        data = ue.load_asset(LIBRARY)
    else:
        factory = ue.DataAssetFactory()
        factory.set_editor_property("data_asset_class", ue.NomadMorphLibrary)
        data = ue.AssetToolsHelpers.get_asset_tools().create_asset("DA_NomadMorphs", DEST, ue.NomadMorphLibrary, factory)
    data.set_editor_properties(dict(
        base_material=ue.load_asset(MATERIAL), ink_color=_color(INK), glint_color=_color(GLINT), atlas_id=ATLAS,
        coat_uv_index=2, lock_uv_index=3, lock_encoding_version=1, plain_marking_id="Plain"))
    counts = fill_library(data)
    ue.load_asset(LOOKUP).set_editor_property("morph_library", data)
    return counts


def setup(*, confirm=False):
    """Every asset step in order. Nothing is saved: check, then save()."""
    _confirm(confirm)
    return dict(meshes=import_meshes(confirm=True), masks=import_masks(confirm=True),
                material=create_material(confirm=True), library=create_library(confirm=True))


def save(*, confirm=False):
    _confirm(confirm)
    paths = [mesh_path(k, p) for k in KITS for p in PARTS] + ["%s/T_NomadMorph_%s" % (DEST, m) for m in MARKS] + [MATERIAL, LIBRARY, LOOKUP]
    saved = [p for p in paths if ue.EditorAssetLibrary.save_asset(p, only_if_is_dirty=False)]
    return dict(saved=len(saved), of=len(paths))


# ---------------------------------------------------------------- readbacks (editor)
def _dyn(path):
    m = ue.load_asset(path)
    dm = ue.DynamicMesh()
    lod = ue.GeometryScriptMeshReadLOD(lod_type=ue.GeometryScriptLODType.SOURCE_MODEL, lod_index=0)
    ue.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(m, dm, ue.GeometryScriptCopyMeshFromAssetOptions(), lod)
    return dm


def _tri_uvs(dm, uv_set, tri):
    r = ue.GeometryScript_MeshQueries.get_triangle_u_vs(dm, uv_set, tri)
    uvs = [x for x in (r if isinstance(r, tuple) else (r,)) if hasattr(x, "x")]
    return [(round(p.x, 6), round(p.y, 6)) for p in uvs[:3]]


def check_mesh(kit, part, sample_every=9):
    """One painted copy vs its original: setup, UV set count, lock codes per triangle, UV0/UV1 parity (sampled)."""
    path, orig = mesh_path(kit, part), orig_path(kit, part)
    m, o = ue.load_asset(path), ue.load_asset(orig)
    bs = _sub().get_lod_build_settings(m, 0)
    q = ue.GeometryScript_MeshQueries
    dm, dmo = _dyn(path), _dyn(orig)
    tris = dm.get_triangle_count()
    codes = {0.125: 0, 0.5: 0, 0.875: 0}
    bad = 0
    for t in range(tris):
        us = {u for u, _ in _tri_uvs(dm, 3, t)}
        if len(us) != 1 or next(iter(us)) not in codes:
            bad += 1
        else:
            codes[next(iter(us))] += 1
    uv_diff = 0
    for t in range(0, min(tris, dmo.get_triangle_count()), sample_every):
        for s in (0, 1):
            if _tri_uvs(dm, s, t) != _tri_uvs(dmo, s, t):
                uv_diff += 1
    slot = m.get_editor_property("materials")[0].get_editor_property("material_interface")
    return dict(
        uv_sets=q.get_num_uv_sets(dm), tris=tris, tris_orig=dmo.get_triangle_count(), paintable=codes[0.125],
        ink=codes[0.5], glint=codes[0.875], bad_lock_tris=bad, uv01_mismatch_samples=uv_diff,
        skeleton=m.get_editor_property("skeleton").get_name(), lods=_sub().get_lod_count(m),
        slot0=slot.get_name() if slot else None, rt=bs.get_editor_property("recompute_tangents"),
        rn=bs.get_editor_property("recompute_normals"), hp=bs.get_editor_property("use_high_precision_tangent_basis"),
        full_uv=bs.get_editor_property("use_full_precision_u_vs"))


def check_assets():
    """Compact receipt for all pilot assets: one line per problem, plus totals."""
    audit = json.loads(pathlib.Path(SRC, "Audit.json").read_text("utf8"))["parts"]
    problems, totals = [], dict(paintable=0, ink=0, glint=0)
    orig_mats = {}
    for kit in KITS:
        for part in PARTS:
            if not ue.EditorAssetLibrary.does_asset_exist(mesh_path(kit, part)):
                problems.append("missing " + mesh_path(kit, part))
                continue
            r = check_mesh(kit, part)
            want = audit["SK_Biped_%s_%s_Morph" % (kit, part)]
            orig_slot = ue.load_asset(orig_path(kit, part)).get_editor_property("materials")[0].get_editor_property("material_interface")
            orig_mats[kit] = orig_slot.get_name() if orig_slot else None
            checks = dict(uv_sets=r["uv_sets"] >= 4, tris=r["tris"] == want["faces"] == r["tris_orig"],
                          locks=(r["ink"], r["glint"], r["bad_lock_tris"]) == (want["ink"], want["glint"], 0),
                          uv01=r["uv01_mismatch_samples"] == 0, skeleton=r["skeleton"] == SKELETON.split("/")[-1],
                          lods=r["lods"] == 1, slot0=r["slot0"] == orig_mats[kit],
                          build=(r["rt"], r["rn"], r["hp"], r["full_uv"]) == (False, False, True, True))
            for k, ok in checks.items():
                if not ok:
                    problems.append("%s_%s %s: %s" % (kit, part, k, {x: r[x] for x in r if x in (k, "tris", "tris_orig", "ink", "glint", "bad_lock_tris", "uv_sets")}))
            for k in totals:
                totals[k] += r[k]
    tex = {}
    for mark in MARKS:
        t = ue.load_asset("%s/T_NomadMorph_%s" % (DEST, mark))
        if not t:
            problems.append("missing mask " + mark)
            continue
        tex[mark] = "%dx%d srgb=%s %s mem=%.1fMB" % (t.blueprint_get_size_x(), t.blueprint_get_size_y(), t.get_editor_property("srgb"),
                                                      str(t.get_editor_property("compression_settings")).split(".")[-1],
                                                      t.blueprint_get_memory_size() / 1048576.0)
    mat = ue.load_asset(MATERIAL)
    lib = ue.MaterialEditingLibrary
    material = dict(skeletal=mat.get_editor_property("used_with_skeletal_mesh"),
                    vectors=sorted(str(n) for n in lib.get_vector_parameter_names(mat)),
                    scalars=sorted(str(n) for n in lib.get_scalar_parameter_names(mat)),
                    textures=[str(n) for n in lib.get_texture_parameter_names(mat)]) if mat else None
    data = ue.load_asset(LIBRARY)
    look = ue.load_asset(LOOKUP)
    library = dict(palettes=len(data.get_editor_property("palettes")), markings=len(data.get_editor_property("markings")),
                   profiles=len(data.get_editor_property("profiles")),
                   linked=look.get_editor_property("morph_library") == data) if data else None
    return dict(ok=not problems, problems=problems[:20], locked_tris=totals, masks=tex, material=material, library=library)


# ---------------------------------------------------------------- PIE helpers
def world():
    w = _game_world()
    if not w:
        raise RuntimeError("Start PIE in Lvl_Gym first")
    return w


def units(w=None):
    return sorted(ue.GameplayStatics.get_all_actors_of_class(w or world(), ue.NomadsUnit), key=lambda u: u.get_name())


def _part_of(mesh_name):
    return mesh_name.replace("_Morph", "").split("_", 3)[-1]


def parts(unit):
    """Visible biped parts: {part: (mesh, slot-0 material, custom depth on, stencil, component)}."""
    rows = {}
    for c in unit.get_components_by_class(ue.SkeletalMeshComponent):
        m = c.get_skeletal_mesh_asset()
        if not m or not c.is_visible():
            continue
        mat = c.get_material(0)
        rows[_part_of(m.get_name())] = (m.get_name(), mat.get_name() if mat else None,
                                        c.get_editor_property("render_custom_depth"), c.get_editor_property("custom_depth_stencil_value"), c)
    return rows


def look(unit):
    return unit.get_component_by_class(ue.NomadBipedAppearanceComponent)


def status(unit):
    return look(unit).get_morph_status()


_configs = {}


def build_config(spec):
    """Transient copy of DA_NomadGeneticsProof that can only roll `spec` (part -> kit; None = that part stays empty).
    Weight 0 = never rolled (Notes/nomad-gen-tool.md), so the roll is deterministic. Never saved."""
    key = tuple(sorted((k, v or "") for k, v in spec.items()))
    if key in _configs:
        return _configs[key]
    src = ue.load_asset(PROOF_CONFIG)
    names = {getattr(ue.NomadBodyPart, v): k for k, v in ENUM.items()}
    cfg = ue.new_object(ue.NomadGeneticsConfig)
    cfg.set_editor_property("traits", src.get_editor_property("traits"))
    rules = []
    for r in src.get_editor_property("body_parts"):
        part = names.get(r.get_editor_property("body_part"))
        pool = []
        for e in r.get_editor_property("pool"):
            n = ue.NomadTraitPoolEntry()
            tid = str(e.get_editor_property("trait_id"))
            n.set_editor_properties(dict(trait_id=tid, weight=1.0 if part in spec and spec[part] == tid else 0.0))
            pool.append(n)
        new = ue.NomadBodyPartRules()  # a new struct: the proof asset itself is never touched
        new.set_editor_properties(dict(
            body_part=r.get_editor_property("body_part"), slot_count=r.get_editor_property("slot_count"),
            default_slots=r.get_editor_property("default_slots"), extra_chance_tiers=r.get_editor_property("extra_chance_tiers"),
            pool=pool))
        rules.append(new)
    cfg.set_editor_property("body_parts", rules)
    _configs[key] = cfg
    return cfg


def set_build(unit, spec):
    """Re-roll this unit's genes so it shows exactly `spec` (same path as a real roll: OnGenesGenerated -> rig)."""
    g = unit.get_component_by_class(ue.NomadGeneticsComponent)
    g.set_editor_property("config", build_config(spec))
    g.generate_genes()


def expect(unit, spec, palette=None):
    """Mismatches between the unit's visible parts and `spec` (painted copies + one shared instance when palette is set)."""
    got = parts(unit)
    wrong = []
    for part, kit in spec.items():
        if not kit:
            if part in got:
                wrong.append("%s should be hidden" % part)
            continue
        name = "SK_Biped_%s_%s%s" % (kit, part, "_Morph" if palette else "")
        if part not in got or got[part][0] != name:
            wrong.append("%s=%s want %s" % (part, got.get(part, ("none",))[0], name))
        elif palette and not (got[part][1] or "").startswith("MI_Morph_%s_" % palette):
            wrong.append("%s slot0=%s" % (part, got[part][1]))
        elif not palette and (got[part][1] or "").startswith("MI_Morph_"):
            wrong.append("%s stale morph slot0" % part)
    if palette and len({row[1] for row in got.values()}) != 1:
        wrong.append("not one shared instance: %s" % sorted({row[1] for row in got.values()}))
    return wrong


def _torso(unit):
    p = parts(unit).get("Torso")
    return p[4] if p else None


async def _frames(n=2):
    for _ in range(n):
        await asyncio.sleep(0.05)


async def _walk(unit, w, distance=1500.0):
    """Order a long walk and wait until the torso plays the walk clip (rate > 0)."""
    loc = unit.get_actor_location()
    r = ue.NavigationSystemV1.get_random_reachable_point_in_radius(w, loc, distance)
    goal = next((x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, ue.Vector)), None)
    unit.move_to_location(goal or loc + ue.Vector(distance, 0, 0))
    for _ in range(40):
        await asyncio.sleep(0.05)
        t = _torso(unit)
        if t and t.get_play_rate() > 0.1 and unit.get_velocity().length() > 100:
            return True
    return False


def _keep_walk_check(unit, act):
    """Runs act() (a synchronous swap) on a walking unit; the walk must continue at the same clip position."""
    t = _torso(unit)
    before = (t.get_position(), t.get_play_rate(), t.get_skeletal_mesh_asset().get_name())
    act()
    t2 = _torso(unit)
    after = (t2.get_position(), t2.get_play_rate(), t2.get_skeletal_mesh_asset().get_name())
    return dict(ok=abs(after[0] - before[0]) < 1e-3 and abs(after[1] - before[1]) < 1e-3 and after[1] > 0.1,
                before="%.3f@%.2f %s" % before, after="%.3f@%.2f %s" % after)


def _cmd(w, text):
    ue.SystemLibrary.execute_console_command(w, text)


# ---------------------------------------------------------------- PIE checks
async def pie_checks():
    """Plan "Next pilot" 1-3 by readback. Leaves every unit back on Original and DA_NomadMorphs exactly as loaded."""
    w = world()
    us = units(w)
    if len(us) < 5:
        raise RuntimeError("need at least 5 nomads, found %d" % len(us))
    out = {}
    data = ue.load_asset(LIBRARY)

    # 0. Baseline: every nomad Original (no record), original meshes and materials.
    out["0_baseline_original"] = all(status(u) == "Original" and not any(r[0].endswith("_Morph") or (r[1] or "").startswith("MI_Morph_")
                                                                         for r in parts(u).values()) for u in us)

    # 1. Trio (all 21 meshes once), explicit selection per nomad.
    trio = us[:3]
    res = []
    for u, (pal, mark, spec) in zip(trio, TRIO):
        set_build(u, spec)
        look(u).set_morph(pal, mark)
        res.append(dict(status=status(u), wrong=expect(u, spec, pal), slot=parts(u)["Torso"][1]))
    out["1_trio"] = res

    # 2. Same combination = same instance; a colour-only change on one leaves the other untouched.
    a, b = us[0], us[3]
    set_build(b, TRIO[0][2])
    look(b).set_morph("Lagoon", "Star")
    shared = parts(a)["Torso"][1] == parts(b)["Torso"][1]
    look(b).set_morph("Dusk", "Star")
    out["2_sharing"] = dict(same_instance=shared, a_after=parts(a)["Torso"][1], b_after=parts(b)["Torso"][1],
                            a_status=status(a), b_status=status(b))

    # 3. Mid-walk: left arm swap (only that part changes), Original <-> morph and a colour change (walk phase kept).
    u = us[1]
    spec = dict(TRIO[1][2])
    walking = await _walk(u, w)
    other = dict(spec, Arm_L="Cat")
    before = {k: v[0] for k, v in parts(u).items()}
    arm = _keep_walk_check(u, lambda: set_build(u, other))
    after = {k: v[0] for k, v in parts(u).items()}
    changed = sorted(k for k in set(before) | set(after) if before.get(k) != after.get(k))
    to_orig = _keep_walk_check(u, lambda: look(u).set_morph("", ""))
    back = _keep_walk_check(u, lambda: look(u).set_morph("Orchid", "Bloom"))
    recolour = _keep_walk_check(u, lambda: look(u).set_morph("Ember", "Bloom"))
    out["3_mid_walk"] = dict(walking=walking, arm=arm, changed_parts=changed, arm_wrong=expect(u, other, "Ember"),
                             to_original=to_orig, back_to_morph=back, colour_only=recolour)
    u.move_to_location(u.get_actor_location())

    # 4. All 54 torso-to-part pairings (9 builds: torso T x every other part K), standing; then no tail and mixed tails.
    u = us[2]
    misses = []
    for torso in KITS:
        for kit in KITS:
            spec = {p: kit for p in PARTS}
            spec["Torso"] = torso
            set_build(u, spec)
            look(u).set_morph("Lagoon", "Tide")
            wrong = expect(u, spec, "Lagoon")
            if wrong or status(u) != "Lagoon / Tide":
                misses.append("%s torso + %s: %s %s" % (torso, kit, status(u), wrong[:2]))
    no_tail = dict(TRIO[2][2], Tail=None)
    set_build(u, no_tail)
    look(u).set_morph("Ember", "Tide")
    out["4_pairings"] = dict(builds=9, pairings=54, misses=misses, no_tail=dict(status=status(u), wrong=expect(u, no_tail, "Ember"),
                                                                                visible=len(parts(u))))

    # 5. Fallback order + recovery: change DA_NomadMorphs IN MEMORY (rebuilt arrays, see fill_library), re-apply, then
    #    rebuild the canonical contents. Never saved. Ember / Tide uses the Dog tail, so each case hits this nomad.
    u = us[4]
    spec = dict(TRIO[2][2])
    set_build(u, spec)
    look(u).set_morph("Ember", "Tide")
    canonical = library_digest(data)
    fb = dict(start=status(u))

    def case(**tweak):
        fill_library(data, **tweak)
        look(u).refresh_appearance()

    try:
        case(skip_profiles={("Dog", "Tail")})
        fb["profile_removed"] = dict(status=status(u), wrong=expect(u, spec, None))
        case(no_mask={"Tide"})
        fb["mask_removed"] = dict(status=status(u), wrong=expect(u, spec, "Ember"), slot=parts(u)["Torso"][1])
        case(unsupported={("Dog", "Tail"): "Tide"})
        fb["marking_unsupported"] = dict(status=status(u), wrong=expect(u, spec, "Ember"), slot=parts(u)["Torso"][1])
        case(no_mask={"Tide", "Plain"})
        fb["plain_unusable_too"] = dict(status=status(u), wrong=expect(u, spec, None))
        case(skip_palettes={"Ember"})
        fb["palette_removed"] = dict(status=status(u), wrong=expect(u, spec, None))
    finally:
        fill_library(data)
    look(u).refresh_appearance()
    fb["recovered"] = dict(status=status(u), wrong=expect(u, spec, "Ember"), library_intact=library_digest(data) == canonical)
    out["5_fallbacks"] = fb

    # 6. Switches: off restores every base slot within a frame; debug view swaps to the debug instances.
    _cmd(w, "nomads.Morph 0")
    await _frames(3)
    off = [status(x) for x in us if str(look(x).get_morph().palette_id) != "None"]
    stale = sum(1 for x in us for r in parts(x).values() if r[0].endswith("_Morph") or (r[1] or "").startswith("MI_Morph_"))
    _cmd(w, "nomads.Morph 1")
    _cmd(w, "nomads.Morph.Debug 1")
    await _frames(3)
    dbg = parts(us[0])["Torso"][1]
    _cmd(w, "nomads.Morph.Debug 0")
    await _frames(3)
    out["6_switches"] = dict(off_statuses=sorted(set(off)), stale_after_off=stale, debug_slot=dbg, after=parts(us[0])["Torso"][1])

    # 7. Outline band untouched: morphed parts still write custom depth + stencil like the rest.
    out["7_outline"] = sorted({(r[2], r[3]) for x in us for r in parts(x).values()})

    # 8. Cost: shared instances in use, mask memory.
    mids = {r[1] for x in us for r in parts(x).values() if (r[1] or "").startswith("MI_Morph_")}
    mem = sum(ue.load_asset("%s/T_NomadMorph_%s" % (DEST, m)).blueprint_get_memory_size() for m in MARKS)
    out["8_cost"] = dict(morph_instances_in_use=len(mids), mask_memory_mb=round(mem / 1048576.0, 1))

    for x in us:  # leave the session as it started: everyone Original
        look(x).set_morph("", "")
    return out


async def portrait_check():
    """D14: the HUD portrait of the selected nomad shows its coat (same painted copies + the same shared instance); a
    colour-only change (genes unchanged) reaches the portrait; Original brings back the original art."""
    w = world()
    u = units(w)[0]
    pc = ue.GameplayStatics.get_player_controller(w, 0)
    set_build(u, TRIO[0][2])
    pc.select_unit(u, False)
    res = {}
    for name, pal, mark in (("morph", "Lagoon", "Star"), ("colour_only", "Dusk", "Star"), ("original", "", "")):
        look(u).set_morph(pal, mark)
        await _frames(6)
        studios = ue.GameplayStatics.get_all_actors_of_class(w, ue.NomadsPortraitStudio)
        mine = {k: v[:2] for k, v in parts(u).items()}
        pic = {k: v[:2] for k, v in parts(studios[0]).items()} if studios else None
        res[name] = dict(match=mine == pic, unit_torso=mine.get("Torso"), portrait_torso=(pic or {}).get("Torso"))
    pc.clear_selection()
    return res


async def frame_cost(call_tool, samples=90):
    """Plan item 7: mean frame timings, every nomad on screen in a grid (same builds, same camera): Original, then morphed
    (4 palette + marking combos), then Original again (the two Original runs show the noise). call_tool = the
    execute_python built-in, for PerfToolset.StatsToolset.GetFrameTimings."""
    import NomadsLook.framing as framing
    w = world()
    us = units(w)
    centre = ue.Vector(-1200, -2000, 0)  # framing "gameplay" focus
    for i, u in enumerate(us):
        u.set_held_still(True)
        u.set_actor_location_and_rotation(centre + ue.Vector((i // 4 - 1) * 220, (i % 4 - 1.5) * 180, 100),
                                          ue.Rotator(roll=0, pitch=0, yaw=180), False, True)
    await framing.pie("gameplay")
    combos = [(p, m) for (p, m, _) in TRIO] + [("Dusk", "Plain")]
    keys = ("frameMs", "gameThreadMs", "renderThreadMs", "gpuMs")

    async def measure():
        await asyncio.sleep(0.5)
        acc = dict.fromkeys(keys, 0.0)
        for _ in range(samples):
            await asyncio.sleep(0.02)
            t = await call_tool("PerfToolset.StatsToolset.GetFrameTimings")
            try:
                t = t["returnValue"]
            except (KeyError, TypeError):
                pass
            for k in keys:
                acc[k] += float(t[k])
        return {k: round(v / samples, 2) for k, v in acc.items()}

    res = {}
    for state in ("original", "morph", "original_again"):
        for i, u in enumerate(us):
            look(u).set_morph(*(combos[i % len(combos)] if state == "morph" else ("", "")))
        res[state] = await measure()
        if state == "morph":  # shared instances in use while all nomads are morphed (expected: one per combo)
            res["morph_instances"] = len({r[1] for x in us for r in parts(x).values() if (r[1] or "").startswith("MI_Morph_")})
            res["nomads"] = len(us)
    for u in us:
        look(u).set_morph("", "")
        u.set_held_still(False)
    return res


async def stills(folder=None, zoom_cm=(1100, 2500)):
    """Trio side by side, still: Original, morph and debug view at the plan's distances (55 deg camera; the pawn's
    minimum arm is 800 cm). PNGs for the Advisor's HTML only."""
    import NomadsLook.framing as framing
    w = world()
    us = units(w)
    folder = pathlib.Path(folder or ue.Paths.project_saved_dir()) / "NomadsMorph" / "stills"
    folder.mkdir(parents=True, exist_ok=True)
    centre = ue.Vector(-1200, -2000, 0)  # framing "gameplay" focus (open display area)
    trio = us[:3]
    others = us[3:]
    for x in others:  # only the trio in shot (restored below)
        x.set_actor_hidden_in_game(True)
    for i, (u, (pal, mark, spec)) in enumerate(zip(trio, TRIO)):
        set_build(u, spec)
        u.set_held_still(True)
        u.set_actor_location_and_rotation(centre + ue.Vector(0, (i - 1) * 180, 100), ue.Rotator(roll=0, pitch=0, yaw=180), False, True)
    shots = []
    for view in ("original", "morph", "debug"):
        for u, (pal, mark, spec) in zip(trio, TRIO):
            look(u).set_morph("" if view == "original" else pal, "" if view == "original" else mark)
        _cmd(w, "nomads.Morph.Debug %d" % (view == "debug"))
        for d in zoom_cm:
            framing.FRAMES["morph_trio_%d" % d] = ((centre.x, centre.y, 0), d, -55)  # runtime-only entry, file untouched
            await framing.pie("morph_trio_%d" % d)
            path = folder / ("trio_%s_%dcm.png" % (view, d))
            _cmd(w, 'Shot -NoSuffix filename="%s"' % path.as_posix())
            for _ in range(40):
                await asyncio.sleep(0.1)
                if path.exists() and path.stat().st_size > 0:
                    break
            shots.append(str(path))
    _cmd(w, "nomads.Morph.Debug 0")
    for u in trio:
        look(u).set_morph("", "")
        u.set_held_still(False)
    for x in others:
        x.set_actor_hidden_in_game(False)
    return shots
