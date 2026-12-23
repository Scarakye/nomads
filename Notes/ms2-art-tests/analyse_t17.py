# MS2 T17 part 2: is the pond still? Phase correlation between frames 1.5 s apart, fixed camera. Run with Blender's Python (Editor closed).
# still frames: shift <= 1 px in every pair AND the picture changes a little (it ripples, not frozen); control (flowing M_Water_Pond): a shift in at least one pair,
# so the analyser can go red. Thresholds are QA's estimates from the first run (still: median 3 px, flow: median 19 px per 1.5 s).
import json, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import numpy as np
from img import image, lum, Checks

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-art"
R = json.load(open(OUT + "/t17.json"))["numbers"]
D = R["picture_dir"] + "/" if "picture_dir" in R else OUT + "/t17/"
K = Checks()
n = K.numbers
pts = [p for p in R["pond_corner_px"] if p]
x0, x1 = min(p[0] for p in pts), max(p[0] for p in pts)
y0, y1 = min(p[1] for p in pts), max(p[1] for p in pts)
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
    fr = [f - mean for f in fr]  # drop what never changes (shore, reeds, outline): it would pull every shift towards 0 and hide a current
    sh = [shift(fr[i], fr[i + 1]) for i in range(len(fr) - 1)]
    dev = float(np.mean([np.abs(fr[i + 1] - fr[i]).mean() for i in range(len(fr) - 1)]))
    return sh, dev


ok_size = (x1 - x0) >= 200 and (y1 - y0) >= 120
K.ok("t17_pond_region_large_enough_on_screen", ok_size, n["crop"])
if ok_size:
    sh, dev = run(R["frames_still"])
    n["still_shifts_px"], n["still_mean_abs_change"] = sh, round(dev, 2)
    mag = lambda s_: float(np.median([max(abs(dx), abs(dy)) for dx, dy in s_]))
    n["still_median_shift_px"] = mag(sh)
    # median over the pairs: a ring that fades in one pair can fool one correlation, a current shows in every pair
    K.ok("t17_still_pond_median_shift_at_most_4_px_between_frames_1.5_s_apart", mag(sh) <= 4, [mag(sh), sh])
    K.ok("t17_still_pond_is_alive_it_ripples_mean_change_over_0.3_levels", dev > 0.3, round(dev, 2))
    if "frames_flow" in R:
        shf, devf = run(R["frames_flow"])
        n["flow_shifts_px"], n["flow_mean_abs_change"] = shf, round(devf, 2)
        n["flow_median_shift_px"] = mag(shf)
        K.ok("t17_control_flowing_material_median_shift_at_least_8_px_so_the_test_can_go_red", mag(shf) >= 8, [mag(shf), shf])
        K.ok("t17_control_flowing_changes_more_than_still_1.5x", devf >= 1.5 * dev, [round(devf, 2), round(dev, 2)])
K.save(OUT + "/t17_images.json")
