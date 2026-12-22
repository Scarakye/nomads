"""Make the new environment art real game elements (batch 3, item 14). Importing changes nothing. UNTESTED (written on disk, away mode).

Editor, PIE stopped. Dry run first (prints what it would do), then confirm:
    import NomadsEnv.env_live as e
    e.plan()                 # dry run
    e.apply(confirm=True)    # sets Display Mesh etc. on the Blueprint defaults, creates 3 campfire BPs + a Large grass BP, saves
    e.check()                # readback

What it sets (C++ added in batch 3: ANomadsResource::DisplayMesh / DisplayScale, ANomadsResourcePatch::DiscDisplayMesh, ANomadsEnvProp):
  trees      BP_Wood_Small/Medium/Big      -> DisplayMesh SM_Tree_Small/Medium/Large (placeholder cylinder stays = trunk footprint, hidden)
  grass      BP_Grass                      -> DisplayMesh SM_Grass_Small, DisplayScale 2 (2x bigger, Amount unchanged = 3)
             BP_Grass_Large (new, child)   -> DisplayMesh SM_Grass_Large, DisplayScale 2, Amount 6
  stockpile  BP_ResourcePatch              -> DiscDisplayMesh SM_Stockpile_Dirt
  campfire   BP_Campfire_Small/Medium/Large (new, ANomadsEnvProp children) -> Mesh SM_Campfire_*, bIsLightSource on
NOT done here (level data, separate step): the placeholder root's scale of grass actors must be 2x too (per placed instance, or BP_Grass
Mesh scale by hand) so the footprint matches; replacing the ENVDISPLAY_* copies in Lvl_Gym with live actors; populating clusters (item 16).
Water: BP_Water keeps its placeholder look unless you also set DisplayMesh = SM_Water_Basin (decision left to the Producer; "water is good").
"""
import unreal as ue

ENV = "/Game/Nomads/Environment/"
BPS = "/Game/Nomads/Blueprints/Resources/"
MESHES = {
    "tree": [("BP_Wood_Small", "Resources/Tree/SM_Tree_Small"), ("BP_Wood_Medium", "Resources/Tree/SM_Tree_Medium"),
             ("BP_Wood_Big", "Resources/Tree/SM_Tree_Large")],
    "grass": [("BP_Grass", "Resources/Grass/SM_Grass_Small")],
    "grass_large": [("BP_Grass_Large", "Resources/Grass/SM_Grass_Large")],
    "campfire": [("BP_Campfire_Small", "Campfire/SM_Campfire_Small"), ("BP_Campfire_Medium", "Campfire/SM_Campfire_Medium"),
                 ("BP_Campfire_Large", "Campfire/SM_Campfire_Large")],
}
GRASS_SCALE = 2.0  # batch 3: all grass is 2x bigger


def _mesh(rel):
    m = ue.load_asset(ENV + rel + "." + rel.rsplit("/", 1)[1])
    if not m:
        raise RuntimeError("Missing mesh " + rel)
    return m


def _cdo(bp_path):
    bp = ue.load_asset(bp_path)
    if not bp:
        raise RuntimeError("Missing Blueprint " + bp_path)
    return bp, ue.get_default_object(bp.generated_class())


def _ensure_child(path, parent_cls):
    if ue.EditorAssetLibrary.does_asset_exist(path):
        return
    folder, name = path.rsplit("/", 1)
    f = ue.BlueprintFactory()
    f.set_editor_property("parent_class", parent_cls)
    ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Blueprint, f)


def plan():
    return {"set": {k: [b for b, _ in v] for k, v in MESHES.items()}, "stockpile": "BP_ResourcePatch.DiscDisplayMesh = SM_Stockpile_Dirt"}


def apply(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    done = []
    res_cls = ue.load_class(None, "/Script/nomads_v1.NomadsResource")
    prop_cls = ue.load_class(None, "/Script/nomads_v1.NomadsEnvProp")
    if not res_cls or not prop_cls:
        raise RuntimeError("C++ classes missing: build batch 3 first")
    _ensure_child(BPS + "BP_Grass_Large", ue.load_asset(BPS + "BP_Grass").generated_class())
    for n, _ in MESHES["campfire"]:
        _ensure_child(BPS + n, prop_cls)
    for kind, rows in MESHES.items():
        for bp_name, rel in rows:
            bp, cdo = _cdo(BPS + bp_name)
            mesh = _mesh(rel)
            if kind == "campfire":
                cdo.get_editor_property("mesh").set_editor_property("static_mesh", mesh)
                cdo.set_editor_property("is_light_source", True)
            else:
                cdo.set_editor_property("display_mesh", mesh)
                if kind.startswith("grass"):
                    cdo.set_editor_property("display_scale", ue.Vector(GRASS_SCALE, GRASS_SCALE, GRASS_SCALE))
                if kind == "grass_large":
                    cdo.set_editor_property("amount", 6)
            ue.BlueprintEditorLibrary.compile_blueprint(bp)  # CDO edits only reach NEW spawns after a compile
            ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
            done.append(bp_name)
    bp, cdo = _cdo(BPS + "BP_ResourcePatch")
    cdo.set_editor_property("disc_display_mesh", _mesh("Stockpile/SM_Stockpile_Dirt"))
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
    done.append("BP_ResourcePatch")
    # Grass root placeholder 2x (footprint matches the 2x art). Idempotent: only if still the original 0.35 scale.
    for n in ("BP_Grass",):
        gbp, gcdo = _cdo(BPS + n)
        m = gcdo.get_editor_property("mesh")
        sc = m.get_editor_property("relative_scale3d")
        if sc.x < 0.5:
            m.set_editor_property("relative_scale3d", ue.Vector(sc.x * GRASS_SCALE, sc.y * GRASS_SCALE, sc.z * GRASS_SCALE))
            ue.BlueprintEditorLibrary.compile_blueprint(gbp)
            ue.EditorAssetLibrary.save_loaded_asset(gbp, only_if_is_dirty=False)
            done.append(n + " root scale x2")
    return done


def check():
    out = {}
    for kind, rows in MESHES.items():
        for bp_name, _ in rows:
            if not ue.EditorAssetLibrary.does_asset_exist(BPS + bp_name):
                out[bp_name] = "missing"
                continue
            _, cdo = _cdo(BPS + bp_name)
            key = "mesh" if kind == "campfire" else "display_mesh"
            m = cdo.get_editor_property(key)
            m = m.get_editor_property("static_mesh") if kind == "campfire" else m
            out[bp_name] = m.get_name() if m else None
    _, cdo = _cdo(BPS + "BP_ResourcePatch")
    d = cdo.get_editor_property("disc_display_mesh")
    out["BP_ResourcePatch"] = d.get_name() if d else None
    return out
