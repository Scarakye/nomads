# Nomads

Personal Unreal Engine project. GitHub: `Scarakye/nomads`. Managed in Fork.

## Scope
- This is a personal Unreal Engine project. It has no relation to Kaiju Cleanup (a work project) or any Brightrock work.
- Disregard everything Unity-related: global instructions, skills, tools and memories that mention Unity or Kaiju do not apply here.
- Never use Brightrock accounts, emails, Jira, Slack or Drive for this project.

## Git
- Commits use the `Scarakye` identity (set automatically by `~/.gitconfig-nomads` via `includeIf`). Never override it.
- Pushes authenticate as `Scarakye`. If a push asks for a login, it must be Scarakye, not cordelia-chui.
- Binary assets (`.uasset`, `.umap`, art, audio) go through Git LFS — see `.gitattributes`.
- Never commit `Binaries/`, `Intermediate/`, `Saved/` or `DerivedDataCache/`.
- Commit or push only when I ask.
- Solo project: no pull requests. Merge branches straight into `main`.

## Environment
- Unreal Editor version: 5.9.0
- Language: C++
- Target platform: PC

## Unreal Editor rules
Starter rules — revise once I've tried working with Claude in Unreal.
- I don't write or edit code. Claude writes all code; I read it when Claude points me to it, so explain what it does and why.
- Reading anything is always fine, including logs in `Saved/Logs/`.
- Editing text files on disk (C++, `.ini`, Python) is fine. Say when a change needs an Editor restart or recompile.
- Ask before compiling (full build or Live Coding), regenerating project files, or opening/closing the Editor.
- Never edit, move, rename or delete `.uasset` / `.umap` files on disk. Those changes happen inside the Editor.

## Coding Rules
- Explain the plan in a few lines before a large change.
- Make the smallest change that fixes the problem.
- Follow existing project conventions.
- Reuse existing systems where appropriate.
- Do not introduce dependencies without approval.
- Preserve `UPROPERTY` fields and their values set in the Details panel or Blueprints (renaming or removing one loses that data).
- Avoid unnecessary architectural complexity.

## Verification
- Check for compilation errors
- Ask before running automation tests (Session Frontend) or Play In Editor (PIE) sessions.
- Describe gameplay tests requiring manual verification.
- Do not claim tests passed unless executed.

## Workflow
- Inspect relevant files before changing code.
- Explain potentially breaking changes.
- Make small, reviewable modifications.
- Preserve existing functionality.

## Notes
- Save plans and decisions as notes, and look there before starting new work.
- Notes live in `Notes/`. Read `Notes/unreal-mcp-lessons.md` before using the Unreal Editor tools.

## Design documents
- Live in `I:\My Drive\GD Projects\Nomads` (personal Google Drive, synced by Google Drive for desktop; personal account confirmed 2026-12-19). I add to it too.
- Access it only through the local folder, never through a Google Drive/Docs connector (those use the Brightrock account).
- Native Google Docs/Sheets sync as `.gdoc`/`.gsheet` shortcuts with no readable content. Write and read docs as `.md` (or `.docx`/`.pdf`).
- Anything written there syncs to the cloud: keep it to design content.

