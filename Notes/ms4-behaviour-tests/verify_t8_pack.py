# MS4 T8: packing before the move with several stockpiles, and with none. A journey from Lvl_Menu, saves nothing. Run it with run.ps1.
# No variable holds a game object across the menu -> map level change.
import os, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
import qa_harness as H
import unreal as ue

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
PHASE = ue.NomadsJourneyPhase
RT, SE = ue.NomadsResourceType, ue.NomadsStatusEffect
TYPES = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)
STORE = ue.NomadsSiteKind.STOCKPILE


def world(): return H.UES.get_game_world()
def journey(): return ue.NomadsJourneySubsystem.get(world()) if world() else None
def nomads(): return ue.GameplayStatics.get_all_actors_of_class(world(), ue.NomadsUnit) if world() else []
def lines(u): return [str(l) for l in u.get_activity_log().get_lines()]
def held(u, t): return u.get_carried_amount(t) + (u.get_survival().get_supply(t) if t in (RT.WATER, RT.PLANTS) else 0)
def slomo(x): ue.SystemLibrary.execute_console_command(world(), "slomo %s" % x)


def menu():
    found = ue.WidgetLibrary.get_all_widgets_of_class(world(), ue.NomadsMenuWidget, False) if world() else []
    return found[0] if found else None


def calm():
    for u in nomads():
        sv = u.get_survival()
        for t in (RT.WATER, RT.PLANTS):
            while sv.get_supply(t) > 0: sv.consume_from_supply(t)
        for t in TYPES: u.add_carried(t, -u.get_carried_amount(t))
        u.get_status().set_frozen(True)
        for e in (SE.THIRSTY, SE.HUNGRY): u.get_status().set_amount(e, 0.0)
        u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)


async def body():
    H.LES.load_level("/Game/Maps/Lvl_Menu")
    H.LES.editor_request_begin_play()
    await H.until(lambda: menu() is not None, 60.0)
    await H.sleep(2.0)
    menu().start_journey()
    ok = await H.until(lambda: journey() is not None and journey().get_phase() == PHASE.ON_MAP and len(nomads()) == 6, 60.0)
    H.ok("journey_started", ok)
    if not ok: return
    await H.sleep(1.5)
    H.calm_boredom(world())
    calm()
    camp = ue.NomadsCampsite.get(world())
    p = nomads()[0].get_actor_location()
    piles = [camp.cheat_place_site(STORE, ue.Vector(p.x + x, p.y + y, p.z), True).get_finished_actor() for x, y in ((600, 0), (-600, 0), (0, 900), (0, -900))]
    # Food and water far away, wood and rock near, the last one empty. Six nomads can carry all of it.
    for pile, stock in zip(piles, ({RT.WOOD: 6}, {RT.ROCK: 6}, {RT.WATER: 6, RT.PLANTS: 6}, {})):
        for t, n in stock.items(): pile.deposit(t, n)
    before = {t: sum(x.get_stored_amount(t) for x in piles) + sum(held(u, t) for u in nomads()) for t in TYPES}
    H.ok("stock_is_in_place", all(before[t] == 6 for t in TYPES), str(before))
    why = journey().request_travel(ue.IntPoint(1, 0))
    slomo(4)
    done = await H.until(lambda: journey().get_phase() == PHASE.CHANGING_MAP or not any(x.get_stored_amount(t) for x in piles for t in TYPES), 240.0, 0.1)
    if journey().get_phase() == PHASE.CHANGING_MAP:
        H.ok("t8_all_stockpiles_emptied", False, ["the map changed first", str(why)])
        return
    left = {t.name: [x.get_stored_amount(t) for x in piles] for t in TYPES}
    H.ok("t8_all_stockpiles_emptied", done, [left, str(why), [lines(u)[:5] for u in nomads()]])
    got = {t.name: sum(held(u, t) for u in nomads()) for t in TYPES}
    H.ok("t8_nothing_lost_or_made", all(got[t.name] + sum(left[t.name]) == before[t] for t in TYPES), [got, left])
    H.ok("t8_nobody_gave_up", not any("reach the stockpile" in l for u in nomads() for l in lines(u)), [lines(u)[:5] for u in nomads()])
    H.R["numbers"]["packed"] = [[held(u, t) for t in TYPES] for u in nomads()]
    here = journey().get_current_map().to_tuple()
    H.ok("t8_then_the_tribe_moves_on", await H.until(
        lambda: journey() is not None and journey().get_phase() == PHASE.ON_MAP and journey().get_current_map().to_tuple() != here, 180.0), [lines(u)[:4] for u in nomads()])
    slomo(1)

    # No stockpile at all.
    await H.sleep(1.5)
    H.ok("t8_new_region_has_no_stockpile", not ue.GameplayStatics.get_all_actors_of_class(world(), ue.NomadsResourcePatch))
    calm()
    here = journey().get_current_map().to_tuple()
    journey().request_travel(ue.IntPoint(2, 0))
    slomo(4)
    H.ok("t8_moves_on_without_a_stockpile", await H.until(
        lambda: journey() is not None and journey().get_phase() == PHASE.ON_MAP and journey().get_current_map().to_tuple() != here, 180.0), [lines(u)[:4] for u in nomads()])
    slomo(1)

    # Exactly one stockpile (added by MS4 Menu from T8's "Done when").
    await H.sleep(1.5)
    calm()
    camp = ue.NomadsCampsite.get(world())
    p = nomads()[0].get_actor_location()
    pile = camp.cheat_place_site(STORE, ue.Vector(p.x + 600, p.y, p.z), True).get_finished_actor()
    for t, n in {RT.WOOD: 4, RT.ROCK: 4, RT.WATER: 2, RT.PLANTS: 2}.items(): pile.deposit(t, n)
    before = {t: pile.get_stored_amount(t) + sum(held(u, t) for u in nomads()) for t in TYPES}
    here = journey().get_current_map().to_tuple()
    why = journey().request_travel(ue.IntPoint(1, 0))
    slomo(4)
    done = await H.until(lambda: journey().get_phase() == PHASE.CHANGING_MAP or not any(pile.get_stored_amount(t) for t in TYPES), 240.0, 0.1)
    early = journey().get_phase() == PHASE.CHANGING_MAP
    H.ok("t8_one_stockpile_emptied", done and not early, [str(why), early])
    if not early:
        got = {t.name: sum(held(u, t) for u in nomads()) + pile.get_stored_amount(t) for t in TYPES}
        H.ok("t8_one_nothing_lost_or_made", all(got[t.name] == before[t] for t in TYPES), [got, str(before)])
    H.ok("t8_moves_on_after_one_stockpile", await H.until(
        lambda: journey() is not None and journey().get_phase() == PHASE.ON_MAP and journey().get_current_map().to_tuple() != here, 180.0), [str(why)])


H.start(body, HERE + "/t8_pack_result.json")
