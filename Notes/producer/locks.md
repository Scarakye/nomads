# Locks and parallel-work protocol (2026-12-22)

Applies to ALL sessions, Claude and Codex. Lock files live in `Notes/producer/locks/`.

## Two folders, each with its own locks (user's yes, 2026-12-23)
| Folder | For | Its locks |
|---|---|---|
| `F:/UnrealProjects/Nomads`, the real project | builds, saving assets, measuring speed, the user's Editor | `Notes/producer/locks/` |
| `F:/UnrealProjects/Nomads-test`, the **test copy** | headless tests, nothing else: no build, no edits, no saved assets | `Notes/producer/locks/` in the copy |

- **Why:** a running Editor locks the game DLL of its own folder only. So a test in the copy runs while the real project builds or an agent saves assets there.
- **A lock counts for its own folder.** Below, "no `editor.lock`" and "no `build.lock`" mean: in the folder you use.
- **At most two Editors in all**, both folders and the user's own Editor counted together (`tasklist | grep -i UnrealEditor` before you start one). Two take up to 13 GB of memory.
- **A speed (GPU) measurement runs alone:** no build and no Editor in either folder.
- **Filling the copy:** `build.sh` does it after each good build, and the tester before each request: `python Notes/qa-harness/sync_test_copy.py` in the real project, a few seconds. It answers STOP while a lock is held in
  either folder. `TEST-COPY.txt` in the copy says which build it holds. Only changed test scripts: the same command with `tests` at the end, also during a build. It holds the copy's `editor.lock` while it copies: take the lock yourself before you start an Editor, after the sync.
- **Trouble with the copy** (dead process, refresh fails): test in the real project under its own locks, and tell the Agent Manager.

## Editor slot: `editor.lock`
- Acquire: write `editor.lock` (JSON: holder thread id, name, since UTC, purpose) ONLY if neither `editor.lock` nor `build.lock` exists: an open Editor on the same folder, headless too, makes a running build fail. Between two test runs, check again. Then confirm the Editor is really up (process UnrealEditor.exe and MCP port 8000). If it is down, relaunch under the batch permission and say so.
- **Work ready, but the lock is held?** The Producer gives the "go" in advance: "take the lock as soon as it is free, then run". Nobody waits for a second message.
- Release: save your own assets, delete `editor.lock`, then report.
- Stale: if the holder's thread is not running or the file is >60 min old with no report, the Producer reclaims it.
- **Two test Editors at once (since 2026-12-23, user's yes; trial passed):** use it for every full regression, 9 min instead of 16. Either through `run_regression.sh <group> 2`, or QA runs two of its feature test scripts side by side with
  `run_headless.ps1`, when each writes its own result and log file. Always one `editor.lock` for both, in the folder they test in, released when both Editors have closed. Both only test and save nothing; a speed (GPU) measurement always runs alone. Not while the user's own Editor is open: the two take up to 13 GB of the PC's 32 (`run_regression.sh` checks; otherwise check that 15 GB are free). Start them 10 s apart. Everything else still uses one Editor per lock: an Editor that saves assets never runs next to another.
- **Every headless Editor gets a time limit**, measuring scripts too: start it with `Notes/qa-harness/run_headless.ps1` and set `-TimeoutSec` to about twice the time you expect (default 900 s). It closes a hanging Editor at that limit; you then delete `editor.lock` at once, also when the script failed.
- The board line "Editor slot" must match the file. The lock file wins.

## Build: `build.lock`
- One full build at a time, in the real project only, when it has no `editor.lock` and every Editor on it is closed, headless too. An Editor on the test copy may stay open; `build.sh` tells them apart. Same acquire/release as above. Never Live Coding for lasting changes.
- **Never keep a file's old time when you copy it into `Source/`** (`cp -p`, `copy2`, a restored backup): the build skips it and mixes old and new code. `touch` it afterwards. Seen 2026-12-24: the game crashed in garbage collection on every level load.

## Files
- Each session edits only files it owns on `board.md`. Prefer NEW files. Shared headers go through the Producer, batched into one build.
- No git writes except the Producer (no commit, stash, reset, checkout, clean). Codex: reading git is fine.
- `.uasset`/`.umap` only inside the Editor, under the slot.
- Before releasing the slot or finishing: save, then list changed files in your feature note. The Producer commits by path list.

## Work streams
- The agent board holds each agent's queue. A session that finishes takes its next item from there without waiting for the user.
- Codex writes code only in files assigned to it on the board. Builds go through the Producer. Steps: `roles.md`, "Codex code and assets".
