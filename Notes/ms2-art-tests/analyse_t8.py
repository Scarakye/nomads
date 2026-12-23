# MS2 T8 part 2: judges the pictures verify_t8_fog.py took. Run with Blender's Python, Editor closed (see Notes/qa-harness/run_ms2_art.sh).
# Result: nomads_v1/Saved/QA/ms2-art/t8_images.json. Thresholds are QA's own estimates, written next to each check; the numbers are kept so they can be tuned.
import json, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import numpy as np
from img import image, lum, sample, Checks

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-art"
R = json.load(open(OUT + "/t8.json"))["numbers"]
D = R["picture_dir"] + "/"
K = Checks()
n = K.numbers


def rd(tag):
    return image(D + tag + ".png")


def profile(L, pts):
    return sample(L, pts, 1)


def ray_stats(L, rays, r, spacing=20):
    """Per ray: contrast (inside - outside), biggest single-sample step / contrast, 10-90 % width in cm. Rays under 20 levels of contrast are skipped."""
    out = []
    for deg, pts in rays.items():
        p = profile(L, pts)
        d = np.arange(len(p)) * spacing
        ins = np.nanmean(p[(d >= 0.5 * r) & (d <= 0.65 * r)]) if np.isfinite(p[(d >= 0.5 * r) & (d <= 0.65 * r)]).any() else np.nan
        outs = np.nanmean(p[(d >= 1.15 * r) & (d <= 1.3 * r)]) if np.isfinite(p[(d >= 1.15 * r) & (d <= 1.3 * r)]).any() else np.nan
        con = ins - outs
        span = (d >= 0.5 * r) & (d <= 1.3 * r)
        if not np.isfinite(con) or con < 20 or np.isfinite(p[span]).mean() < 0.95:
            continue  # no contrast, or the ray leaves the screen inside the fade
        win = (d >= 0.65 * r) & (d <= 1.15 * r)
        q = p[win]
        step = np.nanmax(np.abs(np.diff(q))) / con
        sm = np.convolve(np.nan_to_num(p, nan=outs), np.ones(5) / 5, mode="same")
        hi, lo = outs + 0.9 * con, outs + 0.1 * con
        i90 = next((i for i in range(len(sm)) if d[i] >= 0.5 * r and sm[i] <= hi), None)
        i10 = next((i for i in range(len(sm)) if d[i] >= 0.5 * r and sm[i] <= lo), None)
        width = None if i90 is None or i10 is None else float(d[i10] - d[i90])
        out.append((deg, float(con), float(step), width))
    return out


def ray_stats_visible(L, rays, r, spacing=20):
    """800 cm view: the camera is so close that only the part of one ray around the edge is on screen. Use that part: contrast = brightest - darkest visible sample (smoothed),
    biggest single-sample step over that contrast, 10-90 % width on the way down."""
    out = []
    for deg, pts in rays.items():
        p = profile(L, pts)
        ok = np.isfinite(p)
        d = np.arange(len(p)) * spacing
        sel = ok & (d >= 0.5 * r) & (d <= 1.4 * r)
        if sel.sum() < 15:
            continue
        q = np.convolve(p[sel], np.ones(3) / 3, mode="valid")
        con = q.max() - q.min()
        if con < 20:
            continue
        step = np.max(np.abs(np.diff(q))) / con
        dd = d[sel][1:-1]
        hi_i, lo_i = int(np.argmax(q)), int(np.argmin(q))
        if lo_i <= hi_i:
            continue
        seg, dseg = q[hi_i:lo_i + 1], dd[hi_i:lo_i + 1]
        i90 = int(np.argmax(seg <= q.min() + 0.9 * con)); i10 = int(np.argmax(seg <= q.min() + 0.1 * con))
        out.append((deg, float(con), float(step), float(dseg[i10] - dseg[i90])))
    return out


# 1. soft edge and wide fade at each camera distance
for arm in ("arm800", "arm2500", "arm6000"):
    f = R["frames"][arm]
    L = lum(rd(f["tags"][0]))
    st = (ray_stats_visible if arm == "arm800" else ray_stats)(L, f["rays"], f["radius_cm"])
    n[arm + "_rays"] = [[s[0], round(s[1], 1), round(s[2], 3), s[3]] for s in st]
    need = 1 if arm == "arm800" else 4  # at 800 cm only the ray through the edge point the camera looks at stays on screen
    K.ok("t8_%s_fog_edge_in_view_on_at_least_%d_rays" % (arm, need), len(st) >= need, "rays fully in view with contrast >= 20 levels: %d" % len(st))
    if len(st) >= need:
        med_step = float(np.median([s[2] for s in st]))
        widths = [s[3] for s in st if s[3] is not None]
        med_w = float(np.median(widths)) if widths else None
        n[arm + "_median_step"], n[arm + "_median_width_cm"] = round(med_step, 3), med_w
        # a 500 cm fade sampled every 20 cm has an ideal step of 0.04-0.06 of the contrast; a hard edge (<= 60 cm) is >= 0.33
        K.ok("t8_%s_no_hard_step_median_biggest_step_under_0.15_of_contrast" % arm, med_step < 0.15, round(med_step, 3))
        K.ok("t8_%s_fade_is_wide_median_10_90_width_250_to_1200_cm" % arm, med_w is not None and 250 <= med_w <= 1200, med_w)

# 2. still: the 5 frames at each distance, same pixels. Camera and nomads are held, so only the fog could move.
for arm in ("arm800", "arm2500", "arm6000"):
    f = R["frames"][arm]
    ring = f["ring"]
    base = profile(lum(rd(f["tags"][0])), ring)
    worst_mean, worst_frac = 0.0, 0.0
    for t in f["tags"][1:]:
        cur = profile(lum(rd(t)), ring)
        dif = np.abs(cur - base)
        dif = dif[np.isfinite(dif)]
        if dif.size:
            worst_mean, worst_frac = max(worst_mean, float(dif.mean())), max(worst_frac, float((dif > 24).mean()))
    n[arm + "_ring_still_mean_diff"], n[arm + "_ring_still_frac_over_24"] = round(worst_mean, 2), round(worst_frac, 4)
    K.ok("t8_%s_edge_ring_does_not_shake_mean_diff_under_2_levels" % arm, worst_mean < 2.0, round(worst_mean, 2))
    K.ok("t8_%s_edge_ring_does_not_shake_under_2_percent_pixels_over_24" % arm, worst_frac < 0.02, round(worst_frac, 4))

# 3. fog darkens only what is not seen: same camera, fogged vs everything revealed (2500)
f = R["frames"]["arm2500"]
Lf, Lr = lum(rd(f["tags"][0])), lum(rd("revealed"))
rays = f["rays"]
r = f["radius_cm"]
ins_f, ins_r, out_f, out_r = [], [], [], []
for deg, pts in rays.items():
    pf, pr = profile(Lf, pts), profile(Lr, pts)
    d = np.arange(len(pf)) * 20
    a = (d >= 0.3 * r) & (d <= 0.6 * r)
    b = (d >= 1.3 * r) & (d <= 1.6 * r)
    ins_f.append(np.nanmean(pf[a])); ins_r.append(np.nanmean(pr[a])); out_f.append(np.nanmean(pf[b])); out_r.append(np.nanmean(pr[b]))
ins_ratio = float(np.nanmedian(np.array(ins_f) / np.array(ins_r)))
out_ratio = float(np.nanmedian(np.array(out_f) / np.array(out_r)))
n["inside_fogged_over_revealed"], n["outside_fogged_over_revealed"] = round(ins_ratio, 3), round(out_ratio, 3)
K.ok("t8_what_is_seen_is_not_dimmed_ratio_0.9_to_1.1", 0.9 <= ins_ratio <= 1.1, round(ins_ratio, 3))
K.ok("t8_what_is_not_seen_is_dark_ratio_under_0.35", out_ratio < 0.35, round(out_ratio, 3))
# design side effect (M2 Assumptions, T8): the outer 1 to 1.5 m is nearly black yet can be clicked. Recorded, judged by the user's eye.
ratios = []
for deg, pts in rays.items():
    pf, pr = profile(Lf, pts), profile(Lr, pts)
    d = np.arange(len(pf)) * 20
    m = (d >= r - 150) & (d <= r - 50)
    ratios.append(np.nanmean(pf[m]) / np.nanmean(pr[m]))
n["rim_r_minus_150_to_50_fogged_over_revealed"] = round(float(np.nanmedian(ratios)), 3)

# 4. beyond the map: a clear dark blue (target 37/55/74), not black, day and night; found by colour (the map edge position is not assumed); border still
TARGET = np.array([37.0, 55.0, 74.0])
for key, e in R["edges"].items():
    a0 = rd(e["tags"][0])
    blue = (a0[..., 2] > 60) & (a0[..., 2] > a0[..., 1] + 8) & (a0[..., 1] > a0[..., 0] + 8) & (a0[..., 0] < 80)
    frac = float(blue.mean())
    n["blue_fraction_" + key] = round(frac, 3)
    K.ok("t8_%s_there_is_blue_beyond_the_map_in_view_over_5_percent" % key, frac > 0.05, round(frac, 3))
    if frac > 0.05:
        wm = a0[blue].mean(axis=0)
        n["void_" + key] = [round(float(x), 1) for x in wm]
        K.ok("t8_%s_beyond_map_is_blue_within_18_of_37_55_74" % key, bool(np.all(np.abs(wm - TARGET) <= 18)), n["void_" + key])
        K.ok("t8_%s_beyond_map_is_not_black_luminance_over_35" % key, float(0.2126 * wm[0] + 0.7152 * wm[1] + 0.0722 * wm[2]) > 35, n["void_" + key])
    a2 = rd(e["tags"][2])
    changed = float((np.abs(lum(a0) - lum(a2)) > 16).mean())
    n["edge_changed_pixels_%s" % key] = round(changed, 5)
    K.ok("t8_%s_border_does_not_shake_under_0.2_percent_pixels_changed" % key, changed < 0.002, round(changed, 5))
n["note"] = "Picture checks are relative: they see no hard step and no shaking in a held camera; panning shimmer and 'does it feel like the end of sight' stay with the user."
K.save(OUT + "/t8_images.json")
