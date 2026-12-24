# Shared helpers for the MS2 anatomy tests (T19 head sets, T20 wings, T21 Cat). Written by QA 2026-12-23, never run yet.
# Use: sys.path.insert(0, ".../Notes/ms2-anatomy-tests"); import anat_common as A   (after qa_harness is on the path)
# Everything here only READS the game, except `roll_until` (re-rolls a unit's genes, like a real roll) and `with_empty_lookup`
# (swaps a unit's lookup for a blank one for one roll, then puts it back). Nothing is saved.
import sys
import traceback

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
sys.path.insert(0, "F:/UnrealProjects/Nomads/nomads_v1/Content/Python")
import qa_harness as H  # noqa: E402
import unreal as ue  # noqa: E402

try:
    from NomadsMorph import morph_pilot as mp  # noqa: E402  (project helper: mesh paths, build_config, look)
except Exception as e:  # pragma: no cover
    mp = None
    H.R["errors"].append("import morph_pilot: " + repr(e)[:120])

GS = ue.GameplayStatics
ok = H.ok
KITS = ("Cat", "Dog", "Rabbit")
PARTS = ("Torso", "Head", "Arm_L", "Arm_R", "Leg_L", "Leg_R", "Tail")
HEADSET_DIR = "/Game/Nomads/Biped/HeadSets/SK_T19_"
LOOKUP = "/Game/Nomads/Data/DA_NomadBipedLookup"


def get(obj, key):
    return obj.get_editor_property(key)


def pname(mesh):
    return mesh.get_path_name().split(".")[0] if mesh else ""


def options(fam):
    """The four choices a rolled head of this family may carry (Legacy = unset is never rolled)."""
    return ("Bare", fam + "_Native", "Crescent", "LeafCrescent")


def head_gene(genes):
    heads = [g for g in genes if get(g, "body_part") == ue.NomadBodyPart.HEAD]
    return min(heads, key=lambda g: get(g, "slot_index")) if heads else None


def request_of(unit):
    """(head family, requested head-set id) read from the unit's own genes."""
    h = head_gene(unit.get_component_by_class(ue.NomadGeneticsComponent).get_genes())
    return (str(get(h, "trait_id")), str(get(h, "head_accessory_id"))) if h else ("", "")


def visible_parts(unit):
    """[(component, mesh path)] for every skeletal mesh component that is visible and has a mesh."""
    out = []
    for c in unit.get_components_by_class(ue.SkeletalMeshComponent):
        m = c.get_skeletal_mesh_asset()
        if m and c.is_visible():
            out.append((c, pname(m)))
    return out


def all_skel_components(unit):
    return list(unit.get_components_by_class(ue.SkeletalMeshComponent))


def look_of(unit):
    return unit.get_component_by_class(ue.NomadBipedAppearanceComponent)


def painted(unit):
    return look_of(unit).get_morph_status() != "Original"


def part_paths(unit_genes, is_painted):
    """Mesh path each part SHOULD have from the genes alone (the old, pre-T19 rule: lowest slot of each part picks the trait)."""
    by_part = {}
    for g in unit_genes:
        bp = get(g, "body_part")
        key = None
        for p, enum in mp.ENUM.items():
            if bp == getattr(ue.NomadBodyPart, enum):
                key = p
        if key is None:
            continue
        if key not in by_part or get(g, "slot_index") < by_part[key][0]:
            by_part[key] = (get(g, "slot_index"), str(get(g, "trait_id")))
    fn = mp.mesh_path if is_painted else mp.orig_path
    return {p: fn(t, p) for p, (_, t) in by_part.items()}


def expected_visible(unit):
    """Set of mesh paths the unit should show now, from its genes + the head-set rule (Bare/Native/Crescent/LeafCrescent), or None if unsure."""
    genes = unit.get_component_by_class(ue.NomadGeneticsComponent).get_genes()
    base = part_paths(genes, painted(unit))
    fam, req = request_of(unit)
    if req in options(fam) and "Head" in base:
        base.pop("Head")
        out = set(base.values())
        out.add(HEADSET_DIR + fam[0] + "Bare")
        if req == fam + "_Native":
            out.add(HEADSET_DIR + fam[0] + "Native")
        elif req in ("Crescent", "LeafCrescent"):
            out.add("/Game/Nomads/Biped/HeadSets/SK_T17_" + fam[0] + req)  # MS3 T17: each family has its own Crescent / LeafCrescent mesh
        return out
    return set(base.values())


def spec_all(fam):
    return {p: fam for p in PARTS}


async def settle(t=0.08):
    await H.sleep(t)


async def roll_until(unit, fam, wanted, tries=120):
    """Re-roll the unit's genes with a config that can only give family `fam` for every part, until the head-set request is `wanted`."""
    g = unit.get_component_by_class(ue.NomadGeneticsComponent)
    g.set_editor_property("config", mp.build_config(spec_all(fam)))
    for _ in range(tries):
        g.generate_genes()
        f, r = request_of(unit)
        if f == fam and r == wanted:
            await settle()
            return True
    return False


async def with_empty_lookup(unit, fam):
    """One real roll of `fam` with a blank lookup (no head sets exist, so the request stays unset = how every nomad looked before T19)."""
    look = look_of(unit)
    real = get(look, "lookup")
    g = unit.get_component_by_class(ue.NomadGeneticsComponent)
    g.set_editor_property("config", mp.build_config(spec_all(fam)))
    try:
        look.set_editor_property("lookup", ue.new_object(ue.NomadBipedLookup))
        g.generate_genes()
    finally:
        look.set_editor_property("lookup", real)
    look.refresh_appearance()
    await settle()


async def section(name, coro_fn):
    """Run one block; an exception is recorded as a failed check and the next block still runs."""
    try:
        await coro_fn()
    except Exception as e:
        ok(name + "_ran_without_exception", False, repr(e)[:160])
        H.R["errors"].append(name + ": " + traceback.format_exc()[-400:])


def hold_all(units, keep=None):
    for u in units:
        try:
            u.set_held_still(True)
        except Exception:
            pass
