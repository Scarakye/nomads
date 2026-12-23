# Reads the pictures of measure_motion.py. Usage: analyse_motion.sh (Blender's Python, it has numpy).
# PASS LIMIT, fixed on 2026-12-23 before any data existed (Producer's order), not to be loosened afterwards:
#   the brightness of the same sunlit ground changes at most 2 %. Since the Producer's decision of 2026-12-23 (T1, fix round 1) that is measured
#   (1) from one frame to the next, (2) between a moving picture and a still one from the same camera spot, and (3) with an object under the cursor
#   outlined or not, camera still. All must pass. The change over the whole move is only information: it contains the view angle (the ground is up to
#   15 % brighter on one side of the screen even at rest).
#   Why 2 %: a change of about 1 % is the least the eye can see, side by side and at rest. In a moving picture 2 % is a strict limit; on this ground
#   (about 130 of 255) it is 2 to 3 steps. The user reported flicker while panning, so strict is right.
# The comparison ("auto") must break the limit in the same case, otherwise the test can't see a flicker and the case is INVALID, not passed.
import json, os, sys
import numpy as np
LIMIT = 2.0          # percent
MIN_POINTS = 15      # ground points needed in a frame, else it says nothing (the camera crosses the dark)
MIN_FRAMES = 10      # frames with a measured step, else INVALID
D = sys.argv[1]
J = json.load(open(os.path.join(D, "index.json")))


def lum(f):
    b = open(os.path.join(D, "bmp", f[:-3] + "bmp"), "rb").read()
    off, w, h = (int.from_bytes(b[i:i + 4], "little") for i in (10, 18, 22))
    a = np.frombuffer(b, np.uint8, offset=off, count=(w * 3 + 3) // 4 * 4 * h).reshape(h, -1)[::-1, :w * 3].reshape(h, w, 3)[..., ::-1].astype(float)
    return a @ np.array([0.2126, 0.7152, 0.0722])


def patch(y, px, r):
    """Mean and spread of the square around each point; nan where the point isn't well inside the picture."""
    out = np.full((len(px), 2), np.nan)
    for i, p in enumerate(px):
        if p and 25 <= p[0] < y.shape[1] - 25 and 25 <= p[1] < y.shape[0] - 25:
            q = y[p[1] - r:p[1] + r + 1, p[0] - r:p[0] + r + 1]; out[i] = q.mean(), q.std()
    return out


def sunlit(y, px):
    """Points on even, sunlit ground in a still picture: small spread, brightness within 10 % of the most common one."""
    m = patch(y, px, 7); good = (m[:, 0] > 40) & (m[:, 1] < 3)
    if good.sum() < MIN_POINTS: return np.zeros(len(px), bool)
    h, e = np.histogram(m[good, 0], bins=np.arange(40, 260, 4)); top = e[h.argmax()] + 2
    return good & (abs(m[:, 0] / top - 1) < 0.10)


editor = lambda y: (y < 4).mean() < 0.15  # a picture of the Editor's own window


def against_twins(case):
    """Per twin: (picture, moving against still in %, the same in steps of 255, level at rest, points, pixels off, cm off)."""
    out = []
    for t in J["numbers"].get("twins", []):
        if t["film"] != case["name"]: continue
        f = case["frames"][t["k"]]; y, m = lum(t["file"]), lum(f["file"])
        if editor(y) or editor(m): continue
        s = sunlit(y, t["px"]); a, b = patch(y, t["px"], 3)[:, 0], patch(m, f["px"], 3)[:, 0]
        ok = s & ~np.isnan(a) & ~np.isnan(b)
        if ok.sum() < MIN_POINTS: continue
        px = max(np.hypot(p[0] - q[0], p[1] - q[1]) for p, q, u in zip(t["px"], f["px"], ok) if u)
        out.append((t["k"], 100 * (np.median(b[ok] / a[ok]) - 1), np.median(b[ok] - a[ok]), np.median(a[ok]), int(ok.sum()), px, t["off_cm"]))
    return out


def measure(case):
    # The Editor's own window answered a few picture requests (3 of 768 in the first run). It has no black fog: those pictures aren't the game.
    fr = [f for f in case["frames"] if not editor(lum(f["file"]))]
    case["editor"] = len(case["frames"]) - len(fr)
    if len(fr) < 20: return None
    first, last = lum(fr[0]["file"]), lum(fr[-1]["file"])
    a, b = sunlit(first, fr[0]["px"]), sunlit(last, fr[-1]["px"])
    # Each point is compared with itself at rest: in the last picture, or in the first one if it has left the view.
    ref = np.where(b, patch(last, fr[-1]["px"], 3)[:, 0], np.where(a, patch(first, fr[0]["px"], 3)[:, 0], np.nan))
    v = np.array([patch(lum(f["file"]), f["px"], 3)[:, 0] for f in fr])
    v[:, np.isnan(ref)] = np.nan
    level, steps = {}, {}
    for k in range(len(fr)):  # medians: a point that a shadow or a nomad's outline crosses doesn't count for the rest
        ok = ~np.isnan(v[k])
        if ok.sum() >= MIN_POINTS: level[k] = np.median(v[k][ok] / ref[ok]), np.median(ref[ok])
        both = ok & ~np.isnan(v[k - 1]) if k else ok & False
        if both.sum() >= MIN_POINTS: steps[k] = 100 * (np.median(v[k][both] / np.maximum(v[k - 1][both], 1)) - 1), np.median(v[k][both] - v[k - 1][both])
    if len(steps) < MIN_FRAMES: return None
    l = np.array([x[0] for x in level.values()]); g = np.median([x[1] for x in level.values()])
    k = max(steps, key=lambda i: abs(steps[i][0]))
    return dict(step=abs(steps[k][0]), at=k, step255=max(abs(s[1]) for s in steps.values()), move=100 * (l.max() - l.min()), move255=(l.max() - l.min()) * g,
                ground=g, frames=len(steps), points=int((~np.isnan(ref)).sum()), metres=case["metres"], curve=" ".join("%.1f" % (100 * x) for x in l[::4]))


print("errors:", J["errors"], {k: v for k, v in J["numbers"].items() if k not in ("cases", "twins", "hover")})
res = {c["name"]: measure(c) for c in J["numbers"]["cases"]}
for c in J["numbers"]["cases"]:
    if res[c["name"]]: res[c["name"]]["tw"] = against_twins(c)
bad = bool(J["errors"]) or not res
for n, r in res.items():
    print("%-20s Editor pictures left out: %d | " % (n, [c["editor"] for c in J["numbers"]["cases"] if c["name"] == n][0]) + ("too little ground in view" if not r else "largest step %.2f %% = %.1f of 255 (picture %d) | for information, whole move with view angle %.2f %% = %.1f of 255 | ground %.0f, %d points, %d steps, %.0f m"
          % (r["step"], r["step255"], r["at"], r["move"], r["move255"], r["ground"], r["points"], r["frames"], r["metres"])))
    if r and r["tw"]: print("    moving against still, %: " + "  ".join("%d:%+.2f" % x[:2] for x in r["tw"]) + "   (at most %.0f px apart)" % max(x[5] for x in r["tw"]))
    if r: print("    level in %% of rest, every 4th picture: %s" % r["curve"])
for n in [n for n in res if n.endswith("_held")]:
    h, a = res[n], res.get(n[:-4] + "auto")
    if not h or not a: v = "INVALID (too little ground in view)"
    elif h["metres"] < 20: v = "INVALID (the camera moved only %.0f m)" % h["metres"]
    elif len(h["tw"]) < 3 or not a["tw"]: v = "INVALID (too few still twins)"
    elif max([a["step"]] + [abs(x[1]) for x in a["tw"]]) <= LIMIT: v = "INVALID (automatic exposure shows no flicker here: the test can't see one)"
    else: v = "PASS" if h["step"] <= LIMIT and max(abs(x[1]) for x in h["tw"]) <= LIMIT else "FAIL"
    bad |= v != "PASS"
    print("T1 %-16s %s" % (n[:-5], v))
for hour in dict.fromkeys(["midday", "morning"] + [x["hour"] for x in J["numbers"].get("hover", [])]):
    s = [x for x in J["numbers"].get("hover", []) if x["hour"] == hour]
    if [x["outlined"] for x in s] != [True, False, True]: v = "INVALID (no object was outlined)"
    else:
        on, off, again = (lum(x["file"]) for x in s); ok = sunlit(off, s[1]["px"])
        d = [100 * (np.median(patch(y, s[1]["px"], 3)[ok, 0] / patch(off, s[1]["px"], 3)[ok, 0]) - 1) for y in (on, again)] if ok.sum() >= MIN_POINTS else None
        if any(editor(y) for y in (on, off, again)) or d is None: v = "INVALID (Editor picture or too little ground)"
        else: v = ("PASS" if max(map(abs, d)) <= LIMIT else "FAIL") + " (outline on against off: %+.2f %%, %+.2f %%)" % tuple(d)
    bad |= not v.startswith("PASS")
    print("T1 %-16s %s" % ("hover_" + hour, v))
print("RESULT:", "RED" if bad else "GREEN", "(limit %.0f %% per frame, against a still picture, and by hovering)" % LIMIT)
