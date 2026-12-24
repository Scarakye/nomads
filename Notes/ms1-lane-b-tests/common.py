# Shared helpers for the MS1 lane B tests (HUD lookups, clicks, text reads). QA, 2026-12-23.
# Used by verify_lane_b.py and Notes/timescale-tests/verify_timescale_headless.py. Headless: see Notes/qa-harness/qa_harness.py.
import math
import re
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = ue.GameplayStatics
ok = H.ok


class Ctx:
    w = None
    hud = None
    tw = None
    ctrl = None


C = Ctx()


def near(a, b, rel=0.02):
    return a is not None and abs(a - b) <= rel * max(abs(b), 1e-6)


def visible(widget):
    return widget is not None and widget.get_visibility() != ue.SlateVisibility.COLLAPSED


def wid(name):
    return H.widget_named(C.hud, name)


def caption(btn):
    try:
        return str(btn.get_child_at(0).get_text())
    except Exception as e:
        return "?" + str(e)[:40]


def txt(name):
    w = wid(name)
    try:
        return str(w.get_text()) if w else None
    except Exception as e:
        return "?" + str(e)[:40]


def click(name_or_widget):
    b = wid(name_or_widget) if isinstance(name_or_widget, str) else name_or_widget
    b.on_clicked.broadcast()


def enabled(btn):
    try:
        return bool(btn.get_editor_property("is_enabled"))
    except Exception:
        return bool(btn.get_is_enabled())


def bg(btn):
    c = btn.get_editor_property("background_color")
    return (round(c.r, 3), round(c.g, 3), round(c.b, 3))


def prop(a, name):
    try:
        return a.get_editor_property(name)
    except Exception:
        return a.get_editor_property("b_" + name)


def dil():
    return GS.get_global_time_dilation(C.w)


def xy(a, b):
    return math.hypot(a.x - b.x, a.y - b.y)


def units():
    return sorted(GS.get_all_actors_of_class(C.w, ue.NomadsUnit), key=lambda u: u.get_name())


def hour():
    return float(prop(C.tw, "hour"))


def info_lines():
    """Visible text lines of the info panel (the open tab)."""
    box = wid("InfoLinesBox")
    out = []
    for i in range(box.get_children_count() if box else 0):
        c = box.get_child_at(i)
        if visible(c):
            try:
                out.append(str(c.get_text()).strip())
            except Exception:
                pass
    # MS3 T7: the Memories tab shows rows of three fields in InfoColumnsGrid ("Grass:" | "Count: 8" | "Closest: 7 m"): one line per row
    grid = wid("InfoColumnsGrid")
    if grid and visible(grid):
        table = {}
        for i in range(grid.get_children_count()):
            c = grid.get_child_at(i)
            try:
                sl = c.slot
                table.setdefault(sl.get_editor_property("row"), {})[sl.get_editor_property("column")] = str(c.get_text()).strip()
            except Exception:
                pass
        for r in sorted(table):
            out.append(" ".join(table[r][k] for k in sorted(table[r])))
    return [t for t in out if t]


async def setup(w):
    """Find the HUD, the time/weather actor and the controller. Returns an error string or ''."""
    C.w = w
    lib = getattr(ue, "WidgetLibrary", None) or ue.WidgetBlueprintLibrary
    huds = lib.get_all_widgets_of_class(w, ue.NomadsHudWidget, True)
    if len(huds) != 1:
        return "expected 1 HUD widget, found " + str(len(huds))
    C.hud = huds[0]
    tws = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)
    C.tw = tws[0] if tws else None
    C.ctrl = GS.get_player_controller(w, 0)
    return "" if (C.tw and C.ctrl) else "no time/weather actor or no controller"


def calm(active=()):
    """Freeze every nomad's status and hold all but `active` still, so wanderers can't change what a check reads."""
    for u in units():
        u.get_status().set_frozen(True)
        u.set_held_still(u not in active)
