"""Temporary Gym terrain proof (terrain-proof-1). Editor world, PIE stopped. Importing changes nothing.
Plan: Notes/art-terrain-implementation.md. Note: Notes/terrain-proof.md.
  build_material(confirm=True)      -> /Game/Nomads/Terrain/Proof/M_TerrainProof + MI_Proof_{Top,Ramp,Ground}  (saved assets, deleted at cleanup)
  actors()                          -> readback of the target actors (labels, bounds, slot-0 material)
  apply(variant="B", confirm=True)  -> per-component overrides on the 3 target actors (NOT saved with the level)
  restore(confirm=True)             -> puts back the recorded materials (recorded in proof_original.json next to this file)
Never save Lvl_Gym while overrides are applied.
"""
import json
from pathlib import Path
import unreal as ue

FOLDER = "/Game/Nomads/Terrain/Proof"
PARENT = FOLDER + "/M_TerrainProof"
STORE = Path(__file__).with_name("proof_original.json")
TARGETS = dict(top="GYM_Tier1_Plateau", ramp="GYM_Ramp_T0-T1_Wide_2cell")   # ground slab found by bounds
GROUND, TIER, FACE = (.30, .45, .22), (.39, .51, .25), (.29, .25, .18)      # linear RGB, plan start values
BAND = dict(depth=30.0, darken=0.10)                                         # variant C only


def _lib():
    return ue.MaterialEditingLibrary


def build_material(*, confirm=False):
    if not confirm:
        raise ValueError("confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    if ue.EditorAssetLibrary.does_asset_exist(PARENT):
        return "exists: " + PARENT
    lib = _lib()
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_TerrainProof", FOLDER, ue.Material, ue.MaterialFactoryNew())

    def node(kind, x, y, **props):
        e = lib.create_material_expression(mat, kind, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(src, dst, pin, src_pin=""):
        if not lib.connect_material_expressions(src, src_pin, dst, pin):
            raise RuntimeError("link failed: " + pin)

    def op(kind, a, b, x, y):
        e = node(kind, x, y)
        link(a, e, "A"); link(b, e, "B")
        return e

    def sc(name, v, y):
        return node(ue.MaterialExpressionScalarParameter, -1400, y, parameter_name=name, default_value=v)

    def vec(name, rgb, y):
        return node(ue.MaterialExpressionVectorParameter, -1400, y, parameter_name=name,
                    default_value=ue.LinearColor(*rgb, 1))

    def lerp(a, b, t, x, y):
        e = node(ue.MaterialExpressionLinearInterpolate, x, y)
        link(a, e, "A"); link(b, e, "B"); link(t, e, "Alpha")
        return e

    def sat(a, x, y):
        e = node(ue.MaterialExpressionSaturate, x, y); link(a, e, ""); return e

    def const(v, x, y):
        return node(ue.MaterialExpressionConstant, x, y, r=v)

    top, face = vec("TopColor", TIER, -600), vec("FaceColor", FACE, -500)
    toe, crest = vec("ToeColor", GROUND, -400), vec("CrestColor", TIER, -300)
    toez, crestz = sc("ToeZ", 0.0, -150), sc("CrestZ", 100.0, -80)
    mode, lipz = sc("Mode", 0.0, 0), sc("LipZ", 0.0, 70)
    depth, dark = sc("BandDepth", 30.0, 140), sc("BandDarken", 0.0, 210)

    wp = node(ue.MaterialExpressionWorldPosition, -1400, 400)
    wz = node(ue.MaterialExpressionComponentMask, -1200, 400, b=True, r=False, g=False, a=False)
    link(wp, wz, "")
    pn = node(ue.MaterialExpressionPixelNormalWS, -1400, 520)
    nz = node(ue.MaterialExpressionComponentMask, -1200, 520, b=True, r=False, g=False, a=False)
    link(pn, nz, "")
    # top mask: smooth ramp of normal Z between 0.55 and 0.75
    topm = sat(op(ue.MaterialExpressionDivide, op(ue.MaterialExpressionSubtract, nz, const(.55, -1000, 560), -900, 520),
                  const(.20, -900, 600), -800, 520), -700, 520)
    plateau = lerp(face, top, topm, -500, 300)
    # optional lip band: face pixels within BandDepth below LipZ get darkened by BandDarken
    below = sat(op(ue.MaterialExpressionMultiply,
                   op(ue.MaterialExpressionSubtract, wz, op(ue.MaterialExpressionSubtract, lipz, depth, -1000, 700), -900, 700),
                   const(1000, -900, 780), -800, 700), -700, 700)
    above = sat(op(ue.MaterialExpressionMultiply, op(ue.MaterialExpressionSubtract, lipz, wz, -900, 860),
                   const(1000, -900, 940), -800, 860), -700, 860)
    in_band = op(ue.MaterialExpressionMultiply, below, above, -600, 780)
    face_m = node(ue.MaterialExpressionOneMinus, -600, 600); link(topm, face_m, "")
    amt = op(ue.MaterialExpressionMultiply, op(ue.MaterialExpressionMultiply, in_band, face_m, -450, 700), dark, -300, 700)
    inv = node(ue.MaterialExpressionOneMinus, -300, 800); link(amt, inv, "")
    plateau2 = op(ue.MaterialExpressionMultiply, plateau, inv, -150, 320)
    # ramp: toe -> crest by clamped world Z
    t = sat(op(ue.MaterialExpressionDivide, op(ue.MaterialExpressionSubtract, wz, toez, -900, 1000),
               op(ue.MaterialExpressionSubtract, crestz, toez, -900, 1080), -700, 1000), -550, 1000)
    ramp = lerp(toe, crest, t, -400, 1000)
    m1 = sat(mode, -400, 0)
    m2 = sat(op(ue.MaterialExpressionSubtract, mode, const(1.0, -500, 60), -450, 60), -300, 60)
    col = lerp(lerp(plateau2, ramp, m1, 0, 500), top, m2, 200, 500)
    lib.connect_material_property(col, "", ue.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(const(0.9, 0, 700), "", ue.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(const(0.0, 0, 780), "", ue.MaterialProperty.MP_METALLIC)
    lib.recompile_material(mat)
    ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    return "created " + PARENT


MAP = {"GYM_Tier1_Plateau": "MI_Proof_Top", "GYM_Ramp_T0-T1_Wide_2cell": "MI_Proof_Ramp", "GYM_Ground_02": "MI_Proof_Ground"}


def _acts():
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    return {a.get_actor_label(): a for a in ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()}


def apply(variant="B", *, confirm=False):
    """Variant B = palette. C = B plus a 30 cm, 10% darker band under the plateau lip. UNSAVED level only."""
    if not confirm:
        raise ValueError("confirm=True required")
    acts = _acts()
    for label, mi in MAP.items():
        name = "MI_Proof_TopC" if (variant == "C" and mi == "MI_Proof_Top") else mi
        acts[label].get_component_by_class(ue.StaticMeshComponent).set_material(0, ue.load_asset(FOLDER + "/" + name))
    return "applied " + variant + ". DO NOT SAVE Lvl_Gym. Run restore(confirm=True) when done."


def restore(*, confirm=False):
    if not confirm:
        raise ValueError("confirm=True required")
    acts, saved = _acts(), json.loads(STORE.read_text())
    for label, path in saved.items():
        acts[label].get_component_by_class(ue.StaticMeshComponent).set_material(0, ue.load_asset(path))
    return {k: acts[k].get_component_by_class(ue.StaticMeshComponent).get_material(0).get_name() for k in saved}
