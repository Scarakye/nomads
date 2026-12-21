"""Material test plan + pure helpers (material-test-1). No Unreal import here: safe to run and test offline.

Matrix (Codex Advisor): Notes/art-material-test-matrix.md. Feature note: Notes/material-test.md.
Editor side: mt_build.py (creates the candidate parents, PIE stopped), mt_run.py (captures in PIE).
Offline:
    python -I -B mt_plan.py metrics <run_dir>     # mean luma + % changed vs baseline per capture -> manifest.json/.md
    python -I -B mt_plan.py observe <run_dir> <observations.json>   # {"<row id>": "text", ...} -> manifest
Numbers below are placeholders to tune (user rule), linear RGB unless noted.
"""
import json
import math
import re
import struct
import sys
import zlib
from pathlib import Path

FOLDER = "/Game/Nomads/MaterialTest"
PARENTS = {
    "vc": FOLDER + "/M_MT_VC",                      # opaque, default lit: vertex colour x tint, mottle, local-height gradient
    "foliage": FOLDER + "/M_MT_Foliage",            # same graph, Two Sided Foliage shading (backlight via subsurface colour)
    "ground": FOLDER + "/M_MT_Ground",              # opaque, world-space: variation, patches, slope, bands, height, shore wetness
    "water_tl": FOLDER + "/M_MT_WaterTranslucent",  # translucent, opacity from the baked shore bands in the vertex colours
    "nomad_wrap": FOLDER + "/M_MT_NomadWrap",       # Substrate Toon BSDF + TP_MT_Wrap (wrapped Lambert ramp)
    "nomad_twotone": FOLDER + "/M_MT_NomadTwoTone", # Substrate Toon BSDF + TP_MT_TwoTone (restrained two-tone ramp)
}
TOON = {"wrap": FOLDER + "/TP_MT_Wrap", "twotone": FOLDER + "/TP_MT_TwoTone"}
# Built only if the Toon BSDF parent fails to compile: legacy Subsurface shading (engine wrap) for option A.
FALLBACK = {"nomad_wrap": "nomad_wrap_legacy"}
PARENTS["nomad_wrap_legacy"] = FOLDER + "/M_MT_NomadWrapLegacy"
# Toon ramp input x = NoL * 0.5 + 0.5 (half-Lambert); output multiplies diffuse and REPLACES the cosine falloff
# (engine: Shaders/Private/Substrate/SubstrateToonBSDF.ush). Plain Lambert would be max(0, 2x - 1).
RAMPS = {
    "wrap": [(0.0, 0.0), (0.25, 0.0), (1.0, 1.0)],                        # wrapped Lambert, wrap 0.5: (NoL + .5) / 1.5
    "twotone": [(0.0, 0.2), (0.48, 0.25), (0.56, 0.75), (1.0, 0.95)],     # shadow tone .2-.25, lit tone .75-.95, soft step
}
SPEC_RAMP = [(0.0, 0.0), (1.0, 1.0)]  # linear: avoids the default hard toon highlight ("restrained")
OUT_SUBDIR = "NomadsLook/material_tests"
SEP = "__"

# ---- options -----------------------------------------------------------------------------------------------
# parent None = the asset's CURRENT material (left untouched = baseline). params feed a dynamic instance of the parent.
MATTE = {"Roughness": 1.0, "Specular": 0.3}
OPTIONS = {
    "rock": [
        ("0_current", "Current material", None, {}),
        ("A_matte", "Matte carved planes, vertex colours", "vc", dict(MATTE)),
        ("B_mottle", "A + restrained world-scale mottling", "vc", dict(MATTE, MottleAmount=0.07, MottleScale=160.0)),
    ],
    "grass": [
        ("0_current", "Current material", None, {}),
        ("A_matte", "Matte broad blades", "vc", dict(MATTE)),
        ("B_gradient_backlit", "Root-to-tip gradient + restrained backlight", "foliage",
         dict(MATTE, GradAmount=1.0, GradBottom=0.65, GradTop=1.12, GradStart=0.0, GradEnd=1.0,
              BacklightAmount=0.35, BacklightTint=(1.0, 0.95, 0.7))),
    ],
    "tree": [
        ("0_current", "Current material", None, {}),
        ("A_matte", "Matte trunk and canopy blocks", "vc", dict(MATTE)),
        ("B_canopy_backlit", "Canopy gradient + subtle backlight (canopy = green vertex colour)", "foliage",
         dict(MATTE, MaskByGreen=1.0, GradAmount=1.0, GradBottom=0.75, GradTop=1.12, GradStart=0.35, GradEnd=1.0,
              BacklightAmount=0.25, BacklightTint=(1.0, 0.95, 0.7))),
    ],
    "water": [
        ("0_current", "Current material", None, {}),
        ("A_opaque_stylized", "Opaque stylized shoreline + ripples (authored vertex colours, light sheen)", "vc",
         {"Roughness": 0.45, "Specular": 0.5}),
        ("B_translucent", "Translucent shallow/deep: opacity from the baked shore bands, foam opaque", "water_tl",
         {"ShallowOpacity": 0.35, "DeepOpacity": 0.88, "FoamOpacity": 0.95, "ShoreG": 0.90, "DeepG": 0.40,
          "FoamG": 0.91, "Roughness": 0.3}),
    ],
    "nomad": [
        ("0_current", "Existing lit vertex colour (M_Nomad_VertexColor x species Tint)", None, {}),
        ("A_wrap", "Soft wrapped lighting (Substrate Toon BSDF, wrap ramp 0.5)", "nomad_wrap",
         {"Roughness": 0.8, "Specular": 0.35, "Tint": "species"}),
        ("B_twotone", "Restrained two-tone ramp (Substrate Toon BSDF)", "nomad_twotone",
         {"Roughness": 0.8, "Specular": 0.35, "Tint": "species"}),
    ],
}
GROUP_OPTIONS = {"rock": "rock", "grass": "grass", "tree": "tree", "water_basin": "water", "water_bend": "water",
                 "nomad": "nomad"}

GRASS, GRASSLAND, DIRT, FOREST = (.24, .42, .16), (.36, .45, .20), (.36, .27, .17), (.16, .20, .10)
WET, ROCKY, MOUNTAIN = (.17, .24, .13), (.37, .36, .27), (.40, .37, .32)
POND = {"WetCentre": (-5200.0, 1800.0), "WetHalf": (800.0, 600.0)}  # env-preflight.md; runner re-reads the basin
GROUND_TYPES = {  # matrix: "for each ground type, a plain colour-only treatment and the proposed treatment"
    "grass": ({"BaseColor": GRASS},
              {"BaseColor": GRASS, "VarAmount": .6, "VarColor": (.31, .47, .19), "VarScale": 900.0}),
    "grassland": ({"BaseColor": GRASSLAND},
                  {"BaseColor": GRASSLAND, "VarAmount": .4, "VarColor": (.40, .47, .22), "VarScale": 1200.0,
                   "PatchAmount": .8, "PatchColor": (.47, .44, .24), "PatchScale": 1400.0,
                   "PatchThreshold": .35, "PatchSoftness": .15}),
    "dirt": ({"BaseColor": DIRT, "Roughness": .95},
             {"BaseColor": DIRT, "Roughness": .95, "VarAmount": .6, "VarColor": (.43, .33, .21), "VarScale": 700.0}),
    "forest": ({"BaseColor": FOREST},
               {"BaseColor": FOREST, "VarAmount": .4, "VarColor": (.19, .23, .11), "VarScale": 900.0,
                "PatchAmount": .7, "PatchColor": (.27, .19, .10), "PatchScale": 260.0,
                "PatchThreshold": .25, "PatchSoftness": .12}),
    "wetlands": ({"BaseColor": WET, "Roughness": .6},
                 dict({"BaseColor": GRASS, "VarAmount": .3, "VarColor": (.30, .46, .19), "VarScale": 900.0,
                       "WetAmount": 1.0, "WetColor": (.15, .20, .12), "WetWidth": 350.0, "WetRoughness": .45}, **POND)),
}
# Relief (rocky ground = walkables, mountains = blockers). Slope thresholds bracket the nav walkable slope
# (default agent max slope 44 deg -> normal z 0.72): walkable ramps (z 0.89) stay ground-coloured, cliffs go rock.
BAND = {"BandAmount": .5, "BandScale": 120.0, "BandColor": (.33, .30, .26), "BandWobble": .35, "BandSharp": 2.5}
SLOPE_HEIGHT = dict({"BaseColor": (.36, .40, .25), "SlopeAmount": 1.0, "SlopeColor": MOUNTAIN, "SlopeLow": .66,
                     "SlopeHigh": .76, "HeightAmount": .45, "HeightLow": 0.0, "HeightHigh": 800.0,
                     "HighColor": (.50, .50, .46), "BandSteepOnly": 1.0}, **dict(BAND, BandAmount=.35))
RELIEF_OPTIONS = [
    ("0_current", "Current Gym terrain (palette B on plateau/ramp)", None),
    ("A_plain", "Plain colour: rocky ground on walkables, mountain on blockers",
     {"walk": {"BaseColor": ROCKY}, "block": {"BaseColor": MOUNTAIN}}),
    ("B_bands", "Broad rock bands on blockers, broad variation on walkables",
     {"walk": {"BaseColor": ROCKY, "VarAmount": .5, "VarColor": (.42, .40, .30), "VarScale": 500.0},
      "block": dict(BAND, BaseColor=MOUNTAIN, BandSteepOnly=0.0)}),
    ("C_slope_height", "Height/slope-driven separation (steep = rock, walkable = ground, higher = lighter)",
     {"walk": SLOPE_HEIGHT, "block": SLOPE_HEIGHT}),
]

# ---- frames ------------------------------------------------------------------------------------------------
# Matched views (every comparison): "gameplay" = 55 deg / 2500 cm / yaw 0 and "close" = 55 deg at a per-group arm
# (camera min arm 800). Alternate views (designer, 2026-12-21: test alternate pitch/rotation/zoom where the effect
# depends on view direction): "alt_low" = framing.py's per-asset pitch, "alt_into_sun" = camera yaw facing the sun
# (backlight, specular, shaded faces), "alt_side_lit" = sun from the side (shading terminator), "far" = zoom 4600.
# Yaw: number (deg) or "into_sun" / "side_lit", resolved from the PIE sun direction and recorded per row.
# Focus: (x, y, z) or an actor label; None = the group focus. Grey only for resources/nomads at gameplay distance.
# Group focus points = Notes/env-import.md placements / NomadsLook/framing.py (rock, grass, tree, water, bend, gameplay).
GROUP_FOCUS = {
    "rock": "Res_Rock_2", "grass": (-1450.0, -850.0, 0.0), "tree": (-900.0, -3400.0, 0.0),
    "water_basin": (-5200.0, 1800.0, 0.0), "water_bend": (2500.0, -1000.0, 0.0), "nomad": (-1250.0, 250.0, 0.0),
    "ground": (-1200.0, -2000.0, 0.0), "wetlands": (-4400.0, 1800.0, 0.0), "relief": (-1100.0, 2000.0, 150.0),
    "seam": (-2400.0, 1200.0, 0.0), "rock_repeat": "Res_Rock_2",
}


def F(name, arm, pitch=-55.0, yaw=0.0, grey=False, focus=None):
    return dict(frame=name, arm=arm, pitch=pitch, yaw=yaw, grey=grey, focus=focus)


GAMEPLAY = F("gameplay", 2500, grey=True)
FRAMES = {
    "rock": [GAMEPLAY, F("close", 1100), F("alt_low", 1100, -40.0), F("alt_into_sun", 1100, -40.0, "into_sun")],
    "grass": [GAMEPLAY, F("close", 800), F("alt_low", 900, -40.0), F("alt_into_sun", 900, -40.0, "into_sun")],
    "tree": [GAMEPLAY, F("close", 1620, focus=(-900.0, -3400.0, 250.0)),
             F("alt_low", 2300, -35.0, focus=(-900.0, -3400.0, 300.0)),
             F("alt_into_sun", 2300, -35.0, "into_sun", focus=(-900.0, -3400.0, 300.0))],
    "water_basin": [GAMEPLAY, F("close", 1100, focus=(-4500.0, 1800.0, 0.0)), F("alt_low", 2300, -35.0),
                    F("alt_into_sun", 2500, -45.0, "into_sun")],
    "water_bend": [GAMEPLAY, F("close", 1100), F("alt_low", 2300, -35.0), F("alt_into_sun", 2500, -45.0, "into_sun")],
    "nomad": [GAMEPLAY, F("close", 800), F("alt_side_lit", 1100, -40.0, "side_lit"),
              F("alt_into_sun", 1100, -40.0, "into_sun")],
    "ground": [F("gameplay", 2500), F("close", 1100), F("far", 4600)],
    "wetlands": [F("gameplay", 2500), F("close", 1100), F("alt_into_sun", 1100, -40.0, "into_sun")],
    "relief": [F("gameplay", 2500), F("close", 1100), F("alt_into_sun", 1600, -40.0, "into_sun")],
    "seam": [F("close", 1100)],
    "rock_repeat": [F("close", 1100)],
}
MATRIX_ROW = {
    "rock": "Rock", "grass": "Grass resource", "tree": "Tree", "water_basin": "Water (basin)",
    "water_bend": "Water (bend)", "nomad": "Nomad base", "ground": "Terrain grass/grassland, dirt/forest ground",
    "wetlands": "Wetlands", "relief": "Rocky ground and mountains",
    "seam": "Repeatability: world-space patterns across slab seams", "rock_repeat": "Repeatability: rotated/scaled rocks",
}
SETTLE = {"ground": 2.5, "wetlands": 2.5, "relief": 2.5, "seam": 2.5}  # Lumen re-captures big albedo changes
DEFAULT_SETTLE = 1.5
GPU_GROUPS = {"water_basin", "nomad"}  # options that add passes (translucency) or a new lighting path (toon)
ORDER = ["ground", "rock", "grass", "tree", "water_basin", "water_bend", "nomad", "wetlands", "relief", "seam",
         "rock_repeat"]
UNTESTED = [
    "Animated ripples / motion comparison: both water options keep the authored static vertex-colour ripples, so the "
    "matrix's motion capture does not apply. Untested idea: a panning world-space ripple mask.",
    "Wetlands on the bend: the shore-wetness mask is a rectangle (basin box); a free shoreline needs a baked mask.",
    "Alternate views are representative, not exhaustive: one into-sun yaw (+ side-lit for nomads, low pitch for "
    "resources/water, far zoom for flat ground). 4K widths and the packaged-build look are not covered.",
    "Ground-type alternate pitch/rotation: flat ground options are matte and world-space, so only the far zoom and "
    "the wetlands into-sun sheen are captured.",
    "Per-instance shading-model override (one parent for matte + foliage): two parents used instead.",
    "Outline band on environment assets (band is nomad-only today).",
]


def ground_options(kind):
    """Option list for the terrain groups: (key, name, parent, params) or relief (key, name, parent, by_class)."""
    if kind == "ground":
        out = [("0_current", "Current Gym ground", None, {})]
        for t in ("grass", "grassland", "dirt", "forest"):
            plain, proposed = GROUND_TYPES[t]
            out += [(t + "_plain", t + ": plain colour", "ground", plain),
                    (t + "_proposed", t + ": proposed treatment", "ground", proposed)]
        return out
    if kind == "wetlands":
        plain, proposed = GROUND_TYPES["wetlands"]
        return [("0_current", "Current Gym ground", None, {}),
                ("wetlands_plain", "wetlands: plain colour", "ground", plain),
                ("wetlands_proposed", "wetlands: soft damp transition at the shore", "ground", proposed)]
    if kind == "seam":
        return [(t + "_proposed", t + ": proposed, across the Ground_00/Ground_02 seam", "ground", GROUND_TYPES[t][1])
                for t in ("grass", "grassland", "dirt", "forest")]
    if kind == "relief":
        return [(k, n, None if by is None else "ground", by or {}) for k, n, by in RELIEF_OPTIONS]
    raise KeyError(kind)


def build_plan(groups=None):
    """Expand the matrix into frames. Each frame: group, frame, arm, grey, settle, options[...]."""
    groups = list(groups) if groups else list(ORDER)
    bad = [g for g in groups if g not in FRAMES]
    if bad:
        raise KeyError("Unknown groups: %s" % bad)
    plan = []
    for g in groups:
        if g in GROUP_OPTIONS:
            opts = [dict(key=k, name=n, parent=p, params=prm) for k, n, p, prm in OPTIONS[GROUP_OPTIONS[g]]]
        elif g == "rock_repeat":
            opts = [dict(key=k, name=n + " (rotated/scaled copies)", parent=p, params=prm)
                    for k, n, p, prm in OPTIONS["rock"] if k == "B_mottle"]
        else:
            opts = [dict(key=k, name=n, parent=p, params=prm) for k, n, p, prm in ground_options(g)]
        for fr in FRAMES[g]:
            plan.append(dict(fr, group=g, matrix_row=MATRIX_ROW[g], focus=fr["focus"] or GROUP_FOCUS[g],
                             settle=SETTLE.get(g, DEFAULT_SETTLE), gpu=(g in GPU_GROUPS and fr["frame"] == "gameplay"),
                             options=opts))
    return plan


def resolve_yaw(spec, sun_forward):
    """Camera yaw (deg) for a frame. sun_forward = (x, y, z) direction the sunlight travels (light actor forward).
    into_sun: camera looks against the light (sees backlit/shaded sides, specular); side_lit: light from screen-left."""
    if isinstance(spec, (int, float)):
        return float(spec)
    lx, ly = sun_forward[0], sun_forward[1]
    if abs(lx) < 1e-6 and abs(ly) < 1e-6:
        return 0.0  # sun straight overhead: no preferred yaw
    into = math.degrees(math.atan2(-ly, -lx))
    if spec == "into_sun":
        return round(into, 1)
    if spec == "side_lit":
        return round(((into + 90.0 + 180.0) % 360.0) - 180.0, 1)
    raise ValueError("yaw spec: " + str(spec))


def capture_name(group, frame, option, view="colour"):
    return SEP.join([group, frame, option] + (["grey"] if view == "grey" else [])) + ".png"


def row_id(group, frame, option, view):
    return "/".join((group, frame, option, view))


def count_shots(plan):
    return sum(len(f["options"]) * (2 if f["grey"] else 1) for f in plan)


# ---- manifest ----------------------------------------------------------------------------------------------
def new_manifest(run_id, conditions=None):
    return dict(schema="nomads-material-test/1", run_id=run_id, matrix="Notes/art-material-test-matrix.md",
                conditions=conditions or {}, assets_created=[], rows=[], debug=[], untested=list(UNTESTED),
                skipped=[], notes=[])


def make_row(frame, option, view, image, size, material, targets, framing, nomads=None, gpu=None):
    return dict(id=row_id(frame["group"], frame["frame"], option["key"], view), group=frame["group"],
                matrix_row=frame["matrix_row"], frame=frame["frame"], option=option["key"],
                option_name=option["name"], baseline=option["parent"] is None, view=view,
                material=material, targets=targets, framing=framing, nomads=nomads or [],
                image=str(image), file=Path(str(image)).name, size=list(size) if size else None,
                metrics={}, gpu=gpu, observations="")


def load_manifest(run_dir):
    p = Path(run_dir) / "manifest.json"
    return json.loads(p.read_text(encoding="utf-8")) if p.exists() else None


def _fmt(v):
    if isinstance(v, float):
        return ("%.3f" % v).rstrip("0").rstrip(".")
    if isinstance(v, (list, tuple)):
        return "(" + ", ".join(_fmt(x) for x in v) + ")"
    if isinstance(v, dict):
        return "; ".join("%s: %s" % (k, _fmt(x)) for k, x in v.items())
    return str(v)


def render_md(m):
    c = m.get("conditions", {})
    out = ["# Material test manifest (%s)" % m["run_id"], "",
           "For the Codex Advisor (assembles the HTML). Matrix: `%s`. Source of truth: `manifest.json` next to the "
           "captures. Generated by `Notes/material-test/mt_plan.py`." % m["matrix"], "", "## Fixed conditions", ""]
    out += ["- **%s:** %s" % (k, _fmt(v)) for k, v in c.items()]
    if m.get("assets_created"):
        out += ["", "## Test assets (saved, in `%s`)" % FOLDER, ""] + ["- `%s`" % a for a in m["assets_created"]]
    groups = []
    for r in m["rows"]:
        if r["group"] not in groups:
            groups.append(r["group"])
    for g in groups:
        rows = [r for r in m["rows"] if r["group"] == g]
        out += ["", "## %s" % rows[0]["matrix_row"], "",
                "| Capture | Option | View | Framing | Material + key values | Metrics | Observations |",
                "|---|---|---|---|---|---|---|"]
        for r in rows:
            mat = r["material"] or {}
            what = "current: " + ", ".join(sorted({p.rsplit("/", 1)[-1] for v in mat.get("current", {}).values()
                                                   for p in v})) if r["baseline"] else \
                "`%s` %s" % (str(mat.get("parent", "")).rsplit("/", 1)[-1], _fmt(mat.get("params", {})))
            fr = r["framing"] or {}
            framing = "%s, arm %s, yaw %s, pitch %s, focus %s" % (r["frame"], fr.get("arm_cm"), fr.get("yaw"),
                                                               fr.get("pitch"), _fmt(fr.get("focus")))
            met = r.get("metrics") or {}
            mtxt = "; ".join("%s %s" % (k, _fmt(v)) for k, v in met.items())
            if r.get("gpu"):
                mtxt += ("; " if mtxt else "") + "GPU " + _fmt(r["gpu"].get("summary", {}))
            out.append("| `%s` | %s | %s | %s | %s | %s | %s |" % (r["file"], r["option_name"], r["view"], framing,
                                                                   what.replace("|", "/"), mtxt,
                                                                   r.get("observations", "")))
    if m.get("debug"):
        out += ["", "## Debug captures (not options)", ""] + ["- `%s`: %s" % (Path(d["image"]).name, d["note"])
                                                               for d in m["debug"]]
    if m.get("skipped"):
        out += ["", "## Skipped", ""] + ["- %s" % s for s in m["skipped"]]
    out += ["", "## Untested ideas (marked separately, per matrix)", ""] + ["- %s" % u for u in m["untested"]]
    if m.get("notes"):
        out += ["", "## Notes", ""] + ["- %s" % n for n in m["notes"]]
    return "\n".join(out) + "\n"


def write_manifest(run_dir, m, md_copy=None):
    run_dir = Path(run_dir)
    (run_dir / "manifest.json").write_text(json.dumps(m, indent=1), encoding="utf-8")
    md = render_md(m)
    (run_dir / "manifest.md").write_text(md, encoding="utf-8")
    if md_copy:
        Path(md_copy).write_text(md, encoding="utf-8")
    return str(run_dir / "manifest.json")


# ---- PNG (stdlib) ------------------------------------------------------------------------------------------
def png_rows(path):
    """(width, height, bytes per pixel, [row bytearrays]) for 8-bit RGB/RGBA non-interlaced PNGs."""
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG: %s" % path)
    pos, idat, head = 8, [], None
    while pos + 8 <= len(data):
        size, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        pos += 12 + size
    w, h, depth, ctype, _, _, interlace = head
    bpp = {2: 3, 6: 4}.get(ctype)
    if depth != 8 or interlace or not bpp:
        raise ValueError("needs 8-bit RGB/RGBA non-interlaced PNG")
    raw, stride, rows = zlib.decompress(b"".join(idat)), w * bpp, []
    prev = bytearray(stride)
    for y in range(h):
        base = y * (stride + 1)
        kind, row = raw[base], bytearray(raw[base + 1:base + 1 + stride])
        if kind == 1:
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 255
        elif kind == 2:
            for i in range(stride):
                row[i] = (row[i] + prev[i]) & 255
        elif kind == 3:
            for i in range(stride):
                row[i] = (row[i] + (((row[i - bpp] if i >= bpp else 0) + prev[i]) >> 1)) & 255
        elif kind == 4:
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                b, c = prev[i], (prev[i - bpp] if i >= bpp else 0)
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(row)
        prev = row
    return w, h, bpp, rows


def png_size(path):
    data = Path(path).read_bytes()[:33]
    return struct.unpack(">II", data[16:24]) if data[:8] == b"\x89PNG\r\n\x1a\n" else None


def _samples(decoded, step):
    w, h, bpp, rows = decoded
    for y in range(0, h, step):
        row = rows[y]
        for x in range(0, w, step):
            yield row[x * bpp], row[x * bpp + 1], row[x * bpp + 2]


def mean_luma(decoded, step=6):
    """Mean Rec.709 luma of the 8-bit (display) values, 0..255."""
    n = s = 0
    for r, g, b in _samples(decoded, step):
        s += .2126 * r + .7152 * g + .0722 * b
        n += 1
    return s / n if n else None


def changed_pct(a, b, step=4, tol=12):
    """% of sampled pixels whose max channel difference exceeds tol (0..255). Same size required."""
    if a[:2] != b[:2]:
        return None
    n = hit = 0
    for pa, pb in zip(_samples(a, step), _samples(b, step)):
        n += 1
        hit += max(abs(pa[0] - pb[0]), abs(pa[1] - pb[1]), abs(pa[2] - pb[2])) > tol
    return 100.0 * hit / n if n else None


def add_metrics(run_dir):
    """Offline: mean luma per capture, % changed vs the same frame's baseline (same view)."""
    run_dir = Path(run_dir)
    m = load_manifest(run_dir)
    cache = {}

    def dec(name):
        if name not in cache:
            cache[name] = png_rows(run_dir / name)
        return cache[name]

    base = {(r["group"], r["frame"], r["view"]): r["file"] for r in m["rows"] if r["baseline"]}
    for r in m["rows"]:
        d = dec(r["file"])
        r["metrics"] = {"mean_luma": round(mean_luma(d), 1)}
        ref = base.get((r["group"], r["frame"], r["view"]))
        if ref and ref != r["file"]:
            r["metrics"]["changed_pct_vs_current"] = round(changed_pct(d, dec(ref)), 1)
    write_manifest(run_dir, m, md_copy=m.get("conditions", {}).get("md_copy"))
    return len(m["rows"])


def add_observations(run_dir, observations):
    m = load_manifest(run_dir)
    ids = {r["id"] for r in m["rows"]}
    unknown = [k for k in observations if k not in ids and k != "_notes"]
    for r in m["rows"]:
        if r["id"] in observations:
            r["observations"] = observations[r["id"]]
    m["notes"] += observations.get("_notes", [])
    write_manifest(run_dir, m, md_copy=m.get("conditions", {}).get("md_copy"))
    return unknown


# ---- exposure: bisection on displayed mean luma (higher EV100 = darker) ------------------------------------
class EVSearch:
    """Find the fixed EV100 whose image matches the auto-exposed reference luma."""

    def __init__(self, target, lo=-4.0, hi=8.0, steps=7, tol=0.6):
        self.target, self.lo, self.hi, self.left, self.tol = target, lo, hi, steps, tol
        self.log, self.ev = [], (lo + hi) / 2

    def feed(self, luma):
        self.log.append((round(self.ev, 3), round(luma, 2)))
        if abs(luma - self.target) <= self.tol:
            self.left = 0
            return None
        if luma > self.target:   # too bright -> needs a higher EV
            self.lo = self.ev
        else:
            self.hi = self.ev
        self.left -= 1
        if self.left <= 0:
            self.ev = min(self.log, key=lambda e: abs(e[1] - self.target))[0]
            return None
        self.ev = (self.lo + self.hi) / 2
        return self.ev

    def best(self):
        return min(self.log, key=lambda e: abs(e[1] - self.target)) if self.log else None


# ---- ProfileGPU log parsing --------------------------------------------------------------------------------
GPU_KEYS = ("Translucency", "BasePass", "Lights", "PostProcessing", "Lumen", "Toon", "Substrate", "ShadowDepths")


def parse_profilegpu(text, keys=GPU_KEYS):
    """First row per key (case-insensitive) -> list of the 'N.NNN ms' values on it; 'max_ms' = largest value seen."""
    found, biggest = {}, 0.0
    for line in text.splitlines():
        vals = [float(v) for v in re.findall(r"(\d+\.\d+)\s*ms", line)]
        if not vals:
            continue
        biggest = max(biggest, max(vals))
        low = line.lower()
        for k in keys:
            if k not in found and k.lower() in low:
                found[k] = vals
    found["max_ms"] = biggest
    return found


def median(values):
    v = sorted(x for x in values if x is not None)
    return v[len(v) // 2] if v else None


def summarise_gpu(samples, keys=("Translucency", "BasePass", "PostProcessing", "Lights", "max_ms")):
    """samples: list of parse_profilegpu dicts -> {key: median of the row's LAST ms value (inclusive if shown)}."""
    out = {}
    for k in keys:
        vals = [(s.get(k)[-1] if isinstance(s.get(k), list) else s.get(k)) for s in samples]
        med = median(vals)
        if med is not None:
            out[k] = round(med, 3)
    return out


# ---- undo stack (every PIE change registers its own restore) -----------------------------------------------
class Restorer:
    """push(label, fn) after recording an original; run() undoes in reverse order, never stops on one failure."""

    def __init__(self):
        self.undo, self.errors = [], []

    def push(self, label, fn):
        self.undo.append((label, fn))

    def run(self):
        while self.undo:
            label, fn = self.undo.pop()
            try:
                fn()
            except Exception as e:  # keep restoring the rest; report what failed
                self.errors.append("%s: %r" % (label, e))
        return self.errors


# Nomads in frame (fixed per group, identical for every option and view). "auto" = 2 in front of the assets.
# Yaw 200: three-quarter view towards the default camera (camera at yaw 0 looks along +X).
NOMAD_YAW = 200.0
NOMAD_SPOTS = {
    "nomad": ("crew", [(-1250.0, 100.0), (-1250.0, 250.0), (-1250.0, 400.0)]),
    "ground": ("crew", [(-1175.0, -2400.0), (-1175.0, -2250.0), (-1175.0, -2100.0)]),  # between display rows
    "wetlands": ("pair", [(-4300.0, 1725.0), (-4300.0, 1875.0)]),                       # east bank of the pond
    "relief": ("pair", [(-1700.0, 1925.0), (-1700.0, 2075.0)]),                         # ramp toe
    "rock": "auto", "grass": "auto", "tree": "auto", "water_basin": "auto", "water_bend": "auto",
}
NOMAD_Z = 92.0  # capsule half-height 90 + 2 cm drop; all spots are on tier 0 (ground top z 0)


# ---- focus clustering (pure) -------------------------------------------------------------------------------
def best_cluster(points, radius=1500.0):
    """points: [(x, y, z)] -> (indices of the densest cluster within radius of one member, xy centre)."""
    best = []
    for i, (x, y, _) in enumerate(points):
        near = [j for j, (u, v, _) in enumerate(points) if (u - x) ** 2 + (v - y) ** 2 <= radius ** 2]
        if len(near) > len(best):
            best = near
    if not best:
        return [], None
    cx = sum(points[j][0] for j in best) / len(best)
    cy = sum(points[j][1] for j in best) / len(best)
    return best, (cx, cy)


def crew_spots(min_x, centre_y, count=2, gap=150.0, ahead=150.0, z=92.0):
    """Scale nomads in front of a group (camera side = -X at yaw 0)."""
    first = centre_y - gap * (count - 1) / 2
    return [(min_x - ahead, first + i * gap, z) for i in range(count)]


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "metrics":
        print("rows:", add_metrics(sys.argv[2]))
    elif len(sys.argv) >= 4 and sys.argv[1] == "observe":
        print("unknown ids:", add_observations(sys.argv[2], json.loads(Path(sys.argv[3]).read_text(encoding="utf-8"))))
    else:
        plan = build_plan()
        print("frames:", len(plan), "shots:", count_shots(plan))
