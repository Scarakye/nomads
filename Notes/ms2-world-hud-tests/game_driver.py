# Driver for the MS2 screen tests. The same script runs in two ways (run.sh picks one):
#  - headless Editor (normal): starts play in the Editor, view about 1093x624, exits cleanly.
#  - the game itself, -game, real 1920x1080: only for GPU times. Python has no Editor subsystems there.
# Never end the process from here (threads, os._exit): that left game processes stuck until a restart (2026-12-23). run_game.ps1 is the watchdog.
# body() is an async function; `await sleep(t)`, `await until(pred, t)`.
import json, os, time, traceback
import unreal as ue

GS = ue.GameplayStatics
R = {"checks": {}, "numbers": {}, "errors": []}
C = {"w": None, "pc": None, "pawn": None, "tw": None, "cam": None, "arm": None, "mouse": (0.5, 0.5)}  # mouse: share of the view



class _Sleep:
    def __init__(self, t): self.t = t
    def __await__(self): yield self.t


async def sleep(t): await _Sleep(t)


async def until(pred, timeout, step=0.1):
    end = time.time() + timeout
    while time.time() < end:
        if pred(): return True
        await _Sleep(step)
    return bool(pred())


def ok(name, cond, detail=""):
    R["checks"][name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")


def cmd(text): ue.SystemLibrary.execute_console_command(C["w"], text, C["pc"])


def _editor():
    try: return ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    except Exception: return None


def _find():
    for p in ue.ObjectIterator(ue.NomadsCameraPawn):
        if "Default__" in p.get_name() or not p.get_controller(): continue
        w = p.get_world()
        tws = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather) if w else []
        if tws:
            C.update(w=w, pawn=p, pc=p.get_controller(), tw=tws[0], cam=p.get_components_by_class(ue.CameraComponent)[0],
                     arm=p.get_components_by_class(ue.SpringArmComponent)[0])
            return True
    return False


def camp():
    """The middle of the nomads: a view with things in it."""
    p = [u.get_actor_location() for u in GS.get_all_actors_of_class(C["w"], ue.NomadsUnit)]
    return ue.Vector(sum(q.x for q in p) / len(p), sum(q.y for q in p) / len(p), 0)


def calm():
    for u in GS.get_all_actors_of_class(C["w"], ue.NomadsUnit):
        u.get_status().set_frozen(True)
        u.set_held_still(True)


def reveal(on=True):
    for d in GS.get_all_actors_of_class(C["w"], ue.NomadsDiscovery): d.set_reveal_all(on)


async def state(hour, weather=ue.NomadsWeather.CLEAR, settle=0.5):
    C["tw"].set_editor_property("hold_clock", True)
    C["tw"].set_hour(hour)
    C["tw"].set_weather_instant(weather, 1.0)
    await sleep(settle)


async def aim(point, arm):
    """Look at a point from an exact distance (zoom() eases, so write the arm too)."""
    C["pawn"].focus_on_location(point, 0.0)
    C["pawn"].zoom((C["arm"].get_editor_property("target_arm_length") - arm) / 300.0)
    await until(lambda: abs(C["arm"].get_editor_property("target_arm_length") - arm) < 15, 4.0)
    a = C["pawn"].get_actor_location()
    await sleep(0.3)
    if a.distance(C["pawn"].get_actor_location()) > 5: R["errors"].append("camera drifts: pictures and times are not of the right place")


async def shot(path, w=960, h=540):
    if os.path.exists(path): os.remove(path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    cmd('HighResShot %dx%d filename="%s"' % (w, h, path))
    if not await until(lambda: os.path.exists(path) and os.path.getsize(path) > 0, 15.0):
        R["errors"].append("no shot " + path)
    await sleep(0.15)


def start(body, result):
    async def main():
        les = _editor()
        R["numbers"]["run_in"] = "Editor" if les else "game"
        try:
            if les: les.editor_request_begin_play()
            if not await until(_find, 120.0, 0.5):
                R["errors"].append("no camera pawn or time/weather actor"); return
            await sleep(4.0)
            await body()
        except Exception as e: R["errors"].append(repr(e)[:300] + " | " + traceback.format_exc()[-700:])
        done[0] = True  # the play world goes away now: hands off the mouse
        if les:
            les.editor_request_end_play()
            await sleep(3.0)
    co, wake, h, done = main(), [time.time() + 2.0], [None], [False]

    def tick(dt):
        if C["pc"] and not done[0]:  # the mouse sits in a corner here, and the screen edge would pan the camera away
            vx, vy = C["pc"].get_viewport_size()
            C["pc"].set_mouse_location(int(C["mouse"][0] * vx), int(C["mouse"][1] * vy))
        if time.time() < wake[0]: return
        try: wake[0] = time.time() + float(co.send(None))
        except Exception as e:
            if not isinstance(e, StopIteration): R["errors"].append("driver: " + repr(e)[:300])
            os.makedirs(os.path.dirname(result), exist_ok=True)
            open(result, "w").write(json.dumps(R, indent=1))
            ue.unregister_slate_post_tick_callback(h[0])
            if _editor(): ue.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
            else: ue.SystemLibrary.quit_game(C["w"], C["pc"], ue.QuitPreference.QUIT, False)
    h[0] = ue.register_slate_post_tick_callback(tick)
