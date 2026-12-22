# Time & weather proof (session timeweather-proof-1)

2026-12-22 · Proof stage of [art-global-time-weather-plan.md](art-global-time-weather-plan.md) (sec 02, 03, 06).
Status: **PROOF RUN 2026-12-22 ~01:07-01:10 UTC (Editor lock held, released). Verdict below. PIE ended, 0 dirty packages.**
Taken from Codex's unstarted queue (user rule 2026-12-22). Nothing is saved in the level or assets; nothing committed.
Terms: "nomads" = player units.

## Plan
Goal: prove that in **clear midday, clear night and rainy night** in the Gym the **rabbit ears, nearest rock and ramp entrance**
can still be picked out. If not, say so and stop (plan: fix lighting/contrast before adding weather).

1. PIE only. A Python controller (`tw.py`) edits the **PIE copy** of the Gym's sun, sky light, fog and camera. Nothing is saved.
2. Clock = hour, start hour, day length, speed, hold, scrub. Weather = target, intensity 0-1, blend seconds (section 02).
3. Matched stills (`stills.py`): same camera (55° / 2500 cm), same nomad/rock/ramp, only clock and weather change.
4. Visibility = my eye on small stills **plus** one number per target: local contrast (target patch vs the ring around it, luma 0-255).
5. Restore: end PIE, release time dilation, verify 0 dirty packages, delete the lock.

## Files (all mine)
| File | What |
|---|---|
| `Notes/timeweather-proof.md` | this note |
| `nomads_v1/Saved/NomadsLook/timeweather/tw.py` | controller + maths + offline self-test (`python -I -B tw.py`) |
| `nomads_v1/Saved/NomadsLook/timeweather/stills.py` | probe, staging, capture, contrast numbers, contact sheets |
| `nomads_v1/Saved/NomadsLook/timeweather/<time>/` | stills, per-still JSON, `sheet_full.png`, `sheet_crops.png` (Phase 2) |
`Saved/` is git-ignored: the scripts are local proof tools, not committed. This note is the only repo-visible file.

## How the controller maps to the plan
- **Baseline first:** reads the live PIE sun (intensity, colour, rotation), sky (intensity, colour), fog; every update multiplies
  from that baseline (no drift). Midday key/fill/tint/elevation/azimuth = exactly the baseline.
- **Clock:** seven keys from section 03 (key ×, fill ×) plus my own tints and elevations. Eased interpolation (zero slope at each key, so midnight
  is smooth). Playback `hour += 24 × dt × rate / day_seconds` (wrapped; invalid duration freezes; `hold` freezes the clock only,
  weather keeps blending; game pause stops both). `dt` is **game seconds**, so game speed is applied once. Scrub = direct evaluate.
- **Weather:** five profiles in the table, weights `(1-i) × Clear + i × profile`, eased blend from the **current mixture**, 0 s = immediate.
  Key ×, fill ×, fog cap are weighted sums; fill floor 0.32; fog ceiling 0.30; night rain = key 0.09, fill floored to 0.32 (checked).
- **Rain:** proof-only slanted debug lines over the camera footprint (350 max, fixed seed), no Niagara, no splashes.
- **Fog:** uses the Gym's `ExponentialHeightFog` if there is one (cap, density, start 0.85 × arm, colour). If none, fog is skipped and said so.
- **Exposure:** optional `tw.hold_exposure(ev)` sets Min = Max EV100 on the PIE camera. Needed because the look-dev notes say frozen
  time stops eye adaptation settling. Default = untouched auto exposure (see "Open").

## Decisions (tie-break = simpler option)
- D1 One directional light for sun **and** moon, moving on one continuous path. No reorient-at-zero trick (the plan allows it only
  while strength is zero; key is 0.10-0.18 at night, never 0). Elevation floors at 6° so light never comes from below.
- D2 Night key colour is a blue tint multiplied onto the baseline warm sun (moon look without a second light).
- D3 Snow and sand profiles only change light/fog (no visuals); wetness, snow surface, funnel not in this proof (plan: add one layer at a time).
- D4 Light colours are edited as the stored 0-255 values scaled by the tint (no sRGB round trip). Approximate, proof only.
- D5 Debug-line rain instead of Niagara (no new asset). Cannot judge rain look/motion/cost from it; only whether streaks hide targets.
- D6 Clock tints, elevations and the fog density constant are my first guesses; they are the tuning knobs below.

## Steps once the lock is mine
1. Read `locks/editor.lock` = me; Editor up (process + port 8000), `Lvl_Gym` open, 0 dirty, no PIE.
2. `await tw.start()` (fresh PIE, nomads held still, baseline read back: sun 4.0 / sky 1.2 / mobility Movable expected).
3. `stills.probe()` → choose rabbit nomad, nearest rock, ramp entrance, focus. `stills.stage(...)`, `await stills.frame()`.
4. `await stills.take("midday_clear", 12, ("clear",0))`, `"night_clear"` (hour 0), `"night_rain"` (hour 0, rain 1). Read numbers.
5. Only if needed: `tw.hold_exposure(ev)`, extra variants (rain + clock moving, 5.5/20.0 keys). Playback + blend smoke test via `await tw.run(...)`.
6. `stills.sheet([...])`, view the 2 sheets once. Write results below.
7. `await tw.stop()`; read `editor_state()`: no PIE, 0 dirty; delete the lock; report.

## Restore (nothing to undo on disk)
Everything is on the PIE world, discarded at End PIE. `tw.stop()` also puts game speed back. If PIE is left running, End PIE.
Never save `Lvl_Gym`. Expected final state: `dirty_maps = []`, `dirty_content = []`.

## Where to tune
| What | Where |
|---|---|
| Key/fill ×, tints, elevation per hour | `CLOCK_KEYS` in `tw.py` (the ×s are plan sec 03) |
| Weather ×, fog cap | `WEATHER`, `FOG_CEILING`, `FILL_FLOOR` |
| Fog start / density | `FOG_START_FRAC`, `FOG_DENSITY_PER_CAP` |
| Fixed exposure | `tw.hold_exposure(ev100)` |
| Rain amount / look | `RAIN_STREAKS`, `RAIN_RADIUS`, `RAIN_LEN`, `RAIN_THICK`, `RAIN_SLANT` |
| Day length | `tw.set_clock(day_seconds=)` (default 120 s) |

## Not covered (stated up front)
Motion/flicker over time, GPU/CPU cost, real rain particles/splashes, wet or snow surfaces, funnel, accessibility, exposure stability,
object picking by click, camera sweeps. This proof is stills + light maths only.

## Result (2026-12-22)
Stills: `nomads_v1/Saved/NomadsLook/timeweather/20261222_010754/` (1093 x 595 PIE viewport; `sheet_full.png`, `sheet_crops.png` = the
adapted-exposure set; fixed-exposure frames `midday_clear / night_clear / night_rain.png`, adapted `*_a.png`, numbers in `*.json`).
Staging (PIE only): rabbit = `BP_NomadsUnit1` (Rabbit head; ears are part of that mesh) at (-2100, 2250), `Res_Rock_1` moved to (-2000, 1700),
ramp entrance = toe of `GYM_Ramp_T0-T1_Wide_2cell` at (-1600, 2000), climbing toward +X; camera 55 deg / 2500 cm, focus (-1500, 2000).
Baseline read back: sun 4.0 Movable, yaw -10.3 / pitch -49.5; sky 1.2 Movable; fog actor present.

| Still | Mean luma | Ears / rock / ramp contrast (patch minus ring, luma 0-255) | By eye |
|---|---|---|---|
| Midday clear | 119 | -21 / -20 / +4 | All three readable. Rabbit = white-orange body + dark shadow; rock dark disc; ramp = slightly lighter strip (weak, but clear) |
| Night clear, exposure still at midday level (fixed) | 22 | +3 / -13 / -2 | **Rabbit silhouette + outline readable; rock a faint blob; ramp entrance LOST** (ramp, ground and plateau face nearly same near-black) |
| Night rain, fixed | 32 | +6 / -18 / -3 | Same as night clear; streaks add noise, ramp still lost |
| Night clear, auto exposure adapted 8 s | 95 | -5 / -47 / -5 | Readable (ramp = darker blue rectangle) but looks like day-for-night: **adaptation makes midnight look like noon** (plan warning) |
| Night rain, adapted | 97 | -2 / -44 / -5 | Same; streaks (thick debug lines) busy but do not hide the targets |
Numbers are crude (small patches, one frame); by-eye reading is the main evidence.

**Verdict: PARTIAL / FAIL for the plan's gate.** Midday passes. Night and rainy night pass only when exposure adapts, which removes the night
look; with exposure held, the **ramp entrance disappears** and the rock is marginal. Per the plan: solve lighting and surface contrast
(and an exposure rule: narrow Min/Max EV, tested night floor, ramp-toe value difference) **before** building more weather. Not done: second pass with a
held EV between the two cases (EV scale unknown in this project; try `tw.hold_exposure`), raised night fill floor, blue tint toned down (adapted night is saturated blue).

Controller checks (smoke, PIE): playback 5.0 -> 6.42 h in 1.5 s at day_seconds 24 (1 h/s OK); rain -> clear blend at 50% progress = 0.54 rain (eased OK);
blend finishes exactly at its length; `hold` froze the hour while weather kept going; scrub evaluates directly. Sun/sky/fog/camera writes all applied
(no property errors logged). Light writes use the 0-255 stored colour.
**Not captured:** motion/flicker, exposure stability over time, GPU/CPU cost (no stat unit), real rain (debug lines only, thick and bright),
wet/snow surfaces, funnel, pause behaviour, 7 clock keys x 5 profiles contact sheet, picking by click, greyscale check, other camera angles.
