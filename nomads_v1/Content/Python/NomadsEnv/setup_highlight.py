"""Soft white outline for hovered / selected environment objects. Importing changes nothing. UNTESTED (written on disk, away mode).

Editor, PIE stopped (creates 2 assets and edits 1; nothing else):
    import NomadsEnv.setup_highlight as h
    h.create(confirm=True)       # M_ResourceHighlight + MI_ResourceHighlight (post-process, before DOF like the nomad band)
    h.patch_band(confirm=True)   # M_OutlineBand: ignore stencil >= 240 so the dark nomad band does not outline highlighted objects
    h.check()                    # readback

How it works (Notes/interact-env.md): C++ (`FNomadsHighlight`) writes custom stencil 250 (hover) / 251 (selected) on the object's
meshes. This material inks the pixels just OUTSIDE those stencils: solid for WidthPx, then fading over Softness px. Nomads use
stencil 1..200, so the two outlines never mix. The controller adds the material to the camera's post-process (weight 0 when nothing
is highlighted, so it costs nothing) and pushes InkColor / WidthPx / Softness / HoverOpacity / SelectedOpacity from its
UPROPERTIES (category "Highlight" on BP_NomadsRTSController). Needs r.CustomDepth=3 (already in DefaultEngine.ini).
"""
import unreal as ue

HIGHLIGHT = "/Game/Nomads/LookDev/M_ResourceHighlight"
HIGHLIGHT_INSTANCE = "/Game/Nomads/LookDev/MI_ResourceHighlight"
BAND = "/Game/Nomads/LookDev/M_OutlineBand"

HLSL = """
float2 uv = GetDefaultSceneTextureUV(Parameters, PPI_PostProcessInput0);
float3 src = SceneTextureLookup(uv, PPI_PostProcessInput0, false).rgb;
float2 texel = View.BufferSizeAndInvSize.zw;

float sceneP = SceneTextureLookup(uv, PPI_SceneDepth, false).r;
float customP = SceneTextureLookup(uv, PPI_CustomDepth, false).r;
int stencilP = (int)(SceneTextureLookup(uv, PPI_CustomStencil, false).r + 0.5);
// Inside a visible highlighted object: no ink (exterior outline only).
if (stencilP >= (int)HoverStencil && customP <= sceneP + Bias) { return src; }

float w = WidthPx * View.ViewSizeAndInvSize.y / 1080.0;   // solid part, scales with the screen height
float feather = max(Softness, 1.0);                       // fade-out width (>= 1 px = anti-aliased)
float maxR = w + feather;
float minDist = 99.0;
float strength = 0.0;
[loop] for (int r = 1; r <= 16; ++r)
{
    float rad = r;
    if (rad > maxR + 1.0) { break; }
    [loop] for (int k = 0; k < 16; ++k)
    {
        float a = k * 0.3926991;
        float2 q = uv + float2(cos(a), sin(a)) * rad * texel;
        int stencilQ = (int)(SceneTextureLookup(q, PPI_CustomStencil, false).r + 0.5);
        if (stencilQ >= (int)HoverStencil)
        {
            float customQ = SceneTextureLookup(q, PPI_CustomDepth, false).r;
            float sceneQ = SceneTextureLookup(q, PPI_SceneDepth, false).r;
            // the object is visible there, and this pixel is not in front of it (a nomad in front stays clean)
            if (customQ <= sceneQ + Bias && sceneP >= customQ - Bias)
            {
                minDist = rad;
                strength = (stencilQ >= (int)SelectedStencil) ? SelectedOpacity : HoverOpacity;
            }
        }
    }
    if (minDist < 98.0) { break; }
}
float cover = saturate((maxR - minDist) / feather);
return lerp(src, InkColor * View.PreExposure, cover * strength);  // scene colour here is pre-exposed
"""

PARAMS = [  # name, default. Stencil values must equal FNomadsHighlight in Resources/NomadsHighlight.h.
    ("WidthPx", 2.0), ("Softness", 3.0), ("HoverOpacity", 0.55), ("SelectedOpacity", 0.9),
    ("HoverStencil", 250.0), ("SelectedStencil", 251.0), ("Bias", 20.0),
]
SOFT_WHITE = (1.0, 1.0, 1.0)


def _input(name):
    i = ue.CustomInput()
    i.set_editor_property("input_name", name)
    return i


def _no_pie():
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")


def create(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    _no_pie()
    lib = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    done = []
    if not ue.EditorAssetLibrary.does_asset_exist(HIGHLIGHT):
        folder, name = HIGHLIGHT.rsplit("/", 1)
        mat = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
        mat.set_editor_property("material_domain", ue.MaterialDomain.MD_POST_PROCESS)
        mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
        mat.set_editor_property("disable_pre_exposure_scale", True)  # see patch_exposure()

        def node(kind, x, y, **props):
            e = lib.create_material_expression(mat, kind, x, y)
            for k, v in props.items():
                e.set_editor_property(k, v)
            return e

        params = [node(ue.MaterialExpressionScalarParameter, -700, 100 * i, parameter_name=n, default_value=v)
                  for i, (n, v) in enumerate(PARAMS)]
        ink = node(ue.MaterialExpressionVectorParameter, -700, 100 * len(PARAMS), parameter_name="InkColor",
                   default_value=ue.LinearColor(*SOFT_WHITE, 1))
        custom = node(ue.MaterialExpressionCustom, -300, 300, description="ResourceHighlight", code=HLSL,
                      output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
        names = [n for n, _ in PARAMS] + ["InkColor"]
        custom.set_editor_property("inputs", [_input(n) for n in names])
        for src, pin in zip(params + [ink], names):
            if not lib.connect_material_expressions(src, "", custom, pin):
                raise RuntimeError("Connect failed: " + pin)
        if not lib.connect_material_property(custom, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
            raise RuntimeError("Output connect failed")
        lib.recompile_material(mat)
        if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
            raise RuntimeError("Save failed")
        done.append(HIGHLIGHT)
    if not ue.EditorAssetLibrary.does_asset_exist(HIGHLIGHT_INSTANCE):
        folder, name = HIGHLIGHT_INSTANCE.rsplit("/", 1)
        mi = tools.create_asset(name, folder, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", ue.load_asset(HIGHLIGHT))
        lib.set_material_instance_vector_parameter_value(mi, "InkColor", ue.LinearColor(*SOFT_WHITE, 1))
        lib.update_material_instance(mi)
        ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False)
        done.append(HIGHLIGHT_INSTANCE)
    return done or "Already exist, unchanged"


def patch_exposure(*, confirm=False):
    """Tick "Disable Pre Exposure Scale" on M_ResourceHighlight. The HLSL reads and returns the picture with the exposure already in it;
    without the tick the engine multiplies it in a second time, and the whole picture flashes whenever something is outlined. Idempotent."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    _no_pie()
    mat = ue.load_asset(HIGHLIGHT)
    if mat.get_editor_property("disable_pre_exposure_scale"):
        return "already patched"
    mat.set_editor_property("disable_pre_exposure_scale", True)
    ue.MaterialEditingLibrary.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Save failed")
    return "patched"


_A1 = "int stencilP = (int)(SceneTextureLookup(uv, PPI_CustomStencil, false).r + 0.5);"
_A2 = "if (stencilQ != 0 && stencilQ != stencilP)"
_MARK = "FirstHighlightStencil"


def patch_band(*, confirm=False):
    """Edit the Custom node of M_OutlineBand in place: stencil >= 240 (highlights) is not a nomad. Idempotent."""
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    _no_pie()
    lib = ue.MaterialEditingLibrary
    mat = ue.load_asset(BAND)
    node = lib.get_material_property_input_node(mat, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    if node is None or not isinstance(node, ue.MaterialExpressionCustom):
        raise RuntimeError("M_OutlineBand: emissive is not driven by a Custom node; patch by hand (see Notes/interact-env.md)")
    code = node.get_editor_property("code")
    if _MARK in code:
        return "already patched"
    if _A1 not in code or _A2 not in code:
        raise RuntimeError("M_OutlineBand HLSL differs from setup_band.py; patch by hand (see Notes/interact-env.md)")
    code = code.replace(_A1, _A1 + "\nif (stencilP >= 240) { stencilP = 0; }  // " + _MARK + ": environment highlight, not a nomad")
    code = code.replace(_A2, "if (stencilQ != 0 && stencilQ < 240 && stencilQ != stencilP)")
    node.set_editor_property("code", code)
    lib.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Save failed")
    return "patched"


def check():
    """Readback: assets exist, instance parent + InkColor, band patched."""
    lib = ue.MaterialEditingLibrary
    out = {"material": ue.EditorAssetLibrary.does_asset_exist(HIGHLIGHT),
           "instance": ue.EditorAssetLibrary.does_asset_exist(HIGHLIGHT_INSTANCE)}
    if out["material"]:
        out["exposure_patched"] = ue.load_asset(HIGHLIGHT).get_editor_property("disable_pre_exposure_scale")
    if out["instance"]:
        mi = ue.load_asset(HIGHLIGHT_INSTANCE)
        out["parent"] = mi.get_editor_property("parent").get_path_name()
        out["ink"] = str(lib.get_material_instance_vector_parameter_value(mi, "InkColor"))
    node = lib.get_material_property_input_node(ue.load_asset(BAND), ue.MaterialProperty.MP_EMISSIVE_COLOR)
    out["band_patched"] = bool(node) and _MARK in node.get_editor_property("code")
    return out
