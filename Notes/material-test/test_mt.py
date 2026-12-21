"""Offline tests for mt_plan.py (no Unreal): python -I -B test_mt.py"""
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mt_plan as P  # noqa: E402

FAILS, COUNT = [], [0]


def check(name, cond):
    COUNT[0] += 1
    if not cond:
        FAILS.append(name)


# plan: every matrix row covered, names unique, grey only on resource/nomad gameplay, alternates where view matters
plan = P.build_plan()
names = [P.capture_name(f["group"], f["frame"], o["key"], v) for f in plan for o in f["options"]
         for v in (["colour", "grey"] if f["grey"] else ["colour"])]
check("shot count", len(names) == P.count_shots(plan) == 143)
check("unique names", len(set(names)) == len(names))
check("all groups", {f["group"] for f in plan} == set(P.ORDER))
check("grey scope", {(f["group"], f["frame"]) for f in plan if f["grey"]} ==
      {(g, "gameplay") for g in ("rock", "grass", "tree", "water_basin", "water_bend", "nomad")})
check("matched views", all({"gameplay", "close"} <= {f["frame"] for f in plan if f["group"] == g}
                           for g in ("rock", "grass", "tree", "water_basin", "water_bend", "nomad", "ground")))
check("alt views water/nomad", all(any(f["frame"].startswith("alt_") for f in plan if f["group"] == g)
                                   for g in ("water_basin", "water_bend", "nomad")))
check("gpu frames", {(f["group"], f["frame"]) for f in plan if f["gpu"]} ==
      {("water_basin", "gameplay"), ("nomad", "gameplay")})

# yaw from the sun direction (light travelling +X: camera faces -X to look into it)
check("into_sun", P.resolve_yaw("into_sun", (1.0, 0.0, -1.0)) in (180.0, -180.0))
check("side_lit", P.resolve_yaw("side_lit", (1.0, 0.0, -1.0)) == -90.0)
check("overhead", P.resolve_yaw("into_sun", (0.0, 0.0, -1.0)) == 0.0)
check("numeric yaw", P.resolve_yaw(30, (1, 0, 0)) == 30.0)

# exposure pick: exact, interpolated (log luma), outside the ladder
check("ev exact", P.pick_ev(100, [(0, 180), (1, 140), (2, 100), (3, 70)]) == (2.0, True))
check("ev interp", P.pick_ev(120, [(0, 180), (1, 140), (2, 100)]) == (1.46, True))
check("ev outside", P.pick_ev(500, [(0, 180), (1, 140)]) == (0.0, False))

# ProfileGPU 5.9 table row: exclusive | inclusive | name (U+2503 separators); exact name match only
B = "\u2503"
log = "\n".join([
    "LogRHI: Display:     - Frame Time                    : 10.08ms",
    "LogRHI: Display:     %s 0 %s 0.006 ms %s 0 %s 0.006 ms %s      MarkRadianceProbesUsedByTranslucencyVolume %s" % ((B,) * 6),
    "LogRHI: Display:     %s 0 %s 0.002 ms %s 1 %s 0.099 ms %s                Translucency       %s" % ((B,) * 6),
    "LogRHI: Display:     %s 0 %s 0.010 ms %s 9 %s 8.707 ms %s             Scene              %s" % ((B,) * 6)])
g = P.parse_profilegpu(log)
check("gpu exact name", g.get("Translucency") == 0.099)
check("gpu scene", g.get("Scene") == 8.707)
check("gpu frame", g.get("frame_ms") == 10.08)
check("gpu median", P.summarise_gpu([{"Scene": 1.0}, {"Scene": 3.0}, {"Scene": 2.0}])["Scene"] == 2.0)

# restorer: reverse order, keeps going after a failure, reports it
order = []
R = P.Restorer()
R.push("a", lambda: order.append("a"))
R.push("boom", lambda: 1 / 0)
R.push("c", lambda: order.append("c"))
errs = R.run()
check("restore order", order == ["c", "a"])
check("restore errors", len(errs) == 1 and errs[0].startswith("boom"))

# manifest: rows -> pairs/sheets -> merged metrics -> markdown (baseline rows may hold None paths)
with tempfile.TemporaryDirectory() as tmp:
    run = Path(tmp)
    fr = dict(group="rock", frame="close", matrix_row="Rock")
    base = dict(key="0_current", name="Current", parent=None, params={})
    opt = dict(key="A_matte", name="Matte", parent="vc", params={"Roughness": 1.0})
    m = P.new_manifest("t", {"md_copy": str(run / "copy.md")})
    m["rows"] = [P.make_row(fr, base, "colour", run / "a.png", (4, 2), {"kind": "current", "current": {"x": [None]}},
                            [], {}),
                 P.make_row(fr, opt, "colour", run / "b.png", (4, 2), {"kind": "mid", "parent": "/G/M", "params": {}},
                            [], {})]
    P.write_manifest(run, m)
    check("prep", P.prep_images(run) == (1, 1))
    pairs = json.loads((run / "pairs.json").read_text(encoding="utf-8"))
    check("pair", pairs["pairs"] == [["b.png", "a.png"]])
    (run / "stats.json").write_text(json.dumps({"files": {"a.png": [100.0, 0.0], "b.png": [110.0, 0.1]},
                                                "pairs": {"b.png|a.png": [2.5, 40]}}), encoding="utf-8")
    P.merge_stats(run)
    rows = P.load_manifest(run)["rows"]
    check("metrics", rows[1]["metrics"] == {"mean_luma": 110.0, "pct_pixels_changed": 2.5, "max_diff": 40})
    check("md copy", (run / "copy.md").exists() and "Matte" in (run / "copy.md").read_text(
        encoding="utf-8"))
    check("observe", P.add_observations(run, {"rock/close/A_matte/colour": "ok", "nope": "x"}) == ["nope"])

print("FAIL: " + ", ".join(FAILS) if FAILS else "all %d checks passed" % COUNT[0])
sys.exit(1 if FAILS else 0)
