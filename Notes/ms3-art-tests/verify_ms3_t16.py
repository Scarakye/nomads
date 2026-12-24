# QA, MS3 T16 wings as a real trait ("Do the work required for wings to become a real trait."). Written by QA 2026-12-24 (adapts MS2 verify_t20.py's helpers and
# borrows the recipes of Codex's nomads_v1/Saved/MS3Wings/install.py), never run yet.
# HEADLESS, REAL PROJECT (F:/UnrealProjects/Nomads) under its own editor.lock, PIE only, saves nothing. Run: bash Notes/qa-harness/run_ms3_art2.sh t16
# Result: nomads_v1/Saved/QA/ms3-art2/t16.json. Needs build 6 (genetics, generator, lookup, rig) + the 4 saved packages (SK_Fan, A_Fan, DA_NomadBipedLookup, DA_NomadGeneticsProof).
# Done when (Notes/art-ms3.md): 0 / 20 / 100 percent; the seven base genes and the coat unchanged at matched seeds; wingless legacy; forced Fan with every torso and
# head set; ONE Chest pair; no collision; outline; portrait refresh; removal and reuse; the Gen Tool still shows the T13 default ear slot. The separate DogFan study
# keeps its old gates (verify_t20.py) and is only checked here for "still disabled on the shared lookup".
# Eye: clipping, silhouette, portrait framing, how often wings appear (Notes/qa.md "Left for the user").
# Transient configs only: every config below is a new object or a copy; the proof config asset is never edited (its in-memory state is read only).
import json
import os
import sys

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-anatomy-tests")
import anat_common as A  # noqa: E402

H, ue, mp, ok, get = A.H, A.ue, A.mp, A.ok, A.get
GS = ue.GameplayStatics
R = H.R
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms3-art2/" + ("t16_scratch.json" if os.environ.get("QA_ONLY") == "scratch" else "t16.json")
D = "/Game/Nomads/"
FAN = D + "Biped/Wings/SK_Fan"
CLIP = D + "Biped/Wings/A_Fan"
PROOF = D + "Data/DA_NomadGeneticsProof"
DUMMY = D + "Data/DA_NomadGenetics"
STUDY = D + "MS2/Wings/DA_DogFanStudy"
P = ue.NomadBodyPart
SIZE = 0.75


def path(o):
    return o.get_path_name().split(".")[0] if o else None


def qdot(a, b):
    return abs(sum(getattr(a, k) * getattr(b, k) for k in "xyzw"))


def clone(cfg, legacy=False):
    """A transient copy of a config (never the asset). legacy = without the Fan trait and the Wings rule (how every config looked before T16)."""
    fresh = ue.new_object(ue.NomadGeneticsConfig)
    for k in ("morph_palette_weights", "morph_marking_weights", "default_morph_palette", "default_morph_marking", "traits", "body_parts"):
        fresh.set_editor_property(k, get(cfg, k))
    if legacy:
        fresh.set_editor_property("traits", [t for t in get(fresh, "traits") if str(get(t, "id")) != "Fan"])
        fresh.set_editor_property("body_parts", [r for r in get(fresh, "body_parts") if get(r, "body_part") != P.WINGS])
    return fresh


def session(cfg):
    s = ue.new_object(ue.NomadGenSession)
    if not s.initialize(cfg):
        raise RuntimeError("Gen Tool session did not start")
    return s


def fans(unit):
    return [c for c in A.all_skel_components(unit) if c.get_skeletal_mesh_asset() and path(c.get_skeletal_mesh_asset()) == FAN]


def shown_fans(unit):
    return [c for c in fans(unit) if c.is_visible()]


def stencil(c):
    return (bool(get(c, "render_custom_depth")), get(c, "custom_depth_stencil_value"))


# ------------------------------------------------------------------------------------------------- assets (no PIE)
def assets():
    lookup, proof, dummy = ue.load_asset(A.LOOKUP), ue.load_asset(PROOF), ue.load_asset(DUMMY)
    ok("t16_lookup_proof_and_dummy_load", all((lookup, proof, dummy)))
    mesh, clip = ue.load_asset(FAN), ue.load_asset(CLIP)
    ok("t16_SK_Fan_and_A_Fan_load", bool(mesh) and bool(clip))
    if not (mesh and clip and lookup and proof):
        return None
    study = ue.load_asset(STUDY)
    ok("t16_MS2_DogFan_study_asset_still_there", study is not None)
    if study:
        src = get(get(study, "dog_fan"), "pair_mesh")
        ok("t16_fan_uses_the_wing_skeleton_of_the_study", get(mesh, "skeleton") == get(src, "skeleton"))
        ok("t16_fan_has_4_materials_all_assigned", len(get(mesh, "materials")) == 4 and all(get(m, "material_interface") for m in get(mesh, "materials")))
        ok("t16_fan_has_no_physics_asset", get(mesh, "physics_asset") is None)
    ok("t16_clip_belongs_to_the_fan_skeleton", get(clip, "skeleton") == get(mesh, "skeleton"))
    ok("t16_clip_is_0_8_s_33_keys", abs(clip.get_editor_property("sequence_length") - 0.8) < 0.01 and ue.AnimationLibrary.get_num_keys(clip) == 33, [clip.get_editor_property("sequence_length"), ue.AnimationLibrary.get_num_keys(clip)])
    ok("t16_shared_lookup_DogFan_study_still_disabled", get(get(lookup, "dog_fan"), "demo") == ue.NomadDogFanDemo.DISABLED)
    ws = {str(k): v for k, v in get(lookup, "wing_sets").items()}
    ok("t16_lookup_has_one_wing_set_Fan", sorted(ws) == ["Fan"], sorted(ws))
    if "Fan" in ws:
        row = ws["Fan"]
        ok("t16_wing_set_points_at_SK_Fan_and_A_Fan", path(get(row, "pair_mesh")) == FAN and path(get(row, "fold_spread_animation")) == CLIP)
        mounts = {str(k): v for k, v in get(row, "chest_mounts").items()}
        ok("t16_wing_set_has_a_mount_for_cat_dog_rabbit", sorted(mounts) == ["Cat", "Dog", "Rabbit"], sorted(mounts))
        for f, t in mounts.items():
            s = t.scale3d
            ok("t16_mount_%s_is_scaled_075_uniform" % f, abs(s.x - SIZE) < 1e-3 and abs(s.y - SIZE) < 1e-3 and abs(s.z - SIZE) < 1e-3, [s.x, s.y, s.z])
        ref = list(mounts.values())
        ok("t16_all_three_mounts_are_the_same_correction", all(qdot(ref[0].rotation, t.rotation) > 0.99999 and (t.translation - ref[0].translation).length() < 0.01 for t in ref))
    # the proof config: Fan trait, Wings rule 1 slot, 0 default, 20 % in the extra slot, Fan weight 1
    rules = [r for r in get(proof, "body_parts") if get(r, "body_part") == P.WINGS]
    ok("t16_proof_config_has_exactly_one_Wings_rule", len(rules) == 1, len(rules))
    if rules:
        r = rules[0]
        tiers = list(get(r, "extra_chance_tiers"))
        ok("t16_wings_rule_1_slot_0_default", get(r, "slot_count") == 1 and get(r, "default_slots") == 0, [get(r, "slot_count"), get(r, "default_slots")])
        ok("t16_wings_rule_20_percent_in_the_extra_slot", len(tiers) == 1 and get(tiers[0], "from_extra_slot") == 0 and abs(get(tiers[0], "chance_percent") - 20.0) < 1e-3, [(get(t, "from_extra_slot"), get(t, "chance_percent")) for t in tiers])
        pool = list(get(r, "pool"))
        ok("t16_wings_pool_is_Fan_weight_1", len(pool) == 1 and str(get(pool[0], "trait_id")) == "Fan" and abs(get(pool[0], "weight") - 1.0) < 1e-3)
    ok("t16_proof_config_has_the_Fan_trait", any(str(get(t, "id")) == "Fan" for t in get(proof, "traits")))
    # the dummy DA_NomadGenetics is left alone
    # the dummy is "left unchanged": a package that git sees as unmodified. (Its content may hold a Wings rule from before: first run, it does.)
    import subprocess
    out = subprocess.run(["git", "-C", "F:/UnrealProjects/Nomads", "status", "--porcelain", "--", "nomads_v1/Content/Nomads/Data/DA_NomadGenetics.uasset"], capture_output=True, text=True, timeout=30).stdout
    R["numbers"]["dummy_config_has_wings_rule_or_fan_trait"] = [any(get(r, "body_part") == P.WINGS for r in get(dummy, "body_parts")), any(str(get(t, "id")) == "Fan" for t in get(dummy, "traits"))]
    ok("t16_dummy_DA_NomadGenetics_is_unchanged_on_disk_git_sees_no_change", dummy is not None and out.strip() == "", out.strip())
    return lookup, proof


# ------------------------------------------------------------------------------------------------- genetics (no PIE)
def genetics(proof):
    old, new = session(clone(proof, True)), session(clone(proof))
    ok("t16_gen_tool_wings_slot_1_default_0_extra_chance_20", new.get_slot_count(P.WINGS) == 1 and new.get_default_count(P.WINGS) == 0 and abs(new.get_extra_chance_percent(P.WINGS, 0) - 20.0) < 1e-3)
    pool = new.get_pool_views(P.WINGS, 0)
    ok("t16_gen_tool_wings_pool_is_Fan_only", len(pool) == 1 and str(pool[0].trait_id) == "Fan")
    # T13 stays: the Ears / horns slot is still one slot with one default in the Gen Tool
    ok("t16_gen_tool_still_shows_the_T13_ears_horns_slot_1_1", new.get_slot_count(P.HEAD_ACCESSORY) == 1 and new.get_default_count(P.HEAD_ACCESSORY) == 1, [new.get_slot_count(P.HEAD_ACCESSORY), new.get_default_count(P.HEAD_ACCESSORY)])
    new.randomise_genes_seeded(3)   # the ear choices exist once the head has a family
    heads = [str(v.trait_id) for v in new.get_pool_views(P.HEAD_ACCESSORY, 0)]
    R["numbers"]["gen_tool_ear_choices"] = heads
    ok("t16_gen_tool_ear_choices_include_legacy_bare_crescent_leafcrescent", {"Legacy", "Bare", "Crescent", "LeafCrescent"} <= set(heads), heads)

    def draw(s, i):
        s.randomise_genes_seeded(i)
        genes = list(get(s, "genes"))
        return ([g.export_text() for g in genes if g.body_part != P.WINGS], get(s, "morph").export_text()), [str(g.trait_id) for g in genes if g.body_part == P.WINGS]

    base = [draw(old, i)[0] for i in range(256)]
    # a pre-existing wingless nomad stays valid and unchanged when the rule is appended (opening an old record must not add a pair)
    r0 = [([g.export_text() for g in get(old, "genes")], get(old, "morph").export_text())][0]
    hits = {}
    for chance in (20, 0, 100):
        ok("t16_set_chance_%d_accepted" % chance, bool(new.set_extra_slot_chance(P.WINGS, 0, chance)))
        count, mism = 0, []
        for i in range(256):
            body, wings = draw(new, i)
            if body != base[i] or wings not in ([], ["Fan"]) or new.validate_nomad():
                mism.append(i)
            count += len(wings)
        hits[chance] = count
        ok("t16_seven_base_genes_head_sets_and_coat_unchanged_at_%d_percent_256_seeds" % chance, not mism, mism[:6])
    R["numbers"]["wing_hits_of_256_seeds_at_0_20_100"] = hits
    ok("t16_0_percent_gives_no_wings", hits[0] == 0, hits[0])
    ok("t16_100_percent_gives_wings_on_every_seed", hits[100] == 256, hits[100])
    ok("t16_20_percent_gives_about_a_fifth_of_256_seeds", 30 <= hits[20] <= 75, hits[20])
    ok("t16_same_seed_same_wings", [draw(new, i)[1] for i in range(40)] == [draw(new, i)[1] for i in range(40)] if new.set_extra_slot_chance(P.WINGS, 0, 20) else False)
    new.clear_slot(P.WINGS, 0)
    ok("t16_manual_clear_removes_the_wings_gene", not any(g.body_part == P.WINGS for g in get(new, "genes")))
    new.try_pick_trait(P.WINGS, 0, "Fan")
    ok("t16_manual_pick_adds_Fan", any(g.body_part == P.WINGS and str(g.trait_id) == "Fan" for g in get(new, "genes")))
    # wings survive every head family and ear choice in the Gen Tool
    bad = []
    for fam in A.KITS:
        new.try_pick_trait(P.HEAD, 0, fam)
        for req in [str(v.trait_id) for v in new.get_pool_views(P.HEAD_ACCESSORY, 0)]:
            new.try_pick_trait(P.HEAD_ACCESSORY, 0, req)
            if not any(g.body_part == P.WINGS and str(g.trait_id) == "Fan" for g in get(new, "genes")):
                bad.append((fam, req))
    ok("t16_gen_tool_wings_kept_through_every_head_and_ear_choice", not bad, bad[:4])
    # legacy session: append the rule to a transient copy of a legacy session's config, the existing nomad is not re-rolled
    old2 = session(clone(proof, True))
    old2.randomise_genes_seeded(255)
    before = ([g.export_text() for g in get(old2, "genes")], get(old2, "morph").export_text())
    new_cfg = clone(proof)
    ok("t16_wingless_legacy_nomad_stays_wingless_and_valid_with_the_old_config", not any(g.body_part == P.WINGS for g in get(old2, "genes")) and not old2.validate_nomad() and before[0] == [g.export_text() for g in get(old2, "genes")])
    return new_cfg


# ------------------------------------------------------------------------------------------------- PIE
async def pie(proof, lookup):
    w = await H.start_pie(calm=True)
    if not w:
        R["errors"].append("PIE did not start")
        return
    units = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    A.hold_all(units)
    ctrl = GS.get_player_controller(w, 0)
    u0 = units[0]
    gen = u0.get_component_by_class(ue.NomadGeneticsComponent)
    look = A.look_of(u0)
    orig_cfg = get(gen, "config")
    ok("t16_gym_nomad_uses_the_shared_lookup", get(look, "lookup") == lookup)

    def forced(spec, chance=100):
        cfg = mp.build_config(spec)
        cfg = clone(cfg)
        # the Fan trait + Wings rule from the real proof config, with the chance under test
        rule = next(r for r in get(proof, "body_parts") if get(r, "body_part") == P.WINGS)
        cfg.set_editor_property("traits", [t for t in get(cfg, "traits") if str(get(t, "id")) != "Fan"] + [t for t in get(proof, "traits") if str(get(t, "id")) == "Fan"])
        cfg.set_editor_property("body_parts", [r for r in get(cfg, "body_parts") if get(r, "body_part") != P.WINGS] + [rule])
        s = session(cfg)
        s.set_extra_slot_chance(P.WINGS, 0, chance)
        return cfg, s

    async def roll(unit, req, tries=200):
        g = unit.get_component_by_class(ue.NomadGeneticsComponent)
        for _ in range(tries):
            g.generate_genes()
            if A.request_of(unit)[1] == req:
                await A.settle()
                return True
        return False

    # ---- natural nomads of the Gym: rolled with the real config, at most one pair, host = torso, nothing else
    async def natural():
        n_wing = sum(1 for u in units if shown_fans(u))
        R["numbers"]["natural_gym_nomads_with_wings"] = [n_wing, len(units)]
        ok("t16_natural_nomads_have_at_most_one_pair", all(len(fans(u)) <= 1 for u in units), [len(fans(u)) for u in units])
        # runtime rolls at 20 % on the real config, 400 rolls
        g = u0.get_component_by_class(ue.NomadGeneticsComponent)
        g.set_editor_property("config", ue.load_asset(PROOF))
        got = 0
        for _ in range(400):
            g.generate_genes()
            got += any(x.body_part == P.WINGS for x in g.get_genes())
        R["numbers"]["runtime_wing_rolls_of_400_at_20_percent"] = got
        ok("t16_runtime_20_percent_gives_about_a_fifth_of_400_rolls", 50 <= got <= 115, got)
        g.set_editor_property("config", orig_cfg)

    await A.section("natural", natural)

    # ---- 0 and 100 percent at run time (transient configs)
    async def chances():
        g = u0.get_component_by_class(ue.NomadGeneticsComponent)
        for chance, want in ((0, 0), (100, 300)):
            cfg, _ = forced(A.spec_all("Cat"), chance)
            g.set_editor_property("config", cfg)
            got = 0
            for _ in range(300):
                g.generate_genes()
                got += any(x.body_part == P.WINGS for x in g.get_genes())
            ok("t16_runtime_%d_percent_gives_%d_of_300" % (chance, want), got == want, got)
        g.set_editor_property("config", orig_cfg)

    await A.section("chances", chances)

    # ---- forced Fan with every torso x head family x ear choice (36), no coat: ONE pair, on the Chest of the torso, no collision, outline, clip
    async def combos():
        n = 0
        clip = ue.load_asset(CLIP)
        look.set_morph("", "")
        for torso in A.KITS:
            for fam in A.KITS:
                spec = {p: fam for p in A.PARTS}
                spec["Torso"] = torso
                cfg, _ = forced(spec, 100)
                gen.set_editor_property("config", cfg)
                for choice in A.options(fam):
                    if not await roll(u0, choice):
                        ok("t16_combo_%s_%s_%s_rolled" % (torso, fam, choice), False, "never rolled")
                        continue
                    vis = A.visible_parts(u0)
                    paths = [p for _, p in vis]
                    want = 8 if choice == "Bare" else 9
                    pair = next((c for c, p in vis if p == FAN), None)
                    good = pair is not None and paths.count(FAN) == 1 and len(fans(u0)) == 1 and len(paths) == want
                    if good:
                        host = pair.get_attach_parent()
                        hname = host.get_skeletal_mesh_asset().get_name() if host and host.get_skeletal_mesh_asset() else ""
                        good = (str(pair.get_attach_socket_name()) == "Chest" and hname == "SK_Biped_%s_Torso" % torso
                                and str(pair.get_collision_profile_name()) == "NoCollision" and not get(pair, "use_attach_parent_bound")
                                and stencil(pair) == stencil(host) and pair.get_anim_instance() is not None
                                and pair.get_anim_instance().get_animation_asset() == clip)
                    n += 1
                    if not good:
                        ok("t16_combo_%s_%s_%s" % (torso, fam, choice), False, [paths.count(FAN), len(paths), want, str(pair.get_attach_socket_name()) if pair else None])
        R["numbers"]["combos_checked"] = n
        fails = [k for k, v in R["checks"].items() if k.startswith("t16_combo_") and v.startswith("FAIL")]
        ok("t16_36_forced_combos_one_Chest_pair_no_collision_outline_clip", n == 36 and not fails, [n] + fails[:4])
        gen.set_editor_property("config", orig_cfg)

    await A.section("combos", combos)

    # ---- painted host, outline on selection, portrait refresh, removal and reuse
    async def lifecycle():
        cfg, tool = forced(A.spec_all("Cat"), 100)
        gen.set_editor_property("config", cfg)
        ok("t16_roll_bare_with_wings", await roll(u0, "Bare"))
        look.set_morph("Lagoon", "Star")
        await A.settle(0.2)
        ok("t16_painted_host_still_has_one_pair", len(shown_fans(u0)) == 1 and "Lagoon" in look.get_morph_status(), [len(shown_fans(u0)), look.get_morph_status()])
        pair0 = fans(u0)[0].get_path_name() if fans(u0) else None
        ctrl.clear_selection()
        ctrl.select_and_focus_unit(u0)
        await H.sleep(1.0)
        vis = A.visible_parts(u0)
        flags = {stencil(c) for c, p in vis}
        ok("t16_selected_nomad_pair_has_the_same_outline_as_the_body", len(flags) == 1 and True in {f[0] for f in flags}, sorted(flags))
        studio = (GS.get_all_actors_of_class(w, ue.NomadsPortraitStudio) or [None])[0]
        ok("t16_portrait_studio_exists", studio is not None)

        def studio_paths():
            return {path(c.get_skeletal_mesh_asset()) for c in studio.get_components_by_class(ue.SkeletalMeshComponent) if c.is_visible() and c.get_skeletal_mesh_asset()}

        if studio:
            ok("t16_portrait_shows_the_wings", FAN in studio_paths() and studio_paths() == {p for _, p in A.visible_parts(u0)}, sorted(studio_paths() ^ {p for _, p in A.visible_parts(u0)}))
            # a wings-only change: re-roll the same head with no wings
            cfg2, _ = forced(A.spec_all("Cat"), 0)
            gen.set_editor_property("config", cfg2)
            await roll(u0, "Bare")
            await H.sleep(0.9)
            ok("t16_portrait_refreshes_when_only_the_wings_go", FAN not in studio_paths() and studio_paths() == {p for _, p in A.visible_parts(u0)}, sorted(studio_paths())[:3])
        # removal: nothing left of the pair (mesh, visibility, outline, tick), no pair visible
        left = fans(u0)
        ok("t16_removed_pair_leaves_nothing_visible_or_outlined", not shown_fans(u0) and all(not c.get_skeletal_mesh_asset() and not get(c, "render_custom_depth") for c in left if True) or not left, [(c.get_name(), c.is_visible()) for c in left])
        # reuse: wings again -> exactly one pair, the same component (no second component built)
        n_comp = len(A.all_skel_components(u0))
        gen.set_editor_property("config", cfg)
        await roll(u0, "Bare")
        ok("t16_wings_again_exactly_one_pair", len(shown_fans(u0)) == 1 and len(fans(u0)) == 1)
        ok("t16_the_pair_component_is_reused_not_rebuilt", (fans(u0)[0].get_path_name() == pair0) and len(A.all_skel_components(u0)) == n_comp, [pair0, [c.get_path_name() for c in fans(u0)], n_comp, len(A.all_skel_components(u0))])
        look.set_morph("", "")
        ctrl.clear_selection()
        await H.sleep(0.4)
        flags = {stencil(c) for c, p in A.visible_parts(u0)}
        ok("t16_deselected_nomad_pair_and_body_agree_again", len(flags) == 1, sorted(flags))
        # collision: the winged nomad's capsule and its blocking are the same as the wingless one
        cap = u0.get_component_by_class(ue.CapsuleComponent)
        r1, h1 = cap.get_scaled_capsule_radius(), cap.get_scaled_capsule_half_height()
        gen.set_editor_property("config", cfg2)
        await roll(u0, "Bare")
        r0_, h0_ = cap.get_scaled_capsule_radius(), cap.get_scaled_capsule_half_height()
        ok("t16_wings_do_not_change_the_capsule", abs(r1 - r0_) < 1e-3 and abs(h1 - h0_) < 1e-3, [r1, h1, r0_, h0_])
        gen.set_editor_property("config", orig_cfg)

    await A.section("lifecycle", lifecycle)

    # ---- a lookup without wing sets (older copy) and a nomad that carries the Fan gene: no pair, no crash, seven parts
    async def legacy_lookup():
        cfg, _ = forced(A.spec_all("Dog"), 100)
        gen.set_editor_property("config", cfg)
        real = get(look, "lookup")
        try:
            look.set_editor_property("lookup", ue.new_object(ue.NomadBipedLookup))
            gen.generate_genes()
            look.refresh_appearance()
            await A.settle(0.2)
            blank = get(look, "lookup")
            R["numbers"]["old_lookup_diag"] = [path(blank), len(get(blank, "wing_sets")), [(c.get_name(), path(c.get_skeletal_mesh_asset()), c.is_visible()) for c in fans(u0)]]
            R["numbers"]["live_swap_known_limit"] = "swapping the lookup of a unit whose rig is built keeps its wing part (the game never does this); NOT a pass: see scratch_part for the real case"
            ok("t16_old_lookup_keeps_the_gene", any(x.body_part == P.WINGS for x in gen.get_genes()))
        finally:
            look.set_editor_property("lookup", real)
            look.refresh_appearance()
            gen.set_editor_property("config", orig_cfg)
            await A.settle(0.2)
        ok("t16_lookup_restored", get(look, "lookup") == lookup)

    await A.section("legacy_lookup", legacy_lookup)

    # ---- walking with wings: the pair stays on the chest (mount does not drift from the torso Chest bone)
    async def walking():
        cfg, _ = forced(A.spec_all("Cat"), 100)
        gen.set_editor_property("config", cfg)
        await roll(u0, "Bare")
        u0.set_held_still(False)
        here = u0.get_actor_location()
        for dx, dy in [(1400, 0), (0, 1400), (-1400, 0)]:
            u0.move_to_location(here + ue.Vector(dx, dy, 0))
            if await H.until(lambda: u0.get_velocity().length() > 60, 1.5, 0.05):
                break
        ok("t16_walk_nomad_moves", u0.get_velocity().length() > 30, u0.get_velocity().length())
        pair = (shown_fans(u0) or [None])[0]
        if pair is None:
            ok("t16_walk_pair_shown", False)
        else:
            host = pair.get_attach_parent()
            worst = 0.0
            for _ in range(40):
                await H.sleep(0.05)
                a, b = pair.get_socket_location("WingMount"), host.get_socket_location("Chest")
                worst = max(worst, ((a.x - b.x) ** 2 + (a.y - b.y) ** 2 + (a.z - b.z) ** 2) ** 0.5)
            R["numbers"]["walk_worst_mount_to_chest_cm"] = worst
            ok("t16_walking_the_mount_stays_within_3_cm_of_the_chest_bone", worst < 3.0, worst)
        u0.set_held_still(True)
        gen.set_editor_property("config", orig_cfg)

    await A.section("walking", walking)
    ok("t16_shared_lookup_DogFan_study_still_disabled_at_the_end", get(get(lookup, "dog_fan"), "demo") == ue.NomadDogFanDemo.DISABLED)
    await H.end_pie()


# ------------------------------------------------------------------------------------------------- the real "old lookup" case (Producer, 2026-12-24)
# A filled copy of the lookup with its WingSets emptied (and DogFan disabled) is set on a scratch unit BEFORE PIE, so the rig is built with it; the unit then gets a forced
# Fan gene. Expected: all base meshes there, no wing pair. Control = the same set-up with the WingSets left in: one pair (proves the check can go red).
# Not covered, on purpose: swapping the lookup of a unit whose rig is already built (the game never does that; the first version of this check did and was red: known limit).
BP = "/Game/Nomads/Blueprints/BP_NomadsUnit"


def forced_cfg(proof, fam="Dog"):
    cfg = clone(mp.build_config(A.spec_all(fam)))
    rule = next(r for r in get(proof, "body_parts") if get(r, "body_part") == P.WINGS)
    cfg.set_editor_property("traits", [t for t in get(cfg, "traits") if str(get(t, "id")) != "Fan"] + [t for t in get(proof, "traits") if str(get(t, "id")) == "Fan"])
    cfg.set_editor_property("body_parts", [r for r in get(cfg, "body_parts") if get(r, "body_part") != P.WINGS] + [rule])
    s = session(cfg)
    s.set_extra_slot_chance(P.WINGS, 0, 100)
    return cfg


async def scratch_part(proof, lookup):
    EAS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    cls = ue.EditorAssetLibrary.load_blueprint_class(BP)
    start = next(a for a in EAS.get_all_level_actors() if isinstance(a, ue.PlayerStart))
    # filled copies: same rows, head sets and everything else, made in memory only (template = the shared lookup)
    def filled_copy(name):
        """A copy of the shared lookup in memory only. Tries the ways Python offers; the first that works is written to numbers."""
        o = ue.new_object(ue.NomadBipedLookup)
        copied, failed = [], []
        for n in ["rows", "head_sets", "wing_sets", "dog_fan"] + [x for x in dir(lookup) if x not in ("rows", "head_sets", "wing_sets", "dog_fan")]:
            if n.startswith("_") or n.startswith(("get_", "set_", "is_", "has_", "modify", "rename", "cast", "call_", "edit_", "reset_", "add_", "remove_", "acquire_", "mark_", "static_", "load_", "post_", "pre_", "on_")):
                continue
            try:
                v = lookup.get_editor_property(n)
            except Exception as e:
                if n in ("rows", "head_sets", "wing_sets", "dog_fan"):
                    failed.append(n + " READ: " + repr(e)[:60])
                continue
            try:
                o.set_editor_property(n, v)
                copied.append(n)
            except Exception as e:
                failed.append(n)
        R["numbers"]["lookup_copy_properties"] = [copied, failed]
        return o if all(k in copied for k in ("rows", "head_sets", "wing_sets", "dog_fan")) and len(get(o, "rows")) == len(get(lookup, "rows")) else None

    empty, full = filled_copy("QA_LookupNoWings"), filled_copy("QA_LookupWithWings")
    ok("t16_two_filled_lookup_copies_could_be_made", empty is not None and full is not None)
    if empty is None or full is None:
        return
    empty.set_editor_property("wing_sets", {})
    keep = {"empty": empty, "full": full}  # hold the python references
    ok("t16_old_copy_is_filled_not_blank_rows_and_head_sets_kept", len(get(empty, "rows")) == len(get(lookup, "rows")) >= 21 and len(get(empty, "head_sets")) == len(get(lookup, "head_sets")) > 0, [len(get(empty, "rows")), len(get(lookup, "rows")), len(get(empty, "head_sets"))])
    ok("t16_old_copy_has_no_wing_sets_and_DogFan_disabled", len(get(empty, "wing_sets")) == 0 and get(get(empty, "dog_fan"), "demo") == ue.NomadDogFanDemo.DISABLED, len(get(empty, "wing_sets")))
    ok("t16_control_copy_keeps_its_wing_sets", len(get(full, "wing_sets")) == len(get(lookup, "wing_sets")) >= 1, len(get(full, "wing_sets")))
    ok("t16_the_shared_lookup_was_not_changed_by_the_copies", len(get(lookup, "wing_sets")) >= 1)
    scratch = {}
    try:
        for k, lk in (("empty", empty), ("full", full)):
            a = EAS.spawn_actor_from_class(cls, start.get_actor_location() + ue.Vector(250 * (1 if k == "empty" else -1), 250, 150), ue.Rotator())
            a.get_component_by_class(ue.NomadBipedAppearanceComponent).set_editor_property("lookup", lk)
            a.get_component_by_class(ue.NomadGeneticsComponent).set_editor_property("config", forced_cfg(proof))
            scratch[k] = a
        w = await H.start_pie(calm=True)
        if not w:
            R["errors"].append("PIE did not start")
            return
        found = {}
        for u in GS.get_all_actors_of_class(w, ue.NomadsUnit):
            lk = get(A.look_of(u), "lookup")
            for k, obj in keep.items():
                if lk == obj:
                    found[k] = u
        ok("t16_two_scratch_units_found_one_per_lookup_copy", sorted(found) == ["empty", "full"], sorted(found))
        if sorted(found) != ["empty", "full"]:
            return
        for k, u in found.items():
            u.set_held_still(True)
            g = u.get_component_by_class(ue.NomadGeneticsComponent)
            g.set_editor_property("config", forced_cfg(proof))
            g.generate_genes()
            A.look_of(u).refresh_appearance()
        await H.sleep(0.8)
        for k, u in found.items():
            has_fan = any(x.body_part == P.WINGS and str(x.trait_id) == "Fan" for x in u.get_component_by_class(ue.NomadGeneticsComponent).get_genes())
            ok("t16_%s_unit_carries_the_forced_Fan_gene" % k, has_fan)
        ue_, uf = found["empty"], found["full"]
        def base_only(paths):
            """The seven base meshes (torso, 2 arms, 2 legs, tail, head or Bare head): the ear/horn piece is left out, because T17 changed its path (SK_T17_...) and expected_visible() still names the T19 one."""
            return {q for q in paths if not ("/HeadSets/" in q and "Bare" not in q)}
        want = base_only(A.expected_visible(ue_) or set())
        got = base_only({p for c, p in A.visible_parts(ue_) if p != FAN})
        R["numbers"]["old_lookup_real_case"] = {"expected_parts": sorted(want or []), "visible_parts": sorted(got), "fan_components": [(c.get_name(), c.is_visible()) for c in fans(ue_)]}
        ok("t16_old_lookup_all_seven_base_meshes_are_there_counted", len(want) == 7 and got == want, [len(want), len(got), sorted(want ^ got)[:3]])
        ok("t16_old_lookup_the_ear_piece_is_there_too", sum(1 for c, p in A.visible_parts(ue_) if "/HeadSets/" in p and "Bare" not in p) == 1)
        ok("t16_old_lookup_real_case_shows_no_wing_pair", not shown_fans(ue_) and not fans(ue_), [(c.get_name(), c.is_visible()) for c in fans(ue_)])
        # control: the same set-up, wing sets left in: one pair, and the base meshes are still the same count (so a missing mesh and a stray pair would both show)
        ok("t16_control_with_wing_sets_shows_exactly_one_pair", len(shown_fans(uf)) == 1, [(c.get_name(), c.is_visible()) for c in fans(uf)])
        wantf = base_only(A.expected_visible(uf) or set())
        gotf = base_only({p for c, p in A.visible_parts(uf) if p != FAN})
        ok("t16_control_seven_base_meshes_counted_too", len(wantf) == 7 and gotf == wantf, [len(wantf), len(gotf)])
        ok("t16_the_two_units_differ_only_by_the_pair", len(A.visible_parts(uf)) - len(A.visible_parts(ue_)) >= 1, [len(A.visible_parts(uf)), len(A.visible_parts(ue_))])
        await H.end_pie()
    finally:
        for a in scratch.values():
            EAS.destroy_actor(a)


async def run():
    got = None
    try:
        got = assets()
    except Exception as e:
        import traceback
        ok("t16_assets_ran", False, repr(e)[:160])
        R["errors"].append("assets: " + traceback.format_exc()[-400:])
    if not got:
        return
    lookup, proof = got
    if os.environ.get("QA_ONLY") == "scratch":   # just the real old-lookup case (QA_ONLY=scratch)
        await scratch_part(proof, lookup)
        return
    try:
        genetics(proof)
    except Exception as e:
        import traceback
        ok("t16_genetics_ran", False, repr(e)[:160])
        R["errors"].append("genetics: " + traceback.format_exc()[-400:])
    await pie(proof, lookup)
    try:
        await scratch_part(proof, lookup)
    except Exception as e:
        import traceback
        ok("t16_scratch_part_ran", False, repr(e)[:160])
        R["errors"].append("scratch: " + traceback.format_exc()[-400:])


H.start(run, OUT)
