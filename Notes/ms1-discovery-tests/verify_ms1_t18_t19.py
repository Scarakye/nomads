# MS1 T18 discovery/fog and T19 memory (built by discovery-1), tested by hud-world-1. Written 2026-12-23.
# Needs /Game/Nomads/Discovery/M_FogOfWar (Content/Python/NomadsDiscovery/setup_fog.py). Play mode only, saves nothing.
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script <this> -Result <json> -Log <log>
# Parts: env QA_CASE=fog,memory,tab,other,fps (default all). Result: nomads_v1/Saved/QA/ms1-discovery/result.json + pictures.
import math
import os
import struct
import sys
import traceback
import zlib
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms1-lane-b-tests")
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import common as K
import unreal as ue

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-discovery/"
GS = ue.GameplayStatics
ok = H.ok
N = H.R["numbers"]
W = {}


# ------------------------------------------------------------------ helpers
def actors(cls):
    return list(GS.get_all_actors_of_class(W["w"], cls))


def v(x, y, z=0.0):
    return ue.Vector(x, y, z)


def d2(a, b):
    return math.hypot(a.x - b.x, a.y - b.y)


def surface(x, y, top=60.0):
    """Ground-level floor on the navmesh under (x, y), or None. Traced from just above the ground (under area boxes and roofs)."""
    h = ue.SystemLibrary.line_trace_single(W["w"], v(x, y, top), v(x, y, -600), ue.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                           False, [], ue.DrawDebugTrace.NONE, True)
    if h is None:
        return None
    z = h.to_tuple()[5].z
    return ue.NavigationSystemV1.project_point_to_navigation(W["w"], v(x, y, z), None, None, v(60, 60, 150))


def stand(u, p):
    u.teleport(v(p.x, p.y, p.z + 95.0), u.get_actor_rotation())


async def look():
    """Long enough for the fog to take a few looks (0.1 s) and finish its 0.4 s fade."""
    await H.sleep(0.9)


def fog():
    return W["fog"]


def seen(p):
    return fog().is_seen_now(p)


def can_see(a):
    return ue.NomadsDiscovery.can_see_actor(W["w"], a)


def can_see_p(p):
    return ue.NomadsDiscovery.can_see_point(W["w"], p)


def mem(u):
    return u.get_memory()


def rock_entries(u, r):
    """This nomad's memory lines that sit on resource r."""
    p = r.get_actor_location()
    return [m for m in mem(u).get_memories() if math.hypot(m.location.x - p.x, m.location.y - p.y) < 150]


def log_lines(u):
    return [str(l) for l in u.get_activity_log().get_lines()]


def remembers_lines(u):
    return [l for l in log_lines(u) if "Remembers" in l]


async def aim(point, arm=2500.0):
    pawn = W["pc"].get_controlled_pawn()
    pawn.focus_on_location(point, 0.05)
    await H.sleep(0.5)
    sa = pawn.get_components_by_class(ue.SpringArmComponent)[0]
    for _ in range(3):
        cur = sa.get_editor_property("target_arm_length")
        if abs(cur - arm) < 200:
            break
        pawn.zoom((cur - arm) / 300.0)  # positive steps = closer (checked in the T15-T17 run)
        await H.sleep(0.9)
    await H.sleep(0.8)


async def shot(name):
    path = OUT + name + ".png"
    if os.path.exists(path):
        os.remove(path)
    ue.SystemLibrary.execute_console_command(W["w"], 'HighResShot 1920x1080 filename="%s"' % path, W["pc"])
    await H.until(lambda: os.path.exists(path), 20.0)
    await H.sleep(0.8)
    return path if os.path.exists(path) else None


def load_png(path):
    d = open(path, "rb").read()
    i, idat = 8, b""
    while i < len(d):
        n = struct.unpack(">I", d[i:i + 4])[0]
        t, c = d[i + 4:i + 8], d[i + 8:i + 8 + n]
        i += 12 + n
        if t == b"IHDR":
            w, h, depth, kind = struct.unpack(">IIBB", c[:10])
        if t == b"IDAT":
            idat += c
    bpp = {2: 3, 6: 4}[kind] * (depth // 8)
    raw, stride, rows, prev = zlib.decompress(idat), w * bpp, [], bytearray(w * bpp)
    for y in range(h):
        f = raw[y * (stride + 1)]
        r = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a = r[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1:
                r[x] = (r[x] + a) & 255
            elif f == 2:
                r[x] = (r[x] + b) & 255
            elif f == 3:
                r[x] = (r[x] + (a + b) // 2) & 255
            elif f == 4:
                q = a + b - c
                pa, pb, pc = abs(q - a), abs(q - b), abs(q - c)
                r[x] = (r[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(r)
        prev = r
    return w, h, bpp, rows


def screen_of(p):
    s = W["pc"].project_world_location_to_screen(p)
    if isinstance(s, tuple):
        s = s[-1]
    return s


async def brightness(name, points):
    """Mean brightness (0-255) of the ground at each world point, from a screenshot. None = off screen / no picture."""
    path = await shot(name)
    if not path:
        return [None] * len(points)
    w, h, bpp, rows = load_png(path)
    vx, vy = W["pc"].get_viewport_size()
    out = []
    for p in points:
        s = screen_of(p)
        if s is None:
            out.append(None)
            continue
        x, y = int(s.x * w / vx), int(s.y * h / vy)
        if not (6 <= x < w - 6 and 6 <= y < h - 6):
            out.append(None)
            continue
        px = [rows[yy][xx * bpp + k] for yy in range(y - 5, y + 6) for xx in range(x - 5, x + 6) for k in range(3)]
        out.append(round(sum(px) / len(px), 1))
    return out


async def hover(actor):
    """Put the real mouse cursor on the actor and return what the game says is hovered."""
    p = actor.get_actor_location()
    await aim(p)
    s = screen_of(p)
    if s is None:
        return "off screen"
    W["pc"].set_mouse_location(int(s.x), int(s.y))
    await H.sleep(0.5)
    N.setdefault("mouse", []).append([int(s.x), int(s.y), str(W["pc"].get_mouse_position())])
    return W["pc"].get_hovered_environment_actor()


def label(a):
    return a if isinstance(a, str) or a is None else a.get_actor_label()


async def section(name, coro):
    want = os.environ.get("QA_CASE", "")
    if want and name not in want.split(","):
        coro.close()
        return
    try:
        await coro
    except Exception:
        ok(name + "_script_ran", False, traceback.format_exc()[-700:])


# ------------------------------------------------------------------ setup
def pick_places():
    """Camp = where unused nomads wait. Targets = resources with no other point of interest near, far from camp."""
    res = [r for r in actors(ue.NomadsResource) if not r.is_work_site()]
    pois = res + actors(ue.NomadsResourcePatch) + actors(ue.NomadsEnvProp) + actors(ue.NomadsStatusArea)
    W["pois"] = pois
    camp = None
    for x, y in ((5200, -3800), (5200, 0), (4200, -2500), (0, -4200), (5500, 3800)):
        camp = surface(x, y)
        if camp is not None:
            break
    W["camp"] = camp

    def lonely(r):
        return min(d2(r.get_actor_location(), o.get_actor_location()) for o in pois if o != r)

    far = [r for r in res if str(r.get_resource_type().name) != "WATER" and camp is not None and d2(r.get_actor_location(), camp) > 3500 and abs(r.get_actor_location().z) < 150]
    far.sort(key=lonely, reverse=True)
    W["targets"] = far
    N["camp"] = camp and [round(camp.x), round(camp.y)]
    N["targets"] = [[r.get_actor_label(), round(lonely(r)), round(d2(r.get_actor_location(), camp))] for r in far[:4]]


async def park_all(forget=True):
    """Everyone to camp, held still, needs frozen; then memories wiped so each test starts clean."""
    camp = W["camp"]
    for i, u in enumerate(W["units"]):
        if u.is_dead():
            continue
        u.set_held_still(True)
        u.get_status().set_frozen(True)
        stand(u, surface(camp.x + (i % 4) * 150, camp.y + (i // 4) * 150) or camp)
    await look()
    if forget:
        for u in W["units"]:
            mem(u).forget_everything()
        await look()


def beside(r, metres):
    """A floor spot this many metres (flat) from the resource, or None."""
    p = r.get_actor_location()
    for deg in range(0, 360, 20):
        s = surface(p.x + metres * 100 * math.cos(math.radians(deg)), p.y + metres * 100 * math.sin(math.radians(deg)))
        if s is not None:
            return s
    return None


def lone_dir(centre, dist):
    """A point dist cm from centre that no nomad and no other remembered thing can account for (farthest from all POIs)."""
    best, far = None, -1
    for deg in range(0, 360, 15):
        p = v(centre.x + dist * math.cos(math.radians(deg)), centre.y + dist * math.sin(math.radians(deg)), 0)
        near = min([d2(p, o.get_actor_location()) for o in W["pois"] if d2(o.get_actor_location(), centre) > 150] or [1e9])
        if near > far:
            best, far = p, near
    return best


# ------------------------------------------------------------------ T18
async def t18():
    W["tw"].set_hour(12.0)
    await park_all()
    R, A = W["targets"][0], W["units"][0]
    rp = R.get_actor_location()
    ground = v(rp.x, rp.y, 0)
    probe = surface(rp.x + 250, rp.y) or ground

    ok("t18_unseen_not_visible", not can_see(R) and not seen(ground), "can_see %s seen %s (%s)" % (can_see(R), seen(ground), R.get_actor_label()))
    await aim(rp)
    dark = (await brightness("probe_unseen", [probe]))[0]
    hov = await hover(R)
    ok("t18_unseen_cannot_be_hovered", hov is None, str(label(hov)))
    W["pc"].select_environment_actor(R)
    await H.sleep(0.5)
    ok("t18_unseen_cannot_stay_selected", W["pc"].get_selected_environment_actor() is None, str(label(W["pc"].get_selected_environment_actor())))

    fog().set_reveal_all(True)
    await look()
    control = await hover(R)
    W["cursor_works"] = control == R
    ok("control_cursor_can_be_placed_headless", W["cursor_works"], "hovered %s. If red, the two hover checks prove nothing" % label(control))
    await aim(rp)
    full = (await brightness("probe_revealed", [probe]))[0]
    fog().set_reveal_all(False)
    await look()

    stand(A, beside(R, 8))
    await look()
    ok("t18_near_nomad_reveals", can_see(R) and seen(ground), "")
    hov = await hover(R)
    ok("t18_seen_can_be_hovered", hov == R, str(label(hov)))
    W["pc"].select_environment_actor(R)
    await H.sleep(0.5)
    ok("t18_seen_can_be_selected", W["pc"].get_selected_environment_actor() == R, "")
    await aim(rp)
    lit = (await brightness("2a_seen", [probe]))[0]

    stand(A, W["camp"])
    await look()
    ok("t18_after_leaving_remembered", can_see(R) and not seen(ground), "can_see %s seen %s" % (can_see(R), seen(ground)))
    await aim(rp)
    dim = (await brightness("2b_remembered", [probe]))[0]
    N["brightness_unseen_remembered_seen_revealed"] = [dark, dim, lit, full]
    ok("t18_picture_unseen_is_black", dark is not None and dark < 8, "%s of 255 (revealed %s)" % (dark, full))
    ok("t18_picture_remembered_is_dimmed", None not in (dark, dim, lit) and dark + 8 < dim < lit * 0.8, "unseen %s, remembered %s, seen %s" % (dark, dim, lit))

    others = []  # (centre, circle radius) of everything else A remembers, as the fog computes it
    rbox = R.get_actor_bounds(False)[0]
    boxes = [o.get_actor_bounds(False) for o in W["pois"] if o != R]
    for m in mem(A).get_memories():
        if math.hypot(m.location.x - rbox.x, m.location.y - rbox.y) < 100:
            continue
        near = min(boxes, key=lambda b: math.hypot(b[0].x - m.location.x, b[0].y - m.location.y))
        others.append((m.location.x, m.location.y, max(500.0, math.hypot(near[1].x, near[1].y))))

    def clear_by(p):
        return min([math.hypot(p.x - x, p.y - y) - rad for x, y, rad in others] or [1e9])

    c = v(rbox.x, rbox.y, 0)
    deg = max(range(0, 360, 5), key=lambda a: clear_by(v(c.x + 600 * math.cos(math.radians(a)), c.y + 600 * math.sin(math.radians(a)))))
    inside, outside = [v(c.x + d * math.cos(math.radians(deg)), c.y + d * math.sin(math.radians(deg))) for d in (450, 570)]
    N["circle_clear_of_others_cm"] = round(clear_by(outside))
    ok("t18_remembered_circle_is_5m", can_see_p(inside) and not can_see_p(outside),
       "4.5 m %s, 5.7 m %s (other circles %.0f cm clear of the outer spot, %d other memories)" % (can_see_p(inside), can_see_p(outside), clear_by(outside), len(others)))

    W["pc"].select_environment_actor(R)
    await H.sleep(0.5)
    held = W["pc"].get_selected_environment_actor()
    mem(A).forget_everything()
    await look()
    ok("t18_forgotten_goes_dark_again", not can_see(R), "")
    after = W["pc"].get_selected_environment_actor()
    ok("t18_selection_drops_when_it_goes_dark", held == R and after is None, "selected while remembered %s, after forgetting %s" % (label(held), label(after)))

    # vision radius: day, night in the dark, night in a light
    stand(A, beside(R, 8))
    await look()
    ap = A.get_actor_location()
    at = lambda m: v(ap.x + m * 100, ap.y, 0)
    # all other nomads are at camp, so only A decides what is seen here
    day = [fog().get_vision_radius(A), seen(at(14)), seen(at(16))]
    ok("t18_day_vision_15m", day == [1500.0, True, False], str(day))
    W["tw"].set_hour(0.0)
    await H.sleep(1.5)
    night = [fog().get_vision_radius(A), seen(at(3.5)), seen(at(5.0)), bool(W["tw"].is_lit(ap))]
    ok("t18_night_vision_4m_in_the_dark", night[:3] == [400.0, True, False] and not night[3], str(night))
    await aim(ap)
    at_nomad = v(ap.x + 100, ap.y, 0)
    with_fog = (await brightness("3_night_small_vision", [at_nomad]))[0]
    fog().set_reveal_all(True)
    await look()
    without = (await brightness("3b_night_same_spot_revealed", [at_nomad]))[0]
    fog().set_reveal_all(False)
    await look()
    N["night_brightness_beside_nomad_fog_vs_revealed"] = [with_fog, without]
    fires = [a for a in actors(ue.Actor) if "Campfire" in a.get_class().get_name()]
    if fires:
        f = fires[0].get_actor_location()
        spot = surface(f.x + 250, f.y) or surface(f.x, f.y + 250)
        stand(A, spot)
        await look()
        got = [fog().get_vision_radius(A), bool(W["tw"].is_lit(A.get_actor_location()))]
        ok("t18_night_vision_15m_in_a_light", got == [1500.0, True], str(got))
    else:
        ok("t18_night_vision_15m_in_a_light", False, "no campfire found")
    W["tw"].set_hour(12.0)
    await H.sleep(1.5)

    # the cheat button, both ways, and it must not add memories
    stand(A, W["camp"])
    await park_all()
    far = v(rp.x, rp.y, 0)
    before = len(mem(A).get_memories())
    btn = K.wid("RevealMapButton")
    ok("t18_cheat_button_exists", btn is not None, "")
    if btn:
        K.click(btn)
        await look()
        on = [fog().is_reveal_all(), can_see_p(far), can_see(R), K.caption(btn)]
        ok("t18_cheat_shows_everything", on[:3] == [True, True, True] and "ON" in on[3], str(on))
        await aim(v(0, 0, 0), 6000)
        await shot("4_reveal_all")
        ok("t19_cheat_adds_no_memories", len(mem(A).get_memories()) == before and not mem(A).remembers(R), "%d -> %d" % (before, len(mem(A).get_memories())))
        K.click(btn)
        await look()
        off = [fog().is_reveal_all(), can_see(R), K.caption(btn)]
        ok("t18_cheat_off_hides_again", off[:2] == [False, False] and "OFF" in off[2], str(off))
        for i, u in enumerate(W["units"][:3]):
            stand(u, surface(-3000 + i * 2500, -500 + i * 900) or W["camp"])
        await look()
        await aim(v(0, 0, 0), 6000)
        await shot("1_fog_by_day")


# ------------------------------------------------------------------ T19
async def t19():
    W["tw"].set_hour(12.0)
    await park_all()
    R, A, B = W["targets"][1], W["units"][0], W["units"][1]
    name = "Rock" if "ROCK" in str(R.get_resource_type().name) else str(R.get_resource_type().name).title()
    log0 = len([l for l in remembers_lines(A) if name in l])
    await H.sleep(5.5)  # past the 5 s pause between two "Remembers" lines
    stand(A, beside(R, 8))
    await H.sleep(1.5)
    e = rock_entries(A, R)
    ok("t19_seeing_adds_one_memory", mem(A).remembers(R) and len(e) == 1, "%d entries for %s" % (len(e), R.get_actor_label()))
    ok("t19_memory_has_name_and_amount", bool(e) and e[0].amount == R.get_amount() and str(e[0].name) != "", e and "%s %d" % (e[0].name, e[0].amount))
    log1 = len([l for l in remembers_lines(A) if name in l])
    ok("t19_log_line_added", log1 == log0 + 1, "%d -> %d: %s" % (log0, log1, remembers_lines(A)[-2:]))
    ok("t19_other_nomad_does_not_get_it", not mem(B).remembers(R), "")

    stand(A, W["camp"])
    await H.sleep(5.5)
    stand(A, beside(R, 8))
    await H.sleep(1.5)
    log2 = len([l for l in remembers_lines(A) if name in l])
    ok("t19_second_visit_no_double", len(rock_entries(A, R)) == 1 and log2 == log1, "%d entries, log lines %d -> %d" % (len(rock_entries(A, R)), log1, log2))

    a0 = R.get_amount()
    R.take_units(2)
    await look()
    ok("t19_amount_updates_while_watching", rock_entries(A, R)[0].amount == a0 - 2, "%d, real %d" % (rock_entries(A, R)[0].amount, R.get_amount()))
    stand(A, W["camp"])
    await look()
    R.take_units(2)
    await look()
    ok("t19_amount_kept_while_away", rock_entries(A, R)[0].amount == a0 - 2, "%d, real %d" % (rock_entries(A, R)[0].amount, R.get_amount()))

    spot = beside(R, 8)
    where = R.get_actor_location()
    R.destroy_actor()
    await look()
    ok("t19_gone_while_away_still_remembered", len([m for m in mem(A).get_memories() if math.hypot(m.location.x - where.x, m.location.y - where.y) < 150]) == 1, "")
    stand(A, spot)
    await look()
    ok("t19_gone_and_seen_is_forgotten", not [m for m in mem(A).get_memories() if math.hypot(m.location.x - where.x, m.location.y - where.y) < 150], "")

    # death wipes memories, its remembered places and its sight
    C, T = W["units"][2], W["targets"][2]
    await park_all()
    stand(C, beside(T, 6))
    await look()
    ok("t19_dying_nomad_remembers_first", mem(C).remembers(T), "")
    C.get_status().set_frozen(False)
    C.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 100.0)
    GS.set_global_time_dilation(W["w"], 16.0)
    dead = await H.until(C.is_dead, 40.0, 0.25)
    GS.set_global_time_dilation(W["w"], 1.0)
    await look()
    tp = T.get_actor_location()
    ok("t19_dead_nomad_has_no_memories", dead and len(mem(C).get_memories()) == 0, "dead %s, %d memories" % (dead, len(mem(C).get_memories())))
    ok("t18_dead_nomad_no_longer_sees", dead and not seen(v(tp.x, tp.y)) and not can_see(T), "seen %s can_see %s" % (seen(v(tp.x, tp.y)), can_see(T)))


# ------------------------------------------------------------------ Memories tab
async def open_memories(u):
    W["pc"].select_unit(u, False)
    await H.sleep(0.4)
    btn = K.wid("InfoTabMemories")
    K.click(btn)
    await H.sleep(0.6)
    return K.info_lines()


async def tab():
    W["tw"].set_hour(12.0)
    await park_all()
    A = [u for u in W["units"] if not u.is_dead()][0]

    fog().set_actor_tick_enabled(False)  # no looking, so the wiped memory stays empty
    mem(A).forget_everything()
    lines = await open_memories(A)
    ok("t19_tab_reads_none_yet_when_empty", lines == ["(none yet)"], str(lines[:4]))
    fog().set_actor_tick_enabled(True)

    def crowd(p):
        return sum(1 for o in W["pois"] if d2(p, o.get_actor_location()) < 1400)

    spots = [s for s in (surface(x, y) for x in range(-6000, 6001, 600) for y in range(-4400, 4401, 600)) if s is not None]
    dense = max(spots, key=crowd)
    stand(A, dense)
    await look()
    n = len(mem(A).get_memories())
    lines = await open_memories(A)
    N["tab_dense"] = {"memories": n, "lines": len(lines), "first": lines[:4], "last": lines[-2:]}
    ok("t19_tab_lists_memories", bool(lines) and "m away" in lines[0], str(lines[:2]))
    ok("t19_tab_at_most_30_lines", n > 30 and len(lines) == 30 and lines[-1].startswith("+"), "%d memories -> %d lines, last %s" % (n, len(lines), lines[-1:]))
    # HighResShot leaves the HUD out, so the tab's text is kept in numbers.tab_dense instead of a picture.

    # newest discovery on top (build 8): walk 8 m on, the things that are new must lead the list
    def key(m):
        return (str(m.name), round(m.location.x), round(m.location.y))

    old = set(key(m) for m in mem(A).get_memories())
    for dx, dy in ((800, 0), (-800, 0), (0, 800), (0, -800)):
        p = surface(dense.x + dx, dense.y + dy)
        if p is None:
            continue
        stand(A, p)
        await look()
        now = mem(A).get_memories()
        new = [key(m) for m in now if key(m) not in old]
        if new:
            top = [key(m) for m in now[:len(new)]]
            ok("t19_newest_discovery_on_top", set(top) == set(new), "%d new, %d of them lead the list" % (len(new), len(set(top) & set(new))))
            break
    else:
        ok("t19_newest_discovery_on_top", False, "script: no spot with new things nearby")


# ------------------------------------------------------------------ other features with the fog on
async def other():
    W["tw"].set_hour(12.0)
    await park_all()
    alive = [u for u in W["units"] if not u.is_dead()]
    A, B = alive[0], alive[1]

    R = [r for r in W["targets"][3:] if r.get_amount() > 2][0]
    stand(A, beside(R, 20))
    await look()
    A.set_held_still(False)
    a0 = R.get_amount()
    W["pc"].select_unit(A, False)
    given = W["pc"].issue_gather_order(R)
    GS.set_global_time_dilation(W["w"], 16.0)
    got = await H.until(lambda: R.get_amount() < a0, 40.0)
    GS.set_global_time_dilation(W["w"], 1.0)
    ok("other_gather_order_works_with_fog", got, "order given %s, amount %d -> %d, target %s" % (given, a0, R.get_amount(), label(A.get_gather_target())))
    A.set_held_still(True)

    W["tw"].set_hour(0.0)
    await H.sleep(1.5)
    fires = [a for a in actors(ue.Actor) if "Campfire" in a.get_class().get_name()]
    f = fires[0].get_actor_location()
    start = None
    for dist in (1800, 2200, 2600):
        start = start or surface(f.x + dist, f.y) or surface(f.x, f.y + dist) or surface(f.x - dist, f.y)
    stand(B, start)
    await look()
    B.set_held_still(False)
    GS.set_global_time_dilation(W["w"], 4.0)
    lit = await H.until(lambda: W["tw"].is_lit(B.get_actor_location()), 30.0)
    GS.set_global_time_dilation(W["w"], 1.0)
    ok("other_night_walk_to_light_works_with_fog", lit, "%.0f m from the fire, unit state %s" % (d2(B.get_actor_location(), f) / 100.0, H.tname(B.get_unit_state())))
    B.set_held_still(True)
    W["tw"].set_hour(12.0)
    await H.sleep(1.5)

    await park_all()
    victim, helper = alive[2], alive[3]
    base = surface(W["camp"].x - 1200, W["camp"].y) or W["camp"]
    stand(victim, base)
    stand(helper, surface(base.x + 800, base.y) or W["camp"])
    N["helper_water_given"] = helper.get_survival().add_supply(ue.NomadsResourceType.WATER, 3)  # no water anywhere = nobody can help
    helper.set_held_still(False)
    victim.get_status().set_frozen(False)
    victim.get_status().set_amount(ue.NomadsStatusEffect.THIRSTY, 100.0)
    down = await H.until(victim.is_collapsed, 4.0, 0.1)
    GS.set_global_time_dilation(W["w"], 4.0)
    up = await H.until(lambda: not victim.is_collapsed() and not victim.is_dead(), 30.0)
    GS.set_global_time_dilation(W["w"], 1.0)
    path = ue.NavigationSystemV1.find_path_to_location_synchronously(W["w"], helper.get_actor_location(), victim.get_actor_location(), None, None)
    ok("other_rescue_works_with_fog", down and up, "collapsed %s, up %s, dead %s; helper %.0f m away, state %s, order %s, path ok %s; victim log %s; helper log %s" % (
        down, up, victim.is_dead(), d2(helper.get_actor_location(), victim.get_actor_location()) / 100.0, H.tname(helper.get_unit_state()),
        helper.get_active_order().name, bool(path) and path.is_valid() and not path.is_partial(), log_lines(victim)[:3], log_lines(helper)[:3]))


# ------------------------------------------------------------------ frame rate
async def frames(seconds):
    got = []
    handle = ue.register_slate_post_tick_callback(lambda dt: got.append(dt))
    await H.sleep(seconds)
    ue.unregister_slate_post_tick_callback(handle)
    got.sort()
    mean = sum(got) / len(got)
    return {"fps": round(1.0 / mean, 1), "ms": round(mean * 1000, 2), "ms_95th": round(got[int(len(got) * 0.95)] * 1000, 2)}


async def fps():
    W["tw"].set_hour(12.0)
    for c in ("t.MaxFPS 0", "r.VSync 0", "t.IdleWhenNotForeground 0"):
        ue.SystemLibrary.execute_console_command(W["w"], c, W["pc"])
    alive = [u for u in W["units"] if not u.is_dead()]
    for i, u in enumerate(alive):  # spread out, so many circles are painted
        stand(u, surface(-5000 + (i % 4) * 3000, -3000 + (i // 4) * 2500) or W["camp"])
    await aim(v(0, 0, 0), 6000)
    cam = W["pc"].get_controlled_pawn().get_components_by_class(ue.CameraComponent)[0]

    def material_weight(value):
        pps = cam.get_editor_property("post_process_settings")
        wb = pps.get_editor_property("weighted_blendables")
        arr = wb.get_editor_property("array")
        out = []
        for b in arr:
            b.set_editor_property("weight", value)
            out.append(b)
        wb.set_editor_property("array", out)
        pps.set_editor_property("weighted_blendables", wb)
        cam.set_editor_property("post_process_settings", pps)
        return [b.get_editor_property("weight") for b in cam.get_editor_property("post_process_settings").get_editor_property("weighted_blendables").get_editor_property("array")]

    runs = {"fog": [], "reveal": [], "off": []}
    for _ in range(3):
        for key in ("fog", "reveal", "off"):
            fog().set_actor_tick_enabled(key != "off")  # off = no looks, no memory, no painting
            N["material_weights_" + key] = material_weight(0.0 if key == "off" else 1.0)
            if key != "off":
                fog().set_reveal_all(key == "reveal")
            await H.sleep(1.5)
            runs[key].append(await frames(5.0))
            if key == "off" and len(runs["off"]) == 1:
                await shot("fps_off_no_fog_at_all")
    fog().set_actor_tick_enabled(True)
    material_weight(1.0)
    fog().set_reveal_all(False)
    N["fps"] = runs
    f = sorted(r["ms"] for r in runs["fog"])[1]
    r = sorted(r["ms"] for r in runs["reveal"])[1]
    o = sorted(r["ms"] for r in runs["off"])[1]
    ok("fps_fog_costs_under_2ms", f - o < 2.0, "median frame: fog %.2f ms, reveal-all %.2f ms, fog switched off %.2f ms (headless, 1920x1080)" % (f, r, o))


async def body():
    os.makedirs(OUT, exist_ok=True)
    w = await H.start_pie(5.0, reveal=False)  # this is the fog's own test
    if not w:
        ok("pie_started", False, "")
        return
    W["w"] = w
    W["pc"] = GS.get_player_controller(w, 0)
    err = await K.setup(w)
    if err:
        ok("hud_found", False, err)
        return
    W["tw"] = K.C.tw
    W["tw"].set_editor_property("hold_clock", True)
    W["fog"] = ue.NomadsDiscovery.get(w)
    ok("fog_is_on", W["fog"] is not None and not W["fog"].is_reveal_all(), "actor %s, reveal all %s, FogMaterial %s" % (
        W["fog"], W["fog"] and W["fog"].is_reveal_all(), W["fog"] and W["fog"].get_editor_property("fog_material")))
    if W["fog"] is None or W["fog"].is_reveal_all():
        await H.end_pie()
        return
    W["units"] = sorted(actors(ue.NomadsUnit), key=lambda u: u.get_name())
    for u in W["units"]:
        for p in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            u.set_editor_property(p, 0.0)
    pick_places()
    ok("script_has_camp_and_4_targets", W["camp"] is not None and len(W["targets"]) >= 4, str(N["targets"]))
    await section("fog", t18())
    await section("memory", t19())
    await section("tab", tab())
    await section("other", other())
    await section("fps", fps())
    await H.end_pie()


H.start(body, OUT + "result.json")
