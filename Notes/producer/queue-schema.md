# queue.json schema (Sessions pane)

`Notes/producer/queue.json` feeds the **Sessions** side pane (Claude mod `session-queue`).
The pane gets status, provider, title, link and "needs input" **live from T3**. This file adds what T3 doesn't know:
order of operations, rough ETAs, Editor-slot queue, one-line task.
**Owner:** the Claude Producer. Update it with each report.

## Shape
```json
{
  "updated": "2026-12-21T23:58:00Z",
  "threads": {
    "<T3 threadId>": {
      "task": "one short line: what it does",
      "order": 1,
      "eta_minutes_estimate": 30,
      "eta_set_at": "2026-12-21T23:54:00Z",
      "slot_state": "holder",
      "note": "optional short line"
    }
  },
  "editorQueue": [
    { "threadId": "<T3 threadId>" },
    { "label": "session not started yet" }
  ]
}
```

## Fields
| Field | Required | Meaning |
|---|---|---|
| `updated` | yes | ISO UTC time of the last edit. Older than **30 min** → pane shows a stale warning. |
| `threads` | yes | Keyed by T3 `threadId` (exact, as `t3_thread_list` gives it). Unknown ids are ignored. |
| `task` | no | One line, ≤ ~50 chars. |
| `order` | no | Order of operations, 1 = first. Sorts Working and Queued. No order → listed last. |
| `eta_minutes_estimate` | no | Minutes of work left **when set**. Leave out for "no ETA". |
| `eta_set_at` | no | When the estimate was made. Default: `updated`. Set it per thread, so bumping `updated` doesn't reset every ETA. |
| `slot_state` | no | `holder`, `queued` or `none`. `holder` marks the Editor-slot holder in the queue list. |
| `note` | no | Short extra line (e.g. "waits on build"). |
| `editorQueue` | yes | Editor-slot order, holder first. Each item: `threadId` (title comes from T3) or `label` (for a session not yet started). Empty array = no queue. |

## How the pane uses it
- Sections come from live T3 status, not from this file: **Needs you** (waiting for input), **Working** (running/starting), **Queued / failed** (queued, failed, interrupted). Settled/completed threads are hidden.
- ETA shown = `eta_minutes_estimate` − minutes since `eta_set_at`, rounded: "a few min", "about 10 min", "about 1.5 h", "past estimate". Always labelled (est.).
- Thread missing from this file → still shown, just without task/ETA.
- Invalid JSON → pane shows "queue.json is not valid JSON" and keeps live data.

## Producer checklist (each report)
1. Set `updated` to now.
2. New thread → add its id with `task`, `order`, and an ETA if you have one (`eta_set_at` = now).
3. Finished thread → remove it (it disappears from the pane anyway once settled).
4. Reorder `editorQueue` when the slot changes hands.
