"""Candidate parent materials for the Gym material tests (material-test-1). Editor world, PIE STOPPED.
Importing changes nothing. Plan/values: mt_plan.py. Note: Notes/material-test.md.

    build(confirm=True)   creates (or rebuilds in place) the parents + toon ramps in /Game/Nomads/MaterialTest/,
                          compiles, saves them, writes build_receipt.json next to this file. Touches nothing else.
    check()               readback only: exists, pixel-shader instruction counts, toon ramp keys.

Options are NOT assets: mt_run.py makes dynamic instances of these parents in PIE with the option values.
Delete the folder later in the Editor (Content Browser), never on disk.
"""
import json
from pathlib import Path
import unreal as ue
import mt_plan as P

RECEIPT = Path(__file__).with_name("build_receipt.json")
MP = ue.MaterialProperty


def _noise_fn():
    names = [n for n in dir(ue.NoiseFunction) if n.startswith("NOISEFUNCTION")]
    for want in ("GRADIENT_TEX3", "GRADIENT_TEX_3", "GRADIENT_TEX", "SIMPLEX_TEX"):
        hit = next((n for n in names if want in n), None)
        if hit:
            return getattr(ue.NoiseFunction, hit)
    raise RuntimeError("No usable noise function in %s" % names)


class _Graph:
    """Small wrapper over MaterialEditingLibrary. Pin names as in terrain_proof.py ("A"/"B"/"Alpha"/"")."""

    def __init__(self, mat):
        self.mat, self.lib, self.y = mat, ue.MaterialEditingLibrary, -900

    def node(self, cls, x=-700, **props):
        self.y += 40
        e = self.lib.create_material_expression(self.mat, cls, x, self.y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(self, src, dst, pin="", out=""):
        if not self.lib.connect_material_expressions(src, out, dst, pin):
            raise RuntimeError("link failed: %s[%s] -> %s[%s]" % (src.get_name(), out, dst.get_name(), pin))

    def op(self, cls, a, b):
        e = self.node(cls)
        self.link(a, e, "A")
        self.link(b, e, "B")
        return e

    def mul(self, a, b):
        return self.op(ue.MaterialExpressionMultiply, a, b)

    def add(self, a, b):
        return self.op(ue.MaterialExpressionAdd, a, b)

    def sub(self, a, b):
        return self.op(ue.MaterialExpressionSubtract, a, b)

    def div(self, a, b):
        return self.op(ue.MaterialExpressionDivide, a, b)

    def mx(self, a, b):
        return self.op(ue.MaterialExpressionMax, a, b)

    def lerp(self, a, b, t):
        e = self.node(ue.MaterialExpressionLinearInterpolate)
        self.link(a, e, "A")
        self.link(b, e, "B")
        self.link(t, e, "Alpha")
        return e

    def one(self, cls, a, **props):
        e = self.node(cls, **props)
        self.link(a, e, "")
        return e

    def sat(self, a):
        return self.one(ue.MaterialExpressionSaturate, a)

    def c(self, v):
        return self.node(ue.MaterialExpressionConstant, r=float(v))

    def sc(self, name, v):
        return self.node(ue.MaterialExpressionScalarParameter, -1300, parameter_name=name, default_value=float(v))

    def vec(self, name, rgb):
        rgb = list(rgb) + [0.0] * (3 - len(rgb))
        return self.node(ue.MaterialExpressionVectorParameter, -1300, parameter_name=name,
                         default_value=ue.LinearColor(*rgb[:3], 1.0))

    def mask(self, a, chans, out=""):
        e = self.node(ue.MaterialExpressionComponentMask, r="R" in chans, g="G" in chans, b="B" in chans,
                      a="A" in chans)
        self.link(a, e, "", out)
        return e

    def noise(self, pos, levels):
        e = self.node(ue.MaterialExpressionNoise, scale=1.0, levels=levels, turbulence=False, output_min=-1.0,
                      output_max=1.0, noise_function=_noise_fn())
        self.link(pos, e, "World Position")  # 5.9 pin display name (C++ field is Position)
        return e

    def out(self, e, prop, out=""):
        if not self.lib.connect_material_property(e, out, prop):
            raise RuntimeError("output failed: %s -> %s" % (e.get_name(), prop))


def _material(path, blend=None, shading=None):
    """Create, or clear in place (same path; runtime instances find it by path)."""
    folder, name = path.rsplit("/", 1)
    if ue.EditorAssetLibrary.does_asset_exist(path):
        mat = ue.load_asset(path)
    else:
        mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    ue.MaterialEditingLibrary.delete_all_material_expressions(mat)  # also drops any default node the factory added
    mat.set_editor_property("blend_mode", blend or ue.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("shading_model", shading or ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("two_sided", False)
    mat.set_editor_property("used_with_instanced_static_meshes", True)  # harmless; safe for any instanced copies
    return mat


def _vc_rgb(g):
    vc = g.node(ue.MaterialExpressionVertexColor)
    return vc, g.mask(vc, "RGB")


def build_vc(path, foliage):
    """Vertex colour x Tint x (1 + mottle) x local-height gradient. Foliage: Two Sided Foliage + backlight."""
    mat = _material(path, shading=ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if foliage else None)
    g = _Graph(mat)
    vc, rgb = _vc_rgb(g)
    base = g.mul(rgb, g.vec("Tint", (1, 1, 1)))
    wp = g.node(ue.MaterialExpressionWorldPosition)
    n = g.noise(g.div(wp, g.sc("MottleScale", 160.0)), 2)                       # world-space: placement-independent
    mf = g.add(g.c(1.0), g.mul(n, g.sc("MottleAmount", 0.0)))
    green = g.sat(g.mul(g.sub(g.mask(vc, "G"), g.mask(vc, "R")), g.c(8.0)))    # canopy/leaves = green > red
    cmask = g.lerp(g.c(1.0), green, g.sc("MaskByGreen", 0.0))
    lp = g.node(ue.MaterialExpressionLocalPosition)                              # mesh-relative: shrinks with it
    lb = g.node(ue.MaterialExpressionObjectLocalBounds)
    zmin, zmax = g.mask(lb, "B", out="Min"), g.mask(lb, "B", out="Max")
    t = g.sat(g.div(g.sub(g.mask(lp, "B"), zmin), g.mx(g.sub(zmax, zmin), g.c(1.0))))
    gs, ge = g.sc("GradStart", 0.0), g.sc("GradEnd", 1.0)
    t2 = g.sat(g.div(g.sub(t, gs), g.mx(g.sub(ge, gs), g.c(0.01))))
    gf = g.lerp(g.sc("GradBottom", 1.0), g.sc("GradTop", 1.0), t2)
    gfac = g.lerp(g.c(1.0), gf, g.mul(g.sc("GradAmount", 0.0), cmask))
    col = g.mul(g.mul(base, mf), gfac)
    g.out(col, MP.MP_BASE_COLOR)
    g.out(g.sc("Roughness", 0.84), MP.MP_ROUGHNESS)   # 0.84 = M_Env_VertexColor
    g.out(g.sc("Specular", 0.5), MP.MP_SPECULAR)
    g.out(g.c(0.0), MP.MP_METALLIC)
    if foliage:
        back = g.mul(g.mul(col, g.vec("BacklightTint", (1.0, 0.95, 0.7))), g.mul(g.sc("BacklightAmount", 0.0), cmask))
        g.out(back, MP.MP_SUBSURFACE_COLOR)
    return mat


def build_ground(path):
    """World-space terrain: base, broad variation, sparse patches, slope, horizontal bands, height, shore wetness.
    Every feature is off at amount 0, so a plain-colour option is just BaseColor."""
    mat = _material(path)
    g = _Graph(mat)
    wp = g.node(ue.MaterialExpressionWorldPosition)
    c0 = g.vec("BaseColor", (.30, .45, .22))
    n1 = g.noise(g.div(wp, g.sc("VarScale", 900.0)), 3)
    c1 = g.lerp(c0, g.vec("VarColor", (.30, .45, .22)),
                g.mul(g.sat(g.add(g.mul(n1, g.c(.5)), g.c(.5))), g.sc("VarAmount", 0.0)))
    n2 = g.noise(g.div(wp, g.sc("PatchScale", 1400.0)), 2)
    pm = g.sat(g.div(g.sub(n2, g.sc("PatchThreshold", .35)), g.mx(g.sc("PatchSoftness", .15), g.c(.01))))
    c2 = g.lerp(c1, g.vec("PatchColor", (.47, .44, .24)), g.mul(pm, g.sc("PatchAmount", 0.0)))
    nz = g.mask(g.node(ue.MaterialExpressionVertexNormalWS), "B")
    sl = g.sc("SlopeLow", .66)
    steep = g.sub(g.c(1.0), g.sat(g.div(g.sub(nz, sl), g.mx(g.sub(g.sc("SlopeHigh", .76), sl), g.c(.01)))))
    c3 = g.lerp(c2, g.vec("SlopeColor", (.40, .37, .32)), g.mul(steep, g.sc("SlopeAmount", 0.0)))
    wz = g.mask(wp, "B")
    phase = g.add(g.div(wz, g.sc("BandScale", 120.0)), g.mul(n1, g.sc("BandWobble", .35)))
    bm = g.sat(g.mul(g.one(ue.MaterialExpressionSine, phase, period=1.0), g.sc("BandSharp", 2.5)))
    band_w = g.mul(g.mul(bm, g.sc("BandAmount", 0.0)), g.lerp(g.c(1.0), steep, g.sc("BandSteepOnly", 0.0)))
    c4 = g.lerp(c3, g.vec("BandColor", (.33, .30, .26)), band_w)
    hl = g.sc("HeightLow", 0.0)
    h = g.sat(g.div(g.sub(wz, hl), g.mx(g.sub(g.sc("HeightHigh", 800.0), hl), g.c(1.0))))
    c5 = g.lerp(c4, g.vec("HighColor", (.50, .50, .46)), g.mul(h, g.sc("HeightAmount", 0.0)))
    q = g.sub(g.one(ue.MaterialExpressionAbs, g.sub(g.mask(wp, "RG"), g.mask(g.vec("WetCentre", P.POND["WetCentre"]),
                                                                              "RG"))),
              g.mask(g.vec("WetHalf", P.POND["WetHalf"]), "RG"))                # box distance to the pond rectangle
    d = g.one(ue.MaterialExpressionLength, g.mx(q, g.c(0.0)))
    wet = g.mul(g.sub(g.c(1.0), g.sat(g.div(d, g.mx(g.sc("WetWidth", 300.0), g.c(1.0))))), g.sc("WetAmount", 0.0))
    g.out(g.lerp(c5, g.vec("WetColor", (.15, .20, .12)), wet), MP.MP_BASE_COLOR)
    g.out(g.lerp(g.sc("Roughness", .9), g.sc("WetRoughness", .5), wet), MP.MP_ROUGHNESS)
    g.out(g.sc("Specular", .5), MP.MP_SPECULAR)
    g.out(g.c(0.0), MP.MP_METALLIC)
    return mat


def build_water_tl(path):
    """Translucent water. The generator painted shore bands by distance to shore (green falls 0.94 -> 0.48 from foam
    to deep, raw vertex values), so the colour is a baked shore-distance field that works for any shoreline."""
    mat = _material(path, blend=ue.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    g = _Graph(mat)
    vc, rgb = _vc_rgb(g)
    base = g.mul(rgb, g.vec("Tint", (1, 1, 1)))
    gch = g.mask(vc, "G")
    shore = g.sc("ShoreG", .90)
    deep = g.sat(g.div(g.sub(shore, gch), g.mx(g.sub(shore, g.sc("DeepG", .40)), g.c(.01))))
    foam = g.sat(g.div(g.sub(gch, g.sc("FoamG", .91)), g.c(.03)))
    op = g.mx(g.lerp(g.sc("ShallowOpacity", .35), g.sc("DeepOpacity", .88), deep), g.mul(foam, g.sc("FoamOpacity", .95)))
    dbg = g.sc("DebugMask", 0.0)  # 1 = show masks (R foam, G deep) for a debug capture
    g.out(g.mul(base, g.sub(g.c(1.0), dbg)), MP.MP_BASE_COLOR)
    rg = g.op(ue.MaterialExpressionAppendVector, foam, deep)
    g.out(g.mul(g.op(ue.MaterialExpressionAppendVector, rg, g.c(0.0)), g.mul(dbg, g.c(2.0))), MP.MP_EMISSIVE_COLOR)
    g.out(g.lerp(op, g.c(1.0), dbg), MP.MP_OPACITY)
    g.out(g.sc("Roughness", .3), MP.MP_ROUGHNESS)
    g.out(g.sc("Specular", .5), MP.MP_SPECULAR)
    g.out(g.c(0.0), MP.MP_METALLIC)
    return mat


def _set_ramp(curve_struct, keys):
    """FRuntimeCurveLinearColor: same linear keys on R, G, B. Returns the edited struct."""
    curves = list(curve_struct.get_editor_property("color_curves"))
    for i in range(3):
        made = []
        for t, v in keys:
            k = ue.RichCurveKey()
            k.set_editor_property("interp_mode", ue.RichCurveInterpMode.RCIM_LINEAR)
            k.set_editor_property("time", float(t))
            k.set_editor_property("value", float(v))
            made.append(k)
        curves[i].set_editor_property("keys", made)
    curve_struct.set_editor_property("color_curves", curves)
    return curve_struct


def _ramp_keys(curve_struct):
    c = list(curve_struct.get_editor_property("color_curves"))[0]
    return [(round(k.get_editor_property("time"), 3), round(k.get_editor_property("value"), 3))
            for k in c.get_editor_property("keys")]


def build_toon_profile(path, keys):
    folder, name = path.rsplit("/", 1)
    if ue.EditorAssetLibrary.does_asset_exist(path):
        tp = ue.load_asset(path)
    else:
        tp = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.ToonProfile, ue.ToonProfileFactory())
    s = tp.get_editor_property("settings")
    s.set_editor_property("diffuse_ramp", _set_ramp(s.get_editor_property("diffuse_ramp"), keys))
    s.set_editor_property("specular_ramp", _set_ramp(s.get_editor_property("specular_ramp"), P.SPEC_RAMP))
    tp.set_editor_property("settings", s)  # set_editor_property = PostEditChange, so the GPU profile refreshes
    return tp, _ramp_keys(tp.get_editor_property("settings").get_editor_property("diffuse_ramp"))


def _pin(names, want):
    key = want.replace(" ", "").lower()
    hit = next((n for n in names if n.replace(" ", "").lower() == key), None)
    if not hit:
        raise RuntimeError("No pin %s in %s" % (want, names))
    return hit


def _skinned(mat):
    # Usage flags set up front: a missing flag is auto-added at runtime in the Editor, which recompiles mid-capture
    # (default grey material until done). RecompileMaterial (in _finish) waits for the shaders of these usages.
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mat.set_editor_property("used_with_morph_targets", True)


def build_nomad_toon(path, profile):
    """Substrate Toon BSDF (engine, experimental) on the nomad parts: VertexColor x Tint, like M_Nomad_VertexColor."""
    mat = _material(path)
    _skinned(mat)
    g = _Graph(mat)
    _, rgb = _vc_rgb(g)
    base = g.mul(rgb, g.vec("Tint", (1, 1, 1)))
    tpp =g.node(ue.MaterialExpressionSubstrateToonProfileParameter, parameter_name="ToonProfile", toon_profile=profile)
    toon = g.node(ue.MaterialExpressionSubstrateToonBSDF, -250)
    names = list(ue.MaterialEditingLibrary.get_material_expression_input_names(toon))
    g.link(base, toon, _pin(names, "BaseColor"))
    g.link(g.sc("Roughness", .8), toon, _pin(names, "Roughness"))
    g.link(g.sc("Specular", .35), toon, _pin(names, "Specular"))
    g.link(tpp, toon, _pin(names, "ToonProfile"))
    g.out(toon, MP.MP_FRONT_MATERIAL)
    return mat


def build_nomad_wrap_legacy(path):
    """Fallback for option A only if the Toon BSDF will not compile: legacy Subsurface shading (wrap-style)."""
    mat = _material(path, shading=ue.MaterialShadingModel.MSM_SUBSURFACE)
    _skinned(mat)
    g = _Graph(mat)
    _, rgb = _vc_rgb(g)
    base = g.mul(rgb, g.vec("Tint", (1, 1, 1)))
    g.out(base, MP.MP_BASE_COLOR)
    g.out(g.sc("Roughness", .8), MP.MP_ROUGHNESS)
    g.out(g.mul(base, g.sc("WrapAmount", .5)), MP.MP_SUBSURFACE_COLOR)
    g.out(g.sc("WrapOpacity", .3), MP.MP_OPACITY)
    return mat


def _finish(mat, path):
    lib = ue.MaterialEditingLibrary
    try:
        lib.layout_material_expressions(mat)
    except Exception:
        pass
    errors = [str(e) for e in (lib.recompile_material(mat) or [])]
    st = lib.get_statistics(mat)
    saved = ue.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    return dict(path=path, errors=errors, ps=st.get_editor_property("num_pixel_shader_instructions"),
                vs=st.get_editor_property("num_vertex_shader_instructions"), saved=bool(saved),
                ok=not errors and st.get_editor_property("num_pixel_shader_instructions") > 0)


ALL = ("toon", "vc", "foliage", "ground", "water_tl", "nomad_wrap", "nomad_twotone")


def build(*, confirm=False, only=None):
    """only: subset of ALL (keeps each Editor call short); results merge into build_receipt.json."""
    if not confirm:
        raise ValueError("confirm=True required")
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    want = set(only or ALL)
    out = json.loads(RECEIPT.read_text(encoding="utf-8")) if (only and RECEIPT.exists()) else {"parents": {}, "toon": {}}
    for key, path in (P.TOON.items() if "toon" in want else ()):
        try:
            tp, keys = build_toon_profile(path, P.RAMPS[key])
            saved = ue.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
            out["toon"][key] = dict(path=path, keys=keys, expected=[list(k) for k in P.RAMPS[key]], saved=bool(saved),
                                    ok=[tuple(k) for k in keys] == [tuple(map(float, k)) for k in P.RAMPS[key]])
        except Exception as e:
            out["toon"][key] = dict(path=path, ok=False, error=repr(e))
    jobs = [("vc", lambda p: build_vc(p, False)), ("foliage", lambda p: build_vc(p, True)),
            ("ground", build_ground), ("water_tl", build_water_tl)]
    jobs = [j for j in jobs if j[0] in want]
    for key, ramp in (("nomad_wrap", "wrap"), ("nomad_twotone", "twotone")):
        if key in want and out["toon"].get(ramp, {}).get("ok"):
            jobs.append((key, lambda p, r=ramp: build_nomad_toon(p, ue.load_asset(P.TOON[r]))))
    for key, fn in jobs:
        path = P.PARENTS[key]
        try:
            out["parents"][key] = _finish(fn(path), path)
        except Exception as e:
            out["parents"][key] = dict(path=path, ok=False, error=repr(e))
    if "nomad_wrap" in want and not out["parents"].get("nomad_wrap", {}).get("ok"):
        path = P.PARENTS["nomad_wrap_legacy"]
        try:
            out["parents"]["nomad_wrap_legacy"] = _finish(build_nomad_wrap_legacy(path), path)
        except Exception as e:
            out["parents"]["nomad_wrap_legacy"] = dict(path=path, ok=False, error=repr(e))
    RECEIPT.write_text(json.dumps(out, indent=1), encoding="utf-8")
    brief = {k: (v.get("ok"), v.get("ps"), (v.get("errors") or [v.get("error")])[:1]) for k, v in out["parents"].items()}
    brief.update({"toon_" + k: (v.get("ok"), v.get("keys") or v.get("error")) for k, v in out["toon"].items()})
    return brief


def check():
    out = {}
    for key, path in list(P.PARENTS.items()) + [("toon_" + k, p) for k, p in P.TOON.items()]:
        if not ue.EditorAssetLibrary.does_asset_exist(path):
            out[key] = "missing"
            continue
        a = ue.load_asset(path)
        if isinstance(a, ue.Material):
            st = ue.MaterialEditingLibrary.get_statistics(a)
            out[key] = "ps %d" % st.get_editor_property("num_pixel_shader_instructions")
        else:
            out[key] = _ramp_keys(a.get_editor_property("settings").get_editor_property("diffuse_ramp"))
    return out
