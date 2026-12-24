# MS2 T1 (settings), T7, T9 (portrait name), T10 (memories), T14 (moonlight), T18 (bars): what can be checked without looking at pictures.
# Run: bash run.sh verify_ms2_hud hud.json "MS2 T1 T7 T9 T10 T14 T18"    The pictures' side: measure_exposure.py + analyse.sh.
import math, re, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
import game_driver as D
import unreal as ue
ok, W = D.ok, ue.NomadsWeather
HUD = {}
SEP = " \u00b7 "


def wid(name):
    if name not in HUD:
        for sep in (".", ":"):
            o = ue.find_object(None, HUD["root"].get_path_name() + sep + "WidgetTree." + name)
            if o: HUD[name] = o
        if name not in HUD:
            for o in ue.ObjectIterator(ue.Widget):
                if o.get_name() == name and o.get_path_name().startswith(HUD["root"].get_path_name()): HUD[name] = o; break
    return HUD.get(name)


def txt(name): return str(wid(name).get_text())
def caption(name): return str(wid(name).get_child_at(0).get_text())
def click(name): wid(name).on_clicked.broadcast()
def units(): return sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_nomad_number())
def cvar(n): return ue.SystemLibrary.get_console_variable_int_value(n)
def near(a, b, t): return abs(a - b) <= t


async def t1_t7():
    tw = D.C["tw"]
    ok("t1_vsync_on_in_the_editor", cvar("r.VSyncEditor") == 1, cvar("r.VSyncEditor"))  # the game's own: vsync_in_game in measure_perf.py
    tsr = ue.SystemLibrary.get_console_variable_float_value("r.TSR.History.ScreenPercentage")
    ok("t1_quality_settings_in_use", tsr == 100 and cvar("r.Lumen.ScreenProbeGather.DownsampleFactor") == 32, [tsr, cvar("r.Lumen.ScreenProbeGather.DownsampleFactor")])
    want = {(0, W.CLEAR): 1.0, (12, W.CLEAR): 0.35, (12, W.RAIN): -0.05, (12, W.SNOW): 0.5, (12, W.STORM): -0.45, (12, W.SAND): 0.3, (0, W.RAIN): 1.0, (8, W.CLEAR): 0.0}
    got = {}
    for (h, w), ev in want.items():
        await D.state(h, w, 0.4)
        got["%s %s" % (h, w.name)] = (round(tw.get_held_ev100(), 2), ev)
    ok("t1_exposure_held_as_written_in_the_note", all(near(a, b, 0.05) for a, b in got.values()), got)
    pp = [c for c in tw.get_components_by_class(ue.PostProcessComponent) if "HeldExposure" in c.get_name()]
    s = pp[0].get_editor_property("settings")
    lo, hi = s.get_editor_property("auto_exposure_min_brightness"), s.get_editor_property("auto_exposure_max_brightness")
    ok("t1_lowest_is_highest_brightness", lo == hi and near(lo, tw.get_held_ev100(), 0.01), [lo, hi])
    lights = [l for a in D.GS.get_all_actors_of_class(D.C["w"], ue.Actor) if a.get_class().get_name().startswith("BP_Campfire_") for l in a.get_components_by_class(ue.PointLightComponent)]
    tw.set_editor_property("campfire_flicker", 0.0)
    seen = {}
    for h in (0, 4, 5.5, 8, 12):
        await D.state(h, W.CLEAR, 0.4)
        seen[h] = (tw.get_campfire_exposure_scale(), sum(l.get_editor_property("intensity") for l in lights), tw.get_held_ev100())
    full = seen[0][1]
    ok("t7_fires_are_full_at_night", bool(lights) and near(seen[0][0], 1, 0.001), [len(lights), full])
    # brightness on screen = light / 2^EV: as at night while dark, CampfireDayShare of it in daylight (04:00 is past the fade)
    share = tw.get_editor_property("campfire_day_share")
    screen = {h: round(i / full * 2 ** (1 - ev), 3) for h, (_, i, ev) in seen.items()}
    ok("t7_fires_give_the_day_share_in_daylight", all(near(v, 1 if h == 0 else share, 0.02) for h, v in screen.items()), [share, screen])
    tw.set_editor_property("campfire_flicker", 1.0)


async def t14():
    tw = D.C["tw"]
    await D.state(0, W.CLEAR, 0.4)
    sun = max((l for l in D.GS.get_all_actors_of_class(D.C["w"], ue.DirectionalLight)), key=lambda a: a.light_component.get_editor_property("intensity"))
    lux = lambda: sun.light_component.get_editor_property("intensity")
    # MS3 T9 (Charcoal): the moonlight is ON from the start (weaker: MoonStrength 0.15); the button turns it off (black night) and on again
    ok("t14_starts_with_moonlight_on_T9", tw.get_editor_property("moonlight") and lux() > 0 and caption("MoonlightButton").endswith("ON"), [lux(), caption("MoonlightButton")])
    ok("t14_moonlight_falls_steeply", near(sun.get_actor_rotation().pitch, tw.get_editor_property("moon_pitch"), 1), round(sun.get_actor_rotation().pitch, 1))
    dark = tw.is_dark()
    click("MoonlightButton"); await D.sleep(0.5)
    ok("t14_button_turns_it_off", lux() == 0 and caption("MoonlightButton").endswith("OFF"), [lux(), caption("MoonlightButton")])
    click("MoonlightButton"); await D.sleep(0.5)
    on = lux()
    ok("t14_button_turns_it_on", on > 0 and caption("MoonlightButton").endswith("ON"), [round(on, 3), caption("MoonlightButton")])
    ok("t14_night_stays_night_for_nomads", dark and tw.is_dark(), [dark, tw.is_dark()])
    await D.state(12, W.CLEAR, 0.4); a = lux()
    click("MoonlightButton"); await D.sleep(0.4)
    ok("t14_no_change_by_day", near(a, lux(), 0.001), [a, lux()])
    click("MoonlightButton"); await D.sleep(0.4)   # back on (the default)
    await D.state(0, W.CLEAR, 0.4)


async def t9():
    pc = D.C["pc"]
    D.reveal(True); await D.sleep(0.5)  # what is in the fog can't be selected
    want = {"Wood": "Tree", "Plants": "Grass", "Rock": "Rock", "Water": "Water"}
    done = {}
    for r in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource):
        if r.is_work_site(): continue
        kind = r.get_resource_type().name.capitalize()
        if kind in done: continue
        pc.clear_selection(); pc.select_environment_actor(r); await D.sleep(0.5)
        done[kind] = (txt("PortraitNameText"), txt("TaskText")) if wid("StatusPanel").get_visibility() != ue.SlateVisibility.COLLAPSED else "panel hidden"
    ok("t9_name_is_the_thing", len(done) == 4 and all(v == (want[k], "Resource: " + k) for k, v in done.items()), done)
    pc.clear_selection(); D.reveal(False); await D.sleep(0.3)


def lines():
    out = []
    box = wid("InfoLinesBox")
    for i in range(box.get_children_count()):
        c = box.get_child_at(i)
        if isinstance(c, ue.TextBlock) and c.get_visibility() != ue.SlateVisibility.COLLAPSED: out.append(str(c.get_text()).strip())
    return out


def grid_rows():
    """MS3 T7: the Memories tab rows, [[name, count, closest], ...] from InfoColumnsGrid."""
    grid, table = wid("InfoColumnsGrid"), {}
    for i in range(grid.get_children_count()):
        c = grid.get_child_at(i); sl = c.slot
        table.setdefault(sl.get_editor_property("row"), {})[sl.get_editor_property("column")] = str(c.get_text())
    return [[table[r].get(c) for c in range(3)] for r in sorted(table)]


def expected(u):
    kinds, p = {}, u.get_actor_location()
    for m in u.get_component_by_class(ue.NomadsMemoryComponent).get_memories():
        kinds.setdefault(str(m.name), []).append((m, p))
    return kinds


async def t10():
    pc = D.C["pc"]
    u = max(units(), key=lambda n: len(n.get_component_by_class(ue.NomadsMemoryComponent).get_memories()))
    pc.select_and_focus_unit(u); click("InfoTabMemories"); await D.sleep(0.6)
    kinds = expected(u)
    # MS3 T7: each memory is one row of three fields in InfoColumnsGrid: "Grass:" | "Count: 8" | "Closest: 7 m" (was one text line "Grass - 8 seen - nearest 7 m - 3 left")
    got = {r[0].rstrip(":"): r for r in grid_rows()}
    D.R["numbers"]["memory_lines"] = [" ".join(r) for r in got.values()]
    ok("t10_one_line_per_kind", sorted(got) == sorted(kinds), sorted(got))
    ok("t10_counts_match_the_memory", all(("Count: %d" % len(v)) == got.get(k, [None, None])[1] for k, v in kinds.items()), {k: len(v) for k, v in kinds.items()})
    ok("t10_every_row_has_count_and_closest_no_left_amount", all(re.fullmatch(r"Count: \d+", r[1] or "") and re.fullmatch(r"Closest: \d+ m", r[2] or "") for r in got.values()) and bool(got), [r for r in got.values()][:4])
    k = next((k for k in ("Tree", "Rock", "Grass") if k in got), None)
    dist = lambda: int(re.search(r"Closest: (\d+) m", [r[2] for r in grid_rows() if r[0] == k + ":"][0]).group(1))
    things = {"Tree": "WOOD", "Rock": "ROCK", "Grass": "PLANTS"}
    p = u.get_actor_location()
    mem = u.get_component_by_class(ue.NomadsMemoryComponent)
    real = lambda: min(math.hypot(r.get_actor_location().x - u.get_actor_location().x, r.get_actor_location().y - u.get_actor_location().y) / 100
                       for r in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource) if not r.is_work_site() and r.get_resource_type().name == things[k] and mem.remembers(r))
    a, ra = dist(), real()
    # hold the view range out of it: a short move, read at once
    u.set_actor_location(p + ue.Vector(900, 0, 0), False, True); await D.sleep(0.4)
    b, rb = dist(), real()
    u.set_actor_location(p, False, True)
    ok("t10_distance_is_right_and_follows_the_nomad", near(a, ra, 4) and near(b, rb, 4) and (a != b or near(ra, rb, 1)), [k, a, round(ra, 1), b, round(rb, 1)])


def bars_shown():
    """Names of the nomads whose name, task and bars show above them."""
    lib = getattr(ue, "WidgetLibrary", None) or ue.WidgetBlueprintLibrary
    out = set()
    for b in lib.get_all_widgets_of_class(D.C["w"], ue.NomadsBarsWidget, False):
        if b.get_visibility() == ue.SlateVisibility.COLLAPSED: continue
        col = ue.find_object(None, b.get_path_name() + ".WidgetTree.BarsColumn") or ue.find_object(None, b.get_path_name() + ":WidgetTree.BarsColumn")
        first = col.get_child_at(0) if col else None
        if isinstance(first, ue.TextBlock) and not str(first.get_text()).startswith("Stamina"): out.add(str(first.get_text()))
    return out


async def t18():
    pc, us = D.C["pc"], units()
    name = lambda u: str(u.get_nomad_name())
    a, b, c = us[0], us[1], us[2]
    for i, u in enumerate((a, b, c)): u.set_actor_location(D.camp() + ue.Vector(0, (i - 1) * 500, 100), False, True)  # apart, all in view
    for u in us: u.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 0.0); u.get_status().set_amount(ue.NomadsStatusEffect.HUNGRY, 0.0)
    await D.aim(a.get_actor_location(), 1500)
    pc.clear_selection()
    D.C["mouse"] = (0.8, 0.9); await D.sleep(0.4)
    ok("t18_none_when_nothing_is_wrong", not bars_shown(), sorted(bars_shown()))
    def at(u):
        s = pc.project_world_location_to_screen(u.get_actor_location(), True); s = s[-1] if isinstance(s, tuple) else s
        vx, vy = pc.get_viewport_size()
        return (s.x / vx, s.y / vy)
    D.C["mouse"] = at(b); await D.sleep(0.4)
    ok("t18_hovered_one_shows", bars_shown() == {name(b)}, [sorted(bars_shown()), name(b), at(b)])
    D.C["mouse"] = (0.8, 0.9); await D.sleep(0.4)
    ok("t18_gone_when_the_cursor_leaves", not bars_shown(), sorted(bars_shown()))
    pc.select_and_focus_unit(a); await D.sleep(1.0)
    ok("t18_selected_one_shows", bars_shown() == {name(a)}, [sorted(bars_shown()), name(a)])
    pc.clear_selection(); await D.sleep(0.3)
    c.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 85.0); await D.sleep(0.4)
    ok("t18_urgent_one_shows", bars_shown() == {name(c)}, [sorted(bars_shown()), name(c)])
    c.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 70.0); await D.sleep(0.4)
    ok("t18_not_urgent_below_80", not bars_shown(), sorted(bars_shown()))
    click("AllBarsButton"); await D.sleep(0.5)
    ok("t18_cheat_brings_all_back", {name(a), name(b), name(c)} <= bars_shown() and caption("AllBarsButton").endswith("ON"), [sorted(bars_shown()), caption("AllBarsButton")])
    click("AllBarsButton"); await D.sleep(0.5)
    ok("t18_cheat_off_again", not bars_shown() and caption("AllBarsButton").endswith("OFF"), sorted(bars_shown()))
    D.C["mouse"] = (0.5, 0.5)


async def body():
    lib = getattr(ue, "WidgetLibrary", None) or ue.WidgetBlueprintLibrary
    HUD["root"] = lib.get_all_widgets_of_class(D.C["w"], ue.NomadsHudWidget, True)[0]
    D.calm()
    for part in (t1_t7, t14, t9, t10, t18):
        try: await part()
        except Exception as e: D.R["errors"].append(part.__name__ + ": " + repr(e)[:300])

D.start(body, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/hud.json")
