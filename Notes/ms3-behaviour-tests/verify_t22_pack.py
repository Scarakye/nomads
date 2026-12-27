# MS3 T22 packing: fair shares use the whole stock, and an empty stockpile is not walked to. PIE from Lvl_Menu, saves nothing.
# Result: t22_pack_result.json. No variable holds a game object across the menu -> map level change.
import sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue
sys.path.insert(0, ROOT + "/Notes/ms4-world-tests")
import camp_cheat

PHASE = ue.NomadsJourneyPhase
RT, SE = ue.NomadsResourceType, ue.NomadsStatusEffect
TYPES = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)
STOCK = 6  # of each type: the bags (6 x 3) and supplies of 6 nomads can take all of it


def world():
    return H.UES.get_game_world()


def journey():
    return ue.NomadsJourneySubsystem.get(world()) if world() else None


def nomads():
    return ue.GameplayStatics.get_all_actors_of_class(world(), ue.NomadsUnit) if world() else []


def widget(cls):
    found = ue.WidgetLibrary.get_all_widgets_of_class(world(), cls, False) if world() else []
    return found[0] if found else None


def lines(u):
    return [str(l) for l in u.get_activity_log().get_lines()]


def count(u, text):
    return sum(text in l for l in lines(u))


def held(u, t):
    supply = u.get_survival().get_supply(t) if t in (RT.WATER, RT.PLANTS) else 0
    return u.get_carried_amount(t) + supply


def empty_all():
    pile = camp_cheat.stockpile(journey())
    for t in TYPES:
        pile.withdraw(t, pile.get_stored_amount(t))
    for u in nomads():
        sv = u.get_survival()
        for t in (RT.WATER, RT.PLANTS):
            while sv.get_supply(t) > 0:
                sv.consume_from_supply(t)
        for t in TYPES:
            if u.get_carried_amount(t):
                u.add_carried(t, -u.get_carried_amount(t))
        u.get_status().set_frozen(True)
        for e in (SE.THIRSTY, SE.HUNGRY):
            u.get_status().set_amount(e, 0.0)
        u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)


def snapshot():
    j = journey()
    rows = []
    for u in nomads():
        spot, at = j.get_leave_spot(u), u.get_actor_location()
        rows.append([str(u.get_nomad_name()), H.tname(u.get_unit_state()).split(".")[-1], u.get_active_order().name,
                     "ready" if u.is_ready_to_leave() else "walking" if u.is_walking_to_leave() else "-",
                     int(((at.x - spot.x) ** 2 + (at.y - spot.y) ** 2) ** 0.5), int(u.get_stamina()), lines(u)[:2]])
    return [j.get_phase().name, rows]


async def empty_start():
    """C: the start map as it is (empty stockpile, nothing frozen): everyone gets to the edge and the next map comes."""
    here = journey().get_current_map()
    journey().request_travel(ue.IntPoint(0, 1))
    ue.SystemLibrary.execute_console_command(world(), "slomo 4")
    timeline = H.R["numbers"].setdefault("empty_start", [])
    arrived = False
    for i in range(70):  # H.sleep counts real seconds: 30 x 0.5 s, then 3 s (at most about 2 minutes)
        await H.sleep(0.5 if i < 30 else 3.0)
        m = journey().get_current_map()
        if (m.x, m.y) != (here.x, here.y) and journey().get_phase() == PHASE.ON_MAP:
            arrived = True
            break
        timeline.append(snapshot())
    H.ok("empty_stockpile_tribe_reaches_next_map", arrived, timeline[-1] if timeline else None)
    return arrived


async def body():
    H.LES.load_level("/Game/Maps/Lvl_Menu")
    H.LES.editor_request_begin_play()
    await H.until(lambda: widget(ue.NomadsMenuWidget) is not None, 60.0)
    await H.sleep(2.0)
    widget(ue.NomadsMenuWidget).start_journey()
    ok = await H.until(lambda: journey() is not None and journey().get_phase() == PHASE.ON_MAP and len(nomads()) == 6, 60.0)
    H.ok("journey_started", ok)
    if not ok:
        return
    await H.sleep(1.5)
    if not await empty_start():
        return
    await H.sleep(1.5)
    H.calm_boredom(world())

    # A: stock of every type. Everything is shared out, nothing stays behind.
    empty_all()
    await H.sleep(1.0)
    pile = camp_cheat.stockpile(journey())
    for t in TYPES:
        pile.deposit(t, STOCK)
    before = {t: pile.get_stored_amount(t) for t in TYPES}
    why = journey().request_travel(ue.IntPoint(1, 1))
    ue.SystemLibrary.execute_console_command(world(), "slomo 4")
    # Stop when the map changes too: the stockpile read below is then gone.
    await H.until(lambda: journey().get_phase() == PHASE.CHANGING_MAP or all(count(u, "Packed ") for u in nomads()), 240.0, 0.1)
    packed = all(count(u, "Packed ") for u in nomads())
    H.ok("all_six_packed", packed, [(str(u.get_nomad_name()), lines(u)[:4], why) for u in nomads() if not count(u, "Packed ")])
    if journey().get_phase() == PHASE.CHANGING_MAP:
        H.ok("stock_read_before_the_map_changed", False)
        return
    await H.sleep(1.0)
    left = {t.name: pile.get_stored_amount(t) for t in TYPES}
    got = {t.name: sum(held(u, t) for u in nomads()) for t in TYPES}
    H.ok("nothing_left_behind", all(v == 0 for v in left.values()), left)
    H.ok("nothing_lost_or_made", all(got[t.name] + left[t.name] == before[t] for t in TYPES), [got, left])
    shares = [(str(u.get_nomad_name()), [held(u, t) for t in TYPES]) for u in nomads()]
    H.ok("shares_are_even", all(max(held(u, t) for u in nomads()) - min(held(u, t) for u in nomads()) <= 1 for t in TYPES), shares)
    H.ok("no_one_gave_up_on_the_stockpile", not any(count(u, "reach the stockpile") for u in nomads()),
         [lines(u)[:6] for u in nomads() if count(u, "reach the stockpile")])

    # B: empty stockpile, empty bags. Straight to the edge.
    journey().cancel_travel()
    await H.sleep(2.0)
    empty_all()
    await H.sleep(1.0)
    old = [count(u, "Nothing to pack") for u in nomads()]
    journey().request_travel(ue.IntPoint(1, 1))
    skipped = await H.until(lambda: all(count(u, "Nothing to pack") > o for u, o in zip(nomads(), old)), 5.0)
    H.ok("empty_stockpile_is_skipped", skipped, [lines(u)[:3] for u in nomads()])
    journey().cancel_travel()


H.start(body, ROOT + "/Notes/ms3-behaviour-tests/t22_pack_result.json")
