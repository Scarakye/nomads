import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-world-hud-tests")
import game_driver as D
import unreal as ue
N = D.R["numbers"]
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-world-hud/probe/"
def v(p): return [round(p.x), round(p.y), round(p.z)]
def note(k):
    cm = D.C["pc"].player_camera_manager
    N[k] = dict(pawn=v(D.C["pawn"].get_actor_location()), cam=v(cm.get_camera_location()), rot=str(cm.get_camera_rotation()), arm=D.C["arm"].get_editor_property("target_arm_length"))
async def body():
    N["units"] = [v(u.get_actor_location()) for u in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit)][:4]
    fires = [a for a in D.GS.get_all_actors_of_class(D.C["w"], ue.Actor) if a.get_class().get_name().startswith("BP_Campfire_")]
    N["fires"] = [[a.get_class().get_name(), v(a.get_actor_location())] for a in fires]
    note("start"); await D.shot(OUT + "start_high.png", 1920, 1080)
    D.cmd('Shot filename="%sstart_shot.png"' % OUT); await D.sleep(1)
    D.reveal(True); await D.state(12); await D.sleep(1)
    await D.shot(OUT + "revealed.png")
    await D.aim(fires[0].get_actor_location(), 2500); await D.sleep(1.5); note("fire")
    await D.shot(OUT + "fire.png"); await D.shot(OUT + "fire_1080.png", 1920, 1080)
D.start(body, OUT + "r.json")
