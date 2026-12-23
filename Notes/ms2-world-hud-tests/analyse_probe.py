# Reads probe_motion.py's pictures (analyse_motion.sh probe_motion).
import os, sys
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "analyse_motion.py"), encoding="utf-8").read()
exec(src[:src.index('print("errors:"')])  # its reading functions
N = J["numbers"]
print("errors:", J["errors"], "| exposure and hour, start and end:", N["held_ev"], "| view", N["view"], "far", N.get("far_metres"), "m, in the sun", N.get("far_in_sun"), "| skipped", N.get("skipped"), "| s", N.get("seconds"))
P = lambda f, r=3: patch(lum(f["file"]), f["px"], r)[:, 0]
for c in N["cases"]:
    rows = against_twins(c); wrong = [f for f in c["frames"] if editor(lum(f["file"]))]
    print("\n%s  Editor pictures: %d" % (c["name"], len(wrong)))
    if not rows: print("   no usable twins"); continue
    m = measure(c)  # picture to picture, on the same ground; and the drift over the move (view angle included)
    if m: print("   picture to picture: largest %.2f %% (picture %d) | over the move, view angle included: %.2f %%" % (m["step"], m["at"], m["move"]))
    print("   moving against its still twin, %: " + "  ".join("%d:%+.2f" % r[:2] for r in rows))
    print("   largest %.2f %% = %.1f of 255 | range %.2f %% | twins of the same ground at rest: %s | points %d+, twin off by at most %.0f px, %.1f cm" % (
        max(abs(r[1]) for r in rows), max(abs(r[2]) for r in rows), max(r[1] for r in rows) - min(r[1] for r in rows), " ".join("%.0f" % r[3] for r in rows),
        min(r[4] for r in rows), max(r[5] for r in rows), max(r[6] for r in rows)))
print("\nStill camera, one effect off: ground, and its change per half screen")
for t in N["stills"]:
    y = lum(t["file"]); s = sunlit(y, t["px"]); p = np.array([q if q else (np.nan, np.nan) for q in t["px"]])[s]; v = P(t)[s]
    if s.sum() < 20: print("   %-8s without %-15s too few points" % (t["hour"], t["off"])); continue
    A = np.c_[np.ones(len(p)), (p[:, 0] - 546) / 546, (p[:, 1] - 312) / 312]; co = np.linalg.lstsq(A, np.log(v), rcond=None)[0]
    print("   %-8s without %-15s level %.0f  right %+.1f %%  down %+.1f %%" % (t["hour"], t["off"], np.median(v), 100 * co[1], 100 * co[2]))
