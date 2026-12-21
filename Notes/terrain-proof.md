# Terrain proof (terrain-proof-1)

Plan: `art-terrain-implementation.md` (follow it). Owner: terrain-proof-1. **Status: implemented in Gym, saved (2026-12-21, user: make it permanent). Original proof was temporary; palette B is now in `Lvl_Gym`.**

## Status (2026-12-21)
- DONE: proof run, rolled back, slot released (see RESULT).
- Material workflow APPROVED (Producer, 2026-12-21): persistent `M_TerrainProof` + instances in `/Game/Nomads/Terrain/Proof/`, per-component overrides, delete in the Editor at cleanup (never on disk). Queue: rock-proof-1, look-dev-2, then me.
- **AWAY MODE (user: "I'm away... save what's there and continue... I'll playtest everything together when I'm back").** Order: rock-proof-1 saves Lvl_Gym, then me, then look-dev-2 full build. Plan: proof is temporary; roll back fully at the end, save NOTHING, leave level in post-rock-save state, release slot; list created/deleted assets; give the user an eye-check list + re-apply script (`Notes/terrain-proof/terrain_proof.py`, draft written, untested).
- Nothing touched in the Editor yet. `Lvl_Gym` never saved by this session.

## IMPLEMENTED IN GYM, SAVED (2026-12-21, fix round)
- Palette B is now permanent in `Lvl_Gym` (saved). Slot 0: `GYM_Tier1_Plateau` = `MI_Proof_Top`, `GYM_Ramp_T0-T1_Wide_2cell` = `MI_Proof_Ramp`, `GYM_Ground_02` = `MI_Proof_Ground`. Just press Play, no Python.
- Names kept as `/Game/Nomads/Terrain/Proof/*` (renaming leaves redirectors; not worth the risk). Rename later in the Editor (Content Browser, then Fix Up Redirectors) if wanted.
- Only `GYM_Ground_02` (the slab at the ramp toe) got the new ground colour; the other ground slabs still use `MI_Look_Ground` (same-ish green, slightly different). Extend later if the seam is visible.
- **Readback (script, Editor world):** actors show the 3 new materials; nav path ramp toe to plateau valid, 3 points, not partial; ground to sheer face = no path (same as before); no shader errors in the log; only materials changed, so lighting, ink and band are untouched; `Lvl_Gym` + the 5 terrain assets saved.
- **Revert:** `Notes/terrain-proof/terrain_permanent.py` -> `revert(confirm=True)` puts back `MI_Look_Tier/Ramp/Ground` (originals in `proof_original.json`), then save `Lvl_Gym`. Or revert the `Lvl_Gym.umap` in git.
- **Eye-check:** plateau top light green; its west drop a clear brown band; wide ramp (x -1200, y 2000) green fading toe to crest into the top. Click-test: move one nomad and a group up and down the ramp; click the brown face (should do nothing or stop at its base); gather nearby resources.

### Where to tune
| What | Where |
|---|---|
| Top / face colour | `TopColor`, `FaceColor` on `MI_Proof_Top` (linear RGB) |
| Ground colour | `TopColor` on `MI_Proof_Ground` (Mode 2) |
| Ramp colours / height range | `ToeColor`, `CrestColor`, `ToeZ`, `CrestZ` on `MI_Proof_Ramp` |
| Top/face split sharpness | normal-Z thresholds (0.55 to 0.75) inside `M_TerrainProof` |
| Lip accent (off) | `BandDepth`, `BandDarken`, `LipZ` on `MI_Proof_Top` (`MI_Proof_TopC` = example) |

## Facts from disk (not yet confirmed live)
- Targets: `GYM_Tier1_Plateau`, `GYM_Ramp_T0-T1_Wide_2cell` (alt `..._Narrow_1cell`), lower slab = one of `GYM_Ground_00..06` (find by bounds at ramp toe).
- Saved preset readback expects `MI_Look_Tier`, `MI_Look_Ramp`, `MI_Look_Ground` in slot 0 (pre-preset originals: `MI_PrototypeGrid_Gray_02` / `_Gray`, in `gym_original.json`).
- Look palette (`NomadsLook/__init__.py`, linear): Ground .30/.45/.22, Tier .39/.51/.25, Ramp .46/.39/.23, Wall .42/.39/.33.
- Plan start values: Ground (.30,.45,.22), Tier (.39,.51,.25), Face (.29,.25,.18); ramp toe = Ground, crest = Tier.

## Material design (needs designer OK before it is created)
Scratch parent `M_TerrainProof` (rough 0.9, metal 0), one instance per surface, applied as per-component overrides only:
- `Mode` 0 = plateau (top/face split by world normal Z, soft blend), 1 = ramp (toe to crest by clamped world Z), 2 = flat ground.
- Params: `TopColor`, `FaceColor`, `ToeColor`, `CrestColor`, `ToeZ`, `CrestZ`, optional band `LipZ`, `BandDepth` (20-40 cm), `BandDarken` (0 = off, 0.1 = variant C).
- Proposed location: `/Game/Nomads/Terrain/Proof/` (new, owned). Deleted at cleanup unless the designer wants to keep it.

## Capture plan
A baseline / B palette (/ C lip band only if B is ambiguous), colour + grey, 55 deg, arm 2500, lighting and ink fixed.
Extra checks on B: 2nd yaw, 1100 and 4600 cm, during a move order. Move orders up/down (1 nomad + group) and click at the sheer face, baseline vs B.
Output: `Saved/NomadsLook/terrain_proof_<time>/` (paired names `A_baseline_colour`, `A_baseline_grey`, ...) + receipt JSON.

## RESULT (2026-12-21, away mode; slot released after this)
**Live readback** (Lvl_Gym, editor world): `GYM_Tier1_Plateau` centre (1200,2800,200) ext (2000,2000,200), `SM_Cube`, slot 0 `MI_Look_Tier`. `GYM_Ramp_T0-T1_Wide_2cell` centre (-1200,2000,200) ext (400,400,200), `SM_Ramp`, `MI_Look_Ramp`; it rises from the ground (z 0) to the plateau top (z 400) at the plateau's west face (x -800). Lower slab at the ramp toe = `GYM_Ground_02` (centre (1000,1800,-300), ext (5400,600,300), top z 0), `MI_Look_Ground`. **The cliff face is part of the plateau actor** (same mesh, steep normals), so one material covers top + face.
**Captures** (for the Advisor): `nomads_v1/Saved/NomadsLook/terrain_proof/`, pairs `A_baseline_<shot>_{colour,grey}.png` and `B_palette_<shot>_{colour,grey}.png`; shots `y0` (55 deg, arm 2500, focus (-1100,2000,150)), `y0_1100`, `y0_4600`, `y60` (second yaw; A and B both). Lighting, grade and ink fixed (saved Gym look; camera not overridden for colour; grey = camera saturation 0, `grey_check` ok on all 8). Nomads in frame are the existing dark placeholder cylinders; no moving units (time frozen).
**Findings (my eye, Advisor/designer to confirm):**
- A (baseline): plateau top, drop face and ground are almost the same green; in grey the drop is nearly invisible and the ramp (orange) is the only clue. Marked weak.
- B (palette): the face (.29,.25,.18) reads as a clear brown band under the lighter top; in grey the face is clearly darker than top and ground; the ramp (toe=Ground to crest=Tier) reads as one continuous walkable green and meets the top edge cleanly. Dark nomad silhouettes remain clear on the plateau and ground. 2nd yaw (shaded face side) and 4600/1100 hold up.
- **Lip accent (C): NOT needed.** The drop already reads in colour and grey; I did not capture C (instance `MI_Proof_TopC` exists, `apply("C")` if the designer wants to see it).
- Small note: ramp joins read continuous; the ramp is a touch lighter than the ground at the toe because the slope catches more sun (lighting, not colour).
**Navigation** (NavigationSystem path queries in PIE, baseline = B, identical): ramp toe (-2200,2000) to plateau (400,2800) valid, 3 points, length 2778; ground to the sheer face (-700,3200,420) = no path, both before and after. Materials do not touch collision or navmesh. **Not run:** real click move orders (single + group), clicks on the sheer face, resource gather, capture during a move order (the order UI is not scriptable here without more tooling). Designer to click-test.
**Rollback:** actors restored from the recorded originals (`MI_Look_Tier/Ramp/Ground`, read back); no PIE running; no dirty map; `Lvl_Gym` never saved by me.

## What the proof changed / left behind
- Created and SAVED (kept, uncommitted): `/Game/Nomads/Terrain/Proof/M_TerrainProof`, `MI_Proof_Top`, `MI_Proof_TopC`, `MI_Proof_Ramp`, `MI_Proof_Ground`. Nothing deleted. These are new files only; delete in the Editor if unwanted.
- Level: nothing (temporary overrides applied and reverted, never saved).
- Scripts (not assets): `Notes/terrain-proof/terrain_proof.py` (`apply("B"|"C", confirm=True)`, `restore(confirm=True)`), `cap.py` (capture helper), `proof_original.json` (recorded originals).

## Designer eye-check / re-apply (when back)
Re-apply (editor world, PIE stopped): run in the Python console `P=r'F:/UnrealProjects/Nomads/Notes/terrain-proof/terrain_proof.py'; ns={'__file__':P}; exec(open(P).read(),ns); ns['apply']('B',confirm=True)`, then play. You should see: plateau top light green, its drop a clear brown band, the wide ramp (west side of the first plateau, x -1200 y 2000) in the same green family fading toe to crest. Click-test: move one nomad and a group up/down the ramp; click the brown face; gather nearby resources. Undo: `ns['restore'](confirm=True)`. Never save `Lvl_Gym` while applied.

## Where to tune
| What | Where |
|---|---|
| Top / face / ground colours | `TopColor`, `FaceColor` on the proof instances (linear RGB) |
| Ramp colours and height range | `ToeColor`, `CrestColor`, `ToeZ`, `CrestZ` |
| Top/face split sharpness | normal-Z threshold + blend in `M_TerrainProof` |
| Lip accent | `BandDepth`, `BandDarken` (0 = off) |
