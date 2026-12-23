# MS2 T13: "Single open-top barrel at a fixed size. It doesn't grow or shrink, instead the water level it contains rises or lowers (using bands)";
# plants, wood and rock piles grow with the amount; all can be hovered and selected as now. Approved: one barrel per 50 water, gone at 0.
# HEADLESS, PIE only, nothing saved. Stock goes in and out through the stockpile itself (deposit / withdraw), as nomads do.
# Art not assigned on BP_ResourcePile = "NOT TESTABLE" for that part: it counts in the total but never as passed.
# Not covered: a real mouse click (selection is called directly), and how it looks. By eye: the pieces, the water seen from above.
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-stockpile/t13.json")
ok, N, GS, RT = H.ok, H.R["numbers"], ue.GameplayStatics, ue.NomadsResourceType
SOLID = {"plants": RT.PLANTS, "wood": RT.WOOD, "rock": RT.ROCK}
HOVER, SELECTED = 250, 251   # NomadsHighlight.h
C = {}


def not_testable(name, why): H.R["checks"][name] = "NOT TESTABLE: " + why
def prop(o, n): return o.get_editor_property(n)
def piles(t): return [p for p in GS.get_all_actors_of_class(C["w"], ue.NomadsResourcePile) if p.get_owner() == C["patch"] and p.get_resource_type() == t]
def box(comp):
    o, e = ue.SystemLibrary.get_component_bounds(comp)[:2]
    return dict(width=2 * max(e.x, e.y), height=2 * e.z, bottom=o.z - e.z, top=o.z + e.z, centre=o)
def size(comp): b = box(comp); return (round(b["width"], 1), round(b["height"], 1))
def set_stock(t, n):
    have = C["patch"].get_stored_amount(t)
    if n > have: C["patch"].deposit(t, n - have)
    elif n < have: C["patch"].withdraw(t, have - n)
    return piles(t)
def clear():
    for t in (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK): set_stock(t, 0)


def solid(name, t, art):
    top = C["max"]; steps = [1, top // 4, top // 2, 3 * top // 4, top]
    up = [size(prop(set_stock(t, n)[0], "mesh")) for n in steps]
    down = [size(prop(set_stock(t, n)[0], "mesh")) for n in reversed(steps)][::-1]
    N[name] = dict(amounts=steps, width_height=up)
    ok("t13_%s_grows_with_the_amount" % name, all(a[0] < b[0] and a[1] < b[1] for a, b in zip(up, up[1:])), up)
    ok("t13_%s_shrinks_the_same_way" % name, all(abs(a[0] - b[0]) < 1 and abs(a[1] - b[1]) < 1 for a, b in zip(up, down)), down)
    if art:
        p = set_stock(t, top)[0]; m = prop(p, "mesh"); b = box(m); ground = p.get_actor_location().z
        ok("t13_%s_uses_its_own_mesh" % name, prop(m, "static_mesh") == art, prop(m, "static_mesh").get_name())
        ok("t13_%s_full_pile_fits_its_slot" % name, 0.7 * C["width"] <= b["width"] <= 1.1 * C["width"], [round(b["width"]), C["width"]])
        ok("t13_%s_stands_on_the_ground" % name, abs(b["bottom"] - ground) <= 8, round(b["bottom"] - ground, 1))
    else:
        not_testable("t13_%s_uses_its_own_mesh" % name, "PileMeshes has no mesh for " + name)
    set_stock(t, 0); ok("t13_%s_gone_at_0" % name, not piles(t), len(piles(t)))


def barrel(art, surface):
    top, bands = C["max"], C["bands"]
    if not art or not surface:
        not_testable("t13_barrel", "missing on BP_ResourcePile: " + ", ".join(x for x, y in (("PileMeshes[Water]", art), ("WaterSurfaceMesh", surface)) if not y))
        return
    def read(n):
        ps = set_stock(RT.WATER, n)
        if len(ps) != 1: return dict(n=n, barrels=len(ps), size=None, z=None, level=None, seen=False)
        m, s = prop(ps[0], "mesh"), prop(ps[0], "water_surface"); b = box(m); z = s.get_world_location().z
        return dict(n=n, barrels=1, size=size(m), at=round(b["bottom"], 1), z=round(z, 1), level=(z - b["bottom"]) / b["height"], seen=s.is_visible(),
                    fits=box(s)["width"] <= b["width"] + 0.5)
    up = [read(n) for n in range(1, top + 1)]; down = [read(n) for n in range(top, 0, -1)][::-1]
    ok("t13_one_barrel_from_1_to_full", all(r["barrels"] == 1 for r in up + down), [r["n"] for r in up + down if r["barrels"] != 1])
    if any(r["barrels"] != 1 for r in up + down): return
    sizes = sorted(set((r["size"], r["at"]) for r in up + down))
    ok("t13_barrel_keeps_its_size_and_place", len(sizes) == 1, sizes[:4])
    levels = sorted(set(r["z"] for r in up)); N["water"] = dict(size=up[0]["size"], levels=[round(up[i]["level"], 2) for i in (0, top // 2, top - 1)], heights=levels)
    ok("t13_water_level_has_the_set_number_of_bands", len(levels) == min(bands, top), [len(levels), bands])
    ok("t13_water_level_never_drops_while_filling", all(a["z"] <= b["z"] for a, b in zip(up, up[1:])))
    ok("t13_water_level_goes_down_the_same_way", [r["z"] for r in up] == [r["z"] for r in down], [r["n"] for r, q in zip(up, down) if r["z"] != q["z"]])
    want = [levels[min(len(levels) - 1, -(-r["n"] * bands // top) - 1)] for r in up]
    ok("t13_bands_are_equally_big", [r["z"] for r in up] == want, [r["n"] for r, x in zip(up, want) if r["z"] != x])
    ok("t13_water_visible_and_inside_the_barrel", all(r["seen"] and r["fits"] and 0.0 < r["level"] < 1.0 for r in up), [up[0], up[-1]])
    p = set_stock(RT.WATER, 5)[0]
    ok("t13_barrel_uses_its_meshes", prop(prop(p, "mesh"), "static_mesh") == art and prop(prop(p, "water_surface"), "static_mesh") == surface)
    ok("t13_label_above_the_barrel", prop(p, "label").get_world_location().z > box(prop(p, "mesh"))["top"])
    two = len(set_stock(RT.WATER, top + 1)); one = len(set_stock(RT.WATER, top))
    ok("t13_second_barrel_above_the_maximum", [two, one] == [2, 1], [two, one])
    ok("t13_barrel_gone_at_0", len(set_stock(RT.WATER, 0)) == 0, len(piles(RT.WATER)))


def marks(p):
    """Outline value of every visible mesh of a pile (0 = no outline)."""
    ms = [m for m in p.get_components_by_class(ue.StaticMeshComponent) if m.is_visible()]
    return [prop(m, "custom_depth_stencil_value") if prop(m, "render_custom_depth") else 0 for m in ms]


def under_cursor():
    r = C["pc"].get_hit_result_under_cursor_by_channel(ue.TraceTypeQuery.TRACE_TYPE_QUERY1, True)  # 1 = Visibility
    for h in (r if isinstance(r, tuple) else (r,)):
        if isinstance(h, ue.HitResult):
            return next((x for x in h.to_tuple() if isinstance(x, ue.Actor)), None)


async def hover_select(name, t):
    pc, patch = C["pc"], C["patch"]
    p = set_stock(t, C["max"] // 2)[0]; await H.sleep(0.3)
    m = prop(p, "mesh"); b = box(m); at = ue.Vector(b["centre"].x, b["centre"].y, p.get_actor_location().z + 0.35 * (b["top"] - p.get_actor_location().z))
    pc.get_controlled_pawn().focus_on_location(at, 0.05); await H.sleep(1.5)
    s = pc.project_world_location_to_screen(at)
    if isinstance(s, tuple): s = s[-1]
    if s is None: return ok("t13_%s_hover" % name, False, "off screen: test setup")
    pc.set_mouse_location(int(s.x), int(s.y)); await H.sleep(0.5)
    hit, hov = under_cursor(), pc.get_hovered_environment_actor()
    ok("t13_%s_cursor_hits_the_pile_itself" % name, hit == p, hit.get_name() if hit else None)
    ok("t13_%s_hover_gives_the_stockpile_with_outline" % name, hov == patch and marks(p) and all(x == HOVER for x in marks(p)), [hov.get_name() if hov else None, marks(p)])
    ok("t13_%s_is_walk_through" % name, all(c.get_collision_response_to_channel(ue.CollisionChannel.ECC_PAWN) == ue.CollisionResponseType.ECR_IGNORE
        or c.get_collision_enabled() == ue.CollisionEnabled.NO_COLLISION for c in p.get_components_by_class(ue.StaticMeshComponent)))
    pc.select_environment_actor(hov); await H.sleep(0.3)
    ok("t13_%s_select_outlines_it" % name, pc.get_selected_environment_actor() == patch and all(x == SELECTED for x in marks(p)), marks(p))
    q = set_stock(t, C["max"])[0]; await H.sleep(0.3)
    ok("t13_%s_stays_outlined_when_the_amount_changes" % name, all(x == SELECTED for x in marks(q)), marks(q))
    pc.select_environment_actor(None); pc.set_mouse_location(180, 180); await H.sleep(0.4)
    ok("t13_%s_outline_goes_away" % name, not any(marks(q)), marks(q)); set_stock(t, 0)


async def body():
    C["w"] = await H.start_pie(calm=True)
    C["pc"] = GS.get_player_controller(C["w"], 0)
    ps = [p for p in GS.get_all_actors_of_class(C["w"], ue.NomadsResourcePatch) if prop(p, "pile_class")]
    ok("setup_a_stockpile_on_the_map", bool(ps))
    if not ps: return
    C["patch"] = ps[0]; at = ps[0].get_actor_location()
    for i, u in enumerate(GS.get_all_actors_of_class(C["w"], ue.NomadsUnit)):   # a nomad near the cursor wins, and they would take from the stock
        u.set_held_still(True); u.teleport(ue.Vector(at.x + 3000 + 200 * i, at.y + 3000, at.z + 100), u.get_actor_rotation())
    clear()
    cdo = ue.get_default_object(prop(ps[0], "pile_class")); art = {k: v for k, v in dict(prop(cdo, "pile_meshes")).items() if v}
    C.update(max=cdo.get_max_amount(), width=cdo.get_max_diameter(), bands=prop(cdo, "water_band_count"))
    N["settings"] = dict(max=C["max"], width=C["width"], bands=C["bands"], art={str(k): v.get_name() for k, v in art.items()})
    for name, t in SOLID.items(): solid(name, t, art.get(t))
    barrel(art.get(RT.WATER), prop(cdo, "water_surface_mesh"))
    clear(); C["pc"].set_editor_property("show_mouse_cursor", True)
    for name, t in list(SOLID.items()) + [("water", RT.WATER)]:
        if t in art and (t != RT.WATER or prop(cdo, "water_surface_mesh")): await hover_select(name, t)
        else: not_testable("t13_%s_hover_and_select" % name, "no art assigned")
    await H.end_pie()

H.start(body, RESULT)
