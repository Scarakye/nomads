# MS2 T2: "every nomad in the gather animation is within reach of its resource and faces it, also when others crowd it, it runs out,
# or it shrinks." HEADLESS (Notes/qa-harness/run_headless.ps1). PIE only, nothing saved. Written by behaviour-4 before the fix, so on
# build 9 it shows the bug. Every 0.1 s it measures each nomad with is_gathering_in_place():
#   gap   = flat distance from the nomad's body (capsule) to the resource's present edge (setting GatherReach = 60 cm)
#   angle = between where the nomad looks and that edge
# Part 1: 12 nomads, 3 per type, gathering sped up so each resource shrinks to nothing. Part 2: no orders at all, as in the user's run.
import math, sys, os
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
GS = ue.GameplayStatics
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/t2.json")
SLACK_CM, MAX_ANGLE = 5.0, 25.0


def units(w): return [u for u in GS.get_all_actors_of_class(w, ue.NomadsUnit) if not u.is_dead()]
def rtype(r): return r.get_resource_type().name.upper()


def measure(u):
    r = u.get_gather_target()
    p = u.get_actor_location(); q = r.get_closest_point_to(p)
    dx, dy = q.x - p.x, q.y - p.y
    dist = math.hypot(dx, dy)
    f = u.get_actor_forward_vector()
    ang = math.degrees(math.acos(max(-1, min(1, (f.x * dx + f.y * dy) / dist)))) if dist > 1 else 0.0
    return dist - 30.0, ang, r


async def watch(w, seconds, tag, stats):
    end = GS.get_time_seconds(w) + seconds
    since = {}   # nomad -> time it started gathering in place (the first 0.5 s = still turning)
    while GS.get_time_seconds(w) < end:
        t = GS.get_time_seconds(w)
        for u in units(w):
            if not u.is_gathering_in_place():
                since.pop(u.get_name(), None); continue
            t0 = since.setdefault(u.get_name(), t)
            if t - t0 < 0.5: continue
            gap, ang, r = measure(u)
            s = stats.setdefault(tag + "_" + rtype(r), dict(n=0, far=0, away=0, max_gap=0.0, max_angle=0.0, worst=""))
            s["n"] += 1
            reach = u.get_editor_property("gather_reach")
            s["far"] += gap > reach + SLACK_CM
            s["away"] += ang > MAX_ANGLE
            s["max_angle"] = round(max(s["max_angle"], ang), 1)
            if ang > MAX_ANGLE:   # who, where and doing what: enough to find the cause without another run
                p, q, v = u.get_actor_location(), r.get_actor_location(), u.get_velocity()
                s.setdefault("away_log", []).append("%.2f %s at %s (%d left, footprint %.0f): %.0f deg, gap %.0f, pos (%.0f, %.0f), rock (%.0f, %.0f), yaw %.0f, speed %.1f, in place for %.1f s, progress %.2f, action %s" % (
                    t, u.get_name()[-4:], r.get_name(), r.get_editor_property("amount"), r.get_footprint_radius(), ang, gap, p.x, p.y, q.x, q.y,
                    u.get_actor_rotation().yaw, math.hypot(v.x, v.y), t - t0, u.get_gather_progress(), u.is_playing_action()))
            if gap > s["max_gap"]:
                s["max_gap"] = round(gap, 1)
                a = r.get_editor_property("amount"); m = r.get_component_by_class(ue.StaticMeshComponent)
                s["worst"] = "%s at %s: %d left of %d, footprint %.0f cm, on nav gap %.0f" % (u.get_name(), r.get_name(), a,
                    r.get_editor_property("start_amount"), r.get_footprint_radius(), gap)
        await H.sleep(0.05)


async def run(tag, ordered, seconds, spu):
    w = await H.start_pie(calm=True)
    us = units(w); stats = {}
    for u in us:
        u.set_editor_property("gather_seconds_per_unit", spu)
        u.get_status().set_frozen(True)      # no needs, no stamina loss: only the gathering is tested
    H.R["numbers"][tag + "_resources"] = {}
    if ordered:
        res = [r for r in GS.get_all_actors_of_class(w, ue.NomadsResource) if not r.is_work_site()]
        for i, typ in enumerate(("ROCK", "WOOD", "WATER", "PLANTS")):
            mine = us[i * 3:i * 3 + 3]
            if not mine: continue
            here = mine[0].get_actor_location()
            for r in sorted((r for r in res if rtype(r) == typ), key=lambda r: (r.get_editor_property("amount") > 1000, (r.get_actor_location() - here).length()))[:1]:
                H.R["numbers"][tag + "_resources"][typ] = "%s amount %d footprint %.0f" % (r.get_name(), r.get_editor_property("amount"), r.get_footprint_radius())
                for u in mine: u.gather_resource(r)
    GS.set_global_time_dilation(w, 3.0)
    await watch(w, seconds, tag, stats)
    GS.set_global_time_dilation(w, 1.0)
    H.R["numbers"][tag] = stats
    for k, s in sorted(stats.items()):
        H.ok(k + "_within_reach", s["far"] == 0, "%d of %d samples too far, worst %.0f cm (%s)" % (s["far"], s["n"], s["max_gap"], s["worst"]))
        H.ok(k + "_faces_it", s["away"] == 0, "%d of %d samples, worst %.0f degrees" % (s["away"], s["n"], s["max_angle"]))
    H.ok(tag + "_someone_gathered", sum(s["n"] for s in stats.values()) > 200, sum(s["n"] for s in stats.values()))
    await H.end_pie(); await H.sleep(2.0)


async def body():
    await run("ordered", True, 150, 4.0)
    await run("free", False, 150, 4.0)

H.start(body, RESULT)
