# Producer board

Source of truth for parallel sessions. Maintained by the Producer (`/producer`). Every session: read before editing,
only edit files you own. Last updated: 2026-12-19 23:35 (start-of-day check).

## Editor slot
- **Held by:** nobody
- **Queue:** —

## Sessions
| Session | Feature | Owns (files/folders) | Editor? | Model | Status | Needs you? |
|---|---|---|---|---|---|---|
| [Unit state system for nomads](#local_1344953e-ae7c-48c7-8955-5ed4f1ff5645) | Unit states + gathering | `Source/nomads_v1/AI/`, `Source/nomads_v1/Resources/`, `RTS/NomadsUnit.*`, `RTS/NomadsUnitAIController.*`, `RTS/NomadsRTSController.*`, `nomads_v1.Build.cs`, `Content/Nomads/AI/`, `Lvl_Gym.umap` (rocks placed; verified), `BP_NomadsUnit`, `BP_NomadsResource`, `Blueprints/Resources/`, `Notes/unit-state-system-plan.md` | yes | — | idle (not reporting to Producer) | Playtest not done; compile status unknown |
| [Unit size and multi-unit control in Lvl_Gym](#local_87ead85a-02c3-4542-9cf3-fb32f381d955) | Unit size / multi-unit control | — (work committed in a435907; umap edits since are unit-states') | no | — | idle | Archive? |
| [Character, Camera, Controls](#local_98188549-b289-4316-8648-f807c9cb3764) | Camera + controls | — (committed in a435907) | — | — | idle | Archive? |
| [Unreal Engine capabilities and limitations](#local_0c8e726a-174e-42e5-a80b-ca6d5e3f8295) | Research | — | no | — | idle | Archive? |
| [Claude token usage optimization](#local_bb3a2b40-c2ec-41c0-8271-89d0a24a908f) | Research | — | no | — | idle | Archive? |

Paths are under `nomads_v1/` unless they start with `Notes/`.

## Shared changes
Format: date · what changed · who it affects · relayed?
—

## Queue (waiting for files or the Editor slot)
—

## Playtest batch
—

## Pending compiles (header changes waiting for one rebuild)
—

## Away briefs
Format: **session** · goal · done when · leave for me. Quote the user's words.
—

## Suggested commits
- Unit states + gathering: all modified/untracked files in `git status` except `CLAUDE.md`, `Notes/producer/`,
  `.claude/skills/` (those are Producer setup). `Lvl_Gym.umap` verified: plan places 5 rocks; file saved 23:25 right before this session's last activity (23:26); unit-size went idle 23:16.

## Usage (2026-12-19 23:35)
5h: 37 %, weekly: 92 % (resets 03:00 UTC, ~3 h). Extra usage enabled in account: never use.
