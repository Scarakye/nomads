# MS2 T1 still camera, part 2. Whole-picture mean brightness over 10 pictures: spread under 2 % of the mean, or under 0.5 of 255 (a nearly black picture), same rule as lane B's
# steadiness test (analyse_exposure.py). Also the share of pixels that change by more than 24 levels between neighbouring pictures (rain streaks move, so this is only recorded).
import json, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-art-tests")
import numpy as np
from img import image, lum, Checks

OUT = "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-art"
R = json.load(open(OUT + "/t1.json"))["numbers"]
D = R["picture_dir"] + "/"
K = Checks()
for name, c in R["cases"].items():
    L = [lum(image(D + t + ".png")) for t in c["tags"]]
    means = [float(x.mean()) for x in L]
    spread = 100 * (max(means) - min(means)) / max(np.mean(means), 1)
    churn = [float((np.abs(L[i + 1] - L[i]) > 24).mean()) for i in range(len(L) - 1)]
    K.numbers[name] = dict(means=[round(m, 2) for m in means], spread_pct=round(spread, 2), range_levels=round(max(means) - min(means), 2), max_pixel_churn=round(max(churn), 4), ev100=c["ev100"])
    if "fire_flicker" in name:
        continue  # recorded only: the flame flicker is wanted
    K.ok("t1_%s_still_camera_brightness_steady_under_2_percent_or_0.5_levels" % name, spread < 2 or (max(means) - min(means)) < 0.5, "%.2f %% (range %.2f levels)" % (spread, max(means) - min(means)))
K.save(OUT + "/t1_images.json")
