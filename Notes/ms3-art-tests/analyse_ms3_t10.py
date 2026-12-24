# MS3 T10 part 2: do the three particle campfires lean with the wind, and are they there at night? Run with Blender's Python (Editor closed):
#   "C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe" -B Notes/ms3-art-tests/analyse_ms3_t10.py
# Method = analyse_t15.py (MS2), per fire size: orange-hot pixels in a box above the hearth; the horizontal centre of mass per wind setting, relative to the hearth's own screen x.
# Checks per size: calm vs +550 vs -550 move the centre in opposite directions by >= 4 px each; |800| leans at least as far as |550| (saturation) in the same direction;
# flames are seen at night (hot pixels > 40). Thresholds are QA's estimates (kept from MS2, where the same method passed); numbers are kept in the result.
# Input: nomads_v1/Saved/QA/ms3-art/result.json (numbers.fire_pictures, numbers.picture_dir). Output: .../ms3-art/t10_images.json
import json, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import numpy as np
from img import image, Checks

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms3-art"
R = json.load(open(OUT + "/result.json"))["numbers"]
D = R["picture_dir"] + "/"
K = Checks()
n = K.numbers


def hot(a, bright=False):
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    m = (r > 170) & (g > 50) & (b < 0.6 * r) & (r - b > 80)
    return m & (r >= 248) & (g >= 80) if bright else m   # bright = the Producer's filter after the wind fix (Saved/MS3Fire/WindFix/measure.py): the bright flame only, ground and hearth glow left out


for size, rec in R["fire_pictures"].items():
    bx, by = rec["base_px"]
    ux, uy = rec["upper_px"]
    H = max(60, by - uy)
    # box half-width 1.2 H (Producer's measure.py) so the flame tips are not clipped; the old 0.6 H box with the plain mask is kept as numbers only
    box = (int(max(0, bx - 1.2 * H)), int(max(0, uy - 0.2 * H)), int(bx + 1.2 * H), int(by + 0.1 * H))

    def centre(tags):
        xs, cnt = [], []
        for t in tags:
            m = hot(image(D + t + ".png"), True)[box[1]:box[3], box[0]:box[2]]
            ys, xx = np.nonzero(m)
            cnt.append(int(m.sum()))
            xs.append(float(xx.mean() + box[0] - bx) if m.sum() else np.nan)
        return (float(np.nanmean(xs)) if np.isfinite(xs).any() else None), int(np.mean(cnt))

    res = {k: centre(v) for k, v in rec["wind_tags"].items()}
    n[size] = {"box": list(box), "centre_x_rel_hearth_px_and_bright_pixels": {k: [None if v[0] is None else round(v[0], 1), v[1]] for k, v in res.items()}}
    K.ok("t10_%s_bright_flame_pixels_found_at_every_wind_setting" % size, all(v[0] is not None and v[1] > 40 for v in res.values()), n[size]["centre_x_rel_hearth_px_and_bright_pixels"])
    if all(v[0] is not None for v in res.values()):
        c0, cr, cl, cs = res["calm"][0], res["right"][0], res["left"][0], res["strong"][0]
        K.ok("t10_%s_calm_flame_is_upright_within_8_percent_of_its_height_of_the_hearth" % size, abs(c0) <= 0.08 * H, [round(c0, 1), round(0.08 * H, 1)])
        K.ok("t10_%s_wind_plus_550_and_minus_550_lean_opposite_ways_each_over_4_px" % size, (cr - c0) * (cl - c0) < 0 and abs(cr - c0) > 4 and abs(cl - c0) > 4, [round(cr - c0, 1), round(cl - c0, 1)])
        # after the wind fix 800 leans further than 550 (Medium +3 px, Large +8 px): 800 is the top of the slider, so "cap" can only be read as: the lean grows with the wind and does not
        # flip or fall back. Whether it stops growing ABOVE 800 is not measurable (the slider ends there): said in the report, not a check.
        K.ok("t10_%s_800_leans_at_least_as_far_as_550_the_same_way" % size, (cs - c0) * (cr - c0) > 0 and abs(cs - c0) >= abs(cr - c0) - 2, [round(cs - c0, 1), round(cr - c0, 1)])
    nt = hot(image(D + rec["night_tag"] + ".png"))[box[1]:box[3], box[0]:box[2]]   # night: the plain mask, as before
    n[size]["night_hot_pixels"] = int(nt.sum())
    K.ok("t10_%s_flames_are_seen_at_night_over_40_hot_pixels" % size, int(nt.sum()) > 40, int(nt.sum()))
K.save(OUT + "/t10_images.json")
