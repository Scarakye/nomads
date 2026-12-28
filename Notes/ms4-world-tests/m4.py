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


def legal_points(kind, centre, radius=3000, step=200):
    """Nearest permitted grid points first. Check again as each new site changes the footprint rules."""
    offsets = range(-radius, radius + 1, step)
    for d2, x, y in sorted((x*x + y*y, x, y) for x in offsets for y in offsets):
        if d2 > radius * radius:
            break
        point = V(centre.x + x, centre.y + y, centre.z)
        if D.C["pc"].can_place_site_at(kind, point):
            yield point


def place_near(kind, centre, finished=True, accept=None):
    """Use Build's placement rule even when the fixture needs a finished site immediately."""
    for point in legal_points(kind, centre):
        if accept is None or accept(point):
            site = place(kind, point, finished)
            if site is None:
                raise RuntimeError(f"Accepted {kind.name} site failed to spawn at {point}")
            return site
    raise RuntimeError(f"No legal {kind.name} fixture near {centre}")
