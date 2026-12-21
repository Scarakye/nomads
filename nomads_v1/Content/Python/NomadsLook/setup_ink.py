"""Optional one-time asset creation. Never imported by the PIE module."""
import unreal as ue
from . import INK


INK_INSTANCE = "/Game/Nomads/LookDev/MI_NomadInk"


def create_instance(*, confirm=False, width=5.0, rgb=(.032, .043, .052)):
    """One-off: the shared outline instance the C++ rig applies (width 5 cm = user-approved, colour provisional)."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    if ue.EditorAssetLibrary.does_asset_exist(INK_INSTANCE):
        return "Already exists, unchanged: " + INK_INSTANCE
    parent = ue.load_asset(INK)
    if not parent:
        raise RuntimeError("Run create() first: " + INK)
    folder, name = INK_INSTANCE.rsplit("/", 1)
    mi = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    if not mi:
        raise RuntimeError("Could not create the instance")
    mi.set_editor_property("parent", parent)
    lib = ue.MaterialEditingLibrary
    lib.set_material_instance_scalar_parameter_value(mi, "Width", width)
    lib.set_material_instance_vector_parameter_value(mi, "Ink", ue.LinearColor(*rgb, 1))
    if not ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False):
        raise RuntimeError("Instance save failed")
    return INK_INSTANCE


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
    _configure(mat)
    _graph(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Outline save failed")
    return INK


def upgrade(*, confirm=False):
    """Rebuilds the graph of the existing M_NomadInk (same asset, same path, instances keep working)
    with the smoothed-normal path. Notes/outline-normals.md. UseSmoothed defaults OFF."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    mat = ue.load_asset(INK)
    if not mat:
        raise RuntimeError("Run create() first")
    ue.MaterialEditingLibrary.delete_all_material_expressions(mat)
    _configure(mat)
    _graph(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Outline save failed")
    return INK


def _configure(mat):
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mat.set_editor_property("used_with_static_lighting", False)


OCT_DECODE = """float2 e = UV * 2.0 - 1.0;
float3 n = float3(e.x, e.y, 1.0 - abs(e.x) - abs(e.y));
float t = saturate(-n.z);
n.xy += float2(n.x >= 0.0 ? -t : t, n.y >= 0.0 ? -t : t);
return normalize(n);"""


def _graph(mat):
    """WPO = (UseSmoothed ? tangent->world(octDecode(UV1)) : VertexNormalWS) * Width; mask = back faces only."""
    lib = ue.MaterialEditingLibrary

    def node(kind, x, y, **properties):
        expr = lib.create_material_expression(mat, kind, x, y)
        for key, value in properties.items():
            expr.set_editor_property(key, value)
        return expr

    def link(src, dst, pin, src_pin=""):
        if not lib.connect_material_expressions(src, src_pin, dst, pin):
            raise RuntimeError("Check outline graph input " + pin)

    uv1 = node(ue.MaterialExpressionTextureCoordinate, -1250, 250, coordinate_index=1)
    decode = node(ue.MaterialExpressionCustom, -1000, 250, description="OctDecode", code=OCT_DECODE,
                  output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
    arg = ue.CustomInput()
    arg.set_editor_property("input_name", "UV")
    decode.set_editor_property("inputs", [arg])
    link(uv1, decode, "UV")
    to_world = node(ue.MaterialExpressionTransform, -750, 250,
                    transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT,
                    transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(decode, to_world, "")
    unit = node(ue.MaterialExpressionNormalize, -550, 250)
    link(to_world, unit, "")
    vertex_normal = node(ue.MaterialExpressionVertexNormalWS, -750, 450)
    use = node(ue.MaterialExpressionStaticSwitchParameter, -350, 330,
               parameter_name="UseSmoothed", default_value=False)
    link(unit, use, "True")
    link(vertex_normal, use, "False")
    width = node(ue.MaterialExpressionScalarParameter, -350, 560, parameter_name="Width", default_value=2.5)
    expand = node(ue.MaterialExpressionMultiply, -100, 420)
    link(use, expand, "A")
    link(width, expand, "B")
    sign = node(ue.MaterialExpressionTwoSidedSign, -650, 100)
    back = node(ue.MaterialExpressionOneMinus, -350, 100)
    link(sign, back, "")
    ink = node(ue.MaterialExpressionVectorParameter, -350, -120,
               parameter_name="Ink", default_value=ue.LinearColor(.032, .043, .052, 1))
    for expr, prop in [(expand, ue.MaterialProperty.MP_WORLD_POSITION_OFFSET),
                       (back, ue.MaterialProperty.MP_OPACITY_MASK),
                       (ink, ue.MaterialProperty.MP_EMISSIVE_COLOR)]:
        if not lib.connect_material_property(expr, "", prop):
            raise RuntimeError("Check outline output " + str(prop))
    lib.recompile_material(mat)
