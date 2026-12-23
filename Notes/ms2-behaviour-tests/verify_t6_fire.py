# MS2 T6: "in a full night with all three fire sizes no nomad's position is inside a fire; they walk around fires and sit beside them."
# HEADLESS, PIE only, nothing saved. Part 1: straight walks across each size. Part 2: a move order onto the fire. Part 3: one free night at 8x.
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/t6.json")
ok, N = H.ok, H.R["numbers"]


def radius(f):
    m = f.get_component_by_class(ue.StaticMeshComponent)
    lo, hi = m.get_local_bounds(); s = m.get_world_scale()
    return max((hi.x - lo.x) * s.x, (hi.y - lo.y) * s.y) / 2


async def body():
    await fresh()
    w = C["w"]; U = C["U"]; u = U[0]
    fires = [f for f in GS.get_all_actors_of_class(w, ue.NomadsEnvProp) if f.get_editor_property("is_light_source")]   # QA 2026-12-23: a property in Python, not a call
    sizes = {}
    for f in fires: sizes.setdefault(f.get_class().get_name(), f)
    N["fires"] = {k: round(radius(f)) for k, f in sizes.items()}
    ok("all_three_sizes_are_on_the_map", len(sizes) == 3, N["fires"])
    u.set_held_still(False)
    for k, f in sizes.items():
        c, r = pos(f), radius(f)
        for deg in (0, 90):
            put(u, near(c, r + 400, deg)); await H.sleep(0.4)
            if d2(pos(u), c) > r + 700: N[k + str(deg)] = "no floor on this side"; continue
            goal = near(c, r + 400, deg + 180); u.move_to_location(goal); closest = [9e9]
            def there(): closest[0] = min(closest[0], d2(pos(u), c)); return d2(pos(u), goal) < 150
            got = await until(there, 25, 0.03)
            ok("%s_walks_around_it_%d" % (k, deg), closest[0] >= r, "closest %.0f cm to the middle, fire radius %.0f, arrived %s" % (closest[0], r, got))
        # Through the player's controller: it snaps the click to walkable ground. u.move_to_location() skips that and fails at once.
        pc = GS.get_player_controller(w, 0); pc.select_unit(u, False); sent = pc.issue_move_order_to(c)
        ok(k + "_order_onto_the_fire_is_accepted", sent, sent); await until(lambda: order(u) != "MOVE", 25)
        ok(k + "_order_onto_the_fire_ends_beside_it", r <= d2(pos(u), c) <= r + 200, "%.0f cm from the middle, radius %.0f" % (d2(pos(u), c), r))

    for x in U: x.set_held_still(False); full(x); x.get_status().set_frozen(False)   # real play: they tire and rest
    C["sky"].set_hour(18.5); GS.set_global_time_dilation(w, 8.0)
    inside, samples, rested = {}, 0, 0
    end = now() + float(os.environ.get("QA_NIGHT", "800"))
    dark_seen = False
    while now() < end:
        dark = C["sky"].is_dark(); dark_seen |= dark
        if dark_seen and not dark: break
        for x in U:
            for f in fires:
                gap = d2(pos(x), pos(f)) - radius(f); samples += 1
                if gap < 0: inside["%s in %s" % (x.get_name(), f.get_name())] = round(gap)
                elif gap < 600 and state(x) == "Resting": rested += 1
        for x in U:
            for e, typ in ((SE.THIRSTY, RT.WATER), (SE.HUNGRY, RT.PLANTS)):
                if need(x, typ) > 45: setneed(x, e, 0.0)   # needs would only take them away from the fires
        await H.sleep(0.05)
    N["night"] = dict(samples=samples, dark_seen=dark_seen, still_dark=C["sky"].is_dark(), rests_near_a_fire=rested)
    ok("full_night_nobody_inside_a_fire", dark_seen and not inside, inside or N["night"])
    ok("some_rested_beside_a_fire", rested > 0, rested)
    await H.end_pie()

H.start(body, RESULT)
