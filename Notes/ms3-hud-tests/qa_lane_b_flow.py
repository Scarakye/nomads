# Independent test of MS3 lane B on a real journey: T24, T25, T22 world map screen, Esc in each state, T8 on a generated map.
# bash run.sh qa_lane_b_flow copy "QA lane B flow" 1500
# Levels change inside this run: no variable may hold a game object across a change.
import json
import re
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms3-hud-tests")
import qa_harness as H
import unreal as ue
import qa_cam as cam

OUT = ROOT + "/nomads_v1/Saved/QA/ms3-hud/"
PHASE = ue.NomadsJourneyPhase
GS = ue.GameplayStatics
KILL = ue.NomadsCheat.KILL


def world(): return H.UES.get_game_world()
def journey():
    w = world()
    return ue.NomadsJourneySubsystem.get(w) if w else None
def phase_is(*p):
    j = journey()
    return bool(j) and j.get_phase() in p
def widget(cls):
    w = world()
    found = ue.WidgetLibrary.get_all_widgets_of_class(w, cls, False) if w else []
    return found[0] if found else None
def named(owner, name): return H.widget_named(owner, name) if owner else None
def jw(name): return named(widget(ue.NomadsJourneyWidget), name)
def wm(name): return named(widget(ue.NomadsWorldMapWidget), name)
def shown(o): return bool(o) and o.is_visible()
def press(o): o.on_clicked.broadcast()
def pc(): return GS.get_player_controller(world(), 0)
def pawn(): return pc().get_controlled_pawn()
def paused(): return GS.is_game_paused(world())
def clock(): return GS.get_all_actors_of_class(world(), ue.NomadsTimeWeather)[0]
def nomads(): return sorted(GS.get_all_actors_of_class(world(), ue.NomadsUnit), key=lambda u: u.get_nomad_number())
def alive(): return [u for u in nomads() if not u.is_dead()]


def texts(o, out=None):
    out = [] if out is None else out
    if isinstance(o, ue.TextBlock):
        out.append(str(o.get_text()))
    elif isinstance(o, ue.PanelWidget):
        for i in range(o.get_children_count()):
            texts(o.get_child_at(i), out)
    elif isinstance(o, ue.ContentWidget):
        texts(o.get_content(), out)
    return out


def cell(index):
    grid = wm("WorldMapGrid")
    for i in range(grid.get_children_count()):
        if grid.get_child_at(i).get_id() == index:
            return grid.get_child_at(i)


def status(): return [t for t in texts(wm("WorldMapContent")) if re.search(r"\d/\d|Too|neighbour|already|here", t, re.I)]
def summary(): return "\n".join(texts(jw("GameOverScreen")))


def calm():
    """Nobody does anything of its own: what is gathered and who dies is the test's doing only."""
    for u in alive():
        u.set_held_still(True)
        u.get_status().set_frozen(True)


def camera_moves():
    a = pawn().get_actor_location()
    pawn().pan(ue.Vector2D(0.3, 0.3), 0.1)
    moved = (pawn().get_actor_location() - a).length() > 5.0
    if moved:
        pawn().pan(ue.Vector2D(-0.3, -0.3), 0.1)
    return moved


def keep():
    open(OUT + "qa_lane_b_flow.partial.json", "w").write(json.dumps(H.R, indent=1))


async def menu_up():
    ok = await H.until(lambda: world() is not None and widget(ue.NomadsMenuWidget) is not None, 60.0)
    await H.sleep(1.5)
    return ok


async def start_journey(tag):
    press(named(widget(ue.NomadsMenuWidget), "StartJourneyButton"))
    ok = await H.until(lambda: phase_is(PHASE.ON_MAP) and len(nomads()) == 6, 60.0)
    await H.sleep(1.5)
    j = journey()
    st = j.get_stats()
    names = [str(u.get_nomad_name()) for u in nomads()]
    H.ok(tag + "_start_button_gives_6_living_nomads", ok and len(alive()) == 6 and len(set(names)) == 6, names)
    H.ok(tag + "_starts_clean", st.days == 0 and st.maps_visited == 1 and len(st.gathered) == 0 and not any(n.dead for n in st.nomads)
         and 11.5 < clock().get_editor_property("hour") < 13.5, [st.days, st.maps_visited, len(st.gathered), clock().get_editor_property("hour")])
    H.ok(tag + "_not_paused_no_overlay", not paused() and not shown(jw("EscapeScreen")) and not shown(jw("BlackScreen")) and not shown(jw("GameOverScreen"))
         and not shown(wm("WorldMapPanel")))
    H.ok(tag + "_camera_free", camera_moves())
    return names


async def body():
    H.LES.load_level("/Game/Maps/Lvl_Menu")
    H.LES.editor_request_begin_play()
    H.ok("t24_menu_shows", await menu_up())
    H.ok("t24_menu_has_start_and_quit", shown(named(widget(ue.NomadsMenuWidget), "StartJourneyButton")) and shown(named(widget(ue.NomadsMenuWidget), "QuitButton")))
    H.ok("t24_no_nomads_behind_menu", len(nomads()) == 0, len(nomads()))
    first = await start_journey("t24_first")
    calm()

    # --- T8 on a generated map ---
    pc().set_editor_property("edge_pan_margin", 0.0)
    await cam.sweep("t8_generated", world(), pc(), pawn(), [800.0, 2500.0, 3600.0], [-1, 0, 1])
    await cam.in_motion("t8_generated_moving", world(), pc(), pawn())
    keep()

    # --- T22: the screen, by its own buttons ---
    press(wm("WorldMapButton"))
    await H.sleep(0.5)
    H.ok("t22_button_opens_panel", shown(wm("WorldMapPanel")))
    cells = [" ".join(texts(cell(i))) for i in range(9)]
    H.ok("t22_unvisited_maps_show_nothing", cells == ["", "", "", "", "Here", "", "", "", ""], cells)
    for i, label in ((4, "current"), (0, "diagonal")):
        press(cell(i))
        await H.sleep(0.4)
        H.ok("t22_click_%s_cell_does_not_leave" % label, phase_is(PHASE.ON_MAP), status())
    press(cell(7))
    await H.sleep(0.6)
    H.ok("t22_click_neighbour_starts_leaving", phase_is(PHASE.PACKING, PHASE.WALKING) and any("/6" in t for t in status()), status())
    press(cell(5))
    await H.sleep(0.4)
    H.ok("t22_second_pick_while_leaving_no_crash", phase_is(PHASE.PACKING, PHASE.WALKING), [status(), str(journey().get_travel_target())])

    # Esc while the tribe is leaving
    widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    await H.sleep(0.5)
    H.ok("esc_while_leaving_opens_and_pauses", shown(jw("EscapeScreen")) and paused())
    H.ok("esc_while_leaving_locks_camera", not camera_moves())
    press(jw("ContinueButton"))
    await H.sleep(0.5)
    H.ok("esc_continue_keeps_the_journey_going", not paused() and phase_is(PHASE.PACKING, PHASE.WALKING))

    alive()[5].do_cheat(KILL)
    await H.sleep(0.8)
    H.ok("t22_count_after_a_death", any("/5" in t for t in status()) or not phase_is(PHASE.PACKING, PHASE.WALKING), status())
    if shown(wm("CancelTravelButton")):
        press(wm("CancelTravelButton"))
    await H.sleep(0.6)
    H.ok("t22_cancel_button_stays", phase_is(PHASE.ON_MAP), str(journey().get_phase()))
    for _ in range(5):
        press(wm("WorldMapButton"))
    await H.sleep(0.4)
    H.ok("t22_panel_toggles_repeatedly", not shown(wm("WorldMapPanel")))

    # --- numbers for the summary: gather something ---
    calm()
    u = alive()[0]
    u.set_held_still(False)
    u.set_editor_property("gather_seconds_per_unit", 2.0)
    wood = [r for r in GS.get_all_actors_of_class(world(), ue.NomadsResource)
            if r.get_resource_type() == ue.NomadsResourceType.WOOD and not r.is_work_site()]
    here = u.get_actor_location()
    wood.sort(key=lambda r: (r.get_actor_location() - here).length())
    pc().select_unit(u, False)
    pc().issue_gather_order(wood[0])
    await H.until(lambda: u.get_carried_total() >= 2, 60.0)
    calm()
    u.clear_gather_target()
    await H.sleep(1.0)
    st = journey().get_stats()
    gathered = {str(k).split(".")[-1].split(":")[0]: v for k, v in st.gathered.items()}
    carried = u.get_carried_total()
    H.R["numbers"]["gathered"] = [gathered, carried]
    H.ok("t25_something_was_gathered", sum(gathered.values()) > 0, gathered)
    H.ok("t25_gathered_counts_the_units", sum(gathered.values()) == carried, (gathered, carried))

    # --- two days later, over there and back ---
    clock().skip_days(2.2)
    await H.sleep(1.0)
    del u, wood
    widget(ue.NomadsWorldMapWidget).toggle_panel()
    H.ok("go_north", journey().cheat_go_to_map(ue.IntPoint(2, 1)))
    black = await H.until(lambda: phase_is(PHASE.CHANGING_MAP), 8.0, 0.001)
    await H.sleep(0.05)  # the screen follows the phase on the widget's next tick
    H.ok("black_screen_up_during_change", black and phase_is(PHASE.CHANGING_MAP) and shown(jw("BlackScreen")), black)
    if black:
        vis = jw("BlackScreen").get_visibility()
        H.ok("black_screen_takes_clicks", vis == ue.SlateVisibility.VISIBLE, str(vis))
        widget(ue.NomadsJourneyWidget).toggle_escape_menu()
        H.ok("esc_refused_on_black_screen", not widget(ue.NomadsJourneyWidget).is_escape_menu_open())
        H.ok("world_map_hidden_on_black_screen", not shown(wm("WorldMapColumn")))
    H.ok("arrived_north", await H.until(lambda: phase_is(PHASE.ON_MAP), 40.0))
    await H.sleep(1.5)
    calm()
    H.ok("panel_closed_on_arrival", not shown(wm("WorldMapPanel")))
    H.ok("go_back", journey().cheat_go_to_map(ue.IntPoint(1, 1)))
    await H.sleep(0.5)
    await H.until(lambda: phase_is(PHASE.ON_MAP), 40.0)
    await H.sleep(1.5)
    calm()
    H.ok("t25_maps_visited_not_counted_twice", journey().get_stats().maps_visited == 2, journey().get_stats().maps_visited)

    # --- one death of a real cause, then the rest ---
    victim = alive()[0]
    victim_name = str(victim.get_nomad_name())
    victim.get_status().set_frozen(False)
    victim.do_cheat(ue.NomadsCheat.COLLAPSE)
    ue.SystemLibrary.execute_console_command(world(), "slomo 20")
    died = await H.until(lambda: victim.is_dead(), 90.0, 0.2)
    ue.SystemLibrary.execute_console_command(world(), "slomo 1")
    H.ok("a_collapsed_nomad_dies_by_itself", died)
    del victim
    for x in alive():
        x.do_cheat(KILL)
    del x
    await H.sleep(0.8)
    H.ok("t25_screen_waits_a_moment", phase_is(PHASE.OVER) and not shown(jw("GameOverScreen")))
    H.ok("t25_screen_shows", await H.until(lambda: shown(jw("GameOverScreen")), 8.0))
    text = summary()
    H.R["numbers"]["summary_1"] = text
    H.ok("t25_days_survived", "Days survived: 2" in text, text)
    H.ok("t25_maps_visited", "Maps visited: 2" in text, text)
    H.ok("t25_gathered_shown", re.search(r"Gathered: Wood %d\b" % carried, text) is not None, text)
    H.ok("t25_each_nomad_once", all(text.count(n + ": ") == 1 for n in first), (first, text))
    natural = re.search(re.escape(victim_name) + r": (.+), day (\d+)", text)
    H.ok("t25_real_cause_and_day", bool(natural) and "cheat" not in natural.group(1) and natural.group(2) == "3", natural.group(0) if natural else text)
    H.ok("t25_game_over_blocks_camera", not camera_moves())
    H.ok("t25_no_world_map_button", not shown(wm("WorldMapColumn")))
    widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    H.ok("esc_refused_on_game_over", not widget(ue.NomadsJourneyWidget).is_escape_menu_open())
    H.ok("t25_screen_takes_clicks", jw("GameOverScreen").get_visibility() == ue.SlateVisibility.VISIBLE)
    ue.SystemLibrary.execute_console_command(world(), 'shot showui filename="%sqa_gameover.png"' % OUT)
    await H.sleep(1.5)
    keep()

    # --- back to the menu, a clean second journey ---
    press(jw("GameOverMenuButton"))
    H.ok("t25_button_returns_to_menu", await menu_up())
    H.ok("menu_has_nothing_of_the_old_journey", len(nomads()) == 0 and widget(ue.NomadsJourneyWidget) is None and widget(ue.NomadsWorldMapWidget) is None and not paused())
    second = await start_journey("t25_second")
    H.ok("t25_second_tribe_is_new", second != first, (first, second))
    press(wm("WorldMapButton"))
    await H.sleep(0.5)
    cells = [" ".join(texts(cell(i))) for i in range(9)]
    H.ok("t25_second_world_map_is_clean", cells == ["", "", "", "", "Here", "", "", "", ""], cells)
    for x in alive():
        x.do_cheat(KILL)
    del x
    await H.until(lambda: shown(jw("GameOverScreen")), 10.0)
    text = summary()
    H.ok("t25_second_summary_is_only_its_own", "Days survived: 0" in text and "Maps visited: 1" in text and "Gathered: nothing" in text
         and all(n + ": Killed (cheat), day 1" in text for n in second) and not any(n + ":" in text for n in first if n not in second), text)
    press(jw("GameOverMenuButton"))
    await menu_up()

    # --- Esc on a map: Main menu, then a journey again ---
    await start_journey("third")
    for i in range(6):
        widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    H.ok("esc_toggles_repeatedly_ends_closed", not shown(jw("EscapeScreen")) and not paused())
    widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    await H.sleep(0.4)
    H.ok("esc_panel_has_continue_menu_quit", all(shown(jw(n)) for n in ("ContinueButton", "EscapeMenuButton", "EscapeQuitButton")))
    press(jw("EscapeMenuButton"))
    H.ok("esc_main_menu_goes_to_menu", await menu_up())
    await start_journey("after_esc_menu")
    keep()

    # --- Quit: in this Editor it ends play, in the game it closes the program ---
    widget(ue.NomadsJourneyWidget).toggle_escape_menu()
    await H.sleep(0.4)
    press(jw("EscapeQuitButton"))
    H.ok("quit_from_esc_panel", await H.until(lambda: world() is None, 30.0))
    await H.sleep(2.0)
    H.LES.editor_request_begin_play()
    await menu_up()
    press(named(widget(ue.NomadsMenuWidget), "QuitButton"))
    H.ok("t24_quit_from_menu", await H.until(lambda: world() is None, 30.0))


H.start(body, OUT + "qa_lane_b_flow.json")
