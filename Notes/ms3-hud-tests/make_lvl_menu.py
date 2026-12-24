# MS3 T24 (lane B): creates and saves /Game/Maps/Lvl_Menu, an empty level with ANomadsMenuGameMode. REAL project, editor.lock held, after build 1.
# bash run.sh make_lvl_menu real "create Lvl_Menu". Run once; does nothing when the level exists.
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

PATH = "/Game/Maps/Lvl_Menu"


async def body():
    if ue.EditorAssetLibrary.does_asset_exist(PATH):
        H.ok("menu_level_exists_already", True)
        return
    H.ok("new_level", H.LES.new_level(PATH))
    world = H.UES.get_editor_world()
    mode = ue.NomadsMenuGameMode.static_class()
    world.get_world_settings().set_editor_property("default_game_mode", mode)
    H.ok("game_mode_set", world.get_world_settings().get_editor_property("default_game_mode") == mode)
    H.ok("saved", H.LES.save_current_level())


H.start(body, ROOT + "/nomads_v1/Saved/QA/ms3-hud/make_lvl_menu.json")
