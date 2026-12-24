# MS3 lane B: T24 menu, T25 game over, T22 world map screen, T7 memory lines (and T8 on a journey map). PIE from Lvl_Menu, saves nothing.
# bash run.sh verify_ms3_flow copy "lane B flow" 900
# Levels change inside this run, so no variable may hold a game object across a change (it would keep the old world alive).
import re
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

OUT = ROOT + "/nomads_v1/Saved/QA/ms3-hud/"
PHASE = ue.NomadsJourneyPhase


def world():
    return H.UES.get_game_world()


def journey():
    w = world()
    return ue.NomadsJourneySubsystem.get(w) if w else None


def widget(cls):
    w = world()
    found = ue.WidgetLibrary.get_all_widgets_of_class(w, cls, False) if w else []
    return found[0] if found else None


def named(owner, name):
    return H.widget_named(owner, name) if owner else None


def shown(owner, name):
    o = named(owner, name)
    return bool(o) and o.is_visible()


def click(owner, name):
    named(owner, name).on_clicked.broadcast()


def texts(o, out=None):
    """All text under a widget."""
    out = [] if out is None else out
    if isinstance(o, ue.TextBlock):
        out.append(str(o.get_text()))
    elif isinstance(o, ue.PanelWidget):
        for i in range(o.get_children_count()):
            texts(o.get_child_at(i), out)
    return out


def nomads():
    return sorted(ue.GameplayStatics.get_all_actors_of_class(world(), ue.NomadsUnit), key=lambda u: u.get_nomad_number())


def phase_is(*phases):
    j = journey()
    return bool(j) and j.get_phase() in phases


def shot(name):
    ue.SystemLibrary.execute_console_command(world(), 'shot showui filename="%s%s.png"' % (OUT, name))


def click_start():
    widget(ue.NomadsMenuWidget).start_journey()


def click_menu_button():
    click(widget(ue.NomadsJourneyWidget), "GameOverMenuButton")


def pawn():
    return ue.GameplayStatics.get_player_controller(world(), 0).get_controlled_pawn()


def on_screen(point):
    pc = ue.GameplayStatics.get_player_controller(world(), 0)
    s = pc.project_world_location_to_screen(point)
    s = s[-1] if isinstance(s, tuple) else s
    vx, vy = pc.get_viewport_size()
    return s is not None and 0 <= s.x <= vx and 0 <= s.y <= vy


async def new_journey(tag):
    """From the menu: Start Journey, wait for the first map. Returns the nomads' names."""
    click_start()
    ok = await H.until(lambda: phase_is(PHASE.ON_MAP) and len(nomads()) == 6, 60.0)
    H.ok(tag + "_start_journey_loads_6_nomads", ok, len(nomads()) if world() else None)
    await H.sleep(1.5)
    j = journey()
    st = j.get_stats()
    H.ok(tag + "_clean_start", st.days == 0 and st.maps_visited == 1 and len(st.gathered) == 0 and not any(n.dead for n in st.nomads),
         [st.days, st.maps_visited, len(st.gathered)])
    H.ok(tag + "_no_black_screen_on_map", not shown(widget(ue.NomadsJourneyWidget), "BlackScreen"))
    H.ok(tag + "_menu_is_gone", widget(ue.NomadsMenuWidget) is None)
    H.ok(tag + "_tribe_is_on_screen", on_screen(j.get_arrival_point()))
    return [str(u.get_nomad_name()) for u in nomads()]


def check_memory_lines():
    pc = ue.GameplayStatics.get_player_controller(world(), 0)
    nomad = nomads()[0]
    # A map just arrived on has no memories until something is in sight: put the nomad beside the nearest resource.
    here = nomad.get_actor_location()
    found = ue.GameplayStatics.get_all_actors_of_class(world(), ue.NomadsResource)
    near = min(found, key=lambda r: (r.get_actor_location() - here).length()).get_actor_location()
    nomad.set_actor_location(ue.Vector(near.x + 250.0, near.y, near.z + 100.0), False, True)
    pc.select_unit(nomad, False)
    hud = pc.get_hud().get_hud_widget()
    click(hud, "InfoTabMemories")
    return hud


async def body():
    H.LES.load_level("/Game/Maps/Lvl_Menu")  # returns True even for a missing level
    opened = H.UES.get_editor_world().get_name() == "Lvl_Menu"
    H.ok("menu_level_opens", opened)
    if not opened:
        return
    H.LES.editor_request_begin_play()
    await H.until(lambda: world() is not None and widget(ue.NomadsMenuWidget) is not None, 60.0)
    await H.sleep(2.0)

    # --- T24: the menu ---
    found = texts(named(widget(ue.NomadsMenuWidget), "RootCanvas")) if widget(ue.NomadsMenuWidget) else []
    H.ok("menu_shows_title_and_buttons", all(t in found for t in ("NOMADS", "Start Journey", "Quit")), found)
    shot("flow_menu")
    await H.sleep(1.0)
    first_names = await new_journey("first")

    # --- T8 on a journey map ---
    b = pawn().get_view_bounds()
    H.ok("journey_bounds_are_the_map", b.is_valid and abs((b.max.x - b.min.x) - 12800) < 1 and abs((b.max.y - b.min.y) - 9600) < 1, str(b))
    pawn().set_actor_location(ue.Vector(b.max.x + 3000, b.max.y + 3000, pawn().get_actor_location().z), False, False)
    await H.sleep(2.0)
    b = pawn().get_view_bounds()
    worst = max(max(b.min.x - p.x, p.x - b.max.x, b.min.y - p.y, p.y - b.max.y, 0.0) for p in pawn().get_view_footprint())
    H.ok("journey_corner_view_inside", worst <= 2.0, worst)
    shot("flow_corner")
    await H.sleep(1.0)

    # --- Esc panel ---
    widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    await H.sleep(0.5)
    H.ok("esc_opens_and_pauses", shown(widget(ue.NomadsJourneyWidget), "EscapeScreen") and ue.GameplayStatics.is_game_paused(world()))
    before = pawn().get_actor_location()
    pawn().pan(ue.Vector2D(-1.0, -1.0), 0.2)
    H.ok("esc_locks_the_camera", (pawn().get_actor_location() - before).length() < 1.0)
    shot("flow_escape")
    await H.sleep(1.0)
    click(widget(ue.NomadsJourneyWidget), "ContinueButton")
    await H.sleep(0.5)
    H.ok("continue_closes_and_resumes", not shown(widget(ue.NomadsJourneyWidget), "EscapeScreen") and not ue.GameplayStatics.is_game_paused(world()))
    pawn().pan(ue.Vector2D(-1.0, -1.0), 0.2)
    H.ok("camera_free_again", (pawn().get_actor_location() - before).length() > 50.0)

    # --- T22: the world map ---
    widget(ue.NomadsWorldMapWidget).toggle_panel()
    await H.sleep(0.5)

    def cell_texts():
        grid = named(widget(ue.NomadsWorldMapWidget), "WorldMapGrid")
        cells = {grid.get_child_at(i).get_id(): " ".join(texts(grid.get_child_at(i))) for i in range(grid.get_children_count())}
        return [cells.get(i) for i in range(9)]

    here = journey().get_current_map()
    H.ok("starts_in_the_middle", (here.x, here.y) == (1, 1), [here.x, here.y])
    H.ok("nine_cells_only_here_is_named", cell_texts() == ["", "", "", "", "Here", "", "", "", ""], cell_texts())
    widget(ue.NomadsWorldMapWidget).choose_cell(0)
    await H.sleep(0.3)
    status = texts(named(widget(ue.NomadsWorldMapWidget), "WorldMapContent"))
    H.ok("far_map_refused_with_reason", journey().get_phase() == PHASE.ON_MAP and any("neighbour" in t and "Too far" in t for t in status), status)
    widget(ue.NomadsWorldMapWidget).choose_cell(7)  # north of the middle
    await H.sleep(0.6)
    status = texts(named(widget(ue.NomadsWorldMapWidget), "WorldMapContent"))
    H.ok("leaving_shows_count_and_cancel", phase_is(PHASE.PACKING, PHASE.WALKING) and any(re.search(r"(Packing|Walking to the edge) \d/6", t) for t in status)
         and shown(widget(ue.NomadsWorldMapWidget), "CancelTravelButton"), status)
    shot("flow_worldmap_leaving")
    await H.sleep(1.0)
    click(widget(ue.NomadsWorldMapWidget), "CancelTravelButton")
    await H.sleep(0.5)
    H.ok("cancel_stays", phase_is(PHASE.ON_MAP) and not shown(widget(ue.NomadsWorldMapWidget), "CancelTravelButton"))

    # The walk itself is lane A's and D's: give it 40 s of game time x8, note whether it got there, then jump
    # (CheatGoToMap) so the screens of this lane are tested either way.
    widget(ue.NomadsWorldMapWidget).choose_cell(7)
    ue.SystemLibrary.execute_console_command(world(), "slomo 8")
    walked = await H.until(lambda: phase_is(PHASE.CHANGING_MAP, PHASE.ON_MAP), 40.0, 0.05)
    ready = journey().get_ready_count()
    H.R["numbers"]["walked_by_itself"] = [walked, str(ready), str(journey().get_phase())]
    ue.SystemLibrary.execute_console_command(world(), "slomo 1")
    if not walked:
        journey().cancel_travel()
        H.ok("jump_to_north", journey().cheat_go_to_map(ue.IntPoint(2, 1)))
    seen_black = await H.until(lambda: phase_is(PHASE.CHANGING_MAP), 5.0, 0.02)
    await H.sleep(0.05)
    H.ok("black_screen_while_changing", seen_black and shown(widget(ue.NomadsJourneyWidget), "BlackScreen"), seen_black)
    arrived = await H.until(lambda: phase_is(PHASE.ON_MAP), 40.0)
    await H.sleep(1.0)
    now = journey().get_current_map()
    H.ok("arrived_north", arrived and (now.x, now.y) == (2, 1), [now.x, now.y])
    H.ok("black_screen_gone_tribe_on_screen", not shown(widget(ue.NomadsJourneyWidget), "BlackScreen") and on_screen(journey().get_arrival_point()))
    widget(ue.NomadsWorldMapWidget).toggle_panel()
    await H.sleep(0.5)
    cells = cell_texts()
    H.ok("old_map_visited_new_one_here", cells[4].startswith("Visited") and cells[7] == "Here", cells)
    shot("flow_worldmap_arrived")
    await H.sleep(1.0)
    widget(ue.NomadsWorldMapWidget).toggle_panel()

    # --- T7: memory lines in columns ---
    check_memory_lines()
    await H.sleep(1.5)

    def column_cells():
        hud = ue.GameplayStatics.get_player_controller(world(), 0).get_hud().get_hud_widget()
        return texts(named(hud, "InfoColumnsGrid"))

    cells = column_cells()
    good = len(cells) >= 3 and len(cells) % 3 == 0 and all(
        cells[i].endswith(":") and re.fullmatch(r"Count: \d+", cells[i + 1]) and re.fullmatch(r"Closest: \d+ m", cells[i + 2])
        for i in range(0, len(cells), 3))
    H.ok("memory_lines_are_three_columns", good, cells[:9])
    shot("flow_memories")
    await H.sleep(1.0)

    # --- T25: game over ---
    for u in nomads():
        H.ok("kill_" + str(u.get_nomad_number()), u.do_cheat(ue.NomadsCheat.KILL))
    del u
    await H.sleep(1.0)
    H.ok("over_but_screen_waits", phase_is(PHASE.OVER) and not shown(widget(ue.NomadsJourneyWidget), "GameOverScreen"))
    up = await H.until(lambda: shown(widget(ue.NomadsJourneyWidget), "GameOverScreen"), 6.0)
    H.ok("game_over_screen_shows", up)
    summary = "\n".join(texts(named(widget(ue.NomadsJourneyWidget), "GameOverScreen")))
    H.R["numbers"]["summary"] = summary
    H.ok("summary_days_and_maps", "Days survived: 0" in summary and "Maps visited: 2" in summary, summary)
    H.ok("summary_names_and_causes", all(n + ": Killed (cheat), day 1" in summary for n in first_names), summary)
    H.ok("world_map_button_hidden", not shown(widget(ue.NomadsWorldMapWidget), "WorldMapColumn"))
    widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    H.ok("no_esc_over_game_over", not widget(ue.NomadsJourneyWidget).is_escape_menu_open())
    shot("flow_gameover")
    await H.sleep(1.0)
    click_menu_button()
    back = await H.until(lambda: world() is not None and widget(ue.NomadsMenuWidget) is not None, 60.0)
    H.ok("main_menu_button_returns", back)
    await H.sleep(1.5)
    second_names = await new_journey("second")
    H.ok("second_tribe_is_new", second_names != first_names, second_names)


H.start(body, OUT + "verify_ms3_flow.json")
