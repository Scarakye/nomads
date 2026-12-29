# Milestone watch

A small thread that a scheduled task wakes every 15 minutes during a milestone run. It finds out whether work has stopped. It runs on a
Codex model, because at a Claude usage limit every Claude thread stops, and this one has to notice. The Producer turns
the task on and off; ids are in `roster.md`. Each check starts without memory of the last one.

## Each check
1. In `F:/UnrealProjects/Nomads/Notes/milestones/`, open the file with the highest number (`M<n>-...md`) and read its line that starts with `Status:`.
   Read the line itself, don't search for an exact text: more words may follow `running`. If its first word isn't `running`, answer
   `No milestone running.` and stop.
2. Run `python Notes/producer/usage_check.py` in the project folder. If it says **`CLAUDE: LIMIT until <time>`**, Claude threads can't work, so do only this:
   - The milestone file's Timeline has no line `Claude limit until <that time>`: send the Codex Advisor (id in `Notes/agents/roster.md`) **one** message
     with `t3_thread_send`, `mode: auto`:
     ```
     from: Milestone watch · type: request · needs reply: no
     Claude limit until <time>. Take over the interrupted Claude targets of <milestone file>, following "When Claude runs out of usage" in Notes/producer/milestones.md.
     ```
     Then answer `Handover started` and stop.
   - The line is there, no Codex thread is running, and after that line either a target it names isn't handed back yet, or the Timeline has no `waiting tests done`: send the same message again and stop.
     Not when `usage_check.py` shows Codex at 90 % or more.
   - Otherwise answer `Handover running` and stop.
   **The limit is over** (`CLAUDE: OK`, and the Timeline has a line `Claude limit until ...` with no line `Claude is back` anywhere after it): the Producer's thread has stopped.
   - `t3_thread_list` shows a Producer thread that is newer than that limit line: a fresh one is starting. Answer `Producer is starting` and stop.
   - From the time at the start of the limit line until now is **an hour or more**: start a fresh Producer with `t3_thread_launch`: title `Producer | <milestone> run`, `modelSelection`
     `{"instanceId": "claudeAgent", "model": "claude-opus-5-6", "options": {"effort": "high"}}`, `clientRequestId` `producer-after-limit-<date and time of the limit line>`, message:
     ```
     /producer Refresh: you replace <the Producer's id in the roster>, which stopped at the Claude limit and can't settle itself: settle it. Next: continue the milestone from <file>, following "After the reset, a fresh Producer" in Notes/producer/milestones.md.
     ```
     Then answer `Fresh Producer started` and stop.
   - Less than an hour: send the old Producer the message of step 6, with `Stall: the Claude limit is over.`, then stop.
3. Call `t3_thread_list` with `settled: false`. Leave out yourself, the Agent Manager and the Dashboard Keeper.
4. Compare with the clock (`date -u`). It is a **stall** if any of these is true:
   - no thread is running, and the milestone file has a target that isn't `closed`
   - a thread failed, or waits for input or an approval
   - a thread has been running, but its `updatedAt` is more than 30 minutes old
   - `editor.lock` or `build.lock` is more than 60 minutes old, in `Notes/producer/locks/` or in the test copy, `F:/UnrealProjects/Nomads-test/Notes/producer/locks/`
   - **an idle lane:** the milestone file's "Lanes" table gives a lane a target that isn't `closed`, `testing` or waiting for something, its
     thread hasn't run for more than 30 minutes, and the Timeline doesn't explain why
5. No stall: answer `Working: <names of the running threads>` and stop.
6. Stall: send the Producer (id in `Notes/agents/roster.md`) **one** message with `t3_thread_send`, `mode: auto`:
   ```
   from: Milestone watch · type: request · needs reply: no
   Stall: <what you saw: thread, status, since when>.
   Continue the milestone from <file>, following Notes/producer/milestones.md.
   ```
   Then answer with the same "Stall" line and stop.

## Limits
Look and report only: write no files, and change no threads, locks or tasks. The one exception is starting the fresh Producer in step 2. Use no Editor, builds, git or sub agents.
