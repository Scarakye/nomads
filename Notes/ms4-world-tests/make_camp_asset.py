# Makes /Game/Nomads/Data/DA_NomadsCamp (once) and fills the two Blueprint classes. REAL project, under editor.lock.
import json, os
import unreal as ue

PATH = "/Game/Nomads/Data/DA_NomadsCamp"
R = {}
try:
    asset = ue.load_asset(PATH) if ue.EditorAssetLibrary.does_asset_exist(PATH) else None
    if not asset:
        factory = ue.DataAssetFactory()
        factory.set_editor_property("data_asset_class", ue.NomadsCampSettings)
        asset = ue.AssetToolsHelpers.get_asset_tools().create_asset("DA_NomadsCamp", "/Game/Nomads/Data", ue.NomadsCampSettings, factory)
    for prop, bp in (("campfire_class", "BP_Campfire_Medium"), ("stockpile_class", "BP_ResourcePatch")):
        if not asset.get_editor_property(prop):
            asset.set_editor_property(prop, ue.load_class(None, "/Game/Nomads/Blueprints/Resources/%s.%s_C" % (bp, bp)))
        R[prop] = str(asset.get_editor_property(prop))
    R["saved"] = ue.EditorAssetLibrary.save_asset(PATH, False)
except Exception as e:
    R["error"] = str(e)
open(os.environ["NOMADS_RESULT"], "w").write(json.dumps(R, indent=1))
ue.SystemLibrary.quit_editor()
