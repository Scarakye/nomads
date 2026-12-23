# MS2 T5, the list part (lane B). HEADLESS: run_headless.ps1, editor.lock held. PIE only, saves nothing.
# User: "Keep the nomad's name in the list but show their task as Dead". Done when: the name stays with "Dead", greyed, at the bottom; a click pans to the body.
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms1-lane-b-tests")
import common as K
import qa_harness as H
import unreal as ue
C, ok = K.C, H.ok


def rows():
    box = K.wid("NomadListBox")
    return [box.get_child_at(i) for i in range(box.get_children_count())]


def part(row, name): return ue.find_object(None, row.get_path_name() + ".WidgetTree." + name) or ue.find_object(None, row.get_path_name() + ":WidgetTree." + name)
def text(row): return str(part(row, "NameText").get_text())


def rgb(row):
    c = part(row, "NameText").get_editor_property("color_and_opacity").get_editor_property("specified_color")
    return tuple(round(v, 2) for v in (c.r, c.g, c.b))


async def kill(u):
    u.get_survival().set_editor_property("collapse_seconds_to_death", 2.0)
    u.get_status().set_frozen(False)
    u.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 100.0)
    return await H.until(u.is_dead, 30.0)


async def body():
    w = await H.start_pie(4.0, calm=True)
    err = await K.setup(w)
    if err: ok("setup", False, err); return
    K.calm()
    us = sorted(K.units(), key=lambda u: u.get_nomad_number())
    names = [str(u.get_nomad_name()) for u in us]
    before = [text(r) for r in rows()]
    ok("t5_all_alive_in_number_order", before == names, before)
    first, last = us[0], us[-1]
    C.ctrl.select_and_focus_unit(us[1])
    ok("t5_first_nomad_died", await kill(first))
    await H.sleep(0.5)
    t = [text(r) for r in rows()]
    ok("t5_name_stays_with_task_dead", len(t) == len(names) and names[0] in t[-1] and "Dead" in t[-1], t[-1])
    ok("t5_dead_one_is_at_the_bottom_others_keep_order", t[:-1] == names[1:], t)
    ok("t5_dead_row_is_greyed", rgb(rows()[-1]) != rgb(rows()[0]) and max(rgb(rows()[-1])) < 0.6, [rgb(rows()[-1]), rgb(rows()[0])])
    pawn = C.ctrl.get_controlled_pawn()
    pawn.focus_on_location(first.get_actor_location() + ue.Vector(3000, 3000, 0), 0.0)
    await H.sleep(0.3)
    far = K.xy(pawn.get_actor_location(), first.get_actor_location())
    K.click(part(rows()[-1], "RowButton"))
    await H.sleep(1.2)
    s = C.ctrl.project_world_location_to_screen(first.get_actor_location()); s = s[-1] if isinstance(s, tuple) else s
    vx, vy = C.ctrl.get_viewport_size()
    ok("t5_click_pans_to_the_body", far > 2000 and abs(s.x - vx / 2) < 0.05 * vx and abs(s.y - vy / 2) < 0.05 * vy, [round(far), round(s.x), round(s.y), vx, vy])
    sel = list(C.ctrl.get_selected_units())
    ok("t5_click_on_dead_keeps_the_selection", sel == [us[1]], [str(u.get_nomad_name()) for u in sel])
    ok("t5_last_nomad_died", await kill(last))  # its place doesn't change: the row must still turn grey
    await H.sleep(0.5)
    t = [text(r) for r in rows()]
    ok("t5_two_dead_both_at_the_bottom", all("Dead" in x for x in t[-2:]) and not any("Dead" in x for x in t[:-2]), t[-3:])
    ok("t5_living_name_still_selects", (K.click(part(rows()[0], "RowButton")), list(C.ctrl.get_selected_units()) == [us[1]])[1])


H.start(body, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/t5_list.json")
