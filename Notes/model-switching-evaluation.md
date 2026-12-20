# Model switching — evaluation (2026-12-20)

## Recommendation
**Pick the model manually per session. Don't adopt the per-task "suggest a switch" prompt.**
The Producer already tiers models for the sessions it starts, so most of the savings are in place. The only gap is sessions *you* open, and for those a one-time choice in the model picker costs less effort than approving a switch every task.

opusplan: **not confirmed** for the desktop app. Worth one 2-minute test (steps below). If it works, use it as the default for sessions you open.

## Evidence
- **Tiering already happens.** The Producer skill (§5) sets models when it starts sessions. Producer, Genetic Traits, Status effects and Knowledge all ran on **Sonnet, medium effort**. Only the two sessions you opened yourself ran on **Opus** (environment setup, the first producer chat).
- **Task mix (git log + sessions, 12-18 to 12-20):** mostly heavy work: C++ RTS control, the unit state system, genetics, status effects, knowledge. The simple work (notes, board, CLAUDE.md, config) happens *inside* those sessions, not as separate tasks. Switching mid-session would cause many prompts and save little.
- **Usage:** the weekly limit reset on 2026-12-20 (0 % weekly, 1 % of the 5-hour limit). The tool reports account totals only, so **Nomads' share can't be told**.
- **opusplan:** documented for the CLI (`/model opusplan`, `--model`, or `"model": "opusplan"` in settings.json). The desktop docs don't say whether the picker offers it or whether the settings.json `model` key applies. Source: code.claude.com/docs/en/model-config.md and /desktop.md.
- **Friction:** each suggested switch is one approval prompt plus a decision. With ADHD that is a real cost, for maybe a few % saved per simple task.

## If you want to try opusplan (2 min)
1. Open a new Nomads session in the desktop app and look at the model picker. Is **opusplan** (or "Opus Plan Mode") listed? If yes, pick it. Done.
2. If not listed: add `"model": "opusplan"` to `C:\Users\corde\.claude\settings.json` (user-level, so it isn't committed). Open a new session.
3. Check: ask Claude to run `get_session` on "self". Outside plan mode it should say Sonnet. Enter plan mode and Opus should take over.
4. If it doesn't apply, remove the line and keep picking manually.

## Manual rule of thumb (no setup)
- New system, design, tricky bug → **Opus**
- C++ that follows an agreed plan → **Sonnet, medium**
- Notes, questions, board → **Sonnet, low** (or ask the Producer to start it)

## Not done / blocked
- No settings or memories changed; you decide.
- Didn't probe the picker with `set_session_model` (read-only check only), so opusplan in the desktop app is still unverified.
