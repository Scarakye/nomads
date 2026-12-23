# Locks and parallel-work protocol (2026-12-22)

Applies to ALL sessions, Claude and Codex. Lock files live in `Notes/producer/locks/`.

## Editor slot: `editor.lock`
- Acquire: write `editor.lock` (JSON: holder thread id, name, since UTC, purpose) ONLY if neither `editor.lock` nor `build.lock` exists: an open Editor, headless too, makes a running build fail. Between two test runs, check again. Then confirm the Editor is really up (process UnrealEditor.exe and MCP port 8000). If it is down, relaunch under the batch permission and say so.
- Release: save your own assets, delete `editor.lock`, then report.
- Stale: if the holder's thread is not running or the file is >60 min old with no report, the Producer reclaims it.
- The board line "Editor slot" must match the file. The lock file wins.

## Build: `build.lock`
- One full build at a time, only when no `editor.lock` exists and every Editor is closed, headless too. Same acquire/release as above. Never Live Coding for lasting changes.

## Files
- Each session edits only files it owns on `board.md`. Prefer NEW files. Shared headers go through the Producer, batched into one build.
- No git writes except the Producer (no commit, stash, reset, checkout, clean). Codex: reading git is fine.
- `.uasset`/`.umap` only inside the Editor, under the slot.
- Before releasing the slot or finishing: save, then list changed files in your feature note. The Producer commits by path list.

## Work streams
- The agent board holds each agent's queue. A session that finishes takes its next item from there without waiting for the user.
- Codex writes code only in files assigned to it on the board. Builds go through the Producer. Steps: `roles.md`, "Codex code and assets".
