# Round-2 checks for UNomadGenSession. Run in the Editor (Python). Never saves: every edit is undone with reset_to_saved().
import unreal
P = unreal.NomadBodyPart
K = unreal.NomadTraitKind
s = unreal.new_object(unreal.NomadGenSession)
assert s.initialize(None)
out = []
def check(name, cond):
    out.append(("PASS " if cond else "FAIL ") + name)

def chances(part):
    n = s.get_slot_count(part) - s.get_mandatory_count(part)
    return [round(s.get_bonus_chance_percent(part, i), 3) for i in range(n + 2)]

# 1. one bonus slot changes, others untouched
before = chances(P.EXTRA_LIMBS)
s.set_bonus_slot_chance(P.EXTRA_LIMBS, 1, 77.0)
after = chances(P.EXTRA_LIMBS)
check("per-slot chance: only slot 1 changed", [i for i in range(len(before)) if before[i] != after[i]] == [1] and after[1] == 77.0)
check("unsaved marker set", s.has_unsaved_changes())
s.reset_to_saved()
check("reset restores chances + clears marker", chances(P.EXTRA_LIMBS) == before and not s.has_unsaved_changes())

# 2. slot counts prune genes
s.randomise_genes_seeded(7)
tot, man = s.get_slot_count(P.HEAD), s.get_mandatory_count(P.HEAD)
s.set_slot_counts(P.HEAD, 1, 5)
check("slot counts clamp mandatory to total", s.get_slot_count(P.HEAD) == 1 and s.get_mandatory_count(P.HEAD) == 1)
check("genes beyond new total dropped", all(g.slot_index < 1 for g in s.genes if g.body_part == P.HEAD))
s.reset_to_saved()
check("reset restores counts", (s.get_slot_count(P.HEAD), s.get_mandatory_count(P.HEAD)) == (tot, man))

# 3. trait rows + name/kind
rows = s.get_trait_rows(-1, -1)
check("rows exist", len(rows) > 0)
check("part filter", all(r.body_part == P.TAIL for r in s.get_trait_rows(P.TAIL.value, -1)))
check("kind filter", all(r.kind == K.ADDITIVE for r in s.get_trait_rows(-1, K.ADDITIVE.value)))
r0 = rows[0]
s.set_trait_display_name(r0.trait_id, "ZZ Test")
check("rename shows in rows", any(r.display_name == "ZZ Test" for r in s.get_trait_rows(-1, -1)))
new_kind = K.ADDITIVE if r0.kind == K.EXCLUSIVE else K.EXCLUSIVE
s.set_trait_kind(r0.trait_id, new_kind)
check("kind change shows", all(r.kind == new_kind for r in s.get_trait_rows(-1, -1) if r.trait_id == r0.trait_id))
s.set_pool_weight(r0.body_part, r0.trait_id, 9.0)
check("weight change", any(r.weight == 9.0 for r in s.get_trait_rows(r0.body_part.value, -1) if r.trait_id == r0.trait_id))
s.reset_to_saved()
check("reset restores name/kind/weight", s.get_trait_rows(-1, -1) == rows and not s.has_unsaved_changes())

# 4. move pool entry
why = s.move_pool_entry(r0.body_part, r0.trait_id, r0.body_part); ok = (why == "")  # Python returns only the out-param: "" = success
check("move to same part is a no-op ok", ok)
target = next((p for p in (P.TAIL, P.WINGS, P.PASSIVES) if p != r0.body_part and not any(r.trait_id == r0.trait_id for r in s.get_trait_rows(p.value, -1))), None)
if target is not None:
    why = s.move_pool_entry(r0.body_part, r0.trait_id, target); ok = (why == "")
    check("move works", ok and any(r.trait_id == r0.trait_id for r in s.get_trait_rows(target.value, -1)))
    dup = s.move_pool_entry(target, r0.trait_id, target)  # same part: still fine
    s.reset_to_saved()
    check("reset undoes move", s.get_trait_rows(-1, -1) == rows)

# 5. generation stays valid after edits
s.set_bonus_slot_chance(P.HEAD, 0, 100.0)
bad = 0
for i in range(300):
    s.randomise_all()
    if s.validate_nomad():
        bad += 1
check("300 nomads valid after edits", bad == 0)
s.reset_to_saved()
check("final: nothing unsaved", not s.has_unsaved_changes())
unreal.log("GENTOOL ROUND2\n" + "\n".join(out))
