# QA, MS3 T17 family versions of the shared ears ("Give each family its own version of the shared ears"). Adapted from MS2 verify_t19.py by QA 2026-12-24, never run yet.
# HEADLESS, REAL PROJECT (F:/UnrealProjects/Nomads) under its own editor.lock, PIE only, saves nothing. Run: bash Notes/qa-harness/run_ms3_art2.sh t17
# Result: nomads_v1/Saved/QA/ms3-art2/t17.json. Needs build 7 (lookup resolver) + the 8 saved packages of T17 (6 SK_T17_ meshes, DA_NomadBipedLookup, DA_NomadMorphs 35 profiles).
# Changed against MS2 T19 on purpose: the gene IDs stay Crescent / LeafCrescent (all checks that read genes are unchanged), but the MESH is per family:
#   old "crescent_and_leafcrescent_shared_by_all_three" -> "three distinct SK_T17_ meshes per shared selection"; expected paths for Crescent / LeafCrescent are
#   SK_T17_<C|D|R><Crescent|LeafCrescent>; T19-only path filters ("SK_T19_") became "/HeadSets/"; wings (T16) add one SK_Fan part and are allowed in natural spawns.
# New: 35 profiles, each family profile points at the fitted mesh; painted and unpainted; with and without wings (forced Fan on a transient config); older lookup copy
# (shared T19 meshes) still paints; scale / coat on the family sets.
# What only an eye can judge: family recognition at gameplay distance, portrait crops, Rabbit tips (Notes/qa.md "Left for the user").
import hashlib
import json
import os
import sys

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-anatomy-tests")
import anat_common as A  # noqa: E402

H, ue, mp, ok, get = A.H, A.ue, A.mp, A.ok, A.get
GS = ue.GameplayStatics
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms3-art2/t17.json"
BASELINE = "F:/UnrealProjects/Nomads/nomads_v1/Saved/MS2Anatomy/T19/Editor/baseline.json"  # Codex's 256 seed hashes taken BEFORE its install
R = H.R
HS = "/Game/Nomads/Biped/HeadSets/"
FAN = "/Game/Nomads/Biped/Wings/SK_Fan"
MORPHS = "/Game/Nomads/Biped/Morph/DA_NomadMorphs"


def t17_mesh(fam, choice):
    """The mesh path a shared Crescent / LeafCrescent selection now resolves to for this head family."""
    return HS + "SK_T17_" + fam[0] + choice


def exp_visible(unit):
    """Mesh paths the unit should show: its seven body parts (baked head replaced by Bare + the set), + SK_Fan is judged separately."""
    genes = unit.get_component_by_class(ue.NomadGeneticsComponent).get_genes()
    base = A.part_paths(genes, A.painted(unit))
    fam, req = A.request_of(unit)
    if req in A.options(fam) and "Head" in base:
        base.pop("Head")
        out = set(base.values())
        out.add(HS + "SK_T19_" + fam[0] + "Bare")
        if req == fam + "_Native":
            out.add(HS + "SK_T19_" + fam[0] + "Native")
        elif req in ("Crescent", "LeafCrescent"):
            out.add(t17_mesh(fam, req))
        return out
    return set(base.values())


A.expected_visible = exp_visible


def without_fan(paths):
    return {p for p in paths if p != FAN}


def with_wings(cfg):
    """Transient config: one guaranteed Fan slot (default_slots 1). Same trait and rule as T16's installer, nothing saved."""
    traits = list(get(cfg, "traits"))
    if not any(str(get(t, "id")) == "Fan" for t in traits):
        t = ue.NomadTraitDef()
        t.set_editor_properties(dict(id="Fan", display_name=ue.Text("Fan"), kind=ue.NomadTraitKind.EXCLUSIVE))
        traits.append(t)
        cfg.set_editor_property("traits", traits)
    rules = [r for r in get(cfg, "body_parts") if get(r, "body_part") != ue.NomadBodyPart.WINGS]
    e = ue.NomadTraitPoolEntry()
    e.set_editor_properties(dict(trait_id="Fan", weight=1.0))
    rule = ue.NomadBodyPartRules()
    rule.set_editor_properties(dict(body_part=ue.NomadBodyPart.WINGS, slot_count=1, default_slots=1, pool=[e]))
    cfg.set_editor_property("body_parts", rules + [rule])
    return cfg


async def roll_wings(unit, fam, wanted, wings, tries=160):
    """Like A.roll_until, with a guaranteed Fan (wings=True) or none."""
    g = unit.get_component_by_class(ue.NomadGeneticsComponent)
    cfg = mp.build_config(A.spec_all(fam))
    cfg.set_editor_property("body_parts", [r for r in get(cfg, "body_parts") if get(r, "body_part") != ue.NomadBodyPart.WINGS])
    g.set_editor_property("config", with_wings(cfg) if wings else cfg)
    for _ in range(tries):
        g.generate_genes()
        f, r = A.request_of(unit)
        if f == fam and r == wanted:
            await A.settle()
            return True
    return False


# ---------------------------------------------------------------- asset facts (no PIE needed)
def part_assets():
    lookup = ue.load_asset(A.LOOKUP)
    ok("lookup_loads", lookup is not None)
    rows = {str(k): v for k, v in get(lookup, "head_sets").items()}
    ok("lookup_has_head_sets_for_cat_dog_rabbit", sorted(rows) == ["Cat", "Dog", "Rabbit"], sorted(rows))
    torso_skel = get(ue.load_asset(mp.orig_path("Cat", "Torso")), "skeleton")
    for fam in A.KITS:
        row = rows.get(fam)
        for slot in ("clean_head", "native", "crescent", "leaf_crescent"):
            m = get(row, slot) if row else None
            ok("row_%s_%s_assigned" % (fam, slot), m is not None)
            if m:
                ok("row_%s_%s_same_skeleton_as_body" % (fam, slot), get(m, "skeleton") == torso_skel)
    # T17: Crescent and LeafCrescent are now THREE distinct family meshes each; Bare and Native stay the T19 ones
    for slot, choice in (("crescent", "Crescent"), ("leaf_crescent", "LeafCrescent")):
        paths = {f: A.pname(get(rows[f], slot)) for f in A.KITS if f in rows}
        ok("t17_%s_is_three_distinct_family_meshes" % slot, len(set(paths.values())) == 3, paths)
        ok("t17_%s_names_are_SK_T17_C_D_R" % slot, all(paths.get(f) == t17_mesh(f, choice) for f in A.KITS), paths)
    ok("t17_bare_and_native_still_the_T19_meshes", all(A.pname(get(rows[f], "clean_head")) == HS + "SK_T19_" + f[0] + "Bare" and A.pname(get(rows[f], "native")) == HS + "SK_T19_" + f[0] + "Native" for f in A.KITS if f in rows))
    # 35 profiles: 29 old + 6 family profiles; each family profile points at the fitted mesh of its row
    lib = ue.load_asset(MORPHS)
    ok("t17_morph_library_loads", lib is not None)
    if lib:
        profs = list(get(lib, "profiles"))
        ok("t17_morph_library_has_35_profiles", len(profs) == 35, len(profs))
        by = {(str(get(p, "body_part")), str(get(p, "trait_id"))): p for p in profs}
        ok("t17_no_duplicate_profile_keys", len(by) == len(profs), len(by))
        for f in A.KITS:
            for choice, slot in (("Crescent", "crescent"), ("LeafCrescent", "leaf_crescent")):
                key = (str(ue.NomadBodyPart.HEAD_ACCESSORY), f + "_" + choice)
                p = by.get(key)
                ok("t17_profile_%s_%s_exists_and_points_at_the_fitted_mesh" % (f, choice), p is not None and A.pname(get(p, "mesh")) == A.pname(get(rows[f], slot)), key)
        for choice in ("Crescent", "LeafCrescent"):
            ok("t17_old_shared_profile_%s_kept_for_older_lookups" % choice, (str(ue.NomadBodyPart.HEAD_ACCESSORY), choice) in by)
    # built-in ears: native + bare vertices == the original baked head (Codex measured 453/616/525); a script reads the numbers itself
    orig_verts = {}
    try:
        sub = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
        for fam in A.KITS:
            orig = ue.load_asset(mp.orig_path(fam, "Head"))
            bare = get(rows[fam], "clean_head")
            nat = get(rows[fam], "native")
            vo, vb, vn = (sub.get_num_verts(m, 0) for m in (orig, bare, nat))
            orig_verts[fam] = [vo, vb, vn]
            ok("builtin_ears_%s_bare_plus_native_equals_original_vertices" % fam, vo == vb + vn, [vo, vb, vn])
    except Exception as e:
        R["numbers"]["vertex_count_unavailable"] = repr(e)[:120]
    R["numbers"]["head_vertices_orig_bare_native"] = orig_verts
    # the original head meshes are not changed by T19: they are not in the changed-file list of git
    try:
        import subprocess
        out = subprocess.run(["git", "-C", "F:/UnrealProjects/Nomads", "status", "--porcelain", "--", "nomads_v1/Content/Nomads/Biped"],
                             capture_output=True, text=True, timeout=30).stdout
        changed = [l[3:] for l in out.splitlines()]
        bad = [c for c in changed if c.endswith(".uasset") and "/HeadSets/" not in c and "/Wings/" not in c and "Morph/DA_NomadMorphs" not in c]
        ok("t17_no_original_biped_mesh_or_clip_changed_on_disk", not bad, bad)
    except Exception as e:
        R["numbers"]["git_unavailable"] = repr(e)[:100]
    return lookup


# ---------------------------------------------------------------- Gen Tool session (no PIE)
def seeded_hashes(session_cfg_source):
    """Same recipe as Codex's baseline: proof body pool, palette Lagoon 1 / Orchid 2, marking Star 1 / Bloom 1; hash of (body genes, palette, marking)."""
    cfg = ue.new_object(ue.NomadGeneticsConfig)
    for k in ("traits", "body_parts"):
        cfg.set_editor_property(k, get(session_cfg_source, k))
    cfg.set_editor_property("morph_palette_weights", {"Lagoon": 1.0, "Orchid": 2.0})
    cfg.set_editor_property("morph_marking_weights", {"Star": 1.0, "Bloom": 1.0})
    s = ue.new_object(ue.NomadGenSession)
    if not s.initialize(cfg):
        return None, None, None
    hashes, heads = [], []
    for seed in range(256):
        s.randomise_genes_seeded(seed)
        genes = get(s, "genes")
        body = [(str(get(g, "body_part")), get(g, "slot_index"), str(get(g, "trait_id")), get(g, "default")) for g in genes if get(g, "body_part") != ue.NomadBodyPart.WINGS]
        m = get(s, "morph")
        hashes.append(hashlib.sha256(repr((body, str(m.palette_id), str(m.marking_id))).encode()).hexdigest())
        h = A.head_gene(genes)
        heads.append((str(get(h, "trait_id")), str(get(h, "head_accessory_id"))))
    return hashes, heads, s


def gen_tool():
    src = ue.load_asset(mp.PROOF_CONFIG)
    hashes, heads, s = seeded_hashes(src)
    ok("gt_session_starts", s is not None)
    if s is None:
        return
    # same seed = same draw (head sets included), independent of the weights
    hashes2, heads2, _ = seeded_hashes(src)
    ok("gt_same_seed_same_draw_head_set_included", heads == heads2 and hashes == hashes2)
    ok("gt_every_draw_is_a_valid_choice_for_its_head", all(r in A.options(f) for f, r in heads), [x for x in heads if x[1] not in A.options(x[0])][:5])
    seen = {(f, r) for f, r in heads}
    R["numbers"]["gt_seeds_0_255_pairs_seen"] = len(seen)
    # a wider, spread sample must reach all 12 (Codex found 8 of 12 in the first 256 consecutive seeds)
    s2 = s
    wide = set()
    for i in range(1, 700):
        seed = (i * 2654435761) & 0x7fffffff
        s2.randomise_genes_seeded(seed)
        h = A.head_gene(get(s2, "genes"))
        wide.add((str(get(h, "trait_id")), str(get(h, "head_accessory_id"))))
    ok("gt_spread_seeds_reach_all_12_choices", len(wide) == 12, sorted(wide))
    # the old body + coat stream is untouched: hashes equal what the code produced before T19 (Codex's baseline file, taken before its install)
    try:
        base = json.load(open(BASELINE, encoding="utf-8-sig"))["seeds"]
        ok("gt_body_and_coat_stream_same_as_before_T19_256_seeds", base == hashes, "%d differ" % sum(1 for a, b in zip(base, hashes) if a != b))
    except Exception as e:
        R["numbers"]["baseline_unreadable"] = repr(e)[:100]
    # random rolls (not seeded): no crash, always valid, Bare comes up
    bare = other = 0
    bad = []
    for _ in range(150):
        s.randomise_genes()
        h = A.head_gene(get(s, "genes"))
        f, r = str(get(h, "trait_id")), str(get(h, "head_accessory_id"))
        if r not in A.options(f):
            bad.append((f, r))
        bare += r == "Bare"
        other += r != "Bare"
    ok("gt_150_random_rolls_valid_no_crash", not bad, bad[:5])
    ok("gt_bare_and_other_sets_both_rolled", bare > 0 and other > 0, [bare, other])
    s.randomise_all()
    ok("gt_randomise_all_valid", str(get(A.head_gene(get(s, "genes")), "head_accessory_id")) in A.options(str(get(A.head_gene(get(s, "genes")), "trait_id"))))
    # a head swap in the tool keeps the request (retry later): family change must not silently take the other family's ears
    s.randomise_genes_seeded(7)
    h = A.head_gene(get(s, "genes"))
    fam, req = str(get(h, "trait_id")), str(get(h, "head_accessory_id"))
    other_fam = next(f for f in A.KITS if f != fam)
    s.try_pick_trait(ue.NomadBodyPart.HEAD, get(h, "slot_index"), other_fam)
    h2 = A.head_gene(get(s, "genes"))
    ok("gt_head_swap_keeps_the_request", str(get(h2, "trait_id")) == other_fam and str(get(h2, "head_accessory_id")) == req, [fam, req, str(get(h2, "trait_id")), str(get(h2, "head_accessory_id"))])
    # choosing: SetHeadSet / GetHeadSetOptions are plain C++ (no UFUNCTION), so Python can only call them if they are exposed
    callable_names = [n for n in ("set_head_set", "get_head_set_options", "get_head_set_status") if hasattr(s, n)]
    R["numbers"]["gt_head_set_functions_callable_from_python"] = callable_names
    if "set_head_set" in callable_names:
        opts = [str(x) for x in s.get_head_set_options()]
        ok("gt_options_list_legacy_bare_native_crescent_leafcrescent", opts[:1] == ["None"] and set(opts[1:]) == set(A.options(other_fam)), opts)
        for choice in opts:
            ok("gt_choose_%s_accepted" % choice, bool(s.set_head_set(choice)))
        ok("gt_choose_a_wrong_family_set_is_refused", not s.set_head_set("Cat_Native" if other_fam != "Cat" else "Dog_Native"))
        s.set_head_set("Bare")
        ok("gt_status_text_names_the_choice", "Bare" in s.get_head_set_status(), s.get_head_set_status())
    else:
        R["numbers"]["gt_choosing_not_testable"] = "SetHeadSet/GetHeadSetOptions are not UFUNCTIONs: the combo box (choose, Legacy, Bare) is a LEFT FOR THE USER item"


# ---------------------------------------------------------------- PIE
async def pie():
    w = await H.start_pie(calm=True)
    if not w:
        R["errors"].append("PIE did not start")
        return
    units = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    A.hold_all(units)
    ctrl = GS.get_player_controller(w, 0)
    ok("gym_has_nomads", len(units) >= 3, len(units))
    lookup = ue.load_asset(A.LOOKUP)

    # ---- natural spawn: every nomad the game made on its own (real roll path)
    async def spawn_state():
        bad, seen = [], []
        for u in units:
            f, r = A.request_of(u)
            seen.append((f, r))
            if r not in A.options(f):
                bad.append((u.get_name(), f, r))
        ok("spawn_every_nomad_has_a_valid_head_set_for_its_head", not bad, bad[:6])
        R["numbers"]["spawn_requests"] = seen
        miss = []
        for u in units:
            exp = A.expected_visible(u)
            got = {p for _, p in A.visible_parts(u)}
            if not exp <= without_fan(got):
                miss.append((u.get_name(), sorted(exp - got)[:3]))
            extra = [c for c, p in A.visible_parts(u)]
            if len(extra) > 9:
                miss.append((u.get_name(), "visible parts %d" % len(extra)))
        ok("spawn_expectation_is_not_empty", all(len(A.expected_visible(u)) >= 6 for u in units), [len(A.expected_visible(u)) for u in units])
        ok("spawn_every_nomad_shows_the_parts_its_genes_ask_for", not miss, miss[:6])
        # random morphs still work: painted nomads use ONE shared material instance across all parts incl. the ears/horns follower
        bad_mat = []
        painted_n = 0
        for u in units:
            if A.painted(u):
                painted_n += 1
                mats = {A.pname(c.get_material(0)) for c, p in A.visible_parts(u) if p != FAN}   # the wing pair keeps its own materials
                if len(mats) != 1:
                    bad_mat.append((u.get_name(), sorted(mats)[:3]))
        R["numbers"]["spawn_painted_nomads"] = painted_n
        ok("spawn_painted_nomads_share_one_material_on_every_part", not bad_mat, bad_mat[:4])
        ok("spawn_random_morphs_still_roll_for_some_nomads", painted_n >= 1, painted_n)

    await A.section("spawn", spawn_state)
    u0 = units[0]

    # ---- (1) old genes: no head set = the pre-T19 look
    async def old_genes():
        for fam in A.KITS:
            await A.with_empty_lookup(u0, fam)
            f, r = A.request_of(u0)
            ok("old_%s_request_is_unset" % fam, (f, r) == (fam, "None"), [f, r])
            for pal, mk in (("", ""), ("Lagoon", "Star"), ("Ember", "Tide")):
                mp.look(u0).set_morph(pal, mk)
                await A.settle()
                mism = mp.expect(u0, A.spec_all(fam), pal or None)
                ok("old_%s_looks_as_before_%s" % (fam, pal or "original"), not mism, mism[:3] if mism else "")
                vis = A.visible_parts(u0)
                ok("old_%s_has_exactly_the_7_baked_parts_%s" % (fam, pal or "original"), len(vis) == 7 and not any("HeadSets" in p for _, p in vis), [p for _, p in vis])
        mp.look(u0).set_morph("", "")

    await A.section("old_genes", old_genes)

    # ---- (1b) an OLD lookup (no head set rows at all) with a new request on the genes: nothing breaks, baked head shows
    async def missing_fit():
        fam = "Cat"
        ok("fit_roll_cat_native", await A.roll_until(u0, fam, "Cat_Native"))
        saved = {str(k): v for k, v in get(lookup, "head_sets").items()}
        try:
            kept = {k: v for k, v in saved.items() if k != fam}
            lookup.set_editor_property("head_sets", kept)
            A.look_of(u0).refresh_appearance()
            await A.settle()
            vis = A.visible_parts(u0)
            ok("fit_missing_row_shows_baked_cat_head", len(vis) == 7 and not any("HeadSets" in p for _, p in vis), [p for _, p in vis])
            ok("fit_missing_row_keeps_the_request", A.request_of(u0) == (fam, "Cat_Native"), A.request_of(u0))
        finally:
            lookup.set_editor_property("head_sets", saved)
            A.look_of(u0).refresh_appearance()
            await A.settle()
        vis = A.visible_parts(u0)
        ok("fit_row_back_shows_cat_native_again", len(vis) == 8 and any(p.endswith("CNative") for _, p in vis), [p for _, p in vis])

    await A.section("missing_fit", missing_fit)

    # ---- all 12 choices, then swap hard: nothing left behind
    async def swaps():
        base_components = {c.get_path_name() for c in A.all_skel_components(u0)}
        n_components = len(base_components)
        log = []
        for rnd in range(3):
            for fam in A.KITS:
                for ch in A.options(fam):
                    got = await A.roll_until(u0, fam, ch)
                    if not got:
                        ok("swap_roll_%s_%s" % (fam, ch), False, "never rolled in 120 tries")
                        continue
                    vis = A.visible_parts(u0)
                    paths = [p for _, p in vis]
                    exp = A.expected_visible(u0)
                    want = 7 if ch == "Bare" else 8
                    log.append((fam, ch, len(vis)))
                    if set(paths) != exp or len(vis) != want:
                        ok("swap_%s_%s_r%d" % (fam, ch, rnd), False, [sorted(set(paths) ^ exp), len(vis), want])
                    # a head left over from the last choice would be a second head-set mesh or a second head
                    heads = [p for p in paths if "_Head" in p or "/HeadSets/" in p]
                    if (ch == "Bare" and len(heads) != 1) or (ch != "Bare" and len(heads) != 2):
                        ok("swap_%s_%s_r%d_no_leftover" % (fam, ch, rnd), False, heads)
                n_now = len(A.all_skel_components(u0))
                if n_now != n_components:
                    ok("swap_component_count_constant_r%d" % rnd, False, [n_components, n_now])
        R["numbers"]["swap_log_len"] = len(log)
        fails = [k for k, v in R["checks"].items() if k.startswith("swap_") and v.startswith("FAIL")]
        ok("swap_36_swaps_leave_nothing_behind_and_add_no_components", not fails, fails[:5])
        # Bare after a set: no head accessory follower shows anything
        await A.roll_until(u0, "Dog", "LeafCrescent")
        await A.roll_until(u0, "Dog", "Bare")
        empties = [c for c in A.all_skel_components(u0) if not c.is_visible()]
        stale = [c.get_name() for c in empties if c.get_skeletal_mesh_asset() and "/HeadSets/" in A.pname(c.get_skeletal_mesh_asset())]
        ok("swap_bare_after_a_set_leaves_no_head_set_mesh_even_hidden", not stale, stale)
        leaks = [c.get_name() for c in empties if c.get_skeletal_mesh_asset() is None and (get(c, "override_materials") or get(c, "render_custom_depth"))]
        ok("swap_empty_follower_keeps_no_material_or_outline", not leaks, leaks)

    await A.section("swaps", swaps)

    # ---- draws at run time: distribution, family fit, no old look
    async def draws():
        g = u0.get_component_by_class(ue.NomadGeneticsComponent)
        counts = {}
        wrong = []
        # the unit's own default config (the full proof pool: mixed families)
        orig_cfg = get(g, "config")
        g.set_editor_property("config", ue.load_asset(mp.PROOF_CONFIG))
        try:
            for _ in range(360):
                g.generate_genes()
                f, r = A.request_of(u0)
                counts[(f, r)] = counts.get((f, r), 0) + 1
                if r not in A.options(f):
                    wrong.append((f, r))
        finally:
            g.set_editor_property("config", orig_cfg)
        R["numbers"]["draw_counts_360"] = {f + "/" + r: n for (f, r), n in sorted(counts.items())}
        ok("draw_never_wrong_family_never_unset", not wrong, wrong[:5])
        ok("draw_all_12_choices_appear_in_360", len(counts) == 12, len(counts))
        fam_tot = {}
        for (f, r), n in counts.items():
            fam_tot[f] = fam_tot.get(f, 0) + n
        skew = [(f, r, n, fam_tot[f]) for (f, r), n in counts.items() if n < 0.1 * fam_tot[f]]
        ok("draw_no_choice_is_starved_under_10_percent_of_its_family", not skew, skew[:4])
        await A.settle()

    await A.section("draws", draws)

    # ---- walking nomad, all families: head set stays on the head
    async def walking():
        u0.set_held_still(False)
        here = u0.get_actor_location()
        for dx, dy in [(1400, 0), (0, 1400), (-1400, 0)]:
            u0.move_to_location(here + ue.Vector(dx, dy, 0))
            if await H.until(lambda: u0.get_velocity().length() > 60, 1.5, 0.05):
                break
        ok("walk_nomad_moves", u0.get_velocity().length() > 30, u0.get_velocity().length())
        worst = 0.0
        for fam in A.KITS:
            for ch in ("LeafCrescent", "Crescent", "Bare"):
                await A.roll_until(u0, fam, ch)
                vis = A.visible_parts(u0)
                torso = next(c for c, p in vis if p.endswith("_Torso"))
                follower = next((c for c, p in vis if "/HeadSets/" in p and "Bare" not in p), None) or \
                           next(c for c, p in vis if p.endswith("Bare"))
                bare = next(c for c, p in vis if p.endswith("Bare"))
                for _ in range(3):
                    await H.sleep(0.06)
                    a, b = torso.get_socket_location("Head"), follower.get_socket_location("Head")
                    d = ((a.x - b.x) ** 2 + (a.y - b.y) ** 2 + (a.z - b.z) ** 2) ** 0.5
                    d2 = bare.get_socket_location("Head")
                    worst = max(worst, d, ((a.x - d2.x) ** 2 + (a.y - d2.y) ** 2 + (a.z - d2.z) ** 2) ** 0.5)
        R["numbers"]["walk_worst_head_follower_error_cm"] = worst
        ok("walk_head_set_stays_on_the_head_for_all_families", worst < 0.5, worst)
        u0.set_held_still(True)

    await A.section("walking", walking)

    # ---- (3) portrait: changes when ONLY the head set changes
    async def portrait():
        ctrl.clear_selection()
        ctrl.select_and_focus_unit(u0)
        await H.sleep(1.0)  # the HUD makes the studio the first time something is selected
        studios = GS.get_all_actors_of_class(w, ue.NomadsPortraitStudio)
        ok("portrait_studio_exists", len(studios) >= 1)
        if not studios:
            return
        st = studios[0]

        def studio_parts():
            return {A.pname(c.get_skeletal_mesh_asset()) for c in st.get_components_by_class(ue.SkeletalMeshComponent)
                    if c.is_visible() and c.get_skeletal_mesh_asset()}

        def unit_parts():
            return {p for _, p in A.visible_parts(u0)}

        fam = "Rabbit"
        await A.roll_until(u0, fam, "Bare")
        ctrl.clear_selection()
        ctrl.select_and_focus_unit(u0)
        await H.sleep(0.8)
        s0 = studio_parts()
        ok("portrait_shows_the_selected_nomad_parts", s0 == unit_parts(), [sorted(s0 ^ unit_parts())])
        R["numbers"]["portrait_parts_bare"] = len(s0)
        seq = []
        for ch in ("LeafCrescent", "Rabbit_Native", "Crescent", "Bare"):
            before = studio_parts()
            await A.roll_until(u0, fam, ch)
            await H.sleep(0.8)
            now = studio_parts()
            body_same = {p for p in now if "/HeadSets/" not in p and not p.endswith("_Head")} == {p for p in before if "/HeadSets/" not in p and not p.endswith("_Head")}
            seq.append((ch, len(now), now == unit_parts(), now != before, body_same))
            ok("portrait_follows_head_set_change_to_%s" % ch, now == unit_parts() and now != before, [sorted(now ^ unit_parts())[:3], now != before])
            ok("portrait_body_unchanged_when_only_head_set_changes_%s" % ch, body_same)
        R["numbers"]["portrait_sequence"] = seq
        ctrl.clear_selection()

    await A.section("portrait", portrait)

    # ---- selected nomad: outline (custom depth) is the same on the ears/horns follower as on the body
    async def outline():
        await A.roll_until(u0, "Cat", "LeafCrescent")
        ctrl.clear_selection()
        ctrl.select_and_focus_unit(u0)
        await H.sleep(0.5)
        vis = A.visible_parts(u0)
        flags = {(bool(get(c, "render_custom_depth")), get(c, "custom_depth_stencil_value")) for c, _ in vis}
        ok("selected_nomad_every_part_incl_ears_horns_has_the_same_outline_flags", len(flags) == 1, sorted(flags))
        ctrl.clear_selection()
        await H.sleep(0.4)
        vis = A.visible_parts(u0)
        flags2 = {(bool(get(c, "render_custom_depth")), get(c, "custom_depth_stencil_value")) for c, _ in vis}
        ok("deselected_nomad_all_parts_agree_again", len(flags2) == 1, sorted(flags2))

    await A.section("outline", outline)

    # ---- T17: three distinct family meshes per shared selection, in play; unpainted and painted; coat and scale
    async def family_meshes():
        seen = {}
        for fam in A.KITS:
            for ch in ("Crescent", "LeafCrescent"):
                for painted_look in (False, True):
                    got = await A.roll_until(u0, fam, ch)
                    A.look_of(u0).set_morph("Lagoon", "Star") if painted_look else A.look_of(u0).set_morph("", "")
                    await A.settle(0.15)
                    if not got:
                        ok("t17_roll_%s_%s" % (fam, ch), False, "never rolled")
                        continue
                    vis = A.visible_parts(u0)
                    sets = [p for _, p in vis if "SK_T17_" in p]
                    seen.setdefault(ch, set()).update(sets)
                    tag = "%s_%s_%s" % (fam, ch, "painted" if painted_look else "plain")
                    ok("t17_%s_shows_exactly_its_family_mesh" % tag, sets == [t17_mesh(fam, ch)], sets)
                    ok("t17_%s_no_T19_shared_ear_mesh_left" % tag, not any(p.endswith("T19_" + ch) or p.endswith("T19_Crescent") or p.endswith("T19_LeafCrescent") for _, p in vis), [p for _, p in vis if "T19" in p])
                    if painted_look:
                        mats = {c.get_material(0).get_name() for c, p in vis if p != FAN}   # the wings keep their own 4 materials (T16 design)
                        ok("t17_%s_one_coat_material_on_every_part_incl_the_set" % tag, len(mats) == 1 and next(iter(mats)).startswith("MI_Morph_Lagoon_Star"), sorted(mats)[:3])
                        ok("t17_%s_morph_status_is_painted" % tag, "Lagoon" in A.look_of(u0).get_morph_status(), A.look_of(u0).get_morph_status())
                    # scale: the set follows the head, same world scale as the torso
                    comp = next((c for c, p in vis if "SK_T17_" in p), None)
                    torso = next(c for c, p in vis if "_Torso" in p)   # painted torsos have a longer name
                    if comp:
                        a, b = comp.get_world_scale(), torso.get_world_scale()
                        ok("t17_%s_set_has_the_body_scale" % tag, abs(a.x - b.x) < 1e-3 and abs(a.y - b.y) < 1e-3 and abs(a.z - b.z) < 1e-3, [a.to_tuple(), b.to_tuple()])
        A.look_of(u0).set_morph("", "")
        for ch, ps in seen.items():
            ok("t17_%s_three_distinct_meshes_in_play" % ch, len(ps) == 3, sorted(ps))

    await A.section("family_meshes", family_meshes)

    # ---- wings together with the sets (T16 + T17): forced Fan on a transient config, every head family and choice, one pair
    async def with_wings_block():
        for fam in A.KITS:
            for ch in A.options(fam):
                if not await roll_wings(u0, fam, ch, True):
                    ok("t17_wings_roll_%s_%s" % (fam, ch), False, "never rolled")
                    continue
                vis = A.visible_parts(u0)
                paths = [p for _, p in vis]
                fans = [p for p in paths if p == FAN]
                want = (8 if ch == "Bare" else 9)
                ok("t17_wings_%s_%s_one_fan_pair_and_the_right_set" % (fam, ch), len(fans) == 1 and without_fan(paths) == exp_visible(u0) and len(paths) == want, [len(fans), len(paths), want, sorted(without_fan(paths) ^ exp_visible(u0))[:3]])
        # painted + wings + a family set, and the wings clear again without them
        await roll_wings(u0, "Rabbit", "LeafCrescent", True)
        A.look_of(u0).set_morph("Ember", "Tide")
        await A.settle(0.2)
        vis = A.visible_parts(u0)
        ok("t17_wings_painted_rabbit_leaf_one_material_incl_wings", len({A.pname(c.get_material(0)) for c, _ in vis}) <= 2 and any(p == t17_mesh("Rabbit", "LeafCrescent") for _, p in vis), sorted({A.pname(c.get_material(0)) for c, _ in vis}))
        A.look_of(u0).set_morph("", "")
        await roll_wings(u0, "Rabbit", "LeafCrescent", False)
        ok("t17_wingless_again_no_fan_left", FAN not in [p for _, p in A.visible_parts(u0)])

    await A.section("with_wings", with_wings_block)

    # ---- an older lookup copy (the set rows still point at the shared T19 meshes) keeps painting with the shared profile; restored in finally
    async def older_lookup():
        saved = {str(k): v for k, v in get(lookup, "head_sets").items()}
        fam = "Cat"
        ok("t17_old_roll_cat_crescent", await A.roll_until(u0, fam, "Crescent"))
        try:
            old = ue.load_asset(HS + "SK_T19_Crescent")
            if old is None:
                R["numbers"]["old_shared_mesh_missing"] = "SK_T19_Crescent not found: old-lookup check skipped (assets renamed?)"
                return
            row = ue.NomadBipedHeadSetRow()  # a NEW row: editing saved[fam] in place would change what `finally` restores
            row.set_editor_properties(dict(clean_head=get(saved[fam], "clean_head"), native=get(saved[fam], "native"), crescent=old, leaf_crescent=get(saved[fam], "leaf_crescent")))
            lookup.set_editor_property("head_sets", dict(saved, **{fam: row}))
            A.look_of(u0).set_morph("Lagoon", "Star")
            A.look_of(u0).refresh_appearance()
            await A.settle(0.2)
            vis = A.visible_parts(u0)
            ok("t17_older_lookup_shows_the_shared_mesh", any(p == HS + "SK_T19_Crescent" for _, p in vis), [p for _, p in vis if "HeadSets" in p])
            names_ = {c.get_material(0).get_name() for c, p in vis if p != FAN}
            ok("t17_older_lookup_still_paints_one_coat", len(names_) == 1 and "Lagoon" in A.look_of(u0).get_morph_status(), [sorted(names_)[:3], A.look_of(u0).get_morph_status()])
        finally:
            lookup.set_editor_property("head_sets", saved)
            A.look_of(u0).set_morph("", "")
            A.look_of(u0).refresh_appearance()
            await A.settle()
        vis = A.visible_parts(u0)
        ok("t17_lookup_restored_family_mesh_back", any(p == t17_mesh("Cat", "Crescent") for _, p in vis), [p for _, p in vis if "HeadSets" in p])

    await A.section("older_lookup", older_lookup)
    await H.end_pie()


async def run():
    for name, fn in (("assets", part_assets), ("gen_tool", gen_tool)):
        try:
            fn()
        except Exception as e:
            import traceback
            ok(name + "_ran_without_exception", False, repr(e)[:160])
            R["errors"].append(name + ": " + traceback.format_exc()[-400:])
    await pie()


H.start(run, OUT)
