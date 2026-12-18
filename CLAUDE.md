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

## Unreal Editor rules
Starter rules — revise once I've tried working with Claude in Unreal.
- I don't write or edit code. Claude writes all code; I read it when Claude points me to it, so explain what it does and why.
- Reading anything is always fine, including logs in `Saved/Logs/`.
- Editing text files on disk (C++, `.ini`, Python) is fine. Say when a change needs an Editor restart or recompile.
- Ask before compiling (full build or Live Coding), regenerating project files, or opening/closing the Editor.
- Never edit, move, rename or delete `.uasset` / `.umap` files on disk. Those changes happen inside the Editor.
