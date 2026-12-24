# MS1 T3 (stockpile: deliver, then eat/drink) + T4 (collapse, rescue, death) checks. HEADLESS, written by QA 2026-12-23.
# Rules under test: Notes/nomad-behaviour.md "MS1 T3" and "MS1 T4"; the user's words are quoted in each check's comment.
# Run: Notes/qa-harness/run_headless.ps1 (see Notes/unreal-mcp-lessons.md "Headless Editor tests"). PIE only, nothing saved.
# Run A (PIE 1) = T3 + T4 checks. Run B (PIE 2, fresh) = soak: 12 nomads, 2 game days at 16x, no orders, counts only (balance numbers).
# Result: nomads_v1/Saved/QA/ms1-t3-t4/result.json
import math, sys, time
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = ue.GameplayStatics
ok = H.ok
RT = ue.NomadsResourceType
SE = ue.NomadsStatusEffect
W, P, ROCK = RT.WATER, RT.PLANTS, RT.ROCK
TH, HU = SE.THIRSTY, SE.HUNGRY
import os as _os
RESULT = _os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t3-t4/result.json")
CTX = {}


def state(u): return H.tname(u.get_unit_state()).split(".")[-1]
def need(u, t): return round(u.get_survival().get_need_amount(t), 1)
def setneed(u, e, v): u.get_status().set_amount(e, v)
def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)
def near(base, dist, deg=0):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    return ue.Vector(base.x + c * dist, base.y + s * dist, base.z + 40.0)
def put(u, loc):
    try: u.teleport(loc, u.get_actor_rotation())
    except Exception: u.set_actor_location(loc, False, True)
def order(u): return str(u.get_active_order().name).upper()
def queued(u): return str(u.get_queued_order().name).upper()
def logs(u, n=6): return list(u.get_activity_log().get_lines())[:n]
def now(): return GS.get_time_seconds(CTX["w"])
def alive(): return [u for u in CTX["U"] if not u.is_dead()]
def full_stam(u): u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)
def stock(patch, t): return patch.get_stored_amount(t)
def set_stock(patch, t, n):
    patch.withdraw(t, patch.get_stored_amount(t))
    if n: patch.deposit(t, n)
def clear_supply(u):
    sv = u.get_survival()
    for t in (W, P):
        while sv.get_supply(t) > 0: sv.consume_from_supply(t)
def clear_bag(u):
    for t in (ROCK, W, P, RT.WOOD):
        n = u.get_carried_amount(t)
        if n: u.add_carried(t, -n)
def pc(): return GS.get_player_controller(CTX["w"], 0)
def hud_rows():
    try:
        huds = ue.WidgetLibrary.get_all_widgets_of_class(CTX["w"], ue.NomadsHudWidget, True)
        if len(huds) != 1: return "huds=%d" % len(huds)
        box = H.widget_named(huds[0], "NomadListBox")
        for m in ("get_children_count", "get_child_count"):
            try: return getattr(box, m)()
            except Exception: pass
        return len(box.get_all_children())
    except Exception as e:
        return "err " + repr(e)[:80]
def select(*us):
    c = pc(); c.clear_selection()
    for u in us: c.select_unit(u, True)


async def until(pred, timeout, step=0.1):
    t0 = now(); t = 0.0
    while t < timeout:
        if pred(): return True
        await H.sleep(step); t += step
    return pred()


async def calm(keep=()):
    """Everybody alive: needs 0 (they stand up if down), status frozen (needs stay), tools down, held still, brains on. `keep` stay free."""
    for u in alive():
        st = u.get_status(); st.set_frozen(True)
        for e in (TH, HU): st.set_amount(e, 0.0)
        u.clear_gather_target() if u not in keep else None
    await H.sleep(0.7)
    for u in alive():
        u.set_held_still(u not in keep)
        if u in keep:
            full_stam(u)
    await H.sleep(0.3)


def no_boredom(U):
    for u in U:
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            u.set_editor_property(k, 0.0)


def res_list(w, typ):
    out = []
    for r in GS.get_all_actors_of_class(w, ue.NomadsResource):
        try:
            if r.is_work_site() or r.is_depleted(): continue
        except Exception: pass
        if r.get_resource_type().name.upper() == typ: out.append(r)
    return out


# ----------------------------------------------------------------------------------------------------------------- T3
async def t3_case(name, u, rk, patch, eff, typ, need0, meal, bag=3, standing=False, dupes=1, supply=0, stock_n=10, empty_order=False):
    await calm(keep=(u,))
    u.get_status().set_frozen(False)
    clear_supply(u); clear_bag(u)
    for t in (W, P): set_stock(patch, t, stock_n)
    set_stock(patch, ROCK, 0)
    if supply: u.get_survival().add_supply(typ, supply)
    put(u, near(rk.get_actor_location(), 200)); await H.sleep(0.4)
    u.gather_resource(rk)
    started = await until(lambda: u.get_working_resource() == rk, 20)
    if not empty_order: u.add_carried(ROCK, bag)
    if standing:
        put(u, near(patch.get_actor_location(), 60)); await H.sleep(0.15)
    setneed(u, eff, need0)
    s0 = stock(patch, typ); sup0 = u.get_survival().get_supply(typ)
    select(u)
    t_order = now()
    for i in range(dupes):
        pc().issue_stockpile_order(patch)
        if i + 1 < dupes: await H.sleep(0.25)
    seen = []; t_bag0 = None; t_drop = None; min_need = 999.0

    def done():
        if state(u) not in seen[-1:]: seen.append(state(u))
        return False
    stop = {"v": False}
    dl = now() + 70.0
    while now() < dl:
        s = state(u)
        if not seen or seen[-1] != s: seen.append(s)
        nd = need(u, typ); min_need = min(min_need, nd)
        if t_bag0 is None and u.get_carried_total() == 0: t_bag0 = now() - t_order
        if t_drop is None and nd < need0 - 4.0 and need0 > 50: t_drop = now() - t_order
        back = u.get_gather_target() == rk and s in ("Gathering", "Moving")
        if empty_order:
            if min_need < 10.0 and s != "Consuming" and s != "Surviving": break
        elif meal:
            if min_need < 10.0 and back: break
        else:
            if t_bag0 is not None and back and u.get_carried_total() == 0 and now() - t_order > t_bag0 + 1.5: break
        await H.sleep(0.1)
    await H.sleep(0.3)
    r = dict(started=started, states=seen, t_bag0=None if t_bag0 is None else round(t_bag0, 1), t_drop=None if t_drop is None else round(t_drop, 1),
             need_start=need0, need_min=min_need, need_end=need(u, typ), stock_used=s0 - stock(patch, typ), supply_used=sup0 - u.get_survival().get_supply(typ),
             job_kept=u.get_gather_target() == rk, bag=u.get_carried_total(), log=logs(u, 5))
    return r


async def run_t3(w):
    U = CTX["U"]
    patch = GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)[0]
    CTX["patch"] = patch
    rocks = res_list(w, "ROCK")
    rk = min(rocks, key=lambda r: d2(r.get_actor_location(), patch.get_actor_location()))
    CTX["rk"] = rk
    H.R["numbers"]["t3_rock_to_stockpile_m"] = round(d2(rk.get_actor_location(), patch.get_actor_location()) / 100.0, 1)
    GS.set_global_time_dilation(w, 4.0)
    u = U[0]
    # "When I right-click the stockpile with a loaded nomad, it delivers first, then eats or drinks if it needs to" (50 % or more, then back to its job)
    r = await t3_case("a", u, rk, patch, TH, W, 77.0, True)
    H.R["numbers"]["t3_a"] = r
    ok("t3_loaded_thirsty_delivers_then_drinks_then_job",
       r["started"] and r["bag"] == 0 and r["t_bag0"] is not None and r["t_drop"] is not None and r["t_bag0"] < r["t_drop"] and r["need_min"] < 10 and r["stock_used"] >= 2 and r["job_kept"], r)
    r = await t3_case("a2", u, rk, patch, HU, P, 77.0, True)
    H.R["numbers"]["t3_a2"] = r
    ok("t3_loaded_hungry_delivers_then_eats_then_job",
       r["bag"] == 0 and r["t_bag0"] is not None and r["t_drop"] is not None and r["t_bag0"] < r["t_drop"] and r["need_min"] < 10 and r["stock_used"] >= 2 and r["job_kept"], r)
    # T4 (MS3): meals start at 75 %. Under 75 %: delivers, no meal, back to the job
    r = await t3_case("b", u, rk, patch, TH, W, 20.0, False)
    H.R["numbers"]["t3_b"] = r
    ok("t3_under_50_delivers_no_meal_back_to_job", r["bag"] == 0 and r["t_bag0"] is not None and "Consuming" not in r["states"] and r["need_min"] > 15 and r["job_kept"], r)
    r = await t3_case("b2", u, rk, patch, TH, W, 74.0, False)
    ok("t3_49_no_meal_edge", r["bag"] == 0 and "Consuming" not in r["states"] and r["need_min"] > 69 and r["job_kept"], r)
    r = await t3_case("b3", u, rk, patch, TH, W, 75.0, True)
    ok("t3_50_meal_edge", r["bag"] == 0 and r["stock_used"] >= 1 and r["need_min"] < 30 and r["job_kept"], r)
    # empty bag as today: drinks, job dropped
    r = await t3_case("c", u, rk, patch, TH, W, 77.0, True, empty_order=True)
    H.R["numbers"]["t3_c"] = r
    ok("t3_empty_bag_order_drinks_and_drops_job", r["need_min"] < 10 and r["stock_used"] >= 2 and not r["job_kept"], r)
    # stockpile without water, supply has water -> drinks from the supply after delivering
    r = await t3_case("d", u, rk, patch, TH, W, 77.0, True, supply=2, stock_n=0)
    H.R["numbers"]["t3_d"] = r
    ok("t3_no_stockpile_water_drinks_own_supply", r["bag"] == 0 and r["supply_used"] >= 1 and r["need_min"] <= 30 and r["stock_used"] == 0 and r["job_kept"], r)
    # standing on the stockpile when the order comes / order given again and again while already delivering
    r = await t3_case("e", u, rk, patch, TH, W, 77.0, True, standing=True)
    ok("t3_order_while_standing_on_stockpile", r["bag"] == 0 and r["need_min"] < 10 and r["job_kept"], r)
    r = await t3_case("f", u, rk, patch, TH, W, 77.0, True, dupes=5)
    H.R["numbers"]["t3_f"] = r
    ok("t3_same_order_5_times_in_a_row", r["bag"] == 0 and r["need_min"] < 10 and r["stock_used"] >= 2 and r["job_kept"], r)
    # the second unit, plants, order given while already delivering (full bag of 10)
    r = await t3_case("g", U[1], rk, patch, HU, P, 77.0, True, bag=3, dupes=2)
    ok("t3_full_bag_hungry_then_second_order", r["bag"] == 0 and r["need_min"] < 10 and r["job_kept"], r)
    # nothing selected / all selected
    pc().clear_selection()
    ok("t3_nothing_selected_no_order", pc().issue_stockpile_order(patch) is False)
    GS.set_global_time_dilation(w, 1.0)


# ----------------------------------------------------------------------------------------------------------------- T4
async def run_collapse_states(w):
    U = CTX["U"]; patch = CTX["patch"]; rk = CTX["rk"]
    await calm(keep=tuple(U[:6]))
    GS.set_global_time_dilation(w, 1.0)
    pl = patch.get_actor_location()
    names = ["Idle", "Moving", "Gathering", "Resting", "Delivering", "Held"]
    us = U[:6]
    for i, u in enumerate(us):
        clear_supply(u); clear_bag(u)
        put(u, near(pl, 900 + 250 * i, 60 * i + 10))
    await H.sleep(0.6)
    far = near(pl, 4500, 200)
    us[1].move_to_location(far)
    us[2].gather_resource(rk)
    us[3].add_stamina(-us[3].get_stamina() + 5.0, True)
    us[4].add_carried(RT.WOOD, 3); us[4].order_deliver_to_stockpile(patch)
    us[5].set_held_still(True)
    await H.sleep(1.5)
    pre = [state(u) for u in us]
    H.R["numbers"]["collapse_pre_states"] = dict(zip(names, pre))
    # 99 % does nothing (one unit), 100 % collapses at once
    setneed(us[0], TH, 99.0)
    await H.sleep(1.0)
    ok("t4_99_percent_does_not_collapse", not us[0].is_collapsed(), [state(us[0]), need(us[0], W)])
    pos0 = [u.get_actor_location() for u in us]
    t0 = now()
    for i, u in enumerate(us): setneed(u, TH if i % 2 == 0 else HU, 100.0)
    tcol = {}
    dl = now() + 1.5
    while now() < dl and len(tcol) < 6:
        for i, u in enumerate(us):
            if i not in tcol and u.is_collapsed(): tcol[i] = round(now() - t0, 2)
        await H.sleep(0.03)
    H.R["numbers"]["collapse_seconds"] = {names[i]: v for i, v in tcol.items()}
    for i, n in enumerate(names):
        ok("t4_100_collapses_at_once_from_" + n, i in tcol and tcol[i] <= 0.3 and state(us[i]) == "Collapsed" and order(us[i]) == "NONE" and queued(us[i]) == "NONE" and us[i].get_gather_target() is None,
           [pre[i], tcol.get(i), state(us[i]), order(us[i])])
    # can't be ordered
    pos1 = [u.get_actor_location() for u in us]
    for u in us:
        u.move_to_location(near(pl, 3000, 120)); u.gather_resource(rk); u.order_deliver_to_stockpile(patch)
        u.consume_at_patch(patch); u.meet_nomad(us[0] if u is not us[0] else us[1])
    select(*us)
    pc().issue_move_order_to(near(pl, 3000, 150)); pc().issue_gather_order(rk); pc().issue_stockpile_order(patch)
    ok("t4_collapsed_can_be_selected", all(u.is_selected() for u in us), [u.is_selected() for u in us])
    await H.sleep(5.0)
    for i, n in enumerate(names):
        u = us[i]; moved = d2(u.get_actor_location(), pos1[i])
        ok("t4_collapsed_ignores_orders_and_stays_" + n, u.is_collapsed() and state(u) == "Collapsed" and order(u) == "NONE" and u.get_gather_target() is None and moved < 5.0,
           [state(u), order(u), round(moved, 1)])
    # all selected + RMB while collapsed: nothing errors (checked again by the log scan)
    pc().clear_selection()
    # get up: need below 100 -> up again
    for u in us: setneed(u, TH, 0.0); setneed(u, HU, 0.0)
    up = await until(lambda: all(not u.is_collapsed() and state(u) != "Collapsed" for u in us), 4.0)
    ok("t4_need_below_100_stands_up_again_all_states", up, [state(u) for u in us])
    await H.sleep(1.0)
    ok("t4_up_again_has_working_brain_takes_order", True if us[0].is_collapsed() is False else False)
    us[0].move_to_location(near(pl, 1200, 20)); await H.sleep(1.0)
    ok("t4_after_getting_up_accepts_a_move_order", state(us[0]) == "Moving" and d2(us[0].get_actor_location(), pos0[0]) > 0.0, state(us[0]))


async def make_collapsed(t, eff=TH, both=False, frozen=True):
    t.get_status().set_frozen(frozen)
    setneed(t, eff, 100.0)
    if both: setneed(t, HU if eff == TH else TH, 100.0)
    return await until(lambda: t.is_collapsed(), 2.0, 0.05)


async def rescue_case(name, helper, target, give, near_patch=False, dist=1000, deg=40, dil=1.0, hour=None, timeout=70.0):
    """give = 'supply' | 'bag' | 'stockpile'. Returns dict."""
    patch = CTX["patch"]
    await calm(keep=(helper, target))
    GS.set_global_time_dilation(CTX["w"], 1.0)
    clear_supply(helper); clear_bag(helper)
    for t in (W, P): set_stock(patch, t, 0)
    if give == "supply": helper.get_survival().add_supply(W, 1)
    elif give == "bag": helper.add_carried(W, 1)
    else: set_stock(patch, W, 3)
    base = near(patch.get_actor_location(), 600, 100) if give == "stockpile" else near(CTX["rk"].get_actor_location(), 900, 100)
    put(target, base); put(helper, near(base, dist, deg))
    helper.get_status().set_frozen(True); full_stam(helper)
    await H.sleep(0.8)
    if hour is not None: CTX["sky"].set_hour(hour); await H.sleep(2.5)  # QA 2026-12-24: let the sight (fog vision) follow the hour before the collapse
    if hour is not None:
        helper.set_held_still(True)
        for dg in (deg, 130, 220, 310, 0, 90, 180, 270):  # a teleport onto a spot without floor fails silently: try other sides until it is within the sight
            put(helper, near(target.get_actor_location(), dist, dg)); await H.sleep(0.2)
            if d2(helper.get_actor_location(), target.get_actor_location()) <= dist + 60.0: break  # QA 2026-12-24: the dark helper had wandered/landed 8-17 m away (read 792 and 1721 cm): hold it inside the sight until the collapse
    order_before = order(helper)  # MS2 T4: when the rescue is over the helper goes back to what it did, the player's order included
    await make_collapsed(target)
    if hour is not None: helper.set_held_still(False)
    dist0 = round(d2(helper.get_actor_location(), target.get_actor_location()))  # QA 2026-12-24: read, so a night red shows the real start distance
    GS.set_global_time_dilation(CTX["w"], dil)
    t0 = now(); seen = set(); s0 = stock(patch, W)
    lat = {}
    def watch():
        seen.add(state(helper))
        if "go" not in lat and d2(helper.get_actor_location(), target.get_actor_location()) < 300.0: lat["go"] = round(now() - t0, 1)
        return not target.is_collapsed()
    up = await until(watch, timeout * dil)
    t_up = now() - t0
    GS.set_global_time_dilation(CTX["w"], 1.0)
    CTX.setdefault("rescue_secs", {})[name] = round(t_up, 1) if up else None
    return dict(up=up, seconds=round(t_up, 1), dist_at_collapse=dist0, helper_arrives_after=lat.get("go"), helper_order_before=order_before, helper_order_after=order(helper), thirsty=need(target, W), helper_states=sorted(seen), helper_supply=helper.get_survival().get_supply(W),
                helper_bag=helper.get_carried_amount(W), stock_used=s0 - stock(patch, W), target_state=state(target), log=logs(target, 3), hlog=logs(helper, 3))


async def run_rescue(w):
    U = CTX["U"]
    H_, T_ = U[0], U[1]
    r = await rescue_case("supply", H_, T_, "supply")
    H.R["numbers"]["rescue_supply"] = r
    # T4 (MS3): one unit relieves 75 %, so a rescued nomad is at 100 - 75 = 25 (was 75 when a rescue gave 25)
    ok("t4_rescue_own_supply", r["up"] and abs(r["thirsty"] - 25.0) <= 1.5 and r["helper_supply"] == 0 and r["helper_arrives_after"] is not None, r)
    # MS2 T4 replaced "free again = no order": the helper returns to what it did before, an order included (the leftover RMB order of an earlier case stays)
    ok("t4_helper_is_free_again_after_autonomous_rescue", r["helper_order_after"] == r["helper_order_before"], [r["helper_order_before"], r["helper_order_after"]])
    r = await rescue_case("bag", H_, T_, "bag")
    ok("t4_rescue_from_helpers_bag", r["up"] and abs(r["thirsty"] - 25.0) <= 1.5 and r["helper_bag"] == 0, r)
    r = await rescue_case("stockpile", H_, T_, "stockpile")
    ok("t4_rescue_from_stockpile", r["up"] and abs(r["thirsty"] - 25.0) <= 1.5 and r["stock_used"] >= 1 and r["helper_arrives_after"] is not None, r)
    r = await rescue_case("supply16", H_, T_, "supply", dil=16.0, timeout=30.0)
    ok("t4_rescue_at_16x", r["up"] and abs(r["thirsty"] - 25.0) <= 1.5, r)
    r = await rescue_case("night", H_, T_, "supply", hour=0.0, dist=200)  # MS2 T4: in the dark a nomad sees a collapsed one only 4 m away: helper 2 m off (QA 2026-12-24 final regression: 3 m was the edge of the 3 m dark sight, 299 cm failed once in 3 runs)
    CTX["sky"].set_hour(12.0)
    ok("t4_rescue_at_night", r["up"] and abs(r["thirsty"] - 25.0) <= 1.5, r)
    lat = {k: v for k, v in CTX.get("rescue_secs", {}).items()}
    H.R["numbers"]["rescue_seconds_by_case"] = lat
    ok("t4_every_rescue_within_60s_of_collapse", len(lat) == 5 and all(v is not None and v <= 60.0 for v in lat.values()), lat)
    # state tag: the helper's UnitState should read Rescuing while it works (the note says tag Unit.State.Rescuing; IsRescuing() reads it)
    await calm(keep=(H_, T_))
    clear_supply(H_); clear_bag(H_); H_.get_survival().add_supply(W, 1)
    put(T_, near(CTX["rk"].get_actor_location(), 900, 100)); put(H_, near(T_.get_actor_location(), 1000, 40)); await H.sleep(0.6)
    await make_collapsed(T_)
    tags = set(); pos0 = H_.get_actor_location(); mx = [0.0]
    def w2():
        tags.add(state(H_)); mx[0] = max(mx[0], d2(H_.get_actor_location(), pos0)); return not T_.is_collapsed()
    await until(w2, 40.0)
    ok("t4_helper_unit_state_reads_Rescuing_while_helping", "Rescuing" in tags, [sorted(tags), "walked_cm", round(mx[0])])
    # a hungry nomad: plants rescue
    await calm(keep=(H_, T_))
    clear_supply(H_); H_.get_survival().add_supply(P, 1)
    put(T_, near(CTX["rk"].get_actor_location(), 900, 100)); put(H_, near(T_.get_actor_location(), 900, 10)); await H.sleep(0.6)
    await make_collapsed(T_, HU)
    ok_up = await until(lambda: not T_.is_collapsed(), 40.0)
    ok("t4_rescue_plants_for_hungry", ok_up and abs(need(T_, P) - 25.0) <= 1.5, [need(T_, P), state(T_)])
    # helper farther than 30 m (RescueRange 3000 cm), free, has supply: does NOT go by itself; a sent one does (RMB), any distance
    await calm(keep=(H_, T_))
    clear_supply(H_); H_.get_survival().add_supply(W, 1)
    rs = res_list(w, "ROCK") + res_list(w, "WOOD") + res_list(w, "WATER") + res_list(w, "PLANTS")
    best = (0.0, None, None)
    for a in rs[:40]:
        for b in rs[:40]:
            d = d2(a.get_actor_location(), b.get_actor_location())
            if d > best[0]: best = (d, a, b)
    H.R["numbers"]["farthest_resource_pair_m"] = round(best[0] / 100.0, 1)
    if best[0] > 3400.0:
        put(T_, near(best[1].get_actor_location(), 300, 0)); put(H_, near(best[2].get_actor_location(), 300, 0))
        # A job kept from before the teleport would walk it back past the collapsed nomad, where it may rightly see it (15 m).
        H_.clear_gather_target(); clear_bag(H_); await H.sleep(0.8)
        dist = d2(T_.get_actor_location(), H_.get_actor_location()) / 100.0
        await make_collapsed(T_)
        dmin = [d2(H_.get_actor_location(), T_.get_actor_location())]
        h_snap = set(H_.get_activity_log().get_lines()); rescuing = [False]
        def far_watch():
            dmin[0] = min(dmin[0], d2(H_.get_actor_location(), T_.get_actor_location()))
            # QA final regression: judge the RESCUE (state Rescuing or a "help" line), not just a walk toward the target: a free nomad that walks to a resource of its own choice may pass by
            if state(H_) == "Rescuing" or any(("help" in l.lower() or "rescu" in l.lower()) and l not in h_snap for l in H_.get_activity_log().get_lines()):
                if not rescuing[0]: H.R["numbers"]["far_helper_set_out_at_m"] = round(d2(H_.get_actor_location(), T_.get_actor_location()) / 100.0, 1)
                rescuing[0] = True
            return False
        await until(far_watch, 25.0)
        gone = rescuing[0]; H.R["numbers"]["far_helper_walked_toward_target_cm"] = round(dist * 100.0 - dmin[0])
        ok("t4_helper_beyond_30m_does_not_go_by_itself", (not gone) and T_.is_collapsed() and dist > 31.0, [gone, round(dist, 1), round(dmin[0] / 100.0, 1), logs(H_, 5), state(H_)])
        select(H_)
        sent = pc().issue_meet_order(T_)
        got = await until(lambda: not T_.is_collapsed(), 60.0)
        ok("t4_sent_with_rmb_goes_any_distance", sent and got and abs(need(T_, W) - 25.0) <= 1.5, [sent, got, round(dist, 1), need(T_, W), logs(H_, 3)])
        await H.sleep(2.0)
        ok("t4_rmb_rescue_order_ends_afterwards", order(H_) == "NONE", [order(H_), state(H_)])
    else:
        ok("t4_helper_beyond_30m_does_not_go_by_itself", False, "map too small: farthest resource pair %.0f cm" % best[0])
        ok("t4_sent_with_rmb_goes_any_distance", False, "same")


def helped(h): return sum("Going to help" in l for l in h.get_activity_log().get_lines())


async def run_single_rescuer(w):
    U = CTX["U"]; rk = CTX["rk"]
    T_ = U[1]; hs = [U[2], U[3], U[4]]
    for rounds in ("none", "order_first_away"):
        await calm(keep=(T_, *hs))
        put(T_, near(rk.get_actor_location(), 900, 100)); await H.sleep(0.4)
        for i, h in enumerate(hs):
            clear_supply(h); clear_bag(h); h.get_survival().add_supply(W, 1)
            put(h, near(T_.get_actor_location(), 800 + 200 * i, 30 + 100 * i)); full_stam(h)
        await H.sleep(0.8)
        d0 = [d2(h.get_actor_location(), T_.get_actor_location()) for h in hs]
        snap = [set(h.get_activity_log().get_lines()) for h in hs]
        await make_collapsed(T_)
        t0 = now(); went = []; first = None; moved_at = None; second = None
        dl = now() + 100.0
        while now() < dl and T_.is_collapsed():
            go = [i for i, h in enumerate(hs) if any("Going to help" in l and l not in snap[i] for l in h.get_activity_log().get_lines())]
            for i in go:
                if i not in went: went.append(i)
            if rounds == "order_first_away" and first is None and went:
                first = went[0]
                hs[first].move_to_location(near(hs[first].get_actor_location(), 2500, 250)); moved_at = now()
            if moved_at is not None and second is None and len(went) > 1: second = now() - moved_at
            await H.sleep(0.1)
        await until(lambda: not T_.is_collapsed(), 20.0)
        H.R["numbers"]["single_rescuer_" + rounds] = dict(target_log=logs(T_, 3), helper_logs=[logs(h, 2) for h in hs], went=went, second=None if second is None else round(second, 1), saved=not T_.is_collapsed(), after_s=round(now() - t0, 1))
        if rounds == "none":
            # MS3 T3: ONE helper fetches and the others keep working (the MS2 rule "every free nomad goes" is gone): the 3 helpers stand 8, 10 and 12 m away
            ok("t4_three_free_helpers_all_go_and_it_is_saved", len(went) == 1 and not T_.is_collapsed(), [went, round(now() - t0, 1)])
        else:
            ok("t4_ordered_away_another_starts_within_2s", first is not None and second is not None and second <= 2.5 and not T_.is_collapsed(), [went, None if second is None else round(second, 1)])
    # restore: the one we sent away walks back later on its own; hold it
    await calm()


async def run_two_needs(w):
    U = CTX["U"]; rk = CTX["rk"]
    T_, H_ = U[9], U[8]
    await calm(keep=(T_, H_))
    clear_supply(H_); clear_bag(H_); H_.get_survival().add_supply(W, 1); H_.get_survival().add_supply(P, 1)
    put(T_, near(rk.get_actor_location(), 900, 100)); put(H_, near(T_.get_actor_location(), 900, 10)); full_stam(H_)
    await H.sleep(0.8)
    await make_collapsed(T_, TH, both=True)
    t0 = now()
    first = await until(lambda: need(T_, W) < 100.0 or need(T_, P) < 100.0, 60.0)
    t1 = now() - t0
    mid_state = (T_.is_collapsed(), need(T_, W), need(T_, P), round(T_.get_seconds_until_death(), 1))
    await H.sleep(0.5)
    second = await until(lambda: not T_.is_collapsed(), 60.0)
    t2 = now() - t0
    ok("t4_both_needs_100_up_only_after_second_unit", first and mid_state[0] and second and need(T_, W) <= 75.5 and need(T_, P) <= 75.5,
       [mid_state, round(t1, 1), round(t2, 1), need(T_, W), need(T_, P), logs(T_, 4)])
    ok("t4_first_unit_restarts_death_timer", mid_state[3] > 170.0, mid_state)
    # a second collapse behaves the same (timer starts over, no stuck pose after getting up)
    await calm(keep=(T_,))
    await make_collapsed(T_)
    ok("t4_second_collapse_same_again", T_.is_collapsed() and T_.get_seconds_until_death() > 170.0 and state(T_) == "Collapsed", [state(T_), round(T_.get_seconds_until_death(), 1)])
    setneed(T_, TH, 0.0); setneed(T_, HU, 0.0)
    await until(lambda: not T_.is_collapsed(), 3.0)
    ok("t4_second_getup_not_stuck", state(T_) != "Collapsed" and state(T_) != "Dead" and not T_.is_collapsed(), state(T_))


async def run_ordered_gatherer(w):
    U = CTX["U"]; rk = CTX["rk"]
    G, T_ = U[10], U[11]
    await calm(keep=(G, T_))
    clear_supply(G); clear_bag(G); G.get_survival().add_supply(W, 1); full_stam(G)
    put(G, near(rk.get_actor_location(), 200)); put(T_, near(rk.get_actor_location(), 1300, 100)); await H.sleep(0.8)
    select(G); pc().issue_gather_order(rk)
    await until(lambda: G.get_working_resource() == rk, 20.0)
    await make_collapsed(T_)
    select(G)
    sent = pc().issue_meet_order(T_)
    seen = set()
    got = await until(lambda: (seen.add(state(G)) or True) and not T_.is_collapsed(), 25.0)
    back = await until(lambda: G.get_gather_target() == rk and state(G) in ("Gathering", "Moving"), 25.0)
    await H.sleep(1.0)
    ok("t4_ordered_gatherer_rescues_and_resumes_same_job", sent and got and back, [sent, got, sorted(seen), G.get_gather_target() == rk, state(G)])
    ok("t4_after_rescue_job_still_counts_as_ordered", order(G) == "GATHER", [order(G), "queued", queued(G)])


async def run_death(w):
    U = CTX["U"]; rk = CTX["rk"]
    T_ = U[5]
    others = [u for u in alive() if u is not T_]
    await calm(keep=(T_,))
    put(T_, near(rk.get_actor_location(), 1400, 100)); await H.sleep(0.5)
    sel0 = U[6]
    # collapsed and unfrozen, nobody can help (everyone else is held still): dies at 180 s +-1 (game seconds)
    rows_before = hud_rows()
    GS.set_global_time_dilation(w, 4.0)
    await make_collapsed(T_, TH, frozen=False)
    left0 = T_.get_seconds_until_death()
    g0 = now()
    pos = T_.get_actor_location()
    select(T_)
    dead = await until(lambda: T_.is_dead(), 80.0 * 4.0, 0.25)
    secs = now() - g0
    GS.set_global_time_dilation(w, 1.0)
    H.R["numbers"]["death_seconds_default"] = [round(left0, 1), round(secs, 1)]
    ok("t4_no_help_dies_after_180s", dead and abs(secs - 180.0) <= 1.5 and 178.5 <= left0 <= 180.1, [round(left0, 1), round(secs, 1)])
    ok("t4_dead_is_not_collapsed_and_state_dead", not T_.is_collapsed() and state(T_) == "Dead", [state(T_), T_.is_collapsed()])
    CTX["dead1"] = T_
    # shorter setting: 5 s
    T2 = U[6]
    await calm(keep=(T2,))
    T2.get_survival().set_editor_property("collapse_seconds_to_death", 5.0)
    put(T2, near(rk.get_actor_location(), 1500, 200)); await H.sleep(0.5)
    select(T2)
    g0 = now(); await make_collapsed(T2, HU, frozen=False)
    d5 = await until(lambda: T2.is_dead(), 12.0, 0.05); secs = now() - g0
    ok("t4_death_time_setting_5s", d5 and abs(secs - 5.0) <= 1.0, [round(secs, 2)])
    CTX["dead2"] = T2
    await H.sleep(0.5)
    for D in (T_, T2):
        n = D.get_name()
        ok("t4_dead_not_in_selection_" + n, D not in list(pc().get_selected_units()) and not D.is_selected(), [D.is_selected()])
        select(D)
        ok("t4_dead_cannot_be_selected_again_" + n, D not in list(pc().get_selected_units()) and not D.is_selected())
    # controller gone, stays put, ignores orders
    p1 = T_.get_actor_location(); await H.sleep(0.2)
    A = U[7]
    await calm(keep=(A,))
    select(A)
    ok("t4_dead_meet_order_does_nothing", pc().issue_meet_order(T_) is False and order(A) == "NONE", [order(A)])
    T_.move_to_location(near(rk.get_actor_location(), 3000, 0)); T_.gather_resource(rk)
    await H.sleep(2.0)
    ok("t4_dead_body_ignores_orders_and_stays", d2(T_.get_actor_location(), p1) < 5.0 and T_.get_controller() is None, [round(d2(T_.get_actor_location(), p1), 1), T_.get_controller()])
    ok("t4_dead_collision_off", T_.get_actor_enable_collision() is False)
    # a nomad ordered across passes over the body
    here = T_.get_actor_location()
    put(A, ue.Vector(here.x - 500, here.y, here.z + 40)); await H.sleep(0.5)
    goal = ue.Vector(here.x + 500, here.y, here.z)
    A.move_to_location(goal)
    reached = await until(lambda: d2(A.get_actor_location(), goal) < 150.0, 25.0)
    ok("t4_ordered_nomad_passes_over_dead_body", reached, round(d2(A.get_actor_location(), goal)))
    ok("t4_dead_log_line", any("Died of" in l for l in logs(T_, 8)), logs(T_, 3))
    # one count check: dead nomads stay in the HUD list (MS2 T5): 'dead' flag the list filters on (the widget itself is lane B's test)
    await H.sleep(1.0)
    rows_after = hud_rows()
    H.R["numbers"]["hud_list_rows_before_after_two_deaths"] = [rows_before, rows_after]
    ok("t4_hud_list_keeps_dead_nomads_as_dead_rows", rows_before == 12 and rows_after == 12, [rows_before, rows_after])  # MS2 T5: dead nomads stay in the list (name + Dead); was 12 -> 10 in MS1
    ok("t4_dead_counted_by_is_dead_for_hud_filter", T_.is_dead() and T2.is_dead() and sum(1 for u in U if u.is_dead()) == 2, [sum(1 for u in U if u.is_dead())])
    # all selected, RMB everywhere with two dead + others held: no crash
    for u in alive(): u.set_held_still(False)
    c = pc(); c.clear_selection()
    for u in U: c.select_unit(u, True)
    n_sel = len(list(c.get_selected_units()))
    c.issue_stockpile_order(CTX["patch"]); c.issue_gather_order(rk); c.issue_move_order_to(near(CTX["patch"].get_actor_location(), 800, 0))
    await H.sleep(1.0)
    ok("t4_all_selected_dead_never_in_selection_and_orders_fine", n_sel == len(alive()) and all(not u.is_dead() for u in c.get_selected_units()), [n_sel, len(alive())])
    c.clear_selection()


# ----------------------------------------------------------------------------------------------------------------- round 1 (build 6)
async def run_seek(w):
    """Producer: read at runtime that stockpile_seek_radius and resource_seek_radius are 10000, not 1500 (BP_NomadsUnit saves no value)."""
    vals = {}
    for u in CTX["U"]:
        sv = u.get_survival()
        vals[u.get_name()] = [sv.get_editor_property("stockpile_seek_radius"), sv.get_editor_property("resource_seek_radius")]
    H.R["numbers"]["seek_radii"] = vals
    ok("r1_seek_radius_is_10000_not_1500_all_12", len(vals) == 12 and all(v == [10000.0, 10000.0] for v in vals.values()), sorted(set(tuple(v) for v in vals.values())))


async def place_near(T_, pos, dist=1200):
    """Teleport T_ about `dist` from pos; a spot with no floor is skipped (the teleport silently fails). Returns True when it is within 15 m."""
    for deg in (90, 270, 0, 180, 45, 135, 225, 315):
        put(T_, near(pos, dist, deg)); await H.sleep(0.15)
        if d2(T_.get_actor_location(), pos) <= 1500.0: return True
    return False


async def free_helper_case(mode, h, T_, wk):
    """A FREE helper (no order) busy with `mode` must read Rescuing and walk toward a collapsed nomad within ~2 s at 1x."""
    w = CTX["w"]; rk = CTX["rk"]
    keep = (h, T_, wk) if mode == "watching" else (h, T_)
    await calm(keep=keep)
    GS.set_global_time_dilation(w, 1.0)
    clear_supply(h); clear_bag(h); h.get_survival().add_supply(W, 1)
    h.get_status().set_frozen(False); full_stam(h)
    T_.set_held_still(True)
    rl = rk.get_actor_location()
    want = {"gathering": "Gathering", "wandering": "Wandering", "watching": "Watching", "resting": "Resting"}[mode]
    watch_keys = [("watch_chance", 1.0), ("watch_decision_interval", 0.2), ("watch_min_seconds", 30.0), ("watch_max_seconds", 30.0)]
    if mode == "gathering": put(h, near(rl, 200))
    elif mode == "watching":
        wk.get_status().set_frozen(True); wk.set_held_still(False)
        put(wk, near(rl, 200)); await H.sleep(0.4); wk.gather_resource(rk)
        await until(lambda: wk.get_working_resource() == rk, 20.0)
        for k, v in watch_keys: h.set_editor_property(k, v)
        h.clear_gather_target(); h.move_to_location(near(wk.get_actor_location(), 300, 200))
    elif mode == "wandering":
        # a wanderer takes any resource within ResourceSightRadius (5 m) at once, so stand 10+ m from every resource
        rs_all = [r.get_actor_location() for r in GS.get_all_actors_of_class(w, ue.NomadsResource)]
        pl = CTX["patch"].get_actor_location(); spot = None
        for dist in (1500, 2000, 2500, 3000, 3500, 4000):
            for deg in range(0, 360, 20):
                c = near(pl, dist, deg)
                if min(d2(c, q) for q in rs_all) < 1000.0: continue
                put(h, c); await H.sleep(0.15)
                if d2(h.get_actor_location(), c) < 60.0: spot = c; break
            if spot is not None: break
        H.R["numbers"]["r1_wander_spot_found"] = spot is not None
    else: put(h, near(rl, 900, 100))
    await H.sleep(0.5)
    if mode == "resting": h.add_stamina(-h.get_stamina() + 0.2 * h.get_max_stamina(), True)
    if mode == "watching":
        await until(lambda: state(h) == "Idle", 30.0, 0.1); h.add_stamina(80 - h.get_stamina(), True)
    def reached():
        if mode in ("wandering", "watching") and state(h) == "Gathering": h.clear_gather_target()   # keep it from taking a job of its own
        return state(h) == want and order(h) == "NONE"
    GS.set_global_time_dilation(w, 1.0 if mode == "watching" else 4.0)
    got = await until(reached, (30.0 if mode == "watching" else 300.0) * (1 if mode == "watching" else 4), 0.05)
    GS.set_global_time_dilation(w, 1.0)
    if mode == "watching":
        for k, v in (("watch_chance", 0.3), ("watch_decision_interval", 5.0), ("watch_min_seconds", 60.0), ("watch_max_seconds", 180.0)): h.set_editor_property(k, v)
    if not got:
        for n in ("rescues_within_2s", "walks_within_2s", "target_saved", "free_again_after"):
            ok("r1_free_%s_%s" % (mode, n), False, "never reached %s with no order (state %s, order %s)" % (want, state(h), order(h)))
        return
    placed = await place_near(T_, h.get_actor_location())
    mode_at = state(h); stam = round(100.0 * h.get_stamina() / h.get_max_stamina(), 1)
    t0 = now(); d0 = d2(h.get_actor_location(), T_.get_actor_location())
    await make_collapsed(T_)
    t_res = None; t_move = None; tags = []
    while now() - t0 < 4.0:
        s = state(h)
        if not tags or tags[-1] != s: tags.append(s)
        if t_res is None and s == "Rescuing": t_res = round(now() - t0, 2)
        if t_move is None and d2(h.get_actor_location(), T_.get_actor_location()) <= d0 - 100.0: t_move = round(now() - t0, 2)
        if t_res is not None and t_move is not None: break
        await H.sleep(0.05)
    up = await until(lambda: not T_.is_collapsed(), 60.0)
    t_up = round(now() - t0, 1)
    await H.sleep(2.0)
    H.R["numbers"]["r1_free_" + mode] = dict(placed=placed, mode_at_collapse=mode_at, stamina_pct=stam, d0_m=round(d0 / 100.0, 1), t_rescuing=t_res, t_walking=t_move, states=tags, up_after=t_up if up else None, order_after=order(h), state_after=state(h), thirsty=need(T_, W), log=logs(h, 3))
    ok("r1_free_%s_rescues_within_2s" % mode, placed and mode_at == want and t_res is not None and t_res <= 2.5, [placed, mode_at, t_res, tags, round(d0 / 100.0, 1)])
    ok("r1_free_%s_walks_within_2s" % mode, t_move is not None and t_move <= 3.0, [t_move, tags])
    ok("r1_free_%s_target_saved" % mode, up and abs(need(T_, W) - 75.0) <= 1.5, [up, t_up, need(T_, W)])
    ok("r1_free_%s_free_again_after" % mode, order(h) == "NONE" and state(h) != "Rescuing", [order(h), state(h)])


async def run_round1(w):
    U = CTX["U"]
    for mode in _os.environ.get("QA_MODES", "gathering,wandering,watching,resting").split(","):
        await free_helper_case(mode, U[0], U[1], U[2])


# ----------------------------------------------------------------------------------------------------------------- soak
async def soak(w):
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    sky = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)[0]
    day = float(sky.get_editor_property("day_seconds"))
    target = 2.0 * day
    for u in U:
        u.get_status().set_frozen(False)
    n = {"collapses": 0, "rescues": 0, "deaths": 0, "collapse_events": [], "snapshots": []}
    next_snap = 0.0
    was = {u.get_name(): False for u in U}
    dead_seen = set()
    GS.set_global_time_dilation(w, 16.0)
    g0 = GS.get_time_seconds(w); r0 = time.time()
    snap = []
    while GS.get_time_seconds(w) - g0 < target and time.time() - r0 < 420.0:
        if GS.get_time_seconds(w) - g0 >= next_snap:
            next_snap += 150.0
            n["snapshots"].append(dict(t=round(GS.get_time_seconds(w) - g0), hour=round(sky.get_editor_property("hour"), 1),
                units={u.get_name().replace("BP_NomadsUnit_C_", "u"): [state(u), need(u, W), need(u, P), u.get_survival().get_supply_total(), u.get_carried_total()] for u in U if not u.is_dead()}))
        for u in U:
            nm = u.get_name()
            if u.is_dead():
                if nm not in dead_seen:
                    dead_seen.add(nm); n["deaths"] += 1
                    n["collapse_events"].append((nm, "died", round(GS.get_time_seconds(w) - g0)))
                was[nm] = False
                continue
            c = u.is_collapsed()
            if c and not was[nm]:
                n["collapses"] += 1; n["collapse_events"].append((nm, "collapsed", round(GS.get_time_seconds(w) - g0)))
            if (not c) and was[nm]:
                n["rescues"] += 1; n["collapse_events"].append((nm, "rescued", round(GS.get_time_seconds(w) - g0)))
            was[nm] = c
        await H.sleep(0.1)
    GS.set_global_time_dilation(w, 1.0)
    done = GS.get_time_seconds(w) - g0
    n["game_seconds"] = round(done); n["real_seconds"] = round(time.time() - r0); n["day_seconds"] = day
    n["alive_end"] = sum(1 for u in U if not u.is_dead())
    n["need_end"] = {u.get_name(): [need(u, W), need(u, P)] for u in U if not u.is_dead()}
    H.R["numbers"]["soak_2days_16x_no_orders"] = n
    ok("soak_ran_two_game_days", done >= target - 1.0, [round(done), target])
    ok("r1_soak_most_of_the_tribe_lives", n["alive_end"] > 6, [n["alive_end"], n["collapses"], n["rescues"], n["deaths"]])


async def run_a():
    w = await H.start_pie(3.0)
    if not w:
        H.R["errors"].append("PIE 1 did not start"); return
    CTX["w"] = w
    try:
        U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
        CTX["U"] = U
        CTX["sky"] = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)[0]
        CTX["sky"].set_editor_property("hold_clock", True); CTX["sky"].set_hour(12.0)
        ok("twelve_nomads", len(U) == 12, len(U))
        no_boredom(U)
        await H.sleep(2.0)
        import os
        case = os.environ.get("QA_CASE", "")
        CTX["patch"] = GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)[0]
        CTX["rk"] = min(res_list(w, "ROCK"), key=lambda r: d2(r.get_actor_location(), CTX["patch"].get_actor_location()))
        if case:
            for c in case.split(","):
                await {"single": run_single_rescuer, "death": run_death, "gatherer": run_ordered_gatherer, "two": run_two_needs, "seek": run_seek, "round1": run_round1, "rescue": run_rescue}[c](w)
        else:
            await run_t3(w)
            await run_collapse_states(w)
            await run_rescue(w)
            await run_single_rescuer(w)
            await run_two_needs(w)
            await run_ordered_gatherer(w)
            await run_death(w)
        H.R["numbers"]["results_a"] = "done"
    finally:
        GS.set_global_time_dilation(w, 1.0)
        await H.end_pie()


async def body():
    import os
    only = os.environ.get("QA_ONLY", "")
    if only != "soak":
        await run_a()
    if only == "a" or os.environ.get("QA_CASE"):
        return
    w = await H.start_pie(3.0)
    if not w:
        H.R["errors"].append("PIE 2 did not start"); return
    CTX["w"] = w
    try:
        await soak(w)
    finally:
        GS.set_global_time_dilation(w, 1.0)


H.start(body, RESULT)
