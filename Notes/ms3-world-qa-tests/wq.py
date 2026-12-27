# Shared helpers for the MS3 world-map tests (QA). Built on the driver of the MS2 screen tests (game_driver as D); runs in a windowless Editor on Lvl_World.
import os, re, sys, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ms4-world-tests"))
import camp_cheat

PHASE, CH, RT = ue.NomadsJourneyPhase, ue.NomadsCheat, ue.NomadsResourceType
TYPES = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)
V = ue.Vector
N = D.R["numbers"]
ok = D.ok


def J(): return ue.NomadsJourneySubsystem.get(D.C["w"])
def nomads(): return sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_nomad_number())
def alive(): return [u for u in nomads() if not u.is_dead()]
def things(): return [r for r in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource) if not r.is_work_site()]
def state(u):
    f = re.findall(r'TagName="[^"]*\.([^".]*)"', u.get_unit_state().export_text())
    return "".join(f)
def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)
def phase(): return J().get_phase()
def pname(p): return str(p).split(".")[-1].split(":")[0].strip("<> ")
def cur():
    m = J().get_current_map(); return (m.x, m.y)


def setup_calm(units=None, frozen=True):
    """Boredom chances 0 (a bored nomad drops its job: moves and orders fail without a bug); needs frozen unless frozen=False."""
    for u in (units or nomads()):
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            u.set_editor_property(k, 0.0)
        if frozen:
            u.get_status().set_frozen(True)


async def ready():
    j = J()
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 90)
    await D.sleep(1.0)
    return j


def slomo(x): D.cmd("slomo %s" % x)


def dump(o):
    """Text of an object's values with memory addresses removed, to compare before and after."""
    try: t = o.export_text()
    except Exception: t = str(o)
    return re.sub(r"0x[0-9A-Fa-f]+|\bnomads_v1\.[A-Za-z_0-9:\.]*_\d+|_C_\d+|_\d{3,}", "", t)


def genes_of(u):
    try:
        g = u.get_genetics()
        return dump(g.get_editor_property("genes")) if hasattr(g, "get_editor_property") else dump(g)
    except Exception as e:
        return "ERR " + repr(e)[:80]


def snap(u):
    """Everything that must be the same before and after a map change, field by field."""
    sv, st = u.get_survival(), u.get_status()
    s = {"name": str(u.get_nomad_name()), "number": u.get_nomad_number(), "genes": genes_of(u),
         "bag": {str(t): u.get_carried_amount(t) for t in TYPES}, "supply": {str(t): sv.get_supply(t) for t in TYPES if t in (RT.WATER, RT.PLANTS)},
         "stamina": round(u.get_stamina(), 1), "colour": [round(c, 3) for c in (u.get_portrait_color().r, u.get_portrait_color().g, u.get_portrait_color().b)], "knowledge": dump(u.get_knowledge()),
         "log": [str(x) for x in u.get_activity_log().get_lines()]}
    for t in (RT.WATER, RT.PLANTS):
        try: s["need_" + str(t)] = round(sv.get_need_amount(t), 1)
        except Exception: pass
    return s


def diff(a, b, skip=("log",)):
    out = []
    for k in a:
        if k in skip: continue
        if a[k] != b.get(k): out.append("%s: %s -> %s" % (k, str(a[k])[:80], str(b.get(k))[:80]))
    return out


def start_trip(to):
    """RequestTravel like the world map does. Returns (accepted, reason)."""
    r = J().request_travel(ue.IntPoint(*to))
    if isinstance(r, tuple): return bool(r[0]), str(r[1])
    return bool(r), ""


def stock_set(amounts):
    patch = camp_cheat.stockpile(J())
    for t in TYPES:
        have = patch.get_stored_amount(t)
        want = amounts.get(t, 0)
        if have > want: patch.withdraw(t, have - want)
        elif want > have: patch.deposit(t, want - have)
    return patch


def empty_bags():
    for u in alive():
        for t in TYPES:
            n = u.get_carried_amount(t)
            if n: u.add_carried(t, -n)


def watch_phases(seen):
    p = pname(phase())
    if not seen or seen[-1] != p: seen.append(p)


def bounds_ok(u, margin=400.0):
    """Inside the walled outer ring (margin cm inside the map's ground) and on the floor."""
    b = J().get_map_bounds()
    p = u.get_actor_location()
    return (b.min.x + margin <= p.x <= b.max.x - margin) and (b.min.y + margin <= p.y <= b.max.y - margin) and p.z > -50
