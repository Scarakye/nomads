# Helpers for the MS4 World and zone tests (Notes/campsite-zone.md). Run one in the test copy:
#   powershell -ExecutionPolicy Bypass -File Notes/ms4-world-tests/run.ps1 <script without .py> -TimeoutSec 600
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

V = ue.Vector
PHASE = ue.NomadsJourneyPhase
RT = ue.NomadsResourceType
TYPES = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)
FIRE, STORE = ue.NomadsSiteKind.CAMPFIRE, ue.NomadsSiteKind.STOCKPILE


def of(cls):
    return list(D.GS.get_all_actors_of_class(D.C["w"], cls))


def journey():
    return ue.NomadsJourneySubsystem.get(D.C["w"])


def camp():
    return ue.NomadsCampsite.get(D.C["w"])


def nomads():
    return [u for u in of(ue.NomadsUnit) if not u.is_dead()]


async def ready():
    j = journey()
    return await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 60)


def flat(a, b):
    return ((a.x - b.x) ** 2 + (a.y - b.y) ** 2) ** 0.5


def fires():
    return [a for a in of(ue.NomadsEnvProp) if a.is_light_source]


def place(kind, at, finished=True):
    return camp().cheat_place_site(kind, at, finished)
