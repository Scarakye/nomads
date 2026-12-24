# MS3 lane D: makes and saves DA_NomadsWorld, BP_NomadsWorldGameMode and Lvl_World. After build 1, in the REAL project:
#   run.ps1 make_assets -Real -Level /Game/Maps/Lvl_Gym
# Run again: what exists is kept. In DA_NomadsWorld only empty slots are filled, so Codex's art stays.
import json
import os
import traceback
import unreal as ue

EAL = ue.EditorAssetLibrary
LES = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
EAS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
DATA, MODE = "/Game/Nomads/Data/DA_NomadsWorld", "/Game/Nomads/Blueprints/BP_NomadsWorldGameMode"
GYM, WORLD = "/Game/Maps/Lvl_Gym", "/Game/Maps/Lvl_World"
RES = "/Game/Nomads/Blueprints/Resources/"
# Everything else from the Gym goes: its ground, resources, fires, areas, blockers.
KEEP = {"NavMeshBoundsVolume", "PlayerStart", "DirectionalLight", "SkyLight", "SkyAtmosphere", "VolumetricCloud",
        "ExponentialHeightFog", "PostProcessVolume", "RecastNavMesh", "AbstractNavData", "NomadsTimeWeather", "WorldSettings",
        "WorldDataLayers", "WorldPartitionMiniMap", "Brush"}
R = {"checks": {}, "errors": []}


def ok(name, cond, detail=""):
    R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")


def bp(name):
    return EAL.load_blueprint_class(RES + name)


def make_data():
    if EAL.does_asset_exist(DATA):
        data = ue.load_asset(DATA)
    else:
        factory = ue.DataAssetFactory()
        factory.set_editor_property("data_asset_class", ue.NomadsWorldData)
        data = TOOLS.create_asset(DATA.rsplit("/", 1)[1], DATA.rsplit("/", 1)[0], ue.NomadsWorldData, factory)
        data.set_editor_property("cube_mesh", ue.load_asset("/Game/LevelPrototyping/Meshes/SM_Cube"))
    slots = {
        "ramp_mesh": lambda: ue.load_asset("/Game/LevelPrototyping/Meshes/SM_Ramp"),
        # Placeholders until Codex fills these two (T26).
        "ground_material": lambda: ue.load_asset("/Game/Nomads/Terrain/Proof/MI_Proof_Top"),
        "cliff_material": lambda: ue.load_asset("/Game/Nomads/Terrain/Proof/MI_Proof_Ground"),
        "tree_classes": lambda: [bp("BP_Wood_Small"), bp("BP_Wood_Medium"), bp("BP_Wood_Big")],
        "plant_classes": lambda: [bp("BP_Grass"), bp("BP_Grass_Large")],
        "rock_classes": lambda: [bp("BP_Rock_Small"), bp("BP_Rock_Medium"), bp("BP_Rock_Big")],
        "water_class": lambda: bp("BP_Water"),
        "campfire_class": lambda: bp("BP_Campfire_Medium"),
        "stockpile_class": lambda: bp("BP_ResourcePatch"),
    }
    for key, value in slots.items():
        if not data.get_editor_property(key):
            data.set_editor_property(key, value())
        ok("data_" + key, bool(data.get_editor_property(key)))
    ok("data_saved", EAL.save_asset(DATA, only_if_is_dirty=False))
    return data


def make_mode(data):
    if not EAL.does_asset_exist(MODE):
        factory = ue.BlueprintFactory()
        factory.set_editor_property("parent_class", ue.NomadsWorldGameMode)
        TOOLS.create_asset(MODE.rsplit("/", 1)[1], MODE.rsplit("/", 1)[0], ue.Blueprint, factory)
    mode = EAL.load_blueprint_class(MODE)
    cdo = ue.get_default_object(mode)
    gym = ue.get_default_object(EAL.load_blueprint_class("/Game/Nomads/Blueprints/BP_NomadsGameMode"))
    for key in ("test_unit_class", "default_pawn_class", "player_controller_class", "hud_class", "test_unit_spacing"):
        cdo.set_editor_property(key, gym.get_editor_property(key))
        ok("mode_" + key, cdo.get_editor_property(key) == gym.get_editor_property(key))
    cdo.set_editor_property("world_data", data)
    ok("mode_world_data", cdo.get_editor_property("world_data") == data)
    ok("mode_six_nomads", cdo.get_editor_property("num_test_units") == 6, cdo.get_editor_property("num_test_units"))
    ok("mode_saved", EAL.save_asset(MODE, only_if_is_dirty=False))
    return mode


def make_level(mode):
    if not EAL.does_asset_exist(WORLD):
        ok("level_copied", EAL.duplicate_asset(GYM, WORLD) is not None)
        ok("level_copy_saved", EAL.save_asset(WORLD, only_if_is_dirty=False))
    ok("level_opened", LES.load_level(WORLD) and UES.get_editor_world().get_name() == "Lvl_World")
    if UES.get_editor_world().get_name() != "Lvl_World":
        return  # never touch the Gym
    gone, kept = {}, {}
    for actor in EAS.get_all_level_actors():
        name = actor.get_class().get_name()
        if name in KEEP:
            kept[name] = kept.get(name, 0) + 1
        elif EAS.destroy_actor(actor):
            gone[name] = gone.get(name, 0) + 1
        else:
            R["errors"].append("not removed: " + actor.get_actor_label())
    R["removed"], R["kept"] = gone, kept
    for actor in EAS.get_all_level_actors():
        if actor.get_class().get_name() == "PlayerStart":
            actor.set_actor_location(ue.Vector(0, 0, 100), False, True)
    settings = UES.get_editor_world().get_world_settings()
    settings.set_editor_property("default_game_mode", mode)
    ok("level_mode", settings.get_editor_property("default_game_mode") == mode)
    left = {a.get_class().get_name() for a in EAS.get_all_level_actors()} - KEEP
    ok("level_only_light_and_navmesh", not left, sorted(left))
    ok("level_has_navmesh_bounds", kept.get("NavMeshBoundsVolume", 0) == 1, kept.get("NavMeshBoundsVolume", 0))
    # The nomads' outline (Codex, Notes/look-dev.md): an unbound volume with MI_NomadBand.
    bands = [b.get_editor_property("object").get_name() for a in EAS.get_all_level_actors() if a.get_class().get_name() == "PostProcessVolume"
             and a.get_editor_property("unbound")
             for b in a.get_editor_property("settings").get_editor_property("weighted_blendables").get_editor_property("array")
             if b.get_editor_property("object")]
    ok("level_keeps_outline", "MI_NomadBand" in bands, bands)
    ok("level_saved", LES.save_current_level())


try:
    make_level(make_mode(make_data()))
except Exception:
    R["errors"].append(traceback.format_exc()[-1500:])
with open(os.environ["NOMADS_RESULT"], "w") as f:
    json.dump(R, f, indent=1)
ue.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
