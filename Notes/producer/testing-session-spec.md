# Testing session spec (reusable)

User's words (2026-12-20): "Let's set up a Testing session in away mode to do playtesting after all other sessions are finished. It should validate their work, flag issues and report back to the other sessions to fix." Spec approved by the user.

1. **Start** (fresh, Sonnet, medium effort, auto mode, `use_worktree: false`) only once all feature sessions report done. It takes the Editor slot and holds it for the whole run.
2. **Inputs:** each session's away brief ("done when"), its feature note, and its own test log (e.g. `Notes/nomad-genetics.md` "Test log"). Turn them into ONE checklist, one line per expected behaviour.
3. **Tests:**
   a. One clean full build; errors or new warnings = issues.
   b. Re-run each feature's checks independently; never trust a self-report.
   c. Features together: all HUD side-panel sections + above-head text shown at once, no overlap, no errors in `Saved/Logs/`.
   d. Regressions: selection, move orders, wander/rest, gathering.
   Use the PIE Python method from `Notes/unreal-mcp-lessons.md` (await asyncio.sleep, readbacks, screenshots).
4. **Issues:** repro steps, expected vs actual, screenshot, owner (from board claims). Testing sends issues to the Producer, who forwards them to the owning session. Testing owns no game files and never fixes code. Retest after fixes, max 2 rounds; anything still broken goes to the user.
5. **Report:** `Notes/producer/test-report-<date>.md` (passed / failed / fixed / still open) plus a short "for you to feel" list for the user's own playtest (feel, pacing, readability).
6. Rules to include in its brief: "If unsure, pick the simpler option and note it." Stop at a working verdict, no extra polish.
