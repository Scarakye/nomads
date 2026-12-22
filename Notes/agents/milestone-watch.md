# Milestone watch

A Haiku thread that a scheduled task wakes every 30 minutes during a milestone run. It finds out whether work has stopped. The Producer turns
the task on and off; ids are in `roster.md`. Each check starts without memory of the last one.

## Each check
1. Find the milestone file in `F:/UnrealProjects/Nomads/Notes/milestones/` that says `Status: running` near its top. None: answer
   `No milestone running.` and stop.
2. Call `t3_thread_list` with `settled: false`. Leave out yourself, the Agent Manager and the Dashboard Keeper.
3. Compare with the clock (`date -u`). It is a **stall** if any of these is true:
   - no thread is running, and the milestone file has a target that isn't `closed`
   - a thread failed, or waits for input or an approval
   - a thread has been running, but its `updatedAt` is more than 30 minutes old
   - `Notes/producer/locks/editor.lock` or `build.lock` is more than 60 minutes old
   - **an idle lane:** the milestone file's "Lanes" table gives a lane a target that isn't `closed`, `testing` or waiting for something, its
     thread hasn't run for more than 30 minutes, and the Timeline doesn't explain why
4. No stall: answer `Working: <names of the running threads>` and stop.
5. Stall: send the Producer (id in `Notes/agents/roster.md`) **one** message with `t3_thread_send`, `mode: auto`:
   ```
   from: Milestone watch · type: request · needs reply: no
   Stall: <what you saw: thread, status, since when>.
   Continue the milestone from <file>, following Notes/producer/milestones.md.
   ```
   Then answer with the same "Stall" line and stop.

## Limits
Look and report only: write no files, and change no threads, locks or tasks. Use no Editor, builds, git or sub agents.
