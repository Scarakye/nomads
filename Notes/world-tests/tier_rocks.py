# MS3 T20: can a nomad be ordered to things on another height tier?  run.ps1 tier_rocks -TimeoutSec 800   (for the search as of build 10)
# Repeats the part of the game's search for a place to stand (StartMoveToFreeSpot in NomadsUnitStateTreeNodes.cpp) that a nomad on another
# height depends on: NavMesh at the thing's underside +-60 cm, else at its centre +-160 cm. Checked for every thing. check_seeds.py looks at the true ground height instead, so it doesn't see a thing
# this search misses. Then real orders: up to a medium rock, the same rock from its own tier, and from the plateau down to a pond and a rock.
import math
import os
import re
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ms4-world-tests"))
import camp_cheat

NAV = ue.NavigationSystemV1
PHASE = ue.NomadsJourneyPhase


def on_nav(x, y, z, up=60):
    return NAV.project_point_to_navigation(D.C["w"], ue.Vector(x, y, z), None, None, ue.Vector(100, 100, up)) is not None


def spots(thing, heights):
    """How many of 12 places around the thing have NavMesh at one of these (height, how far up and down)."""
    mid, n = thing.get_actor_location(), 0
    for i in range(12):
        out = ue.Vector(math.cos(i * math.pi / 6), math.sin(i * math.pi / 6), 0)
        e = thing.get_closest_point_to(mid + out * 1500)
        n += any(on_nav(e.x + out.x * 45, e.y + out.y * 45, z, up) for z, up in heights)
    return n


def state(u):
    return "".join(re.findall(r'TagName="[^"]*\.([^".]*)"', u.get_unit_state().export_text()))


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    units = D.GS.get_all_actors_of_class(w, ue.NomadsUnit)
    for u in units:
        u.get_status().set_frozen(True)
    nomad = units[0]
    size = j.get_world_size()
    kinds, missed, target = {}, [], None
    for seed in range(101, 107):
        first = True
        for x in range(size.x):
            for y in range(size.y):
                j.cheat_new_world(seed) if first else j.cheat_go_to_map(ue.IntPoint(x, y))
                first = False
                await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
                camp = round(j.get_arrival_point().z / 400) * 400
                for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource):
                    at = r.get_actor_location()
                    ground = round(at.z / 400) * 400
                    if r.is_work_site():
                        continue
                    kind = r.get_class().get_name()
                    k = kinds.setdefault(kind, {"checked": 0, "missed": 0, "centre_above_ground": round(at.z - ground)})
                    k["checked"] += 1
                    if "Rock_Medium" in kind and ground > camp and not target:
                        target = (seed, x, y, ground)
                    if spots(r, ((r.get_ground_z() + 5, 60), (at.z + 5, 160))) == 0:
                        k["missed"] += 1
                        missed.append("%d (%d,%d) %s ground %d, places at true ground height %d of 12" % (seed, x, y, kind, ground, spots(r, ((ground, 60),))))
    D.R["kinds"] = kinds
    D.R["missed"] = missed[:20]
    D.ok("every_thing_has_a_place_seen_from_another_tier", not missed, "%d missed" % len(missed))
    D.ok("found_a_medium_rock_on_a_plateau", target is not None)
    if not target:
        return

    seed, x, y, high = target
    D.R["numbers"]["map"] = [seed, x, y]

    def things(word, ground):
        found = [r for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource) if word in r.get_class().get_name()
                 and not r.is_work_site() and round(r.get_actor_location().z / 400) * 400 == ground]
        return sorted(found, key=lambda r: r.get_distance_to(nomad))

    for tag, word, ground, above in (("rock_from_the_camp", "Rock_Medium", high, False), ("rock_from_its_own_tier", "Rock_Medium", high, True),
                                     ("pond_from_the_plateau", "Water", 0, True), ("low_rock_from_the_plateau", "Rock", 0, True)):
        j.cheat_new_world(seed)
        await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
        if (x, y) != (0, 0):
            j.cheat_go_to_map(ue.IntPoint(x, y))
            await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
        nomad.add_stamina(1000.0, True)
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            nomad.set_editor_property(k, 0.0)
        if above:
            at = things("Rock_Medium", high)[0].get_actor_location()
            for i in range(12):
                p = ue.Vector(at.x + 350 * math.cos(i * math.pi / 6), at.y + 350 * math.sin(i * math.pi / 6), high)
                if on_nav(p.x, p.y, p.z):
                    nomad.set_actor_location(p + ue.Vector(0, 0, 95), False, True)
                    break
            await D.sleep(1.0)
        found = things(word, ground)
        D.R["numbers"][tag + "_nomad_z"] = round(nomad.get_actor_location().z)
        if not found:
            D.R["numbers"][tag] = "none on this map: not tested"
            continue
        D.R["numbers"][tag + "_thing"] = [found[0].get_class().get_name(), round(found[0].get_actor_location().z), round(found[0].get_ground_z())]
        nomad.gather_resource(found[0])
        # Really at work on this very thing: the state "Gathering" already counts on the way, also to something it chose itself.
        came = await D.until(lambda: nomad.get_working_resource() == found[0] or nomad.get_gather_target() != found[0], 90)
        D.ok("gathers_" + tag, came and nomad.get_working_resource() == found[0], "gap %d cm, %s" % (nomad.get_gap_to(found[0]), state(nomad)))


D.start(body, os.environ["NOMADS_RESULT"])
