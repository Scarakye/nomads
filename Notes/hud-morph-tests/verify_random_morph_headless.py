# Random morphs (hud-morph-2's checks), PORTED to the headless harness by QA 2026-12-23 (all checks kept; same logic).
# Run: Notes/qa-harness/run_headless.ps1 -Script <this> -Result nomads_v1/Saved/QA/random-morph/result.json -Log <log>  (hold editor.lock)
# PIE only. The "off" run flips the GameMode class default in memory only and puts it back in `finally`.
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue

GS = ue.GameplayStatics
UES = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
R = H.R
ok = H.ok
start_pie = H.start_pie
end_pie = H.end_pie


class asyncio:
    sleep = staticmethod(H.sleep)


def look(u):
    return u.get_component_by_class(ue.NomadBipedAppearanceComponent)


def rec(u):
    m = look(u).get_morph()
    return (str(m.palette_id), str(m.marking_id))


def units(w):
    return sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_nomad_number())


def find_cheat_button(hud, caption):
    for b in ue.ObjectIterator(ue.Button):
        p = b.get_path_name()
        if p.startswith(hud.get_path_name()) and b.get_child_at(0) is not None:
            try:
                if str(b.get_child_at(0).get_text()) == caption:
                    return b
            except Exception:
                pass
    return None


async def run():
    if UES.get_game_world():
        R["errors"].append("PIE already running: not touched")
        return
    if UES.get_editor_world().get_name() != "Lvl_Gym":
        R["errors"].append("open level is not Lvl_Gym")
        return

    # --- Run 1: flag ON (default) ---
    w = await start_pie()
    if not w:
        R["errors"].append("PIE did not start")
        return
    us = units(w)
    gm_cls = GS.get_game_mode(w).get_class()
    R["numbers"]["nomads"] = len(us)
    R["numbers"]["game_mode"] = gm_cls.get_name()
    ok("flag_default_on", bool(GS.get_game_mode(w).get_editor_property("random_morphs_on_start")))
    recs = [rec(u) for u in us]
    ok("all_have_palette", all(r[0] != "None" for r in recs), recs)
    combos = set(recs)
    R["numbers"]["distinct_combos"] = len(combos)
    ok("variety", len(combos) >= 3, sorted(combos))
    st = [look(u).get_morph_status() for u in us]
    ok("none_fell_back", not any(s.startswith("Original") or "fallback" in s for s in st), [s for s in st if "fallback" in s or s.startswith("Original")][:3])
    ok("effective_matches_requested", all((str(look(u).get_effective_morph().palette_id), str(look(u).get_effective_morph().marking_id)) == rec(u)
                                          or str(look(u).get_effective_morph().marking_id) == "Plain" for u in us))

    # Seeded roll: same seed twice = same result; different seeds give more than one result.
    a = us[0]
    look(a).randomise_morph_seeded(1234)
    r1 = rec(a)
    look(a).randomise_morph_seeded(1234)
    ok("seeded_repeats", rec(a) == r1, [r1, rec(a)])
    seen = set()
    for s in range(40):
        look(a).randomise_morph_seeded(s)
        seen.add(rec(a))
    ok("seeded_varies", len(seen) >= 4, len(seen))

    # Cheat button: applies to the SELECTED nomads only.
    lib = getattr(ue, "WidgetLibrary", None) or ue.WidgetBlueprintLibrary
    hud = lib.get_all_widgets_of_class(w, ue.NomadsHudWidget, True)[0]
    btn = find_cheat_button(hud, "Random morph")
    ok("cheat_button_exists", btn is not None)
    pc = GS.get_player_controller(w, 0)
    target, other = us[0], us[1]
    look(target).set_morph("Lagoon", "Plain")
    look(other).set_morph("Lagoon", "Plain")
    pc.select_and_focus_unit(target)
    await asyncio.sleep(0.6)
    changed = 0
    for _ in range(12):  # a press could roll Lagoon/Plain again by chance (1 in ~16): try a few
        btn.on_clicked.broadcast()
        if rec(target) != ("Lagoon", "Plain"):
            changed += 1
            break
    ok("cheat_changes_selected", changed == 1, rec(target))
    ok("cheat_leaves_unselected", rec(other) == ("Lagoon", "Plain"), rec(other))
    await asyncio.sleep(0.5)
    st = look(target).get_morph_status()
    ok("cheat_result_shown", not st.startswith("Original") and "fallback" not in st, st)
    # Portrait follows (fingerprint changes -> studio re-applies): compare the studio's parts with the unit's coat is covered by the pilot's
    # portrait_check; here only that it is still alive.
    ok("portrait_studio_alive", len(GS.get_all_actors_of_class(w, ue.NomadsPortraitStudio)) >= 1)
    await end_pie()

    # --- Run 2: flag OFF (class default flipped in memory, restored below) ---
    cdo = ue.get_default_object(gm_cls)
    try:
        cdo.set_editor_property("random_morphs_on_start", False)
        w = await start_pie()
        if not w:
            R["errors"].append("PIE 2 did not start")
            return
        recs = [rec(u) for u in units(w)]
        # PIE may rebuild the Blueprint's defaults and drop the in-memory flip (seen 2026-12-22): then the OFF path is UNVERIFIED, not failed.
        if bool(GS.get_game_mode(w).get_editor_property("random_morphs_on_start")):
            R["checks"]["off_all_original"] = "SKIPPED: PIE ignored the in-memory class-default flip (instance flag still true); untick it on BP_NomadsGameMode to test by hand"
        else:
            ok("off_all_original", all(r[0] == "None" for r in recs), recs[:3])
        await end_pie()
    finally:
        cdo.set_editor_property("random_morphs_on_start", True)
    ok("flag_restored", bool(cdo.get_editor_property("random_morphs_on_start")))



H.start(run, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/random-morph/result.json")
