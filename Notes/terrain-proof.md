# Terrain proof (terrain-proof-1)

Plan: `art-terrain-implementation.md` (follow it). Owner: terrain-proof-1. **Temporary, unsaved. No rollout.**

## Status (2026-12-21)
- Offline prep done (plan, palette, original materials read). **Waiting for Editor slot** (held by rock-proof-1) and for the designer's OK on the scratch-material workflow.
- Material workflow APPROVED (Producer, 2026-12-21): persistent `M_TerrainProof` + instances in `/Game/Nomads/Terrain/Proof/`, per-component overrides, delete in the Editor at cleanup (never on disk). Queue: rock-proof-1, look-dev-2, then me.
- **AWAY MODE (user: "I'm away... save what's there and continue... I'll playtest everything together when I'm back").** Order: rock-proof-1 saves Lvl_Gym, then me, then look-dev-2 full build. Plan: proof is temporary; roll back fully at the end, save NOTHING, leave level in post-rock-save state, release slot; list created/deleted assets; give the user an eye-check list + re-apply script (`Notes/terrain-proof/terrain_proof.py`, draft written, untested).
- Nothing touched in the Editor yet. `Lvl_Gym` never saved by this session.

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

## What the proof changed
(empty so far)

## Where to tune
| What | Where |
|---|---|
| Top / face / ground colours | `TopColor`, `FaceColor` on the proof instances (linear RGB) |
| Ramp colours and height range | `ToeColor`, `CrestColor`, `ToeZ`, `CrestZ` |
| Top/face split sharpness | normal-Z threshold + blend in `M_TerrainProof` |
| Lip accent | `BandDepth`, `BandDarken` (0 = off) |
