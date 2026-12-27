# Probe: what can Python read on a nomad, the status, memory, discovery, map actors. Writes numbers only.
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ms4-world-tests"))
import camp_cheat

def names(o, keys):
    return sorted(n for n in dir(o) if any(k in n for k in keys))

async def body():
    j = ue.NomadsJourneySubsystem.get(D.C["w"])
    await D.until(lambda: j.get_phase() == ue.NomadsJourneyPhase.ON_MAP, 60)
    u = D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit)[0]
    D.R["numbers"]["unit"] = names(u, ["carr", "name", "number", "log", "down", "dead", "leav", "pack", "ready", "know", "gene", "look", "supply", "cheat", "stamina", "held", "state", "memory", "portrait", "bored", "colla"])
    st = u.get_status()
    D.R["numbers"]["status"] = [n for n in dir(st) if not n.startswith("_")][:80]
    sv = u.get_survival()
    D.R["numbers"]["survival"] = [n for n in dir(sv) if not n.startswith("_")][:120]
    D.R["numbers"]["memory"] = [n for n in dir(u.get_memory()) if not n.startswith("_")][:60]
    D.R["numbers"]["journey"] = [n for n in dir(j) if not n.startswith("_") and "get" in n or "cheat" in n]
    D.R["numbers"]["gamemode"] = [n for n in dir(ue.NomadsDiscovery) if not n.startswith("_")][:60]
    mp = D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsMap)
    D.R["numbers"]["map_actor"] = [n for n in dir(mp[0]) if not n.startswith("_")][-60:] if mp else None
    D.R["numbers"]["stockpile"] = [n for n in dir(camp_cheat.stockpile(j)) if not n.startswith("_")][-80:]
    D.R["numbers"]["cheat_enum"] = [str(x) for x in dir(ue.NomadsCheat) if x.isupper()]
    D.R["numbers"]["unit_state"] = str(u.get_unit_state().export_text())
    D.ok("probe_ran", True)

D.start(body, os.environ["NOMADS_RESULT"])
