"""Finds notes that need someone's attention. Used by dash.py ("check" and the board's "Needs attention" list).

It only compares files and dates, so it finds notes that are probably outdated. Whether one is wrong takes a reader.
"""
import os, re, subprocess
from datetime import datetime

CODE = "nomads_v1/Source/"
FEATURE_GROUPS = ("Game features", "Art")  # the notes that describe code; rules and planning notes only mention it
LINK = re.compile(r"\]\(([^)\s]+)\)|`([^`\s]+)`")
ENDING = re.compile(r"\.(?:md|html|py|cmd)$|(?:^|/)Nomad\w*\.(?:cpp|h)$")  # Unreal's own files aren't in the project, so skip them
MARGIN = 120  # seconds: a note saved moments before the last code save still counts as current


def git(root, *args):
    # no-optional-locks: looking must never get in the way of someone committing at the same moment
    return subprocess.run(["git", "--no-optional-locks", "-C", root, "-c", "core.quotepath=off", *args], check=True, capture_output=True,
                          text=True, encoding="utf-8", creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).stdout.splitlines()


def last_changes(root):
    """When each note and code file last changed: its last commit, or its save time if it has uncommitted changes."""
    when, at = {}, 0
    for line in git(root, "log", "--format=%x01%ct", "--name-only", "--", CODE, "Notes", ".claude", ".agents", "CLAUDE.md"):
        if line.startswith("\x01"):
            at = int(line[1:])
        elif line:
            when.setdefault(line, at)
    for line in git(root, "status", "--porcelain", "-uall", "--", CODE, "Notes", ".claude", ".agents", "CLAUDE.md"):
        path = line[3:].split(" -> ")[-1].strip('"')
        if os.path.isfile(os.path.join(root, path)):
            when[path] = os.path.getmtime(os.path.join(root, path))
    return when


def missing_links(root, path, text, names):
    """Files the note points to that are nowhere in the project."""
    gone = set()
    for m in LINK.finditer(text):
        target = (m[1] or m[2]).split("#")[0].split("?")[0].replace("\\", "/")
        target = re.sub(r":\d+$", "", target).replace(".h/.cpp", ".h").replace(".cpp/.h", ".h")
        if not ENDING.search(target) or re.search(r"[<>*{}|…$%]|://|\.\.\.", target) or target.startswith((".", "/")) and "/" not in target[1:]:
            continue
        places = [target, os.path.join(root, target), os.path.join(root, os.path.dirname(path), target)]
        if not any(os.path.exists(p) for p in places) and os.path.basename(target).lower() not in names:
            gone.add(target)
    return sorted(gone)


def main_files(text, code):
    """The code files a note is about: named at least twice, or as often as any other. A single passing mention doesn't count."""
    count = {}
    for word in re.findall(r"\w+", text):
        for stem in {word, word[1:] if word[:1] in "AUFSE" else word} & code.keys():  # the class ANomadsUnit lives in the file NomadsUnit
            count[stem] = count.get(stem, 0) + 1
    return [s for s, n in count.items() if n >= min(2, max(count.values()))]


def run(root, data, art):
    """The list for the board: [{path, why, kind}]. A note may appear once per kind."""
    found = [{"path": p, "kind": "unsorted", "why": "Nobody has decided if this is living or transient"} for p in data.get("unsorted", [])]
    found += [{"path": d["path"], "kind": "reviewed", "why": f"You ticked this, but {d['by']} has not deleted it"} for d in data.get("reviewed", [])]
    when = last_changes(root)
    names = {os.path.basename(f).lower() for f in git(root, "ls-files", "--cached", "--others", "--exclude-standard") if os.path.isfile(os.path.join(root, f))}
    names |= {f.lower() for place in (art, os.path.join(root, "nomads_v1/Saved")) for _, _, files in os.walk(place) for f in files}
    code = {}
    for f in when:
        stem, ending = os.path.splitext(os.path.basename(f))
        if f.startswith(CODE) and stem.startswith("Nomad") and ending in (".h", ".cpp") and os.path.isfile(os.path.join(root, f)):
            code[stem] = max(code.get(stem, 0), when[f])
    for note in data.get("notes", []):
        path = note["path"]
        if not path.endswith(".md") or not os.path.isfile(os.path.join(root, path)):
            continue
        with open(os.path.join(root, path), encoding="utf-8", errors="replace") as f:
            text = f.read()
        gone = missing_links(root, path, text, names)
        if gone:
            found.append({"path": path, "kind": "links", "why": "Points to missing files: " + ", ".join(gone)})
        seen = when.get(path, 0)
        if note.get("checked"):
            seen = max(seen, datetime.fromisoformat(note["checked"].replace("Z", "+00:00")).timestamp())
        newer = sorted(s for s in main_files(text, code) if code[s] > seen + MARGIN) if note["group"] in FEATURE_GROUPS else []
        if newer:
            found.append({"path": path, "kind": "older", "why": "Older than the code it describes: " + ", ".join(newer)})
    return found
