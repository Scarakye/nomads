# Gen Tool session (morph weights, seeded body stream, reset), PORTED to the headless harness by QA 2026-12-23.
# Was: check_session.py (plain asserts, run by hand in the Editor). Every assert is now its own check, same logic.
# Run: Notes/qa-harness/run_headless.ps1 -Script <this> -Result nomads_v1/Saved/QA/gen-session/result.json -Log <log>  (hold editor.lock)
# No PIE, nothing saved: a NEW config object is built in memory from DA_NomadGeneticsProof, the asset itself is only read.
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal

ok = H.ok


async def run():
    source = unreal.load_asset("/Game/Nomads/Data/DA_NomadGeneticsProof")
    ok("proof_genetics_asset_exists", source is not None)
    if source is None:
        return
    config = unreal.new_object(unreal.NomadGeneticsConfig)
    for name in ("body_parts", "traits"):
        config.set_editor_property(name, source.get_editor_property(name))
    config.set_editor_property("morph_palette_weights", {})
    config.set_editor_property("morph_marking_weights", {})
    config.set_editor_property("default_morph_palette", unreal.Name("None"))
    config.set_editor_property("default_morph_marking", unreal.Name("None"))

    session = unreal.new_object(unreal.NomadGenSession)
    ok("session_initialises", bool(session.initialize(config)))
    session.nomad_name = "Seed check"

    def ids():
        morph = session.get_editor_property("morph")
        return str(morph.palette_id), str(morph.marking_id)

    def body(seed):
        session.randomise_genes_seeded(seed)
        return tuple(session.describe_nomad())

    seeds = (0, 1, 72, -13, 2091)
    baseline = {seed: body(seed) for seed in seeds}
    ok("no_weights_morph_stays_none", ids() == ("None", "None"), ids())
    ok("set_weight_palette_lagoon_1", bool(session.set_morph_weight(True, "Lagoon", 1)))
    ok("set_weight_palette_orchid_2", bool(session.set_morph_weight(True, "Orchid", 2)))
    ok("set_weight_palette_ember_0", bool(session.set_morph_weight(True, "Ember", 0)))
    ok("set_weight_marking_star_1", bool(session.set_morph_weight(False, "Star", 1)))
    ok("weights_mark_unsaved_changes", bool(session.has_unsaved_changes()))

    first, same_body, palette_ok = {}, [], []
    for seed in seeds:
        same_body.append(body(seed) == baseline[seed])
        first[seed] = ids()
        palette_ok.append(first[seed][0] in {"Lagoon", "Orchid"})
    ok("weights_do_not_change_the_body_stream", all(same_body), same_body)
    ok("seeded_palette_is_one_of_the_weighted", all(palette_ok), first)

    config.set_editor_property("morph_palette_weights", {"Orchid": 2.0, "Lagoon": 1.0})
    same_body2, same_ids = [], []
    for seed in seeds:
        same_body2.append(body(seed) == baseline[seed])
        same_ids.append(ids() == first[seed])
    ok("config_weights_keep_the_body_stream", all(same_body2), same_body2)
    ok("config_weights_keep_the_same_morph_per_seed", all(same_ids), same_ids)
    ok("name_kept", session.nomad_name == "Seed check", session.nomad_name)

    session.randomise_all()
    ok("randomise_all_uses_weighted_palette", ids()[0] in {"Lagoon", "Orchid"}, ids())
    ok("set_preview_morph_accepts_valid", bool(session.set_preview_morph("Orchid", "Bloom")))
    ok("set_default_morph_accepts_valid", bool(session.set_default_morph("Lagoon", "Star")))
    before_reset = tuple(session.describe_nomad())
    session.reset_to_saved()
    ok("reset_clears_unsaved", not session.has_unsaved_changes())
    ok("reset_keeps_preview_morph", ids() == ("Orchid", "Bloom"), ids())
    ok("reset_keeps_the_nomad", tuple(session.describe_nomad()) == before_reset)
    ok("unknown_palette_refused", not session.set_preview_morph("NoSuchPalette", "Star"))
    ok("refused_morph_leaves_morph_unchanged", ids() == ("Orchid", "Bloom"), ids())
    ok("baseline_body_still_reproducible", body(seeds[0]) == baseline[seeds[0]])
    ok("seeded_roll_back_to_none_without_weights", ids() == ("None", "None"), ids())
    H.R["numbers"]["seeds_checked"] = len(seeds)


H.start(run, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/gen-session/result.json")
