# Locks and parallel-work protocol (2026-12-22)

Applies to ALL sessions, Claude and Codex. Lock files live in `Notes/producer/locks/`.

## Editor slot: `editor.lock`
- Acquire: write `editor.lock` (JSON: holder thread id, name, since UTC, purpose) ONLY if the file does not exist. Then confirm the Editor is really up (process UnrealEditor.exe and MCP port 8000). If it is down, relaunch under the batch permission and say so.
- Release: save your own assets, delete `editor.lock`, then report.
- Stale: if the holder's thread is not running or the file is >60 min old with no report, the Producer reclaims it.
- The board line "Editor slot" must match the file. The lock file wins.

## Build: `build.lock`
- One full build at a time, only when the Editor is closed. Same acquire/release as above. Never Live Coding for lasting changes.

## Files
- Each session edits only files it owns on `board.md`. Prefer NEW files. Shared headers go through the Producer, batched into one build.
- No git writes except the Producer (no commit, stash, reset, checkout, clean). Codex: reading git is fine.
- `.uasset`/`.umap` only inside the Editor, under the slot.
- Before releasing the slot or finishing: save, then list changed files in your feature note. The Producer commits by path list.

## Work streams
- Claude stream and Codex stream each keep a queue in `queue.json`; a session finishing work gets its next item from its queue without waiting for the user.
- Codex writes code to disk freely in files it owns; anything needing a build or the Editor is queued as a request to the Producer (build) or takes the slot (tests).
