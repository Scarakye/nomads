"""Makes /Game/Nomads/Discovery/M_FogOfWar, the material that darkens what no nomad sees. Importing changes nothing.

Headless (take Notes/producer/locks/editor.lock first):
    powershell -File Notes/qa-harness/run_headless.ps1 <this file> <project>/Saved/Discovery/setup_fog.json <log file>
    = create + check + a short play session with a screenshot. In an open Editor, PIE stopped:
    import NomadsDiscovery.setup_fog as f; f.create(confirm=True); f.check()

How it works (Notes/discovery-memory.md): ANomadsDiscovery keeps a small brightness picture of the map (FogPicture). For every
pixel on screen this material takes the ground position behind it, looks it up in that picture and multiplies the colour:
1 = seen now, about 0.35 = remembered (also greyer), 0 = black. It runs AFTER the tonemapper: drawn earlier, the black parts would
count in the auto exposure and the visible circles would turn far too bright.
"""
import unreal as ue

FOLDER, NAME = "/Game/Nomads/Discovery", "M_FogOfWar"
PATH = FOLDER + "/" + NAME
# Shown when no picture is set: white = everything visible.
WHITE = "/Engine/EngineResources/WhiteSquareTexture"


def _sampler_for(texture):
    """The sampler type must fit the default texture, or the material doesn't compile."""
    kind, srgb = ue.MaterialSamplerType, texture.get_editor_property("srgb")
    if texture.get_editor_property("compression_settings") == ue.TextureCompressionSettings.TC_GRAYSCALE:
        return kind.SAMPLERTYPE_GRAYSCALE if srgb else kind.SAMPLERTYPE_LINEAR_GRAYSCALE
    return kind.SAMPLERTYPE_COLOR if srgb else kind.SAMPLERTYPE_LINEAR_COLOR


def _build(mat):
    lib = ue.MaterialEditingLibrary

    def node(kind, x, y, **props):
        e = lib.create_material_expression(mat, kind, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(src, out, dst, *pins):
        """Connects to the first pin name that exists (names differ between engine versions)."""
        if not any(lib.connect_material_expressions(src, out, dst, pin) for pin in pins):
            raise RuntimeError("Connect failed: %s -> %s %s" % (src.get_name(), dst.get_name(), pins))

    def mask(src, x, y, blue):
        m = node(ue.MaterialExpressionComponentMask, x, y, r=True, g=True, b=blue, a=False)
        link(src, "", m, "", "Input")
        return m

    # Ground position of the pixel -> 0..1 across the map
    world = mask(node(ue.MaterialExpressionWorldPosition, -1500, 0), -1300, 0, False)
    map_min = mask(node(ue.MaterialExpressionVectorParameter, -1500, 150, parameter_name="MapMin",
                        default_value=ue.LinearColor(-6400, -4800, 0, 0)), -1300, 150, False)
    map_size = mask(node(ue.MaterialExpressionVectorParameter, -1500, 350, parameter_name="MapSize",
                         default_value=ue.LinearColor(12800, 9600, 1, 1)), -1300, 350, False)
    from_corner = node(ue.MaterialExpressionSubtract, -1100, 50)
    link(world, "", from_corner, "A")
    link(map_min, "", from_corner, "B")
    uv = node(ue.MaterialExpressionDivide, -950, 100)
    link(from_corner, "", uv, "A")
    link(map_size, "", uv, "B")
    white = ue.load_asset(WHITE)
    picture = node(ue.MaterialExpressionTextureSampleParameter2D, -750, 50, parameter_name="FogPicture",
                   texture=white, sampler_type=_sampler_for(white))
    link(uv, "", picture, "UVs", "Coordinates")

    # Colour x brightness, greyer where it is dimmed
    screen = node(ue.MaterialExpressionSceneTexture, -950, -300, scene_texture_id=ue.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    colour = mask(screen, -650, -300, True)
    dimmed = node(ue.MaterialExpressionOneMinus, -450, 150)
    link(picture, "R", dimmed, "", "Input")
    grey = node(ue.MaterialExpressionScalarParameter, -450, 300, parameter_name="RememberedGrey", default_value=0.6)
    amount = node(ue.MaterialExpressionMultiply, -280, 200)
    link(dimmed, "", amount, "A")
    link(grey, "", amount, "B")
    greyed = node(ue.MaterialExpressionDesaturation, -120, -200)
    link(colour, "", greyed, "", "Input")
    link(amount, "", greyed, "Fraction")
    result = node(ue.MaterialExpressionMultiply, 60, -100)
    link(greyed, "", result, "A")
    link(picture, "R", result, "B")
    if not lib.connect_material_property(result, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Output connect failed")


def create(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    if ue.EditorAssetLibrary.does_asset_exist(PATH):
        return "Already exists, unchanged"
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("material_domain", ue.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    _build(mat)  # an error here leaves an unsaved material: nothing reaches the disk
    ue.MaterialEditingLibrary.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Save failed")
    return "Created " + PATH


def check():
    lib = ue.MaterialEditingLibrary
    mat = ue.load_asset(PATH)
    if not mat:
        return {"exists": False}
    return {"exists": True, "location": str(mat.get_editor_property("blendable_location")),
            "parameters": sorted(str(n) for n in list(lib.get_texture_parameter_names(mat))
                                 + list(lib.get_vector_parameter_names(mat)) + list(lib.get_scalar_parameter_names(mat)))}


def _run_headless():
    import sys
    project = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()).replace("\\", "/")
    sys.path.insert(0, project + "../Notes/qa-harness")
    import qa_harness as H

    async def body():
        H.R["numbers"]["create"] = create(confirm=True)
        info = check()
        H.ok("material exists", info["exists"])
        H.ok("parameters", info.get("parameters") == ["FogPicture", "MapMin", "MapSize", "RememberedGrey"], info.get("parameters"))
        w = await H.start_pie(settle=8.0)
        fog = ue.NomadsDiscovery.get(w)
        H.ok("fog spawned", fog is not None)
        H.ok("fog is on", fog is not None and not fog.is_reveal_all())
        resources = H.GS.get_all_actors_of_class(w, ue.NomadsResource)
        visible = sum(1 for r in resources if ue.NomadsDiscovery.can_see_actor(w, r))
        H.R["numbers"]["resources visible"] = "%d of %d" % (visible, len(resources))
        H.ok("some resources visible, some hidden", 0 < visible < len(resources), H.R["numbers"]["resources visible"])
        units = H.GS.get_all_actors_of_class(w, ue.NomadsUnit)
        memories = [u.get_component_by_class(ue.NomadsMemoryComponent) for u in units]
        H.ok("every nomad has a memory", bool(units) and all(memories), len(units))
        H.R["numbers"]["memories per nomad"] = [len(m.get_memories()) for m in memories if m][:12]
        await H.sleep(10.0)  # the new material's shaders may still be compiling
        ue.SystemLibrary.execute_console_command(w, "HighResShot 1280x720 filename=\"%sSaved/Discovery/fog.png\"" % project)
        await H.sleep(3.0)

    H.start(body, project + "Saved/Discovery/setup_fog.json")


if __name__ == "__main__":
    _run_headless()
