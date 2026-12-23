# MS1 T13 (nomad names) + T12 (one activity-log line per action). HEADLESS, written by QA 2026-12-23.
# User's words: T13 "Randomly generate some names upon level start." Done when: 12 different nature words at every start, the same name in
# the list, panel, label and log.  T12 "Activity Log: Combine similar entries such as 'Rested to 100%' and 'Resting for X s'. Instead, the
# entry should read 'Rested to 100% by resting for X s'." Done when: that one line; the same for other pairs; no pair left for one action.
# Run: Notes/qa-harness/run_headless.ps1 (see Notes/unreal-mcp-lessons.md "Headless Editor tests"). PIE only, nothing saved.
# PIE 1 = names + HUD + one case per action + 3-min mixed scan. PIE 2 = names only (must differ from PIE 1). Env QA_CASE=a,b,... runs only those log cases.
# Result: nomads_v1/Saved/QA/ms1-t12-t13/result.json
import math, re, sys, os
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = ue.GameplayStatics
ok = H.ok
RT = ue.NomadsResourceType
SE = ue.NomadsStatusEffect
W, P, ROCK, WOOD = RT.WATER, RT.PLANTS, RT.ROCK, RT.WOOD
TH, HU = SE.THIRSTY, SE.HUNGRY
RESULT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t12-t13/result.json"
CTX = {}
PAIR_RE = re.compile(r"\b(Resting|Gathering|Delivering|Consuming|Moving|Meeting|Watching|Rescuing|Collapsed|Surviving|Heading) for [\d.]+ s")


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
def lines(u): return list(u.get_activity_log().get_lines())
def now(): return GS.get_time_seconds(CTX["w"])
def alive(): return [u for u in CTX["U"] if not u.is_dead()]
def full_stam(u): u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)
def set_stam(u, p): u.add_stamina(p / 100.0 * u.get_max_stamina() - u.get_stamina(), True)
def stock(patch, t): return patch.get_stored_amount(t)
def set_stock(patch, t, n):
    patch.withdraw(t, patch.get_stored_amount(t))
    if n: patch.deposit(t, n)
def clear_supply(u):
    sv = u.get_survival()
    for t in (W, P):
        while sv.get_supply(t) > 0: sv.consume_from_supply(t)
def clear_bag(u):
    for t in (ROCK, W, P, WOOD):
        n = u.get_carried_amount(t)
        if n: u.add_carried(t, -n)
def pc(): return GS.get_player_controller(CTX["w"], 0)
def select(*us):
    c = pc(); c.clear_selection()
    for u in us: c.select_unit(u, True)
def new_lines(u, base): return [l for l in lines(u) if l not in base]
def strip(l): return re.sub(r"^\[\d+:\d+\] ", "", l)


async def until(pred, timeout, step=0.1):
    t = 0.0
    while t < timeout:
        if pred(): return True
        await H.sleep(step); t += step
    return pred()


async def calm(keep=()):
    """Everybody alive: needs 0, status frozen, tools down, held still. `keep` stay free."""
    for u in alive():
        st = u.get_status(); st.set_frozen(True)
        for e in (TH, HU): st.set_amount(e, 0.0)
        if u not in keep: u.clear_gather_target()
    await H.sleep(0.7)
    for u in alive():
        u.set_held_still(u not in keep)
        if u in keep: full_stam(u)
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


# ------------------------------------------------------------------------------------------------------------------ T13 names
def words_of(u):
    return [str(x) for x in u.get_editor_property("name_words")]


def check_names(w, tag):
    U = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    names = {u.get_name(): str(u.get_nomad_name()) for u in U}
    vals = list(names.values())
    WL = words_of(U[0])
    H.R["numbers"]["names_" + tag] = names
    H.R["numbers"]["name_words_count"] = len(WL)
    ok(tag + "_twelve_nomads", len(U) == 12, len(U))
    ok(tag + "_all_names_different", len(set(vals)) == len(vals), vals)
    ok(tag + "_every_name_is_a_listed_nature_word", all(v in WL for v in vals), [v for v in vals if v not in WL])
    ok(tag + "_no_nomad_N_fallback", not any(re.match(r"^Nomad \d+$", v) for v in vals), vals)
    return U, names


def widget_texts(w):
    """All text in the live HUD pieces: list rows, bars. Returns dict name->list of strings. Headless HUD may not exist: caller records."""
    out = {"rows": [], "bars": [], "huds": 0}
    try:
        huds = ue.WidgetLibrary.get_all_widgets_of_class(w, ue.NomadsHudWidget, True)
        out["huds"] = len(huds)
    except Exception as e:
        out["err_hud"] = repr(e)[:80]
    for cls, key in (("NomadsListRowWidget", "rows"), ("NomadsBarsWidget", "bars")):
        try:
            for x in ue.WidgetLibrary.get_all_widgets_of_class(w, getattr(ue, cls), False):
                t = H.widget_named(x, "NameText")
                if t: out[key].append(str(t.get_text()))
        except Exception as e:
            out["err_" + key] = repr(e)[:80]
    return out


async def names_in_hud(w, U, names):
    hud = None
    try:
        huds = ue.WidgetLibrary.get_all_widgets_of_class(w, ue.NomadsHudWidget, True)
        hud = huds[0] if huds else None
    except Exception as e:
        H.R["numbers"]["hud_err"] = repr(e)[:100]
    await H.sleep(1.0)
    tx = widget_texts(w)
    H.R["numbers"]["hud_texts_sample"] = {k: (v[:14] if isinstance(v, list) else v) for k, v in tx.items()}
    vals = set(names.values())
    if tx["rows"]:
        ok("t13_list_rows_show_the_same_names", set(tx["rows"]) == vals, [sorted(vals - set(tx["rows"])), sorted(set(tx["rows"]) - vals)])
    else:
        H.R["numbers"]["list_rows_not_readable_headless"] = True
    if tx["bars"]:
        ok("t13_bars_show_names_of_units", set(tx["bars"]) <= vals and len(tx["bars"]) >= 1, sorted(set(tx["bars"]) - vals))
    else:
        H.R["numbers"]["bars_not_readable_headless"] = True
    # info + portrait panel: select each unit in turn, read the two name texts
    if hud:
        bad = []; n = 0
        info = H.widget_named(hud, "InfoNameText"); por = H.widget_named(hud, "PortraitNameText")
        for u in U[:6]:
            select(u); await H.sleep(0.5)
            a = str(info.get_text()) if info else None; b = str(por.get_text()) if por else None
            n += 1
            if not (a == names[u.get_name()] or b == names[u.get_name()]): bad.append((u.get_name(), names[u.get_name()], a, b))
        ok("t13_panel_name_matches_selected_unit", n > 0 and not bad, bad)
        select()
    # log: the name another nomad prints is the same word (a meet order logs the target's name)
    return hud


async def meet_log_name(U, names):
    a, b = U[0], U[1]
    await calm(keep=(a, b))
    a.get_status().set_frozen(False)
    put(b, near(a.get_actor_location(), 1200, 30)); await H.sleep(0.5)
    base = set(lines(a))
    select(a); sent = pc().issue_meet_order(b)
    await until(lambda: any("Met " in l for l in new_lines(a, base)), 40.0)
    nl = new_lines(a, base)
    ok("t13_log_line_uses_the_same_name", sent and any(names[b.get_name()] in l for l in nl), [names[b.get_name()], nl[:3]])


# ------------------------------------------------------------------------------------------------------------------ T12 cases
async def case_rest(w, U):
    u = U[2]
    await calm(keep=(u,)); u.get_status().set_frozen(False)
    base = set(lines(u)); set_stam(u, 24)
    got = await until(lambda: any("by resting for" in l for l in new_lines(u, base)), 60.0)
    await H.sleep(0.5)
    nl = [strip(l) for l in new_lines(u, base)]
    H.R["numbers"]["t12_rest_lines"] = nl
    ok("t12_rest_one_line_rested_to_100_by_resting_for_x", got and any(re.fullmatch(r"Rested to 100% by resting for [\d.]+ s", l) for l in nl), nl)
    ok("t12_rest_no_second_resting_for_line", not any(l.startswith("Resting for") or l == "Rested to 100%" for l in nl), nl)


async def case_gather(w, U):
    u = U[3]; rk = CTX["rk"]
    await calm(keep=(u,)); u.get_status().set_frozen(False); clear_bag(u)
    put(u, near(rk.get_actor_location(), 200)); await H.sleep(0.4)
    base = set(lines(u)); u.gather_resource(rk)
    started = await until(lambda: u.get_working_resource() == rk, 20)
    await until(lambda: u.get_carried_total() >= 1, 120.0)
    u.move_to_location(near(u.get_actor_location(), 600, 90))        # ends the Gathering action: the result goes into its line
    await until(lambda: state(u) == "Moving", 3.0)
    await H.sleep(0.4)
    nl = [strip(l) for l in new_lines(u, base)]
    H.R["numbers"]["t12_gather_lines"] = nl
    ok("t12_gather_one_line_gathered_n_type_in_x", started and any(re.fullmatch(r"Gathered \d+ Rock in [\d.]+ s", l) for l in nl), nl)
    ok("t12_gather_no_heading_to_or_gathering_for_line", not any(l.startswith("Heading to Rock") or l.startswith("Gathering for") for l in nl), nl)


async def case_deliver(w, U):
    u = U[4]; patch = CTX["patch"]
    await calm(keep=(u,)); u.get_status().set_frozen(False); clear_bag(u)
    put(u, near(CTX["rk"].get_actor_location(), 300, 40)); await H.sleep(0.4)
    u.add_carried(WOOD, 3)
    base = set(lines(u)); select(u); pc().issue_stockpile_order(patch)
    emptied = await until(lambda: u.get_carried_total() == 0, 60.0)
    await H.sleep(1.0)
    nl = [strip(l) for l in new_lines(u, base)]
    H.R["numbers"]["t12_deliver_lines"] = nl
    ok("t12_deliver_one_line_delivered_3_wood_in_x", emptied and any(re.fullmatch(r"Delivered 3 Wood in [\d.]+ s", l) for l in nl), nl)
    ok("t12_deliver_no_heading_or_delivering_for_line", not any(l.startswith("Heading to stockpile") or l.startswith("Delivering for") or l == "Delivered 3 Wood" for l in nl), nl)


async def case_drink(w, U, eff=TH, typ=W, word="Water"):
    u = U[5]; patch = CTX["patch"]; rk = CTX["rk"]
    await calm(keep=(u,)); u.get_status().set_frozen(False)
    clear_supply(u); clear_bag(u)
    for t in (W, P): set_stock(patch, t, 10)
    put(u, near(rk.get_actor_location(), 200)); await H.sleep(0.4)
    u.gather_resource(rk); await until(lambda: u.get_working_resource() == rk, 20)
    u.add_carried(ROCK, 3)
    setneed(u, eff, 60.0)
    base = set(lines(u)); select(u); pc().issue_stockpile_order(patch)
    await until(lambda: need(u, typ) < 10.0, 60.0)
    await until(lambda: u.get_gather_target() == rk and state(u) in ("Gathering", "Moving"), 20.0)
    await H.sleep(0.5)
    nl = [strip(l) for l in new_lines(u, base)]
    H.R["numbers"]["t12_meal_lines_" + word] = nl
    ok("t12_%s_one_line_drank_or_ate_n_from_stockpile_in_x" % word.lower(), any(re.search(r"(drank|ate) \d+ %s from the stockpile in [\d.]+ s" % word, l) for l in nl), nl)
    ok("t12_%s_no_consuming_for_or_separate_drank_1_lines" % word.lower(), not any(l.startswith("Consuming for") or re.fullmatch(r"(Drank|Ate) 1 \w+", l) for l in nl), nl)


async def case_move(w, U):
    u = U[6]
    await calm(keep=(u,)); u.get_status().set_frozen(False)
    base = set(lines(u)); select(u)
    pc().issue_move_order_to(near(u.get_actor_location(), 900, 200))
    await until(lambda: state(u) == "Moving", 3.0)
    await until(lambda: state(u) != "Moving", 40.0)
    await H.sleep(0.5)
    nl = [strip(l) for l in new_lines(u, base)]
    H.R["numbers"]["t12_move_lines"] = nl
    ok("t12_move_one_line_ordered_move_took_x", any(re.fullmatch(r"Ordered: move to target \(\d+ m away\), took [\d.]+ s", l) for l in nl), nl)
    ok("t12_move_no_moving_for_line", not any(l.startswith("Moving for") for l in nl), nl)


async def case_meet(w, U):
    a, b = U[7], U[8]
    await calm(keep=(a, b)); a.get_status().set_frozen(False)
    put(b, near(a.get_actor_location(), 1000, 150)); await H.sleep(0.5)
    base = set(lines(a)); select(a); sent = pc().issue_meet_order(b)
    got = await until(lambda: any(l.startswith("Met ") or " Met " in l for l in new_lines(a, base)), 40.0)
    await H.sleep(1.0)
    nl = [strip(l) for l in new_lines(a, base)]
    H.R["numbers"]["t12_meet_lines"] = nl
    ok("t12_meet_one_line_met_x_took_y", sent and got and any(re.match(r"Met \w+: .*, took [\d.]+ s$", l) for l in nl), nl)
    ok("t12_meet_no_heading_to_or_meeting_for_line", not any(l.startswith("Heading to") or l.startswith("Meeting for") for l in nl), nl)


async def case_watch(w, U):
    wk, wt = U[9], U[10]
    await calm(keep=(wk, wt)); wk.get_status().set_frozen(True); wt.get_status().set_frozen(True)
    rk = CTX["rk"]
    put(wk, near(rk.get_actor_location(), 200)); await H.sleep(0.3); wk.gather_resource(rk)
    await until(lambda: wk.get_working_resource() == rk, 20)
    for k, v in [("watch_chance", 1.0), ("watch_decision_interval", 0.2), ("watch_min_seconds", 12.0), ("watch_max_seconds", 12.0)]:
        wt.set_editor_property(k, v)
    wt.clear_gather_target(); wt.move_to_location(near(wk.get_actor_location(), 300, 200))
    await until(lambda: state(wt) == "Idle", 30); wt.add_stamina(80 - wt.get_stamina(), True)
    base = set(lines(wt))
    watching = await until(lambda: state(wt) == "Watching", 15)
    ended = await until(lambda: any("Finished watching" in l for l in new_lines(wt, base)), 40.0)
    await H.sleep(0.5)
    nl = [strip(l) for l in new_lines(wt, base)]
    H.R["numbers"]["t12_watch_lines"] = nl
    ok("t12_watch_one_finished_watching_line", watching and ended and any(re.fullmatch(r"Finished watching \w+ \(\d+ s\)", l) for l in nl), nl)
    ok("t12_watch_no_watching_for_line", not any(l.startswith("Watching for") for l in nl), nl)
    # the note says "Watching X gather Rock" may stay while it runs: the pair rule is that no second line says the time
    ok("t12_watch_at_most_two_lines_for_the_action", len([l for l in nl if "atching" in l]) <= 1 + 1 and not any(PAIR_RE.search(l) for l in nl), nl)


async def case_rescue(w, U):
    h, t = U[0], U[1]; patch = CTX["patch"]
    await calm(keep=(h, t)); GS.set_global_time_dilation(w, 1.0)
    clear_supply(h); clear_bag(h)
    for x in (W, P): set_stock(patch, x, 0)
    h.get_survival().add_supply(W, 1)
    base_pos = near(CTX["rk"].get_actor_location(), 900, 100)
    put(t, base_pos); put(h, near(base_pos, 1000, 40))
    h.get_status().set_frozen(True); full_stam(h); await H.sleep(0.8)
    bh, bt = set(lines(h)), set(lines(t))
    t.get_status().set_frozen(True); setneed(t, TH, 100.0)
    col = await until(lambda: t.is_collapsed(), 2.0, 0.05)
    GS.set_global_time_dilation(w, 4.0)
    up = await until(lambda: not t.is_collapsed(), 70.0 * 4.0)
    GS.set_global_time_dilation(w, 1.0); await H.sleep(0.8)
    nh = [strip(l) for l in new_lines(h, bh)]; nt = [strip(l) for l in new_lines(t, bt)]
    H.R["numbers"]["t12_rescue_helper_lines"] = nh; H.R["numbers"]["t12_rescue_target_lines"] = nt
    ok("t12_rescue_helper_one_line_rescued_x_with_1_water_after_y", col and up and any(re.fullmatch(r"Rescued \w+ with 1 Water after [\d.]+ s", l) for l in nh), nh)
    ok("t12_rescue_helper_no_going_to_help_or_rescuing_for_line", not any(l.startswith("Going to help") or l.startswith("Rescuing for") for l in nh), nh)
    ok("t12_collapse_target_one_line_saved_by_x_back_on_its_feet_after_y", any(re.fullmatch(r"Saved by \w+ \(1 Water\): back on its feet after [\d.]+ s", l) for l in nt), nt)
    ok("t12_collapse_target_no_collapsed_for_or_back_on_its_feet_alone", not any(l.startswith("Collapsed for") or l == "Back on its feet" for l in nt), nt)


CASES = {"rest": case_rest, "gather": case_gather, "deliver": case_deliver, "drink": case_drink, "move": case_move, "meet": case_meet, "watch": case_watch, "rescue": case_rescue}


async def eat_case(w, U):
    await case_drink(w, U, HU, P, "Plants")


async def mixed_scan(w, U, real_s=180.0):
    """Everybody free at 16x, no orders from us: sample every nomad's log twice a second, keep every distinct line ever seen."""
    for u in alive():
        u.set_held_still(False); u.get_status().set_frozen(False); u.clear_gather_target()
    GS.set_global_time_dilation(w, 16.0)
    seen = {}; t = 0.0
    # build 9 re-test: a "Heading to" line is a leftover only once the nomad has left the action. Per sample, per nomad: the state, the
    # position of each Heading line (0 = newest) and how many Heading lines there are. Leftover = Heading line while the state is not an
    # action state, in 2 samples in a row (64 game s), or 2+ Heading lines at once.
    ACTIVE = ("Gathering", "Moving", "Delivering", "Meeting", "Rescuing", "Consuming")
    streak = {}; stale = {}; evid = []; hseen = {}
    while t < real_s:
        for u in U:
            ls = lines(u); st = state(u); n = u.get_name()
            for l in ls: seen.setdefault(n, set()).add(l)
            hs = [(i, strip(l)) for i, l in enumerate(ls) if strip(l).startswith("Heading to")]
            for i, l in hs:
                hseen.setdefault((n, l), []).append((i, st))
            bad = bool(hs) and (st not in ACTIVE or len(hs) > 1)
            streak[n] = streak.get(n, 0) + 1 if bad else 0
            if streak[n] == 2:
                stale[n] = stale.get(n, 0) + 1
                evid.append((n, st, hs[:3], len(ls)))
        await H.sleep(2.0); t += 2.0
    GS.set_global_time_dilation(w, 1.0)
    allv = [(n, strip(l)) for n, s in seen.items() for l in s]
    pairs = [(n, l) for n, l in allv if PAIR_RE.search(l)]
    kinds = {}
    for n, l in allv:
        k = re.sub(r"[\d.]+", "#", l)[:48]; kinds[k] = kinds.get(k, 0) + 1
    H.R["numbers"]["mixed_scan_distinct_lines"] = len(allv)
    H.R["numbers"]["mixed_scan_line_kinds"] = dict(sorted(kinds.items(), key=lambda kv: -kv[1])[:60])
    H.R["numbers"]["mixed_scan_longest"] = sorted(((len(l), l) for _, l in allv), reverse=True)[:5]
    ok("t12_mixed_scan_no_state_for_x_s_pair_line_anywhere", len(allv) > 30 and not pairs, [len(allv), pairs[:6]])
    # two lines for one action: "Idle for" / "Wandering for" stay (single line). Heading-to with Gathered adjacent is a pair.
    heads = [(n, l) for n, l in allv if l.startswith("Heading to") ]
    H.R["numbers"]["mixed_scan_heading_lines_ever_seen"] = len(heads)
    H.R["numbers"]["mixed_scan_heading_states_when_seen"] = sorted({st for v in hseen.values() for _, st in v})
    H.R["numbers"]["mixed_scan_heading_samples_not_newest"] = sum(1 for v in hseen.values() for i, _ in v if i > 0)
    H.R["numbers"]["mixed_scan_heading_samples_total"] = sum(len(v) for v in hseen.values())
    ok("t12_mixed_scan_no_heading_to_line_left_after_nomad_left_the_action", not evid, evid[:6])


def check_log_panel(hud):
    lt = H.widget_named(hud, "LogText") if hud else None
    if lt is None:
        H.R["numbers"]["log_panel_not_found"] = True; return
    try:
        ok("t12_log_text_auto_wraps_so_long_lines_are_not_cut", bool(lt.get_editor_property("auto_wrap_text")), lt.get_editor_property("auto_wrap_text"))
    except Exception as e:
        H.R["numbers"]["log_panel_wrap_err"] = repr(e)[:80]


async def run_a():
    w = await H.start_pie(3.0)
    if not w:
        H.R["errors"].append("PIE 1 did not start"); return
    CTX["w"] = w
    try:
        U, names = check_names(w, "t13_a")
        CTX["U"] = U; CTX["names"] = names
        CTX["sky"] = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)[0]
        CTX["sky"].set_editor_property("hold_clock", True); CTX["sky"].set_hour(12.0)
        no_boredom(U)
        CTX["patch"] = GS.get_all_actors_of_class(w, ue.NomadsResourcePatch)[0]
        CTX["rk"] = min(res_list(w, "ROCK"), key=lambda r: d2(r.get_actor_location(), CTX["patch"].get_actor_location()))
        hud = await names_in_hud(w, U, names)
        check_log_panel(hud)
        GS.set_global_time_dilation(w, 4.0)
        want = os.environ.get("QA_CASE", "")
        want = want.split(",") if want else ["names_log", "rest", "gather", "deliver", "drink", "eat", "move", "meet", "watch", "rescue", "scan"]
        for c in want:
            GS.set_global_time_dilation(w, 4.0)
            if c == "names_log": await meet_log_name(U, names)
            elif c == "eat": await eat_case(w, U)
            elif c == "scan": await mixed_scan(w, U)
            else: await CASES[c](w, U)
        H.R["numbers"]["pie_a"] = "done"
    finally:
        GS.set_global_time_dilation(w, 1.0)
        await H.end_pie()


async def run_b():
    w = await H.start_pie(3.0)
    if not w:
        H.R["errors"].append("PIE 2 did not start"); return
    try:
        U, names = check_names(w, "t13_b")
        a = H.R["numbers"].get("names_t13_a")
        if a:
            ok("t13_second_start_gives_different_names", names != a, [sorted(set(a.values()) & set(names.values()))])
            # same actor names between starts, so compare per unit: at least some units changed their word
            ok("t13_second_start_most_units_got_a_new_word", sum(1 for k in names if a.get(k) != names[k]) >= 6, sum(1 for k in names if a.get(k) != names[k]))
    finally:
        await H.end_pie()


async def body():
    await run_a()
    if not os.environ.get("QA_CASE"):
        await run_b()


H.start(body, RESULT)
