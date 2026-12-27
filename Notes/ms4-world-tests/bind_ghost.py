# Binds Codex's preview material to DA_NomadsCamp.GhostMaterial (only that slot). REAL project, under editor.lock.
import json, os
import unreal as ue

PATH = "/Game/Nomads/Data/DA_NomadsCamp"
MATERIAL = "/Game/Nomads/Environment/MS4/Build/M_PreviewSite"
R = {}
try:
    asset = ue.load_asset(PATH)
    material = ue.load_asset(MATERIAL)
    assert asset and material, (asset, material)
    R["before"] = str(asset.get_editor_property("ghost_material"))
    asset.set_editor_property("ghost_material", material)
    R["saved"] = ue.EditorAssetLibrary.save_asset(PATH, False)
    R["after"] = asset.get_editor_property("ghost_material").get_path_name()
except Exception as e:
    R["error"] = str(e)
open(os.environ["NOMADS_RESULT"], "w").write(json.dumps(R, indent=1))
ue.SystemLibrary.quit_editor()
