# Independent test of MS3 lane B on the Gym: T6 panel (every button clicked), T7 memory lines, T8 camera + speed slider.
# bash run.sh qa_lane_b copy "QA lane B gym" 1500
import re
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
sys.path.insert(0, ROOT + "/Notes/ms3-hud-tests")
from ms2_common import *
import qa_cam as cam

OUT = ROOT + "/nomads_v1/Saved/QA/ms3-hud/"
USER_BUTTONS = ["kill", "collapse", "exhausted", "tired", "bored", "eat", "drink", "call", "help", "give", "take",
                "drop off", "rest", "walk loaded", "walk tired", "get up"]


def ctrl(): return GS.get_player_controller(C["w"], 0)
def hud(): return ctrl().get_hud().get_hud_widget()
def named(n): return H.widget_named(hud(), n)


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


def buttons():
    col = named("ActionButtons")
    found = {}
    for i in range(col.get_children_count()):
        c = col.get_child_at(i)
        if isinstance(c, ue.Button):
            found[" ".join(texts(c)).strip().lower()] = c
    return found


def note(): return str(named("ActionNoteText").get_text())


def press(name):
    named("ActionNoteText").set_text("")
    C["B"][name].on_clicked.broadcast()
    return note()


def select(*units):
    ctrl().clear_selection()
    for u in units:
        ctrl().select_unit(u, True)


def free(u):
    u.set_held_still(False)
    u.get_status().set_frozen(False)


async def scene(u):
    """Everyone calm and still, then only u is selected and free."""
    for x in C["U"]:
        if not x.is_dead() and x.is_collapsed():
            x.do_cheat(ue.NomadsCheat.GET_UP)
    await reset()
    select(u)
    free(u)


def snapshot():
    return [(x.is_dead(), x.is_collapsed(), x.is_exhausted(), x.is_tired(), x.get_carried_total(),
             x.get_survival().get_supply(RT.WATER), order(x)) for x in C["U"]]


async def t6():
    found = buttons()
    C["B"] = found
    H.ok("t6_panel_has_the_16_buttons", sorted(found) == sorted(USER_BUTTONS), list(found))
    H.ok("t6_panel_visible", named("CheatPanel").is_visible())
    if sorted(found) != sorted(USER_BUTTONS):
        return
    U = C["U"]
    u, other = U[0], U[1]

    await reset()
    ctrl().clear_selection()
    before = snapshot()
    notes = {n: press(n) for n in USER_BUTTONS}
    await H.sleep(1.0)
    H.ok("t6_none_selected_says_so", all(v == "Select a nomad first" for v in notes.values()), notes)
    H.ok("t6_none_selected_changes_nothing", snapshot() == before)

    await scene(u)
    n = press("tired")
    H.ok("t6_btn_tired", u.is_tired() and not u.is_exhausted() and not n, (n, u.is_tired()))
    H.ok("t6_btn_tired_only_the_selected", not other.is_tired())

    await scene(u)
    n = press("exhausted")
    H.ok("t6_btn_exhausted", u.is_exhausted() and not n, n)

    await scene(u)
    n = press("rest")
    ok = await until(lambda: state(u) == "Resting", 12)
    H.ok("t6_btn_rest", ok and not n, (n, state(u)))
    n = press("get up")
    ok = await until(lambda: state(u) != "Resting", 8)
    H.ok("t6_btn_get_up_from_rest", ok, (n, state(u)))

    await scene(u)
    n = press("bored")
    await H.sleep(0.5)
    said = str(u.get_task_text()) + " | " + " / ".join(str(x) for x in lines(u, 3))
    H.ok("t6_btn_bored", "bored" in said.lower() and not n, (n, said))

    for name, supply, need_type, effect in (("eat", RT.PLANTS, RT.PLANTS, SE.HUNGRY), ("drink", RT.WATER, RT.WATER, SE.THIRSTY)):
        await scene(u)
        n = press(name)
        high = need(u, need_type)
        ok = await until(lambda: need(u, need_type) < 40, 20)
        H.ok("t6_btn_" + name, high >= 70 and ok and not n, (n, high, need(u, need_type)))

    await scene(u)
    u.add_stamina(-u.get_max_stamina(), True)
    n = press("eat")
    H.ok("t6_btn_eat_exhausted_refused_with_note", "not possible" in n, n)

    await scene(u)
    put(other, near(pos(u), 200, 0))
    await H.sleep(0.3)
    # whoever is nearest gets it, which need not be `other`: count everyone else's supply
    others = lambda: sum(x.get_survival().get_supply_total() for x in U if x != u)
    had = others()
    n = press("give")
    ok = await until(lambda: others() > had, 8)
    H.ok("t6_btn_give", ok and not n, (n, had, others()))

    await scene(u)
    pile = patches()[0]
    pile.deposit(RT.WATER, 3)
    stored, had = pile.get_stored_amount(RT.WATER), u.get_survival().get_supply(RT.WATER)
    n = press("take")
    await H.sleep(1.0)
    H.ok("t6_btn_take", u.get_survival().get_supply(RT.WATER) == had + 1 and pile.get_stored_amount(RT.WATER) == stored - 1 and not n,
         (n, had, u.get_survival().get_supply(RT.WATER), stored, pile.get_stored_amount(RT.WATER)))

    await scene(u)
    total = sum(p.get_stored_amount(RT.WOOD) for p in patches())
    n = press("drop off")
    ok = await until(lambda: sum(p.get_stored_amount(RT.WOOD) for p in patches()) > total, 60)
    H.ok("t6_btn_drop_off", ok and u.get_carried_total() == 0 and not n, (n, u.get_carried_total(), lines(u, 3)))

    for name, check in (("walk loaded", lambda: u.get_carried_total() == u.get_carry_capacity()), ("walk tired", lambda: u.is_tired())):
        await scene(u)
        a = pos(u)
        n = press(name)
        ok = await until(lambda: d2(a, pos(u)) > 100, 10)
        H.ok("t6_btn_" + name.replace(" ", "_"), ok and check() and not n, (n, d2(a, pos(u)), check(), state(u)))

    for name in ("call", "help"):
        await scene(u)
        put(other, near(pos(u), 500, 0))
        await H.sleep(0.3)
        down = await collapse(other)
        n = press(name)
        acting = await until(lambda: stage(u) != "NONE" or not other.is_collapsed(), 8)
        saved = await until(lambda: not other.is_collapsed(), 90)
        H.ok("t6_btn_" + name, down and acting and saved and not n, (n, down, acting, saved, stage(u), lines(u, 3)))

    await scene(u)
    n = press("call")
    H.ok("t6_btn_call_nobody_down", not n and not u.is_dead(), (n, str(u.get_task_text())))
    await scene(u)
    n = press("help")
    H.ok("t6_btn_help_nobody_down_note", "not possible" in n, n)

    await scene(u)
    n = press("collapse")
    H.ok("t6_btn_collapse", u.is_collapsed() and not n, n)
    n = press("tired")
    H.ok("t6_btn_refused_while_collapsed", "not possible" in n, n)
    n = press("get up")
    H.ok("t6_btn_get_up", not u.is_collapsed() and not n, (n, u.is_collapsed()))

    await scene(u)
    for _ in range(15):
        press("drink"); press("walk loaded"); press("bored"); press("rest")
    await H.sleep(3.0)
    H.ok("t6_hammering_buttons_survives", not u.is_dead() and len(buttons()) == 16, (state(u), lines(u, 2)))


async def t7():
    await scene(C["U"][0])
    u = C["U"][0]
    areas = GS.get_all_actors_of_class(C["w"], ue.NomadsStatusArea)
    H.R["numbers"]["areas"] = [str(a.get_editor_property("effect")) for a in areas]
    burned = [a for a in areas if "BURNED" in str(a.get_editor_property("effect"))]
    if burned:
        at = pos(burned[0])
        put(u, ue.Vector(at.x + 350, at.y, pos(u).z + 20))
    await H.sleep(2.5)
    select(u)
    named("InfoTabMemories").on_clicked.broadcast()
    await H.sleep(1.0)

    def rows():
        grid = named("InfoColumnsGrid")
        table = {}
        for i in range(grid.get_children_count()):
            child = grid.get_child_at(i)
            slot = child.slot
            table.setdefault(slot.get_editor_property("row"), {})[slot.get_editor_property("column")] = str(child.get_text())
        return [[table[r].get(c) for c in range(3)] for r in sorted(table)]

    got = rows()
    H.R["numbers"]["memory_rows"] = got
    good = bool(got) and all(a and a.endswith(":") and b and re.fullmatch(r"Count: \d+", b) and c and re.fullmatch(r"Closest: \d+ m", c) for a, b, c in got)
    H.ok("t7_every_line_has_three_fields", good, got[:6])
    H.ok("t7_a_burned_area_exists_in_the_gym", bool(burned), H.R["numbers"]["areas"])
    mine = [r for r in got if r[0] == "Burned area:"]
    H.ok("t7_burned_area_line", bool(mine) and re.fullmatch(r"Count: [1-9]\d*", mine[0][1] or "") is not None, mine)
    if mine:
        metres = int(re.findall(r"\d+", mine[0][2])[0])
        H.ok("t7_closest_is_plausible", metres <= 5, (mine[0], metres))
    kinds = [r[0] for r in got]
    H.ok("t7_one_line_per_kind", len(kinds) == len(set(kinds)), kinds)
    old = [t for t in texts(named("InfoColumnsGrid").get_parent()) if re.search(r"\bleft\b", t)]
    H.ok("t7_no_old_wording", not old, old[:3])
    named("InfoTabKnowledge").on_clicked.broadcast()
    await H.sleep(0.6)
    H.ok("t7_no_stale_rows_on_other_tab", not rows(), rows()[:3])
    named("InfoTabMemories").on_clicked.broadcast()
    await H.sleep(0.6)
    H.ok("t7_rows_come_back", bool(rows()))
    ctrl().clear_selection()
    await H.sleep(0.6)
    H.ok("t7_nothing_selected_nothing_shown", not named("InfoPanel").is_visible(), named("InfoPanel").is_visible())


async def settle(pawn, t=1.5):
    await H.sleep(t)


async def speed():
    w, c = C["w"], ctrl()
    pawn = c.get_controlled_pawn()
    pc_cam = GS.get_player_camera_manager(w, 0)
    slider = named("CameraSpeedSlider")
    H.ok("t8_slider_exists_in_cheats", slider is not None and slider.is_visible())
    H.ok("t8_default_speed_07", abs(pawn.get_speed_scale() - 0.7) < 0.001 and abs(slider.get_value() - 0.7) < 0.01, (pawn.get_speed_scale(), slider.get_value()))
    got = {}
    for s in (1.0, 0.7):
        slider.on_value_changed.broadcast(s)
        await H.sleep(0.2)
        H.ok("t8_slider_sets_%d" % int(s * 100), abs(pawn.get_speed_scale() - s) < 0.001
             and ("%.2f" % s) in str(named("CameraSpeedText").get_text()), str(named("CameraSpeedText").get_text()))
        pawn.reset_rotation()
        pawn.zoom(100.0)
        pawn.focus_on_location(ue.Vector(0, 0, 0), 0.0)
        await H.sleep(1.0)
        m = {}
        a = pawn.get_actor_location(); pawn.pan(ue.Vector2D(1.0, 0.0), 0.05); m["pan"] = (pawn.get_actor_location() - a).length()
        await H.sleep(1.0)
        a = pc_cam.get_camera_rotation(); pawn.rotate(20.0, 10.0); await H.sleep(0.5)
        r = pc_cam.get_camera_rotation(); m["turn"] = abs(r.yaw - a.yaw); m["tilt"] = abs(r.pitch - a.pitch)
        arm = pawn.get_component_by_class(ue.SpringArmComponent)
        pawn.reset_rotation(); await H.sleep(1.5)
        a = arm.get_editor_property("target_arm_length"); pawn.zoom(-3.0); await H.sleep(2.5)
        m["zoom"] = abs(arm.get_editor_property("target_arm_length") - a)
        a = pawn.get_height_offset(); pawn.elevate(1.0, 0.2); m["rise"] = abs(pawn.get_height_offset() - a)
        pawn.elevate(-1.0, 0.2)
        pawn.zoom(100.0)
        pawn.focus_on_location(ue.Vector(0, 0, 0), 0.0); await H.sleep(1.0)
        a = pawn.get_actor_location()
        start = GS.get_real_time_seconds(w)
        pawn.focus_on_location(ue.Vector(a.x + 1500, a.y, 0), 1.0)
        last, t = a, start
        while GS.get_real_time_seconds(w) - start < 4.0:
            await H.sleep(0.001)
            now_at = pawn.get_actor_location()
            if (now_at - last).length() > 0.5:
                t = GS.get_real_time_seconds(w)
            last = now_at
        m["glide_seconds"] = t - start
        got[s] = m
    H.R["numbers"]["speed"] = got
    for k in ("pan", "turn", "tilt", "zoom", "rise"):
        ratio = got[0.7][k] / got[1.0][k] if got[1.0][k] else None
        H.ok("t8_%s_30_percent_slower" % k, ratio is not None and abs(ratio - 0.7) < 0.04, (ratio, got[1.0][k], got[0.7][k]))
    ratio = got[1.0]["glide_seconds"] / got[0.7]["glide_seconds"] if got[0.7]["glide_seconds"] else 0
    H.ok("t8_glide_30_percent_slower", 0.6 < ratio < 0.82, (ratio, got[1.0]["glide_seconds"], got[0.7]["glide_seconds"]))
    slider.on_value_changed.broadcast(0.7)


async def t8():
    w, c = C["w"], ctrl()
    pawn = c.get_controlled_pawn()
    c.set_editor_property("edge_pan_margin", 0.0)
    await speed()
    await cam.sweep("t8_gym", w, c, pawn, [800.0, 1500.0, 2500.0, 3100.0, 3600.0], [-1, 0, 1])
    await cam.in_motion("t8_gym_moving", w, c, pawn)
    await cam.tilt_and_focus("t8_gym", w, c, pawn)
    H.ok("t8_16x9_still_tilts_to_22", abs(H.R["numbers"]["t8_gym_flattest_shown_tilt"] + 22.0) < 0.2, H.R["numbers"]["t8_gym_flattest_shown_tilt"])


async def body():
    await fresh()
    C["sky"].set_hour(12.0)
    for part in (t6, t7, t8):
        try:
            await part()
        except Exception as e:
            import traceback
            H.R["errors"].append(part.__name__ + ": " + repr(e)[:200] + " | " + traceback.format_exc()[-600:])


H.start(body, OUT + "qa_lane_b.json")
