# MS4 art binding. REAL project, headless, under editor.lock. NOMADS_MODE=bind sets and saves, anything else only reads back.
import json, os, traceback
import unreal as ue

HERE = os.path.dirname(os.path.abspath(__file__))
MODE = os.environ.get("NOMADS_MODE", "read")
DA = "/Game/Nomads/Data/DA_NomadsCamp"
BP = "/Game/Nomads/Blueprints/BP_NomadsUnit"
ENV = "/Game/Nomads/Environment/MS4/"
ANIM = "/Game/Nomads/Biped/Animations/"
RT = ue.NomadsResourceType
CAMP_SLOTS = ("zone_edge_material", "campfire_low_mesh", "campfire_out_mesh", "loose_meshes", "campfire_stage_meshes",
              "stockpile_stage_meshes", "ghost_material")
UNIT_SLOTS = ("build_animation", "sleep_animation", "collapsed_animation", "dead_animation")


def plain(v):
    if v is None: return None
    if isinstance(v, ue.Object): return v.get_path_name()
    if isinstance(v, ue.Map): return {k.name: plain(x) for k, x in v.items()}
    if isinstance(v, ue.Array): return [plain(x) for x in v]
    return str(v)


def load(path):
    a = ue.load_asset(path)
    assert a, "missing " + path
    return a


def read():
    da, cdo = load(DA), ue.get_default_object(load(BP).generated_class())
    return {"DA_NomadsCamp": {p: plain(da.get_editor_property(p)) for p in CAMP_SLOTS},
            "BP_NomadsUnit": {p: plain(cdo.get_editor_property(p)) for p in UNIT_SLOTS}}


def dirty():
    return [p.get_name() for p in ue.EditorLoadingAndSavingUtils.get_dirty_content_packages()]


R = {"mode": MODE}
try:
    R["before"] = read()
    if MODE == "bind":
        first = os.path.join(HERE, "values_before.json")  # for undo: never overwritten
        if not os.path.exists(first):
            open(first, "w").write(json.dumps(R["before"], indent=1))
        R["dirty_after_load"] = dirty()
        da = load(DA)
        da.set_editor_property("zone_edge_material", load(ENV + "Build/M_ZoneEdge"))
        da.set_editor_property("campfire_low_mesh", load("/Game/Nomads/Environment/MS4/Campfire/SM_Campfire_Medium_Low"))
        da.set_editor_property("campfire_out_mesh", load("/Game/Nomads/Environment/MS4/Campfire/SM_Campfire_Medium_Out"))
        da.set_editor_property("loose_meshes", {t: load(ENV + "Loose/SM_Loose_" + t.name.title()) for t in (RT.PLANTS, RT.WOOD, RT.ROCK, RT.WATER)})
        da.set_editor_property("campfire_stage_meshes", [load(ENV + "Build/SM_SiteCampfire_0%d" % i) for i in (1, 2)])
        da.set_editor_property("stockpile_stage_meshes", [load(ENV + "Build/SM_SiteStockpile_0%d" % i) for i in (1, 2)])
        R["saved_camp"] = ue.EditorAssetLibrary.save_asset(DA, False)
        if BP in R["dirty_after_load"]:
            R["saved_unit"] = "NOT SAVED: BP_NomadsUnit was dirty before this change"
        else:
            cdo = ue.get_default_object(load(BP).generated_class())
            cdo.set_editor_property("build_animation", load(ANIM + "A_Biped_Build"))
            cdo.set_editor_property("sleep_animation", load(ANIM + "A_Biped_Sleep"))
            R["saved_unit"] = ue.EditorAssetLibrary.save_asset(BP, False)
        R["after"] = read()
        R["still_dirty"] = dirty()
except Exception:
    R["error"] = traceback.format_exc()
open(os.path.join(HERE, "bind_%s.json" % MODE), "w").write(json.dumps(R, indent=1))
ue.SystemLibrary.quit_editor()
