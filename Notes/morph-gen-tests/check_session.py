"""Run in Unreal Editor Python after the batched build. No asset edits or saves."""

import unreal


def run():
    source = unreal.load_asset("/Game/Nomads/Data/DA_NomadGeneticsProof")
    assert source, "The proof genetics asset is required"
    config = unreal.new_object(unreal.NomadGeneticsConfig)
    for name in ("body_parts", "traits"):
        config.set_editor_property(name, source.get_editor_property(name))
    config.set_editor_property("morph_palette_weights", {})
    config.set_editor_property("morph_marking_weights", {})
    config.set_editor_property("default_morph_palette", unreal.Name("None"))
    config.set_editor_property("default_morph_marking", unreal.Name("None"))

    session = unreal.new_object(unreal.NomadGenSession)
    assert session.initialize(config)
    session.nomad_name = "Seed check"

    def ids():
        morph = session.get_editor_property("morph")
        return str(morph.palette_id), str(morph.marking_id)

    def body(seed):
        session.randomise_genes_seeded(seed)
        return tuple(session.describe_nomad())

    seeds = (0, 1, 72, -13, 2091)
    baseline = {seed: body(seed) for seed in seeds}
    assert ids() == ("None", "None")
    assert session.set_morph_weight(True, "Lagoon", 1)
    assert session.set_morph_weight(True, "Orchid", 2)
    assert session.set_morph_weight(True, "Ember", 0)
    assert session.set_morph_weight(False, "Star", 1)
    assert session.has_unsaved_changes()
    first = {}
    for seed in seeds:
        assert body(seed) == baseline[seed]
        first[seed] = ids()
        assert first[seed][0] in {"Lagoon", "Orchid"}
    config.set_editor_property("morph_palette_weights", {"Orchid": 2.0, "Lagoon": 1.0})
    for seed in seeds:
        assert body(seed) == baseline[seed]
        assert ids() == first[seed]
    assert session.nomad_name == "Seed check"
    session.randomise_all()
    assert ids()[0] in {"Lagoon", "Orchid"}
    assert session.set_preview_morph("Orchid", "Bloom")
    assert session.set_default_morph("Lagoon", "Star")
    before_reset = tuple(session.describe_nomad())
    session.reset_to_saved()
    assert not session.has_unsaved_changes()
    assert ids() == ("Orchid", "Bloom")
    assert tuple(session.describe_nomad()) == before_reset
    assert not session.set_preview_morph("NoSuchPalette", "Star")
    assert ids() == ("Orchid", "Bloom")
    assert body(seeds[0]) == baseline[seeds[0]]
    assert ids() == ("None", "None")
    return {"seeds_checked": len(seeds), "body_stream_preserved": True, "reset_passed": True}


if __name__ == "__main__":
    unreal.log(str(run()))
