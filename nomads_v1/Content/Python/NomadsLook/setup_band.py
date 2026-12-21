"""Exterior screen-space outline band (prototype). Importing changes nothing.

Editor, PIE stopped (creates two assets, nothing else):
    import NomadsLook.setup_band as b; b.create(confirm=True)
PIE test (no level change, nothing saved):
    b.enable(width_px=3, shared=True)      # custom depth+stencil on, hull off, band on camera
    b.disable()                            # back to the hull baseline (nomads.Outline 1)

How it works (Notes/look-dev.md): nomad parts write custom stencil (C++ `SyncOutline`, nomads.OutlineBand).
This post-process material looks at a ring of pixels around each pixel. A pixel gets ink when a neighbour
within WidthPx belongs to a nomad (stencil != own stencil) that is visible there and not behind what this
pixel shows (depth reject, DepthBias cm). Own stencil is treated as 0 when scene geometry hides the nomad here.
Width, colour and bias are per-instance: the environment later uses its own instance.
"""
import unreal as ue

BAND = "/Game/Nomads/LookDev/M_OutlineBand"
BAND_INSTANCE = "/Game/Nomads/LookDev/MI_NomadBand"

HLSL = """
float2 uv = GetDefaultSceneTextureUV(Parameters, PPI_PostProcessInput0);
float3 src = SceneTextureLookup(uv, PPI_PostProcessInput0, false).rgb;
float2 texel = View.BufferSizeAndInvSize.zw;

float sceneP = SceneTextureLookup(uv, PPI_SceneDepth, false).r;
float customP = SceneTextureLookup(uv, PPI_CustomDepth, false).r;
int stencilP = (int)(SceneTextureLookup(uv, PPI_CustomStencil, false).r + 0.5);
// Nomad hidden here by nearer scene geometry: this pixel shows the scene.
if (stencilP != 0 && sceneP < customP - Bias) { stencilP = 0; }
float depthP = (stencilP == 0) ? sceneP : customP;

// Width in pixels from camera distance (cm): piecewise linear through four tunable points, scaled to the output height.
float w;
if (depthP <= DistMid)      w = lerp(WidthNear, WidthMid, saturate((depthP - DistNear) / max(DistMid - DistNear, 1.0)));
else if (depthP <= DistFar) w = lerp(WidthMid, WidthFar, saturate((depthP - DistMid) / max(DistFar - DistMid, 1.0)));
else                        w = lerp(WidthFar, WidthMax, saturate((depthP - DistFar) / max(DistMax - DistFar, 1.0)));
w *= View.ViewSizeAndInvSize.y / 1080.0;

// Nearest qualifying neighbour distance (0.5 px ring steps, 12 taps per ring), then a 1 px coverage ramp = antialiased edge.
float maxR = w + 0.5;
float minDist = 99.0;
[loop] for (int r = 1; r <= 24; ++r)
{
    float rad = r * 0.5;
    if (rad > maxR) { break; }
    [loop] for (int k = 0; k < 12; ++k)
    {
        float a = k * 0.5235988;
        float2 q = uv + float2(cos(a), sin(a)) * rad * texel;
        int stencilQ = (int)(SceneTextureLookup(q, PPI_CustomStencil, false).r + 0.5);
        if (stencilQ != 0 && stencilQ != stencilP)
        {
            float customQ = SceneTextureLookup(q, PPI_CustomDepth, false).r;
            float sceneQ = SceneTextureLookup(q, PPI_SceneDepth, false).r;
            // visible there, and not behind what this pixel shows
            if (customQ <= sceneQ + Bias && depthP >= customQ - Bias) { minDist = rad; }
        }
    }
    if (minDist < 98.0) { break; }
}
float cover = saturate(w + 0.5 - minDist);
return lerp(src, InkColor * View.PreExposure, cover * Opacity);  // scene colour here is pre-exposed
"""

PARAMS = [  # name, default (scalar), (vector for InkColor)
    ("WidthNear", 3.0), ("DistNear", 1100.0), ("WidthMid", 2.0), ("DistMid", 2500.0),
    ("WidthFar", 1.0), ("DistFar", 4600.0), ("WidthMax", 0.75), ("DistMax", 6000.0),
    ("Bias", 20.0), ("Opacity", 0.75),
]
WARM_CHARCOAL = (0.108, 0.0877, 0.0757)  # scene-linear (pre-exposed space); displays ~ sRGB #51473F after tonemap+grade (measured 77,70,67 at the previous step)


def _input(name):
    i = ue.CustomInput()
    i.set_editor_property("input_name", name)
    return i


def _graph(mat, node):
    lib = ue.MaterialEditingLibrary
    params = [node(ue.MaterialExpressionScalarParameter, -700, 100 * i, parameter_name=n, default_value=v)
              for i, (n, v) in enumerate(PARAMS)]
    ink = node(ue.MaterialExpressionVectorParameter, -700, 100 * len(PARAMS), parameter_name="InkColor",
               default_value=ue.LinearColor(*WARM_CHARCOAL, 1))
    custom = node(ue.MaterialExpressionCustom, -300, 300, description="OutlineBand", code=HLSL,
                  output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
    names = [n for n, _ in PARAMS] + ["InkColor"]
    custom.set_editor_property("inputs", [_input(n) for n in names])
    for src, pin in zip(params + [ink], names):
        if not lib.connect_material_expressions(src, "", custom, pin):
            raise RuntimeError("Connect failed: " + pin)
    if not lib.connect_material_property(custom, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Output connect failed")


def _instance(path, parent, ink):
    tools = ue.AssetToolsHelpers.get_asset_tools()
    lib = ue.MaterialEditingLibrary
    if ue.EditorAssetLibrary.does_asset_exist(path):
        mi = ue.load_asset(path)
    else:
        folder, name = path.rsplit("/", 1)
        mi = tools.create_asset(name, folder, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    lib.clear_all_material_instance_parameters(mi) if hasattr(lib, "clear_all_material_instance_parameters") else None
    lib.set_material_instance_vector_parameter_value(mi, "InkColor", ue.LinearColor(*ink, 1))
    lib.update_material_instance(mi)
    ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False)


COOL_SLATE = (0.0725, 0.0925, 0.113)  # displays ~ #3F4A55 (previous step measured 57,73,99)
SLATE_INSTANCE = "/Game/Nomads/LookDev/MI_NomadBand_CoolSlate"


def upgrade(*, confirm=False):
    """Rebuild M_OutlineBand in place (same path): before-DOF location (stable with TSR), distance-based width,
    antialiased coverage, warm charcoal default. Instances keep their names."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    lib = ue.MaterialEditingLibrary
    mat = ue.load_asset(BAND)
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)

    def node(kind, x, y, **props):
        e = lib.create_material_expression(mat, kind, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e
    _graph(mat, node)
    lib.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Save failed")
    _instance(BAND_INSTANCE, mat, WARM_CHARCOAL)
    _instance(SLATE_INSTANCE, mat, COOL_SLATE)
    return [BAND, BAND_INSTANCE, SLATE_INSTANCE]


def create(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    lib = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    done = []
    if not ue.EditorAssetLibrary.does_asset_exist(BAND):
        folder, name = BAND.rsplit("/", 1)
        mat = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
        mat.set_editor_property("material_domain", ue.MaterialDomain.MD_POST_PROCESS)
        mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)

        def node(kind, x, y, **props):
            e = lib.create_material_expression(mat, kind, x, y)
            for k, v in props.items():
                e.set_editor_property(k, v)
            return e

        _graph(mat, node)
        lib.recompile_material(mat)
        if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
            raise RuntimeError("Save failed")
        done.append(BAND)
    if not ue.EditorAssetLibrary.does_asset_exist(BAND_INSTANCE):
        folder, name = BAND_INSTANCE.rsplit("/", 1)
        mi = tools.create_asset(name, folder, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", ue.load_asset(BAND))
        lib.set_material_instance_scalar_parameter_value(mi, "WidthPx", 3.0)
        lib.set_material_instance_scalar_parameter_value(mi, "Bias", 20.0)
        lib.update_material_instance(mi)
        ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False)
        done.append(BAND_INSTANCE)
    return done or "Already exist, unchanged"


# ---- PIE helpers (runtime only, nothing saved) -------------------------------------------------

def _cam_and_world():
    from . import _world, _camera
    w = _world()
    return w, _camera(w)[1]


def enable(width_px=None, shared=True, bias=20.0, instance=BAND_INSTANCE):
    """Band on, hull off, for the current PIE session. The material instance is edited in memory only via a dynamic copy."""
    w, cam = _cam_and_world()
    mid = ue.MaterialLibrary.create_dynamic_material_instance(w, ue.load_asset(instance))
    if width_px:
        for n in ("WidthNear", "WidthMid", "WidthFar", "WidthMax"):
            mid.set_scalar_parameter_value(n, float(width_px))
    mid.set_scalar_parameter_value("Bias", float(bias))
    cmd = lambda c: ue.SystemLibrary.execute_console_command(w, c)
    cmd("r.CustomDepth 3")  # project default is 1 (depth only): stencil needs 3 (set in DefaultEngine.ini when kept)
    cmd("nomads.OutlineBandShared %d" % (1 if shared else 0))
    cmd("nomads.OutlineBand 1")
    s = cam.get_editor_property("post_process_settings")
    wb = ue.WeightedBlendable(weight=1.0, object=mid)
    s.set_editor_property("weighted_blendables", ue.WeightedBlendables([wb]))
    cam.set_editor_property("post_process_settings", s)
    return mid


def disable():
    w, cam = _cam_and_world()
    cmd = lambda c: ue.SystemLibrary.execute_console_command(w, c)
    cmd("nomads.OutlineBand 0")
    cmd("nomads.Outline 1")
    s = cam.get_editor_property("post_process_settings")
    s.set_editor_property("weighted_blendables", ue.WeightedBlendables([]))
    cam.set_editor_property("post_process_settings", s)
    cmd("r.CustomDepth 1")
