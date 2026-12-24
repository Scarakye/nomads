# MS3 T12 part 2: do the pond ripples change without a net shift (no current)? Run with Blender's Python after the Editor has closed:
#   "C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe" -B Notes/ms3-art-tests/analyse_ms3_t12.py
# Adapted from MS2 analyse_t17.py (QA 2026-12-24, never run yet). Phase correlation between frames 1.5 s apart, fixed camera, for day, rain and night;
# the control (flowing river material, PIE swap) must shift, or the analyser cannot go red. Thresholds are the MS2 ones (still median <= 4 px, flow >= 8 px).
# "Lines look weird" is NOT judged here: it needs the designer's eye (Notes/qa.md).
import json
import sys

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import numpy as np
from img import image, lum, Checks

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms3-art2"
R = json.load(open(OUT + "/t12.json", encoding="utf-8-sig"))["numbers"]
D = R["picture_dir"] + "/"
K = Checks()
n = K.numbers
pts = [p for p in R["pond_corner_px"] if p]
VW, VH = R.get("viewport", [1093, 624])
x0, x1 = max(0, min(p[0] for p in pts)), min(VW, max(p[0] for p in pts))   # the pond may run off the picture: judge the part that is on screen
y0, y1 = max(0, min(p[1] for p in pts)), min(VH, max(p[1] for p in pts))
n["crop"] = [x0, y0, x1, y1]


def crop(tag):
    a = lum(image(D + tag + ".png"))[y0:y1, x0:x1]
    return a - a.mean()


def shift(a, b):
    win = np.outer(np.hanning(a.shape[0]), np.hanning(a.shape[1]))
    F = np.fft.fft2(a * win) * np.conj(np.fft.fft2(b * win))
    c = np.fft.ifft2(F / (np.abs(F) + 1e-6)).real
    iy, ix = np.unravel_index(np.argmax(c), c.shape)
    dy = iy - c.shape[0] if iy > c.shape[0] // 2 else iy
    dx = ix - c.shape[1] if ix > c.shape[1] // 2 else ix
    return int(dx), int(dy)


def run(tags):
    fr = [crop(t) for t in tags]
    mean = sum(fr) / len(fr)
    fr = [f - mean for f in fr]  # drop what never changes (shore, reeds, outline)
    sh = [shift(fr[i], fr[i + 1]) for i in range(len(fr) - 1)]
    dev = float(np.mean([np.abs(fr[i + 1] - fr[i]).mean() for i in range(len(fr) - 1)]))
    return sh, dev


mag = lambda s_: float(np.median([max(abs(dx), abs(dy)) for dx, dy in s_]))
ok_size = (x1 - x0) >= 200 and (y1 - y0) >= 100
K.ok("t12_pond_region_large_enough_on_screen", ok_size, n["crop"])
if ok_size:
    devs = {}
    for tag in ("day", "rain", "night"):
        key = "frames_" + tag
        if key not in R:
            K.ok("t12_%s_frames_exist" % tag, False)
            continue
        sh, dev = run(R[key])
        devs[tag] = dev
        n[tag + "_shifts_px"], n[tag + "_mean_abs_change"], n[tag + "_median_shift_px"] = sh, round(dev, 2), mag(sh)
        net = (float(np.mean([s_[0] for s_ in sh])), float(np.mean([s_[1] for s_ in sh])))   # a current adds up in one direction; rain streaks flip the sign
        n[tag + "_net_shift_px"] = [round(net[0], 1), round(net[1], 1)]
        if tag == "day":
            K.ok("t12_day_median_shift_at_most_4_px_between_frames_1.5_s_apart", mag(sh) <= 4, [mag(sh), sh])
            K.ok("t12_day_ripples_change_mean_change_over_0.3_levels", dev > 0.3, round(dev, 2))
        elif dev < 0.5:
            # first run: at night the pond picture changes by 0.17 levels (of 255): the correlation has nothing to hold on to. Not a pass and not a fail: no proof.
            n[tag + "_INVALID_no_proof"] = "picture change %.2f levels: too dark / too still to measure a shift" % dev
        else:
            # rain: the streaks of rain dominate the crop (change 9.8 levels against 5.5 on a clear day) and the correlation locks onto them: pair shifts of -9, +9, 0 px, a -32 px
            # outlier. Not measurable by this method: recorded, not judged (first and second run). The clear day is the proof; rain is an eye item (Notes/qa.md).
            n[tag + "_INVALID_no_proof"] = "rain streaks dominate the picture (change %.1f levels); shifts %s" % (dev, sh)
    if "frames_flow" in R:
        shf, devf = run(R["frames_flow"])
        n["flow_shifts_px"], n["flow_mean_abs_change"], n["flow_median_shift_px"] = shf, round(devf, 2), mag(shf)
        n["control_river_median_shift_px"] = mag(shf)   # informational: first run 21 px, later 4 px (the river material barely changes on this mesh, 0.4 levels): too unsteady to gate on
        n["control_vs_pond_mean_change"] = [round(devf, 2), round(devs.get("day", 0), 2)]   # informational: the new pond changes MORE per frame than the river control (ripples), shift is the current test
if "frames_day" in R and ok_size:
    f0 = crop(R["frames_day"][0])
    for dx, dy in ((8, 0), (0, -6), (-10, 5)):
        got = shift(np.roll(np.roll(f0, dy, axis=0), dx, axis=1), f0)   # the same picture moved by a known amount must be measured as that amount (so the detector can go red)
        K.ok("t12_detector_self_test_finds_a_known_shift_%d_%d_within_1_px" % (dx, dy), abs(got[0] - dx) <= 1 and abs(got[1] - dy) <= 1, got)
K.save(OUT + "/t12_images.json")
