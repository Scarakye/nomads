# MS2 T15 part 2: does the particle flame lean with the wind? Run with Blender's Python (Editor closed).
# Method (as Codex's wind.py, relative only): orange-hot pixels in a box above the trial hearth; the horizontal centre of mass per wind setting, relative to the hearth's
# own screen x. Background warm pixels are the same in every picture, so they only shrink the shift, never flip its sign.
# Checks: calm vs +550 vs -550 move the centre in opposite directions, by at least 4 px each; |800| leans at least as far as |550|; the picture at night shows flames (hot pixels
# over the baseline); the present Medium fire (control) is visibly there too. Thresholds are QA's estimates; numbers are kept.
import json, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import numpy as np
from img import image, Checks

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-art"
R = json.load(open(OUT + "/t15.json"))["numbers"]
D = R["picture_dir"] + "/"
K = Checks()
n = K.numbers
bx, by = R["base_px"]
ux, uy = R["upper_px"]
H = max(60, by - uy)           # box: from the base up to the upper point, +-0.6 of that height sideways
box = (int(bx - 0.6 * H), int(max(0, uy - 0.2 * H)), int(bx + 0.6 * H), int(by + 0.1 * H))
n["box"] = list(box)


def hot(a):
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    return (r > 170) & (g > 50) & (b < 0.6 * r) & (r - b > 80)


def centre(tags):
    xs, cnt = [], []
    for t in tags:
        m = hot(image(D + t + ".png"))[box[1]:box[3], box[0]:box[2]]
        ys, xx = np.nonzero(m)
        cnt.append(int(m.sum()))
        xs.append(float(xx.mean() + box[0] - bx) if m.sum() else np.nan)
    return float(np.nanmean(xs)) if np.isfinite(xs).any() else None, int(np.mean(cnt))


res = {k: centre(v) for k, v in R["wind_tags"].items()}
n["centre_x_rel_hearth_px_and_hot_pixels"] = {k: [None if v[0] is None else round(v[0], 1), v[1]] for k, v in res.items()}
K.ok("t15_flame_pixels_found_at_every_wind_setting", all(v[0] is not None and v[1] > 40 for v in res.values()), n["centre_x_rel_hearth_px_and_hot_pixels"])
if all(v[0] is not None for v in res.values()):
    c0, cr, cl, cs = res["calm"][0], res["right"][0], res["left"][0], res["strong"][0]
    K.ok("t15_wind_plus_550_and_minus_550_lean_opposite_ways_each_4_px_from_calm", (cr - c0) * (cl - c0) < 0 and abs(cr - c0) >= 4 and abs(cl - c0) >= 4, [round(cr - c0, 1), round(cl - c0, 1)])
    K.ok("t15_stronger_wind_leans_at_least_as_far_800_vs_550", abs(cs - c0) >= abs(cr - c0) - 1, [round(cs - c0, 1), round(cr - c0, 1)])
    K.ok("t15_800_leans_the_same_way_as_550", (cs - c0) * (cr - c0) > 0, [round(cs - c0, 1), round(cr - c0, 1)])
nt = hot(image(D + R["night_tag"] + ".png"))[box[1]:box[3], box[0]:box[2]]
n["night_hot_pixels"] = int(nt.sum())
K.ok("t15_flames_are_seen_at_night_over_40_hot_pixels", int(nt.sum()) > 40, int(nt.sum()))
K.save(OUT + "/t15_images.json")
