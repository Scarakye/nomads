# MS4 Build menu: T1, T2, T5 and T12's panel. PIE on Lvl_Gym (sites designated there work fully), saves nothing.
# bash run.sh verify_ms4_menu copy "MS4 build menu"
# Calls the controller's public functions, the same ones the mouse uses. Real clicks and looks stay on the playtest list.
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

OUT = ROOT + "/nomads_v1/Saved/QA/ms4-menu/"
TOOL = ue.NomadsBuildTool
KIND = ue.NomadsSiteKind


def flat(v, dx=0.0, dy=0.0):
    return ue.Vector(v.x + dx, v.y + dy, v.z)


def sites(w):
    return ue.GameplayStatics.get_all_actors_of_class(w, ue.NomadsSite)


def widget_of(w, cls, name):
    found = ue.WidgetLibrary.get_all_widgets_of_class(w, cls, False)
    return H.widget_named(found[0], name) if found else None


def free_spot(ctrl, kind, around, taken=()):
    """First allowed spot on rings around a point. None = nothing allowed."""
    for r in range(600, 3000, 200):
        for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
            p = flat(around, dx * r, dy * r)
            if ctrl.can_place_site_at(kind, p) and all((p - t).length() > 900 for t in taken):
                return p
    return None


async def body():
    w = await H.start_pie(4.0, calm=True)
    ctrl = ue.GameplayStatics.get_player_controller(w, 0)
    ctrl.set_editor_property("edge_pan_margin", 0.0)
    nomads = ue.GameplayStatics.get_all_actors_of_class(w, ue.NomadsUnit)
    start = nomads[0].get_actor_location()
    start.z = 0.0

    # T1: button, menu, tools.
    menu = ue.NomadsBuildMenuWidget
    H.ok("t1_build_button_exists", widget_of(w, menu, "BuildButton") is not None)
    ctrl.set_build_menu_open(True)
    await H.sleep(0.3)
    H.ok("t1_menu_opens", ctrl.is_build_menu_open())
    for name in ("BuildCampfireButton", "BuildStockpileButton", "BuildZoneButton"):
        H.ok("t1_has_" + name, widget_of(w, menu, name) is not None)
    for tool in (TOOL.CAMPFIRE, TOOL.STOCKPILE, TOOL.PAINT_ZONE, TOOL.ERASE_ZONE):
        ctrl.start_build_tool(tool)
        H.ok("t1_starts_%s" % tool.name, ctrl.get_build_tool() == tool)
    ctrl.stop_build_tool()
    H.ok("t1_stop_keeps_menu", ctrl.get_build_tool() == TOOL.NONE and ctrl.is_build_menu_open())
    ctrl.start_build_tool(TOOL.CAMPFIRE)
    ctrl.set_build_menu_open(False)
    H.ok("t1_closing_menu_stops_tool", ctrl.get_build_tool() == TOOL.NONE and not ctrl.is_build_menu_open())

    # T2: place, and refuse.
    ctrl.set_build_menu_open(True)
    placed = []
    for kind, tool in ((KIND.CAMPFIRE, TOOL.CAMPFIRE), (KIND.STOCKPILE, TOOL.STOCKPILE)):
        spot = free_spot(ctrl, kind, start, placed)
        H.ok("t2_%s_spot_found" % kind.name, spot is not None)
        if spot is None:
            continue
        before = len(sites(w))
        ctrl.start_build_tool(tool)
        H.ok("t2_%s_click_designates" % kind.name, ctrl.use_build_tool_at(spot) and len(sites(w)) == before + 1)
        H.ok("t2_%s_back_to_menu" % kind.name, ctrl.get_build_tool() == TOOL.NONE and ctrl.is_build_menu_open())
        H.ok("t2_%s_not_on_a_site" % kind.name, not ctrl.can_place_site_at(kind, spot))
        placed.append(spot)
    for r in ue.GameplayStatics.get_all_actors_of_class(w, ue.NomadsResource):
        H.ok("t2_refused_on_%s" % r.get_name(), not ctrl.can_place_site_at(KIND.CAMPFIRE, r.get_actor_location()))
    for s in sites(w):
        H.ok("t2_%s_unfinished" % s.get_name(), not s.is_finished() and s.get_finished_actor() is None)

    # T5: paint and erase. The zone itself is the World lane's.
    campsite = ue.NomadsCampsite.get(w)
    far = flat(start, 3500.0, 3500.0)  # outside every site's circle
    ctrl.start_build_tool(TOOL.PAINT_ZONE)
    was_inside = campsite.is_inside(far)
    ctrl.use_build_tool_at(far)
    H.ok("t5_painted_is_inside", campsite.is_inside(far), "before: %s" % was_inside)
    H.ok("t5_tool_stays_on", ctrl.get_build_tool() == TOOL.PAINT_ZONE)
    ctrl.start_build_tool(TOOL.ERASE_ZONE)
    ctrl.use_build_tool_at(far)
    H.ok("t5_erased_is_outside", not campsite.is_inside(far))
    ctrl.start_build_tool(TOOL.ERASE_ZONE)
    if placed:
        ctrl.use_build_tool_at(placed[0])
        H.ok("t5_erase_leaves_circles", campsite.is_inside(placed[0]))
    ctrl.stop_build_tool()

    # T12: the site panel.
    ctrl.set_build_menu_open(False)
    if sites(w):
        site = sites(w)[0]
        ctrl.select_site(site)
        await H.sleep(0.3)
        H.ok("t12_site_selected", ctrl.get_selected_site() == site)
        for name in ("SitePanel", "SiteMinusButton", "SitePlusButton", "SiteRemoveButton"):
            H.ok("t12_has_" + name, widget_of(w, ue.NomadsSitePanelWidget, name) is not None)
        ctrl.select_unit(nomads[0], False)
        H.ok("t12_selecting_a_nomad_drops_the_site", ctrl.get_selected_site() is None)

    # Art slots: the imported icons and the see-through material.
    found = ue.WidgetLibrary.get_all_widgets_of_class(w, menu, False)
    for name in ("build_icon", "campfire_icon", "stockpile_icon", "zone_icon", "erase_icon"):
        H.ok("art_" + name, bool(found) and found[0].get_editor_property(name) is not None)
    settings = ue.load_asset("/Game/Nomads/Data/DA_NomadsCamp")
    H.ok("art_ghost_material_set", settings is not None and settings.get_editor_property("ghost_material") is not None,
         "empty = the preview is solid, not see-through")

    # Finish (Behaviour and Search build on it): the real building appears and leads back to its site.
    for s in sites(w):
        name = s.get_kind().name
        s.finish()
        built = s.get_finished_actor()
        H.ok("finish_%s_builds" % name, s.is_finished() and built is not None)
        if built:
            H.ok("finish_%s_found_from_building" % name, ue.NomadsSite.find_for(built) == s)
            ctrl.select_environment_actor(built)
            H.ok("finish_%s_building_selects_site" % name, ctrl.get_selected_site() == s)
            ctrl.select_site(s)
    await H.sleep(1.0)

    ue.AutomationLibrary.take_high_res_screenshot(1920, 1080, OUT + "menu.png")
    await H.sleep(3.0)


H.start(body, OUT + "verify_ms4_menu.json")
