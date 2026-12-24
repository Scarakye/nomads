# MS3 lane D: the map is swapped while every nomad is in the middle of something else, and a tree is open in the side panel's place.
# Looks for what the review couldn't judge: tasks of ST_Nomad that end while their target is destroyed, and the HUD during a swap.
#   run.ps1 swap_busy [-Game]      picture: Saved/WorldTests/swap_busy_<n>.png
import os
import re
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

PHASE, CH, RT, SE = ue.NomadsJourneyPhase, ue.NomadsCheat, ue.NomadsResourceType, ue.NomadsStatusEffect


def nomads():
    return sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_nomad_number())


def state(u):
    found = re.search(r'TagName="([^"]*)"', u.get_unit_state().export_text())  # Python has no tag library
    return found.group(1).split(".")[-1] if found else ""


def nearest(u, kind):
    all_ = [r for r in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource)
            if not r.is_work_site() and r.get_resource_type() == kind]
    return min(all_, key=lambda r: r.get_distance_to(u), default=None)


async def swap(j, to):
    ok = j.cheat_go_to_map(ue.IntPoint(*to))
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    m = j.get_current_map()
    return ok and (m.x, m.y) == to


async def body():
    j = ue.NomadsJourneySubsystem.get(D.C["w"])
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    units = nomads()
    for u in units:
        u.get_status().set_frozen(True)
    gatherer, rester, carrier, bored, fallen, helper = units

    for number, to in enumerate(((2, 1), (1, 1), (1, 2)), 1):
        tag = "swap%d" % number
        tree = nearest(gatherer, RT.WOOD)
        gatherer.gather_resource(tree)
        rester.do_cheat(CH.REST)
        carrier.add_carried(RT.WOOD, 2)
        carrier.do_cheat(CH.DROP_OFF)
        bored.do_cheat(CH.BORED)
        if number == 1:
            fallen.do_cheat(CH.COLLAPSE)
            await D.sleep(1.5)
            helper.do_cheat(CH.HELP)
        else:
            helper.gather_resource(nearest(helper, RT.WATER))
        # Number 3 swaps at once, while tasks have only just begun; the others when the work is going on.
        await D.until(lambda: state(gatherer) == "Gathering", 0.3 if number == 3 else 45)
        D.R["numbers"][tag + "_before"] = {str(u.get_nomad_name()): state(u) for u in units}
        D.ok(tag + "_arrives", await swap(j, to))
        await D.sleep(0.5)
        D.ok(tag + "_tree_is_gone", not ue.SystemLibrary.is_valid(tree))
        D.ok(tag + "_no_old_targets", not any(u.has_gather_target() for u in units), [state(u) for u in units])
        D.cmd('shot showui filename="%s"' % os.path.join(os.path.dirname(os.environ["NOMADS_RESULT"]), "swap_busy_%d.png" % number).replace("\\", "/"))

        # Afterwards everyone who stands can work with things of the new map.
        fresh = nearest(gatherer, RT.WOOD)
        gatherer.gather_resource(fresh)
        works = await D.until(lambda: state(gatherer) == "Gathering", 45)
        D.ok(tag + "_gathers_on_the_new_map", works, state(gatherer))
        old = {u: u.get_actor_location() for u in (rester, carrier, bored)}
        for u in old:
            u.move_to_location(u.get_actor_location() + ue.Vector(-500 if u.get_actor_location().x > 0 else 500, 0, 0))
        await D.sleep(5.0)
        moved = [round((u.get_actor_location() - p).length()) for u, p in old.items()]
        # Two rules of the nomads: a tired one rests before it walks, and an order waits while one helps a collapsed nomad.
        fine = [d > 150 or state(u) in ("Resting", "Rescuing") for d, u in zip(moved, old)]
        D.ok(tag + "_the_others_obey", all(fine), [(d, state(u)) for d, u in zip(moved, old)])
        D.ok(tag + "_nobody_falls", all(-20 < u.get_actor_location().z < 1000 for u in units), [round(u.get_actor_location().z) for u in units])
        D.R["numbers"][tag + "_after"] = {str(u.get_nomad_name()): state(u) for u in units}

    # Someone dies here: the body stays behind and is back when the tribe is.
    fallen.do_cheat(CH.KILL)
    await D.sleep(1.0)
    D.ok("dies", fallen.is_dead())
    await swap(j, (1, 1))
    D.ok("body_not_here", fallen.get_editor_property("hidden") and not j.is_on_this_map(fallen))
    await swap(j, (1, 2))
    D.ok("body_is_back", not fallen.get_editor_property("hidden") and j.is_on_this_map(fallen))


D.start(body, os.environ["NOMADS_RESULT"])
