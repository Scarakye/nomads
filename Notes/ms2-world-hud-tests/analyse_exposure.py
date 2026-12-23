# Reads a folder made by measure_exposure.py Usage: to_bmp.ps1 <folder>, then <Blender 5.3 python> analyse_exposure.py <folder>
# sweep: the fixed EV100 that gives the same mean brightness as the automatic exposure. fires: share of white pixels.
import json, sys, os
import numpy as np
D = sys.argv[1]
J = json.load(open(os.path.join(D, "index.json")))
print("errors:", J["errors"])


def lum(f):
    b = open(os.path.join(D, "bmp", f[:-3] + "bmp"), "rb").read()
    off, w, h = (int.from_bytes(b[i:i + 4], "little") for i in (10, 18, 22))
    a = np.frombuffer(b, np.uint8, offset=off, count=(w * 3 + 3) // 4 * 4 * h).reshape(h, -1)[::-1, :w * 3].reshape(h, w, 3)[..., ::-1].astype(float)
    return a, a @ np.array([0.2126, 0.7152, 0.0722])


def ground(pictures):
    """Brightness of the sunlit ground in each picture. Not the picture's average: after a jump the camera still glides for 0.3 s, so the first
    pictures show another piece of the map, and their average differs without any surface changing. The ground = the most common colour of the last one."""
    def tint(a): return np.stack([a[..., 0], a[..., 2]], -1) / np.maximum(a[..., 1:2], 1)
    last, y = pictures[-1]
    lit = y > 60
    if lit.mean() < 0.05: return [y.mean() for _, y in pictures], 0  # night: too dark to tell colours apart
    h, r, b = np.histogram2d(*tint(last)[lit].T, bins=50, range=[[0, 2.5], [0, 2.5]])
    i, j = np.unravel_index(h.argmax(), h.shape); want = np.array([r[i], b[j]]) + 0.025
    out, count = [], []
    for a, y in pictures:
        v = y[(y > 60) & (abs(tint(a) - want) < 0.08).all(-1)]
        top = 60.5 + np.convolve(np.histogram(v, bins=np.arange(60, 257))[0], np.ones(5), "same").argmax()
        v = v[abs(v - top) < 4]; out.append(v.mean()); count.append(len(v))
    return out, min(count)


groups, fires, steady = {}, {}, {}
print({k: v for k, v in J["numbers"].items() if k.startswith("sun_")})
for s in J["numbers"]["shots"]:
    if s["kind"] == "sweep": groups.setdefault((s["weather"], s["hour"], s["spot"]), {})[s["ev"]] = lum(s["file"])[1].mean()
    elif s["kind"] == "moon":
        y = lum(s["file"])[1]
        mid = y[200:340, 380:580]  # around the nomad
        print("moon %-5s %.2f: whole picture %.1f, brightest 5 %% above %.0f, middle %.1f" % (s["spot"], s["moon"], y.mean(), np.percentile(y, 95), mid.mean()))
    elif s["kind"] == "dawn":
        y = lum(s["file"])[1]
        print("%-16s EV %.2f  very bright %5.2f %%  bright (>=215) %5.2f %%  mean %.0f" % (s["name"], s["ev"], 100 * (y >= 235).mean(), 100 * (y >= 215).mean(), y.mean()))
    elif s["kind"] == "steady": steady.setdefault((s["mode"], s["case"]), []).append(lum(s["file"]))
    else:
        a, y = lum(s["file"])
        fires.setdefault((s["size"], s["arm"]), {})[s["hour"]] = (100 * (a.min(axis=2) >= 250).mean(), 100 * (y >= 235).mean(), y.mean())
for k, d in sorted(groups.items()):
    auto = d.pop(None); evs = sorted(d); ys = [d[e] for e in evs]  # brightness falls as EV rises
    ev = np.interp(-auto, [-y for y in ys], evs) if auto is not None else None
    print("%-7s %5s %-6s auto %.0f = EV %.2f   (%s)" % (*k, auto, ev, " ".join("%d:%.0f" % (e, y) for e, y in zip(evs, ys))))
for k, d in sorted(fires.items()):
    print("%-7s %5d  " % k + "  ".join("%s: %.2f/%.2f/%.0f" % (h, *v) for h, v in sorted(d.items())))
view = {k: [y.mean() for _, y in v] for k, v in steady.items()}
size = {k: ground(v) for k, v in steady.items()}
steady = {k: v[0] for k, v in size.items()}
for (mode, case), ys in sorted(steady.items()):
    spread = 100 * (max(ys) - min(ys)) / max(np.mean(ys), 1)
    v = view[mode, case]
    print("steady %-5s %-10s ground changes %.1f %%   %s   (%d pixels; whole picture %.1f %%)" % (mode, case, spread, " ".join("%.1f" % y for y in ys), size[mode, case][1], 100 * (max(v) - min(v)) / max(np.mean(v), 1)))
    if mode == "held":  # a 45 m jump, the camera glides out the last metres
        a = steady[("auto", case)]; auto = 100 * (max(a) - min(a)) / max(np.mean(a), 1)
        print("   T1", "PASS" if spread < 2 or spread < auto / 3 or max(ys) - min(ys) < 0.5 else "FAIL", "(under 2 %, or a third of the automatic exposure's, or half a step of 255)")
for k, d in sorted(fires.items()):  # -h = the same view with the fires' light off
    more = {h: d[h][1] - d[-h][1] for h in d if h > 0 and -h in d}
    if more: print("T7 %-7s %5d" % k, "PASS" if max(more.values()) <= 1 else "FAIL", "very bright because of the fires, % of the picture: " + "  ".join("%s h: %.2f" % x for x in sorted(more.items())))
print("fires: hour: % pixels white / % very bright / mean brightness")
