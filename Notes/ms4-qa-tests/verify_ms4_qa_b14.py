# MS4 QA, build 14: independent short checks of what build 14 changed. Lvl_Gym, test copy, saves nothing.
#   t13: leftover wood after a fire job that ends BEFORE the first drop (walking, covered by another carrier, meal, rest, darkness, new order,
#        no stockpile, full stockpiles)
#   zone: the zone edge over a pond and beside rocks, fires and piles (T4/T11)
#   sleep: the bound sleep pose (T10): lies in it, gets up in the morning and for an order, no sliding
#   group: six group moves with a per-nomad log of the moment it leaves Moving (the "7.1 m short" question)
# Written by QA. NOMADS_CASES=t13,zone,sleep,group picks cases; NOMADS_T13=walk,covered,... picks T13 cases.
import os, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
SPOT = {}


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def pc(): return GS.get_player_controller(C["w"], 0)
def wood_in_stores(): return sum(p.get_stored_amount(RT.WOOD) for p in patches())
def said(u, text, n=60): return sum(text in str(x) for x in lines(u, n))
def clear_sites():
    for s in list(camp().get_sites()): camp().remove_site(s)
def calm(u):
    for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"): u.set_editor_property(k, 0.0)
def store_at(at):
    s = camp().cheat_place_site(KIND.STOCKPILE, at, True)
    if not s: raise RuntimeError("no stockpile at %s" % at)
    return s.get_finished_actor()
def anim(u):
    for c in u.get_components_by_class(ue.SkeletalMeshComponent):
        i = c.get_anim_instance()
        if i and i.get_class().get_name() == "NomadBipedAnimInstance":
            a = i.get_animation_asset()
            return a.get_name() if a else None
    return None
def height(u):
    """Highest bone minus lowest bone in cm (a standing nomad is tall, a lying one is flat). Bounds don't follow the animation, bones do."""
    best = 0.0
    for c in u.get_components_by_class(ue.SkeletalMeshComponent):
        names = None
        try: names = [c.get_bone_name(i) for i in range(c.get_num_bones())]
        except Exception: pass
        if not names:
            try: names = list(c.get_all_socket_names())
            except Exception: names = []
        zs = []
        for n in names:
            try: zs.append(c.get_socket_location(n).z)
            except Exception: pass
        if zs: best = max(best, max(zs) - min(zs))
    return round(best, 1)


async def scene(hour, hold=False):
    speed(1)
    clear_sites()
    C["sky"].set_editor_property("hold_clock", False)
    await reset()
    C["sky"].set_hour(hour)
    if hold: C["sky"].set_editor_property("hold_clock", True)
    for u in C["U"]: calm(u)


# ---------------- T13: the job ends before the first drop ----------------
async def t13_case(kind):
    base = SPOT["base"]
    await scene(12.0, hold=True)
    if kind != "nostore":
        store = store_at(ground(near(base, 700, 180)))
    for p in patches():
        for t in (RT.WOOD, RT.ROCK, RT.PLANTS): p.withdraw(t, p.get_stored_amount(t))
    if kind == "nostore":
        for p in patches(): p.destroy_actor()
        H.ok("t13_nostore_setup_no_stockpile_left", len(patches()) == 0, len(patches()))
    if kind == "full":
        for p in patches(): p.deposit(RT.ROCK, 1000)
        H.ok("t13_full_setup_nothing_accepts_wood", not any(p.can_accept(RT.WOOD) for p in patches()))
    site = ue.NomadsSite.designate(C["w"], KIND.CAMPFIRE, base)
    u = C["U"][0]
    place(u, ground(near(base, 450, 90)))
    N = 2
    u.add_carried(RT.WOOD, N)
    stores0 = wood_in_stores()
    missing0 = site.get_missing(RT.WOOD)
    if kind == "meal":
        store.deposit(RT.PLANTS, 3)
        setneed(u, SE.HUNGRY, 88.0)
    if kind == "rest":
        u.get_status().set_frozen(False)
        u.add_stamina(-u.get_stamina(), True)
    if kind == "dark":
        C["sky"].set_hour(23.0)
        lit = C["sky"].is_lit(pos(store))
        H.ok("t13_dark_setup_stockpile_is_dark", not lit, lit)
    u.set_held_still(False); speed(8)
    joined = site.add_nomad(u, True)
    H.ok("t13_%s_setup_joined" % kind, joined)
    if not joined: speed(1); return
    if kind == "meal":
        got = await until(lambda: state(u) == "Consuming", 30)
        H.ok("t13_meal_setup_builder_is_eating", got, [state(u), lines(u, 3)])
        if not got: speed(1); return
    if kind == "rest":
        got = await until(lambda: state(u) == "Resting", 30)
        H.ok("t13_rest_setup_builder_is_resting", got, [state(u), lines(u, 3)])
        if not got: speed(1); return
    # Another carrier brings all the wood the fire needs, before this builder has dropped anything (the build 14 case).
    site.deliver(RT.WOOD, site.get_missing(RT.WOOD))
    H.ok("t13_%s_still_carries_everything_before_release" % kind, u.get_carried_amount(RT.WOOD) == N and site.get_missing(RT.WOOD) == 0, [u.get_carried_amount(RT.WOOD), site.get_missing(RT.WOOD)])
    site.set_max_nomads(0)  # the job ends
    at_release = (state(u), u.get_carried_amount(RT.WOOD), wood_in_stores() - stores0)
    await H.sleep(0.2)
    H.ok("t13_%s_builder_has_left_the_site" % kind, u.get_site() is None, state(u))
    if kind == "order":
        far = SPOT["spots"][25]
        u.move_to_location(far)
        await until(lambda: state(u) == "Moving", 5)
        await until(lambda: state(u) != "Moving", 90)
        delivering = 0
        end = now() + 30
        while now() < end:
            await H.sleep(0.1)
            if state(u) == "Delivering": delivering += 1
        speed(1)
        H.ok("t13_order_new_order_cancels_the_delivery", delivering == 0 and wood_in_stores() == stores0, [delivering, wood_in_stores() - stores0, state(u), u.get_carried_amount(RT.WOOD)])
        return
    if kind in ("nostore", "full"):
        seen = set(); stuck = 0; end = now() + 120; last = None; same = 0
        while now() < end:
            await H.sleep(0.2)
            s = state(u); seen.add(s)
        speed(1)
        H.R["numbers"]["t13_" + kind] = dict(states=sorted(seen), carried=u.get_carried_amount(RT.WOOD), lines=[str(x) for x in lines(u, 8)])
        H.ok("t13_%s_nobody_lost_or_doubled" % kind, wood_in_stores() == stores0 and u.get_carried_amount(RT.WOOD) >= N, [wood_in_stores() - stores0, u.get_carried_amount(RT.WOOD)])
        H.ok("t13_%s_nobody_is_stuck_in_a_delivery" % kind, state(u) != "Delivering" and state(u) != "Moving" or u.get_carried_amount(RT.WOOD) == N, [state(u), sorted(seen)])
        spam = said(u, "Delivering", 40)
        H.ok("t13_%s_no_delivery_log_spam" % kind, spam <= 3, [spam, lines(u, 8)])
        # The unit is free: a direct order works.
        u.move_to_location(SPOT["spots"][9]); speed(4)
        moved = await until(lambda: d2(pos(u), SPOT["spots"][9]) < 600, 60)
        speed(1)
        H.ok("t13_%s_unit_still_obeys_orders" % kind, moved, round(d2(pos(u), SPOT["spots"][9])))
        return
    if kind == "dark":
        await H.sleep(3.0)
        H.ok("t13_dark_waits_for_light_and_keeps_the_wood", wood_in_stores() == stores0 and u.get_carried_amount(RT.WOOD) == N, [wood_in_stores() - stores0, u.get_carried_amount(RT.WOOD), state(u)])
        C["sky"].set_hour(12.0)
    if kind in ("meal", "rest"):
        H.ok("t13_%s_released_while_%s_wood_still_in_the_bag_nothing_dropped_there" % (kind, "eating" if kind == "meal" else "resting"), at_release[0] == ("Consuming" if kind == "meal" else "Resting") and at_release[1] == N and at_release[2] == 0, at_release)
    t_rel = now()
    got = await until(lambda: wood_in_stores() - stores0 >= N, 900 if kind == "rest" else 200)
    speed(1)
    H.R["numbers"]["t13_" + kind] = dict(got=wood_in_stores() - stores0, seconds=round(now() - t_rel), carried=u.get_carried_amount(RT.WOOD))
    H.ok("t13_%s_leftover_reaches_the_stockpile" % kind, got, [wood_in_stores() - stores0, u.get_carried_amount(RT.WOOD), state(u), lines(u, 5)])
    H.ok("t13_%s_nothing_lost_or_doubled" % kind, got and wood_in_stores() - stores0 == N and u.get_carried_amount(RT.WOOD) == 0 and site.get_missing(RT.WOOD) == 0, [wood_in_stores() - stores0, u.get_carried_amount(RT.WOOD), site.get_missing(RT.WOOD)])


async def t13():
    for kind in os.environ.get("NOMADS_T13", "walk,meal,rest,dark,order,nostore,full").split(","):
        try: await t13_case(kind)
        except Exception as e:
            import traceback
            H.R["errors"].append("t13 %s: %r | %s" % (kind, e, traceback.format_exc()[-400:]))
        speed(1)


# ---------------- zone edge over a pond, beside rocks, fires, piles ----------------
def ribbon_points():
    pts = []
    for c in ue.ObjectIterator(ue.InstancedStaticMeshComponent):
        if c.get_world() == C["w"]:
            m = c.get_material(0)
            if m and m.get_name() == "M_ZoneEdge":
                for i in range(c.get_instance_count()):
                    t = c.get_instance_transform(i, True)
                    if isinstance(t, tuple): t = next(x for x in t if not isinstance(x, bool))
                    pts.append(t.translation)
    return pts


def floor_z(p):
    """The lowest solid thing in the column at p = the ground under any prop (same trace Codex's pond check uses)."""
    hits = ue.SystemLibrary.line_trace_multi_for_objects(C["w"], ue.Vector(p.x, p.y, 5000), ue.Vector(p.x, p.y, -2000),
        [ue.ObjectTypeQuery.OBJECT_TYPE_QUERY1], False, [], ue.DrawDebugTrace.NONE, True)
    zs = [h.to_tuple()[4].z for h in hits or []]
    return min(zs) if zs else None


def rim_spot(kind, rock, gap=1430):
    """A legal spot for a site whose 15 m circle has its rim about 0.7 m beside the rock."""
    for deg in range(0, 360, 15):
        p = ground(near(pos(rock), gap, deg))
        if p and pc().can_place_site_at(kind, p): return p
    return None


async def zone():
    await scene(12.0)
    base = SPOT["base"]
    w = ue.GameplayStatics.get_all_actors_of_class(C["w"], ue.NomadsResource)
    pond = next((a for a in w if a.get_actor_label() == "GYM_Water_Surface"), None)
    H.ok("zone_pond_found_in_the_gym", pond is not None)
    if not pond: return
    centre, ext, _ = ue.SystemLibrary.get_component_bounds(pond.root_component)
    surface = centre.z + ext.z
    # fire + stockpile near the base and a painted band through the pond and across several rocks
    fire = camp().cheat_place_site(KIND.CAMPFIRE, base, True)
    pile = store_at(ground(near(base, 900, 180)))
    camp().paint_zone(centre, 680, False)
    rocks = res(RT.ROCK)[:8]
    for r in rocks: camp().paint_zone(pos(r), 85, False)
    rims = []   # fires and piles whose circle rim runs beside a rock
    for i, r in enumerate(res(RT.ROCK)[8:20]):
        kind = KIND.CAMPFIRE if i % 2 == 0 else KIND.STOCKPILE
        at = rim_spot(kind, r)
        if at and len(rims) < 6:
            site = camp().cheat_place_site(kind, at, True)
            if site: rims.append((kind, r))
    H.R["numbers"]["zone_rim_sites"] = [str(k) for k, _ in rims]
    rocks = rocks + [r for _, r in rims]
    # loose piles (dropped resources) with a painted ring round them: the edge runs beside each pile
    piles = []
    for i, t in enumerate((RT.WOOD, RT.ROCK, RT.PLANTS, RT.WOOD, RT.ROCK, RT.PLANTS)):
        at = ground(near(base, 2600 + 200 * (i % 3), 20 + 55 * i))
        if not at: continue
        lo = camp().drop_loose(t, 2, at)
        if lo:
            camp().paint_zone(pos(lo), 90, False); piles.append(lo)
    H.R["numbers"]["zone_loose_piles"] = len(piles)
    camp().set_zone_shown(True)
    await H.sleep(0.6)
    edge = list(camp().get_zone_edge())
    H.R["numbers"]["zone_edge_points"] = len(edge)
    ribbon = ribbon_points()
    H.ok("zone_ribbon_exists_and_follows_the_edge", len(ribbon) > 0 and abs(len(ribbon) - len(edge) // 2) <= max(4, len(edge) // 20), [len(ribbon), len(edge)])
    over = [p for p in ribbon if abs(p.x - centre.x) < ext.x - 1 and abs(p.y - centre.y) < ext.y - 1]
    H.R["numbers"]["zone_over_pond"] = dict(n=len(over), surface=round(surface, 1), z_min=round(min((p.z for p in over), default=0), 1), z_max=round(max((p.z for p in over), default=0), 1))
    H.ok("zone_edge_over_the_pond_exists", len(over) > 5, len(over))
    H.ok("zone_edge_over_the_pond_is_above_the_water_surface", bool(over) and all(p.z >= surface + 1 for p in over), [round(min(p.z for p in over) - surface, 1)] if over else None)
    H.ok("zone_edge_over_the_pond_is_not_floating_high", bool(over) and all(p.z <= surface + 60 for p in over), [round(max(p.z for p in over) - surface, 1)] if over else None)
    # beside rocks, fires and piles: the line stays near the ground
    props = [(pos(r), r.get_footprint_radius() + 150) for r in rocks] + [(pos(lo), 200) for lo in piles]
    near_props = [p for p in ribbon if any(d2(p, at) < gap + 100 for at, gap in props) and not (abs(p.x - centre.x) < ext.x and abs(p.y - centre.y) < ext.y)]
    lifts = []
    for p in near_props:
        g = floor_z(p)
        if g is not None: lifts.append(p.z - g)
    H.R["numbers"]["zone_near_props"] = dict(n=len(near_props), checked=len(lifts), max_lift=round(max(lifts, default=0), 1), min_lift=round(min(lifts, default=0), 1))
    H.ok("zone_edge_beside_props_has_samples", len(lifts) >= 10 and len(piles) >= 3, [len(lifts), len(piles)])
    H.ok("zone_edge_beside_props_stays_on_the_ground", bool(lifts) and max(lifts) < 40, round(max(lifts, default=0), 1))
    H.ok("zone_edge_beside_props_not_buried", bool(lifts) and min(lifts) > -10, round(min(lifts, default=0), 1))
    camp().set_zone_shown(False)
    await H.sleep(0.3)
    H.ok("zone_edge_hidden_again", not any(c.is_visible() for c in ue.ObjectIterator(ue.InstancedStaticMeshComponent) if c.get_world() == C["w"] and c.get_material(0) and c.get_material(0).get_name() == "M_ZoneEdge"))


# ---------------- sleep pose (T10, bound) ----------------
async def sleep():
    base = SPOT["base"]
    await scene(23.0, hold=True)
    fire = camp().cheat_place_site(KIND.CAMPFIRE, base, True)
    fire.set_fuel(5.0)
    u = C["U"][0]
    stand = None

    async def to_sleep():
        u.set_held_still(True)
        fire.set_fuel(5.0)
        C["sky"].set_hour(23.0)
        place(u, ground(near(base, 700, 0)))
        u.add_stamina(15.0 - u.get_stamina(), True)
        u.set_held_still(False)
        speed(4)
        ok = await until(lambda: state(u) == "Sleeping" and anim(u) == "A_Biped_Sleep", 90)
        await H.sleep(2.0)
        return ok

    place(u, ground(near(base, 700, 0))); await H.sleep(0.5)
    stand = height(u)
    H.ok("sleep_pose_is_bound_standing_is_not_sleep_pose", anim(u) != "A_Biped_Sleep", anim(u))
    H.ok("sleep_pose_lies_down_in_the_bound_pose", await to_sleep(), [state(u), anim(u), lines(u, 4)])
    lying = height(u); start = pos(u); odd = []
    end = now() + 10
    while now() < end:
        await H.sleep(0.2)
        if anim(u) != "A_Biped_Sleep" or state(u) != "Sleeping": odd.append((state(u), anim(u)))
    H.R["numbers"]["sleep_heights_cm"] = dict(standing=stand, lying=lying)
    H.ok("sleep_pose_is_lower_than_standing", lying < stand * 0.6, [stand, lying])
    H.ok("sleep_pose_holds_and_stays_put", not odd and d2(start, pos(u)) < 5, [odd[:3], round(d2(start, pos(u)), 1)])
    H.ok("sleep_pose_not_inside_the_fire", d2(pos(u), pos(fire)) > 150, round(d2(pos(u), pos(fire))))

    async def got_up(name, how):
        how()
        samples = []; end = now() + 14
        while now() < end:
            samples.append((state(u), anim(u), u.get_velocity().length()))
            await H.sleep(0.05)
        woke = next((i for i, s in enumerate(samples) if s[0] != "Sleeping"), None)
        slid = [s for s in samples if s[1] == "A_Biped_Sleep" and s[2] > 10]
        H.ok(name + "_gets_up_out_of_the_pose", woke is not None and samples[-1][1] != "A_Biped_Sleep", [state(u), anim(u), lines(u, 3)])
        H.ok(name + "_does_not_slide_along_in_the_pose", not slid, [len(slid), slid[:2]])
        H.R["numbers"][name + "_standing_height_after"] = height(u)
    await got_up("morning", lambda: C["sky"].set_hour(8.0))
    H.ok("sleep_pose_morning_body_is_up_out_of_the_lying_pose", height(u) > lying * 1.2, [height(u), lying, state(u), anim(u)])
    C["sky"].set_hour(23.0)
    H.ok("sleep_pose_down_again", await to_sleep(), [state(u), anim(u), lines(u, 4)])
    await got_up("order", lambda: u.move_to_location(SPOT["spots"][20]))
    speed(1)


# ---------------- group move: where does each nomad leave Moving? ----------------
async def group():
    base = SPOT["base"]; goal = SPOT["spots"][25]
    short = []
    for rnd in range(6):
        await scene(12.0)
        crowd = C["U"][:8]
        for i, u in enumerate(crowd):
            place(u, ground(near(base, 250, i * 45)) or SPOT["spots"][3]); u.set_held_still(False)
        for u in crowd: u.move_to_location(goal)
        speed(4)
        t0 = now()
        was_moving = {u: False for u in crowd}
        leave = {}      # u -> (seconds, state it went to, cm from goal, distance travelled since the order)
        trace = {u: [] for u in crowd}
        while now() - t0 < 100 and len(leave) < len(crowd):
            await H.sleep(0.1)
            for u in crowd:
                s = state(u)
                if not trace[u] or trace[u][-1][0] != s: trace[u].append((s, round(now() - t0, 1), round(d2(pos(u), goal))))
                if s == "Moving": was_moving[u] = True
                elif was_moving[u] and u not in leave: leave[u] = (round(now() - t0, 1), s, round(d2(pos(u), goal)))
        # watch 25 more game seconds: do they walk off afterwards?
        t1 = now()
        while now() - t1 < 25:
            await H.sleep(0.1)
            for u in crowd:
                s = state(u)
                if trace[u][-1][0] != s: trace[u].append((s, round(now() - t0, 1), round(d2(pos(u), goal))))
        speed(1)
        rows = []
        for u in crowd:
            l = leave.get(u)
            final = round(d2(pos(u), goal))
            rows.append(dict(nomad=str(u.get_nomad_name()), left_moving_s=l[0] if l else None, went_to=l[1] if l else None, goal_cm_at_leaving=l[2] if l else None, goal_cm_25s_later=final))
        stop_short = [r for r in rows if r["goal_cm_at_leaving"] is None or r["goal_cm_at_leaving"] > 500]
        wandered = [r for r in rows if r["goal_cm_at_leaving"] is not None and r["goal_cm_at_leaving"] <= 500 and r["goal_cm_25s_later"] > 800]
        H.R["numbers"]["group_move_%d" % rnd] = dict(rows=rows, stopped_short=stop_short, arrived_then_wandered=wandered,
            traces={str(u.get_nomad_name()): trace[u][:8] for u in crowd if any(r["nomad"] == str(u.get_nomad_name()) for r in stop_short + wandered)})
        short += stop_short
        H.ok("group_move_%d_nobody_stops_short_of_the_goal_(5_m)" % rnd, not stop_short, [(r["nomad"], r["went_to"], r["goal_cm_at_leaving"]) for r in stop_short])
    H.R["numbers"]["group_moves_stopped_short_total"] = len(short)


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot) and bool(spot["far"]))
    if not spot: return
    SPOT.update(spot)
    only = os.environ.get("NOMADS_CASES", "")
    for case in (t13, zone, sleep, group):
        if only and case.__name__ not in only.split(","): continue
        try:
            await case()
        except Exception as e:
            import traceback
            H.R["errors"].append("%s: %r | %s" % (case.__name__, e, traceback.format_exc()[-500:]))
    speed(1)

H.start(body, HERE + "/qa_b14_result%s.json" % os.environ.get("NOMADS_SUFFIX", ""))
