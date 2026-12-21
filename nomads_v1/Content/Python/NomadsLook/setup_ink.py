"""Optional one-time asset creation. Never imported by the PIE module."""
import unreal as ue
from . import INK


def create(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE before creating the material")
    if ue.EditorAssetLibrary.does_asset_exist(INK):
        return "Already exists, unchanged: " + INK
    folder, name = INK.rsplit("/", 1)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, ue.Material, ue.MaterialFactoryNew())
    if not mat or mat.get_path_name() != INK + "." + name:
        raise RuntimeError("Could not create the dedicated material")
    lib = ue.MaterialEditingLibrary
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("used_with_skeletal_mesh", True)

    def node(kind, x, y, **properties):
        expr = lib.create_material_expression(mat, kind, x, y)
        for key, value in properties.items():
            expr.set_editor_property(key, value)
        return expr

    normal = node(ue.MaterialExpressionVertexNormalWS, -650, 400)
    width = node(ue.MaterialExpressionScalarParameter, -650, 570,
                 parameter_name="Width", default_value=2.5)
    expand = node(ue.MaterialExpressionMultiply, -350, 420)
    sign = node(ue.MaterialExpressionTwoSidedSign, -650, 180)
    back = node(ue.MaterialExpressionOneMinus, -350, 180)
    ink = node(ue.MaterialExpressionVectorParameter, -350, -120,
               parameter_name="Ink", default_value=ue.LinearColor(.032, .043, .052, 1))
    for src, dst, pin in [(normal, expand, "A"), (width, expand, "B"), (sign, back, "")]:
        if not lib.connect_material_expressions(src, "", dst, pin):
            raise RuntimeError("Check outline graph input " + pin)
    for expr, prop in [(expand, ue.MaterialProperty.MP_WORLD_POSITION_OFFSET),
                       (back, ue.MaterialProperty.MP_OPACITY_MASK),
                       (ink, ue.MaterialProperty.MP_EMISSIVE_COLOR)]:
        if not lib.connect_material_property(expr, "", prop):
            raise RuntimeError("Check outline output " + str(prop))
    lib.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Outline save failed")
    return INK
