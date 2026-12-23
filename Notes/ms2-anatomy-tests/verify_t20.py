# MS2 T20 (wings): QA's own test, written 2026-12-23 BEFORE the first run; assets are still being made by Codex (names below are from its plan).
# User's words (milestone): "a nomad with wings that fold and spread" - "one pair on a rig that suits flying later; folded and spread wings don't cut
# through arms, tail or load" - Don't: flying, inheritance, longer limbs. Producer's list: own lookup copy in MS2/Wings/, the shared lookup's DogFan stays
# disabled so normal nomads have no wings, folded and spread wings clear arms, tail and load.
# Run (hold editor.lock): run_headless.ps1 -Script <this> -Result nomads_v1/Saved/QA/ms2-anatomy/t20.json -Log <log> -TimeoutSec 600
# PIE only, nothing saved. Study lookup edits (the demo mode) are in memory and put back in `finally`.
# LIMIT, said up front: clearance here is measured between BONES (wing joints vs arm, hand and tail joints), a proxy. The surfaces are Codex's offline
# test (1,122 samples) and the user's eyes. A bone gap that is too small is a real red; a big gap does not prove the meshes do not touch.
import sys

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-anatomy-tests")
import anat_common as A  # noqa: E402

H, ue, mp, ok, get = A.H, A.ue, A.mp, A.ok, A.get
GS = ue.GameplayStatics
R = H.R
OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anatomy/t20.json"
STUDY = "/Game/Nomads/MS2/Wings/DA_DogFanStudy"
BP = "/Game/Nomads/Blueprints/BP_NomadsUnit"
MIX = {"Torso": "Dog", "Head": "Cat", "Arm_L": "Rabbit", "Arm_R": "Cat", "Leg_L": "Dog", "Leg_R": "Dog", "Tail": "Rabbit"}  # the one body the pair is fitted to


def dist(a, b):
    return ((a.x - b.x) ** 2 + (a.y - b.y) ** 2 + (a.z - b.z) ** 2) ** 0.5


def wing_comps(unit):
    out = []
    for c in A.all_skel_components(unit):
        m = c.get_skeletal_mesh_asset()
        if m and ("Wing" in A.pname(m) or "DogFan" in A.pname(m)):
            out.append(c)
    return out


def shown_wings(unit):
    return [c for c in wing_comps(unit) if c.is_visible()]


def bone_pos(comp, name):
    return comp.get_socket_location(name)


def bones(comp):
    return [str(comp.get_bone_name(i)) for i in range(comp.get_num_bones())]


async def legacy_build(unit, spec):
    """Like mp.set_build, but with no head set rolled (head request unset = the old look). The pair is fitted to the Cat head by its trait id,
    and a T19 clean head resolves to another id (Codex's note), so wings need a legacy head."""
    look = A.look_of(unit)
    real = get(look, "lookup")
    g = unit.get_component_by_class(ue.NomadGeneticsComponent)
    g.set_editor_property("config", mp.build_config(spec))
    try:
        look.set_editor_property("lookup", ue.new_object(ue.NomadBipedLookup))
        g.generate_genes()
    finally:
        look.set_editor_property("lookup", real)
    look.refresh_appearance()
    await A.settle(0.3)


def assets():
    shared = ue.load_asset(A.LOOKUP)
    fit = get(shared, "dog_fan")
    ok("t20_shared_lookup_dogfan_is_disabled", get(fit, "demo") == ue.NomadDogFanDemo.DISABLED, str(get(fit, "demo")))
    study = ue.load_asset(STUDY)
    ok("t20_own_lookup_copy_exists_in_MS2_Wings", study is not None, STUDY)
    if study is None:
        return None
    ok("t20_own_lookup_is_a_different_asset_from_the_shared_one", A.pname(study) != A.pname(shared))
    ok("t20_copy_has_same_body_rows_as_shared", len(get(study, "rows")) == len(get(shared, "rows")) >= 21, [len(get(study, "rows")), len(get(shared, "rows"))])
    ok("t20_copy_has_same_head_set_rows_as_shared",
       sorted(str(k) for k in get(study, "head_sets").keys()) == sorted(str(k) for k in get(shared, "head_sets").keys()))
    sf = get(study, "dog_fan")
    R["numbers"]["study_demo_saved_as"] = str(get(sf, "demo"))
    torso, pair, clip = get(sf, "host_torso"), get(sf, "pair_mesh"), get(sf, "fold_spread_animation")
    ok("t20_fit_has_host_pair_and_clip", all((torso, pair, clip)), [A.pname(x) for x in (torso, pair, clip)])
    if not all((torso, pair, clip)):
        return study
    ok("t20_fit_host_is_the_dog_torso", A.pname(torso) == mp.orig_path("Dog", "Torso"), A.pname(torso))
    ok("t20_wings_have_their_own_skeleton_not_the_body_one", get(pair, "skeleton") != get(torso, "skeleton"))
    ok("t20_clip_belongs_to_the_wing_skeleton", get(clip, "skeleton") == get(pair, "skeleton"))
    ok("t20_clip_is_about_0_8_s_long", 0.75 <= clip.get_editor_property("sequence_length") <= 0.85, clip.get_editor_property("sequence_length"))
    R["numbers"]["wing_asset_paths"] = [A.pname(x) for x in (pair, clip)]
    return study


async def pie(study):
    w = await H.start_pie(calm=True)
    if not w:
        R["errors"].append("PIE did not start")
        return
    allu = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    units = [u for u in allu if A.pname(get(A.look_of(u), "lookup")) != STUDY]
    A.hold_all(allu)
    shared = ue.load_asset(A.LOOKUP)

    # ---- normal nomads: no wings anywhere, also after many re-rolls
    async def normal():
        ok("t20_gym_nomads_show_no_wings", all(not wing_comps(u) or not shown_wings(u) for u in units), [u.get_name() for u in units if shown_wings(u)])
        g = units[0].get_component_by_class(ue.NomadGeneticsComponent)
        for _ in range(150):
            g.generate_genes()
        await A.settle()
        ok("t20_150_random_rolls_never_give_wings", not shown_wings(units[0]))
        # the body the pair is fitted to, on a NORMAL unit with the shared lookup: still no wings
        mp.set_build(units[1], MIX)
        await A.settle(0.2)
        ok("t20_fitted_body_on_a_normal_nomad_has_no_wings", not shown_wings(units[1]), [A.pname(c.get_skeletal_mesh_asset()) for c in shown_wings(units[1])])
        ok("t20_normal_nomad_still_has_7_to_8_parts", 7 <= len(A.visible_parts(units[1])) <= 8, len(A.visible_parts(units[1])))

    await A.section("normal", normal)
    if study is None:
        await H.end_pie()
        return

    # ---- the winged nomad: a scratch unit made BEFORE PIE with the study lookup (the wing part is built when the rig is built)
    route = "scratch_unit_with_study_lookup"
    cand = [u for u in GS.get_all_actors_of_class(w, ue.NomadsUnit) if A.pname(get(A.look_of(u), "lookup")) == STUDY]
    ok("t20_exactly_one_unit_uses_the_study_lookup", len(cand) == 1, len(cand))
    if len(cand) != 1:
        await H.end_pie()
        return
    wing = cand[0]
    saved_fit = None
    R["numbers"]["wing_unit_route"] = route
    wing.set_held_still(True)
    fit_owner = study
    await H.sleep(0.6)

    def set_demo(name):
        fit = get(fit_owner, "dog_fan")
        fit.set_editor_property("demo", getattr(ue.NomadDogFanDemo, name.upper()))
        fit_owner.set_editor_property("dog_fan", fit)
        A.look_of(wing).refresh_appearance()
        A.look_of(wing).refresh_appearance()

    async def wings():
        await legacy_build(wing, MIX)
        A.look_of(wing).set_morph("", "")
        # Dog torso + legs, Rabbit left arm and tail, Cat head and right arm, head request = whatever was rolled (set_build rolls a head set)
        host = next((c for c, p in A.visible_parts(wing) if p.endswith("Dog_Torso")), None)
        ok("t20_study_nomad_has_the_dog_torso", host is not None, [p for _, p in A.visible_parts(wing)])
        for mode in ("Folded", "Spread"):
            set_demo(mode)
            await H.sleep(0.4)
            pr = shown_wings(wing)
            ok("t20_%s_exactly_one_pair_is_shown" % mode, len(pr) == 1, len(pr))
            if len(pr) != 1 or host is None:
                continue
            pair = pr[0]
            names = bones(pair)
            R["numbers"]["wing_bones"] = names
            ok("t20_%s_pair_has_independent_mount_base_and_fan_joints" % mode,
               "WingMount" in names and all(n in names for n in ("WingBase_L", "WingBase_R", "WingFan_L", "WingFan_R")), names)
            ok("t20_%s_pair_is_attached_at_the_chest" % mode, pair.get_attach_parent() == host and str(pair.get_attach_socket_name()) == "Chest",
               [str(pair.get_attach_socket_name())])
            ok("t20_%s_pair_has_no_collision" % mode, str(pair.get_collision_profile_name()) == "NoCollision", str(pair.get_collision_profile_name()))
            chest = bone_pos(host, "Chest")
            span = dist(bone_pos(pair, "WingFan_L"), bone_pos(pair, "WingFan_R"))
            R["numbers"]["span_" + mode] = span
            R["numbers"]["fan_to_chest_" + mode] = [dist(bone_pos(pair, "WingFan_L"), chest), dist(bone_pos(pair, "WingFan_R"), chest)]
            # mirror: left and right equally far from the chest and the spine plane
            dl, dr = R["numbers"]["fan_to_chest_" + mode]
            ok("t20_%s_pair_is_symmetric" % mode, abs(dl - dr) < 3.0, [dl, dr])
            # clearance (bones only): fan joints against every arm, hand, elbow and tail joint of the host
            skel = bones(host)
            targets = [n for n in skel if any(k in n.lower() for k in ("arm", "hand", "elbow", "wrist", "tail", "finger")) and "clav" not in n.lower() and "shoulder" not in n.lower()]
            R["numbers"]["clearance_target_bones"] = targets
            ok("t20_%s_there_are_arm_and_tail_bones_to_measure" % mode, len(targets) >= 4, targets)
            worst = min((dist(bone_pos(pair, f), bone_pos(host, t)), f, t) for f in ("WingFan_L", "WingFan_R") for t in targets) if targets else (0, "", "")
            R["numbers"]["closest_fan_to_limb_bone_" + mode] = worst
            ok("t20_%s_fan_joint_at_least_8_cm_from_every_arm_hand_tail_joint_standing" % mode, worst[0] >= 8.0, worst)
        fs, ss = R["numbers"].get("span_Folded"), R["numbers"].get("span_Spread")
        if fs and ss:
            # NOTE the joints are the fan PIVOTS: the feather tips (Codex: 170 folded, 252 spread) are not bones, so the joint distance only moves a few cm
            ok("t20_spread_pose_differs_from_folded_joint_span_by_3_cm_or_more", abs(ss - fs) >= 3.0, [fs, ss])
            ok("t20_folded_span_is_narrower_than_the_body_plus_wings_limit_200_cm", fs < 200, fs)

    await A.section("wings", wings)

    async def walking():
        """Both hold poses, while the nomad walks (arms and tail swing): fan joints stay put on the chest, clearance holds on every sample."""
        host = next((c for c, p in A.visible_parts(wing) if p.endswith("Dog_Torso")), None)
        if host is None:
            ok("t20_walk_host_found", False)
            return
        wing.set_held_still(False)
        here = wing.get_actor_location()
        for dx, dy in [(1400, 0), (0, 1400), (-1400, 0)]:
            wing.move_to_location(here + ue.Vector(dx, dy, 0))
            if await H.until(lambda: wing.get_velocity().length() > 60, 1.5, 0.05):
                break
        ok("t20_walk_nomad_moves", wing.get_velocity().length() > 30, wing.get_velocity().length())
        for mode in ("Folded", "Spread", "Cycle"):
            set_demo(mode)
            await H.sleep(0.3)
            pair = (shown_wings(wing) or [None])[0]
            if pair is None:
                ok("t20_walk_%s_pair_shown" % mode, False)
                continue
            skel = bones(host)
            targets = [n for n in skel if any(k in n.lower() for k in ("arm", "hand", "elbow", "wrist", "tail", "finger")) and "clav" not in n.lower() and "shoulder" not in n.lower()]
            minimum, rel, spans = 1e9, [], []
            for _ in range(40):
                await H.sleep(0.05)
                minimum = min(minimum, min(dist(bone_pos(pair, f), bone_pos(host, t)) for f in ("WingFan_L", "WingFan_R") for t in targets))
                chest = bone_pos(host, "Chest")
                rel.append(dist(bone_pos(pair, "WingMount"), chest))
                spans.append(dist(bone_pos(pair, "WingFan_L"), bone_pos(pair, "WingFan_R")))
            R["numbers"]["walk_%s_closest_cm_and_span_range" % mode] = [minimum, min(spans), max(spans)]
            ok("t20_walk_%s_mount_stays_on_the_chest" % mode, max(rel) < 3.0, max(rel))
            ok("t20_walk_%s_fan_joint_at_least_6_cm_from_arm_hand_tail_joints_over_40_samples" % mode, minimum >= 6.0, minimum)
            if mode == "Cycle":
                ok("t20_cycle_wings_move_between_folded_and_spread", max(spans) - min(spans) > 0.5 * (R["numbers"].get("span_Spread", 250) - R["numbers"].get("span_Folded", 170)),
                   [min(spans), max(spans)])
            if mode == "Folded":
                ok("t20_walk_folded_stays_folded", max(spans) - min(spans) < 5.0, [min(spans), max(spans)])
        wing.set_held_still(True)

    await A.section("walking", walking)

    # ---- fit gates: a body the pair is not fitted to gets no wings; Disabled removes them; back again
    async def gates():
        set_demo("Spread")
        await legacy_build(wing, MIX)
        ok("t20_gate_fitted_body_shows_wings", len(shown_wings(wing)) == 1)
        for label, spec in (("all_cat", A.spec_all("Cat")), ("dog_torso_cat_tail", dict(MIX, Tail="Cat")), ("rabbit_torso", dict(MIX, Torso="Rabbit"))):
            await legacy_build(wing, spec)
            ok("t20_gate_%s_no_wings_and_no_hidden_wing_mesh" % label,
               not shown_wings(wing) and not any(c.get_skeletal_mesh_asset() and "Wing" in A.pname(c.get_skeletal_mesh_asset()) for c in wing_comps(wing)),
               [A.pname(c.get_skeletal_mesh_asset()) for c in wing_comps(wing)])
            ok("t20_gate_%s_body_still_complete" % label, 7 <= len(A.visible_parts(wing)) <= 8, len(A.visible_parts(wing)))
        await legacy_build(wing, MIX)
        ok("t20_gate_fitted_body_again_wings_back", len(shown_wings(wing)) == 1)
        # morphs and head sets together with wings
        for pal, mk in (("Lagoon", "Star"), ("Ember", "Tide"), ("", "")):
            A.look_of(wing).set_morph(pal, mk)
            await A.settle(0.15)
            ok("t20_wings_stay_with_morph_%s" % (pal or "original"), len(shown_wings(wing)) == 1)
        A.look_of(wing).set_morph("", "")
        # a head set on the winged body: the fit wants the Cat head by trait id, a T19 clean head has another id -> record what happens (question, not a check)
        g = wing.get_component_by_class(ue.NomadGeneticsComponent)
        g.set_editor_property("config", mp.build_config(MIX))
        seen = {}
        for _ in range(60):
            g.generate_genes()
            r = A.request_of(wing)[1]
            seen.setdefault(r, set()).add(len(shown_wings(wing)))
            if len(shown_wings(wing)) > 1:
                ok("t20_never_more_than_one_wing_pair_through_head_set_swaps", False, r)
                break
        else:
            ok("t20_never_more_than_one_wing_pair_through_head_set_swaps", True)
        R["numbers"]["wing_pairs_shown_by_head_set_request"] = {k: sorted(v) for k, v in seen.items()}
        await legacy_build(wing, MIX)
        ok("t20_legacy_head_again_wings_back", len(shown_wings(wing)) == 1)
        set_demo("Disabled")
        await A.settle(0.3)
        ok("t20_disabled_removes_the_wings", not shown_wings(wing))
        set_demo("Folded")
        await A.settle(0.3)
        ok("t20_enabled_again_wings_back", len(shown_wings(wing)) == 1)

    await A.section("gates", gates)

    # ---- put everything back, and prove the shared lookup is still disabled at the end
    fit = get(study, "dog_fan")
    fit.set_editor_property("demo", ue.NomadDogFanDemo.CYCLE)  # as saved
    study.set_editor_property("dog_fan", fit)
    R["numbers"]["load_clearance_not_testable"] = "no carried-load mesh exists in the game (only a label), so nothing can be measured against it: LEFT FOR THE USER"
    ok("t20_shared_lookup_dogfan_still_disabled_after_the_run", get(get(shared, "dog_fan"), "demo") == ue.NomadDogFanDemo.DISABLED)
    await H.end_pie()


async def run():
    study = None
    try:
        study = assets()
    except Exception as e:
        import traceback
        ok("t20_assets_ran_without_exception", False, repr(e)[:160])
        R["errors"].append("assets: " + traceback.format_exc()[-400:])
    scratch = None
    EAS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    try:
        if study is not None:
            start = next(a for a in EAS.get_all_level_actors() if isinstance(a, ue.PlayerStart))
            cls = ue.EditorAssetLibrary.load_blueprint_class(BP)
            scratch = EAS.spawn_actor_from_class(cls, start.get_actor_location() + ue.Vector(0, 0, 150), ue.Rotator())
            scratch.get_component_by_class(ue.NomadBipedAppearanceComponent).set_editor_property("lookup", study)
        await pie(study)
    finally:
        if scratch is not None:
            EAS.destroy_actor(scratch)


H.start(run, OUT)
