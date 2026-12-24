# MS3 T20, T21: pictures of whole generated maps from above, north up. In the test copy:  run.ps1 look_maps -Game
# Pictures: Saved/WorldTests/map_<seed>_<x><y>.png. Neighbours (0,0), (0,1), (1,0), (1,1) of one world, so that their edges can be compared.
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

PHASE = ue.NomadsJourneyPhase
SEED = 101


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    out = os.path.dirname(os.environ["NOMADS_RESULT"])
    D.reveal()
    await D.state(13.0)
    camera = D.C["cam"]
    pawn_arm = D.C["arm"]
    pawn_arm.set_editor_property("do_collision_test", False)
    camera.set_field_of_view(40.0)
    ready = j.cheat_new_world(SEED)
    for x, y in ((0, 0), (0, 1), (1, 0), (1, 1)):
        if (x, y) != (0, 0):
            ready = j.cheat_go_to_map(ue.IntPoint(x, y))
        await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
        D.C["pawn"].set_actor_tick_enabled(False)
        camera.set_world_location_and_rotation(ue.Vector(-3500, 0, 16500), ue.Rotator(roll=0, pitch=-78, yaw=0), False, True)
        D.reveal()
        await D.sleep(2.0)
        name = os.path.join(out, "map_%d_%d%d.png" % (SEED, x, y)).replace("\\", "/")
        await D.shot(name, 1280, 960)
        D.ok("map_%d%d" % (x, y), ready and os.path.exists(name))


D.start(body, os.environ["NOMADS_RESULT"])
