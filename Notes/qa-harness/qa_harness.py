# qa_harness: shared driver for headless PIE test scripts (extracted from Notes/weather-panel-tests/verify_weather_panel.py).
# Usage in a test script (run with `-ExecCmds="py <script>"`, see Notes/unreal-mcp-lessons.md "Headless Editor tests"):
#   sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness"); import qa_harness as H
#   async def body(w): ...      # w = PIE world; use `await H.sleep(t)`, `await H.until(pred, timeout)`, H.ok(name, cond, detail)
#   H.start(body, "F:/.../result.json")        # last line of the script
# The driver advances the coroutine from a Slate tick (no top-level await), starts/stops PIE, writes the JSON receipt, quits the Editor.
# PIE only, nothing is saved. Real-time sleeps (like asyncio.sleep in the old Editor-tool scripts).
import json
import os
import re
import sys
import time
import traceback
import unreal as ue

LES = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
GS = ue.GameplayStatics
R = {"checks": {}, "numbers": {}, "errors": []}


class _Sleep:
    def __init__(self, t):
        self.t = t

    def __await__(self):
        yield self.t


async def sleep(t):
    await _Sleep(t)


async def until(pred, timeout, step=0.25):
    t = 0.0
    while t < timeout:
        if pred():
            return True
        await sleep(step)
        t += step
    return pred()


def ok(name, cond, detail=""):
    R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")


def tname(tag):
    """GameplayTag -> "A.B.C" ('' if empty). No tag library is exposed to Python: parse the text form."""
    try:
        m = re.search(r'TagName="([^"]*)"', tag.export_text())
        return m.group(1) if m else ""
    except Exception as e:
        return "?" + str(e)[:40]


def widget_named(hud, name):
    hp = hud.get_path_name()
    for sep in (".", ":"):
        try:
            o = ue.find_object(None, hp + sep + "WidgetTree." + name)
        except Exception:
            o = None
        if o:
            return o
    for o in ue.ObjectIterator(ue.Widget):
        p = o.get_path_name()
        if o.get_name() == name and p.startswith(hp):
            return o
    return None


def reveal_all(w, on=True):
    """Fog of war (on since 2026-12-23 05:42 UTC): hover, cursor clicks and screenshots need the whole map revealed. Returns True when it worked."""
    try:
        d = None
        try:
            d = ue.NomadsDiscovery.get(w)
        except Exception:
            pass
        if d is None:
            ds = ue.GameplayStatics.get_all_actors_of_class(w, ue.NomadsDiscovery)
            d = ds[0] if ds else None
        if d is None:
            R["errors"].append("reveal_all: no NomadsDiscovery in the world")
            return False
        d.set_reveal_all(bool(on))
        return True
    except Exception as e:
        R["errors"].append("reveal_all: " + repr(e)[:120])
        return False


def calm_boredom(w):
    """Boredom chances to 0 on every nomad (MS1 T6: a bored nomad drops its job and breaks exact-order checks). Not for the boredom tests."""
    for u in ue.GameplayStatics.get_all_actors_of_class(w, ue.NomadsUnit):
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            try:
                u.set_editor_property(k, 0.0)
            except Exception as e:
                R["errors"].append("calm_boredom " + k + ": " + repr(e)[:80])
                return


async def start_pie(settle=3.0, timeout=60.0, reveal=True, calm=False):
    """calm=True also sets the 4 boredom chances to 0. Starts PIE and (default) reveals the whole map. reveal=False, or env QA_FOG=1, keeps the fog: only for the fog's own test."""
    LES.editor_request_begin_play()
    t = 0.0
    while UES.get_game_world() is None and t < timeout:
        await sleep(0.5)
        t += 0.5
    w = UES.get_game_world()
    if w:
        await sleep(1.0)
        if reveal and os.environ.get("QA_FOG") != "1":
            reveal_all(w)
        await sleep(max(0.0, settle - 1.0))  # spawn + BeginPlay
        if calm:
            calm_boredom(w)
    return w


async def end_pie():
    LES.editor_request_end_play()
    for _ in range(40):
        if UES.get_game_world() is None:
            break
        await sleep(0.5)


async def _main(body, level):
    if UES.get_game_world():
        R["errors"].append("PIE already running: not touched")
        return
    if UES.get_editor_world().get_name() != level:
        R["errors"].append("open level is " + UES.get_editor_world().get_name() + ", expected " + level)
        return
    try:
        await body()
    except Exception as e:
        R["errors"].append("exception: " + repr(e)[:200] + " | " + traceback.format_exc()[-500:])
    finally:
        if UES.get_game_world():
            await end_pie()
    await sleep(1.0)
    passed = sum(1 for v in R["checks"].values() if v.startswith("PASS"))
    R["summary"] = str(passed) + "/" + str(len(R["checks"])) + " checks passed (PIE stopped)"


def start(body, result_path, level="Lvl_Gym"):
    """Register the tick driver. `body` is an async function taking no arguments (it calls start_pie itself)."""
    co = _main(body, level)
    wake = [time.time() + 5.0]  # let the Editor finish loading
    handle = [None]

    def finish():
        try:
            os.makedirs(os.path.dirname(result_path), exist_ok=True)
            open(result_path, "w").write(json.dumps(R, indent=1))
        finally:
            ue.unregister_slate_post_tick_callback(handle[0])
            ue.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")

    def tick(dt):
        if time.time() < wake[0]:
            return
        try:
            wake[0] = time.time() + float(co.send(None))
        except StopIteration:
            finish()
        except Exception as e:
            R["errors"].append("driver: " + repr(e)[:200])
            finish()

    handle[0] = ue.register_slate_post_tick_callback(tick)
