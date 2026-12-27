# MS4 T3: generated maps start with nothing built. Old scripts that need a campfire and a stockpile call this.
import unreal as ue


def stockpile(journey):
    """The stockpile of this map. None there: a finished fire and stockpile are placed beside the arrival point first."""
    patch = journey.get_stockpile()
    if patch:
        return patch
    camp = ue.NomadsCampsite.get(journey)
    at = journey.get_arrival_point()
    camp.cheat_place_site(ue.NomadsSiteKind.CAMPFIRE, ue.Vector(at.x - 400, at.y - 800, at.z), True)
    camp.cheat_place_site(ue.NomadsSiteKind.STOCKPILE, ue.Vector(at.x + 400, at.y + 800, at.z), True)
    return journey.get_stockpile()
