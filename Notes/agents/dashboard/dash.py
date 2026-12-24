"""Updates the agent dashboard's data (data.js, next to this file). The page only draws it.

  python Notes/agents/dashboard/dash.py start  <agent> "<task>" [--min 20]   begin a task (takes it off the queue if queued)
  python Notes/agents/dashboard/dash.py done   <agent>                       finish the current task
  python Notes/agents/dashboard/dash.py queue  <agent> "<task>" [--min 10] [--pos 1]
  python Notes/agents/dashboard/dash.py drop   <agent> "<task>"              remove a queued task
  python Notes/agents/dashboard/dash.py wait   <agent> "<what for>"          show as waiting ("" clears; start clears too)
  python Notes/agents/dashboard/dash.py size                                 how full your memory (context) is, and whether a refresh is due.
        Every command measures it, puts it on your card and says so when a refresh is due
  python Notes/agents/dashboard/dash.py items  <agent>=<n> [<agent>=<n> ...]   only for a Codex agent without a measured size (0 hides it)
  python Notes/agents/dashboard/dash.py add    <agent> "<name>" --model "<model>" --reports "<who>" [--group feature]
  python Notes/agents/dashboard/dash.py model  <agent> "<model>"             the model it runs on now, shown on its card
  python Notes/agents/dashboard/dash.py remove <agent>

Docs (paths from the project folder, e.g. Notes/biped.md):
  python Notes/agents/dashboard/dash.py deliver <agent> <path> "<title>" [--kind playtest|plan|other]
        transient doc for the user to review: goes on "Your Actions". Deliver again after a new version. A new playtest
        page replaces the old one. Once the user ticks it, your next command takes it off the board and names the file.
  python Notes/agents/dashboard/dash.py coming  <agent> "<title>" "<what it waits for>"
        something the user will get to review or choose, but can't yet: greyed out on "Your Actions". deliver with the same title
        replaces it; "" as the last value takes it off. Call something the user's step only once it is delivered.
  python Notes/agents/dashboard/dash.py note    <path> "<title>" --group "<group>"   living doc: goes on "Agent Notes"
  python Notes/agents/dashboard/dash.py unnote  <path>
  python Notes/agents/dashboard/dash.py delete  <path> [<path> ...]   the only way to delete a doc. Refuses, and deletes
        nothing, if any is listed as living, waits for the user's tick, is not saved in git, or is still mentioned
        somewhere (mentions among the docs being deleted together don't count). The Producer commits the deletion.
  python Notes/agents/dashboard/dash.py check   [<path> ...]   what needs attention: docs nobody sorted, reviewed docs not deleted
        yet, links to missing files, notes whose code changed since they were last checked. With paths: only those. Run it on your notes
        before your session closes; it must say "all clear".
  python Notes/agents/dashboard/dash.py checked <agent> <path>    you read the note against the code, and it is right now
        (after correcting it, too: saving a note doesn't clear it. Only after really reading it)
  python Notes/agents/dashboard/dash.py hold    <path> "<until what>"   not sorted yet on purpose, e.g. "batch 3 closes"
  python Notes/agents/dashboard/dash.py reserve "<why>"     Editor kept for the user while no agent holds it ("" clears)

Something a command can't fix? Message the Dashboard Keeper: Notes/agents/dashboard-keeper.md says how.

The Editor flag comes from Notes/producer/locks/editor.lock. The Milestone section comes from the newest Notes/milestones/M<n>-*.md: its
"Status:" line, its target headings (`### T1 · <name> · Must | <state>`) and the last line of its Timeline. sync and tick are for the page's server (serve.py).

Leave out --min when there is no basis for an estimate: the page then says "no estimate".
"""
import argparse, glob, json, os, re, subprocess, sys, tempfile, time
from datetime import datetime, timezone

sys.dont_write_bytecode = True  # no __pycache__ folder in the notes
import notecheck

HERE = os.path.dirname(os.path.abspath(__file__))
DATA, LOCK = os.path.join(HERE, "data.js"), os.path.join(HERE, "data.lock")
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
ART = "F:/3D Modelling/Projects/Nomads/"  # art studies live outside the project folder
CLAUDE_LOGS = os.path.join(os.path.expanduser("~"), ".claude", "projects", "F--UnrealProjects-Nomads")
CODEX_LOGS = os.path.join(os.path.expanduser("~"), ".codex", "sessions")
CODEX_LIMIT = 160_000  # Codex shortens its own memory at about 240k, Claude at about 370k
HEAD, TAIL = "window.dashData(", ");\n"
STAMP = os.path.join(tempfile.gettempdir(), "nomads-notecheck.stamp")  # when the last full check ran


def now():
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def lock():
    """One writer at a time, so two agents updating together cannot lose each other's change."""
    for _ in range(50):
        try:
            os.close(os.open(LOCK, os.O_CREAT | os.O_EXCL))
            return
        except (FileExistsError, PermissionError):
            try:
                if time.time() - os.path.getmtime(LOCK) > 30:  # left behind by a crash
                    os.remove(LOCK)
            except OSError:
                pass
            time.sleep(0.1)
    sys.exit("dashboard data is locked, try again")


def load():
    if not os.path.exists(DATA):
        return {"itemLimit": 150, "tokenLimit": 250000, "agents": []}
    with open(DATA, encoding="utf-8") as f:
        return json.loads(f.read().strip()[len(HEAD):-len(TAIL.strip())])


def full(path):
    return path if path.startswith(ART) else os.path.join(ROOT, path)


def clean(path):
    path = path.replace("\\", "/")
    root = ROOT.replace("\\", "/") + "/"
    if path.lower().startswith(root.lower()):
        path = path[len(root):]
    if ".." in path or not os.path.isfile(full(path)):
        sys.exit(f"no such file: {path}")
    return path


def editor(data):
    """Who holds the Editor, from the lock file. Threads are matched to agents through the roster."""
    try:
        with open(os.path.join(ROOT, "Notes/producer/locks/editor.lock"), encoding="utf-8-sig") as f:
            text = f.read()
    except OSError:
        return None
    try:
        held = json.loads(text)
    except ValueError:
        held = {}
    words = [v for v in held.values() if isinstance(v, str)]
    try:
        with open(os.path.join(ROOT, "Notes/agents/roster.md"), encoding="utf-8") as f:
            rows = [line for line in f if line.startswith("|")]
    except OSError:
        rows = []
    roles = [row.split("|")[1].strip() for row in rows for w in words if w.startswith("mcp:") and w in row]
    agent = next((a for a in data["agents"] for w in words + roles if w.lower().startswith((a["name"].lower(), a["id"]))), None)
    plain = [held.get(k) for k in ("name", "holder") if held.get(k) and ":" not in held[k]]
    return {"agent": agent and agent["id"], "name": agent["name"] if agent else (plain or ["Unnamed holder"])[0],
            "purpose": held.get("purpose", ""), "since": held.get("since")}


def log_file(session):
    """The log of a Claude session, or of a Codex one ("codex:<id>")."""
    if session.startswith("codex:"):
        return next(iter(glob.glob(os.path.join(CODEX_LOGS, "*", "*", "*", f"*{session[6:]}.jsonl"))), "")
    return os.path.join(CLAUDE_LOGS, session + ".jsonl")


def context(session):
    """Tokens an agent re-reads each turn: what its last answer took in, from its own log. None if unknown."""
    try:
        with open(log_file(session), "rb") as f:
            size = f.seek(0, os.SEEK_END)
            for tail in (400_000, size):  # the end is nearly always enough; a huge last line needs the whole file
                f.seek(max(0, size - tail))
                for line in reversed(f.read().split(b"\n")):
                    if b'"usage"' not in line and b'"last_token_usage"' not in line:
                        continue
                    try:
                        row = json.loads(line)
                    except ValueError:  # cut off at the start, or still being written
                        continue
                    if session.startswith("codex:"):
                        info = (row.get("payload") or {}).get("info") or {}
                        if n := (info.get("last_token_usage") or {}).get("input_tokens"):
                            return n
                        continue
                    said = row.get("message")
                    if not isinstance(said, dict) or row.get("isSidechain") or said.get("model") == "<synthetic>" or not said.get("usage"):
                        continue
                    return sum(said["usage"].get(k) or 0 for k in ("input_tokens", "cache_read_input_tokens", "cache_creation_input_tokens"))
    except OSError:
        pass
    return None


def measure(data):
    """Updates every agent's context size. An agent's log is learned when it runs this script itself: its thread id is
    looked up in the roster, so nobody types a size. Returns the agent running this, if it is on the board."""
    thread, session, me = os.environ.get("T3CODE_THREAD_ID"), os.environ.get("CLAUDE_CODE_SESSION_ID"), None
    if not session and (codex := os.environ.get("CODEX_THREAD_ID")):
        session = "codex:" + codex
        try:
            with open(log_file(session), encoding="utf-8", errors="replace") as f:
                if '"subagent"' in f.readline():  # a helper carries its parent's thread id, but has its own memory
                    session = None
        except OSError:
            session = None
    if thread and session:
        try:
            with open(os.path.join(ROOT, "Notes/agents/roster.md"), encoding="utf-8") as f:
                role = next((line.split("|")[1].strip().lower() for line in f if line.startswith("|") and "`" + thread + "`" in line), "")
        except OSError:
            role = ""
        me = next((a for a in data["agents"] if role and role.startswith((a["name"].lower(), a["id"]))), None)
        if me:
            me["log"] = session
            me.pop("limit", None)
            if session.startswith("codex:"):
                me["limit"] = CODEX_LIMIT
    for a in data["agents"]:
        if a.get("log") and (n := context(a["log"])):
            a["tokens"] = n
            a.pop("items", None)
    return me


def milestone():
    """Progress of the newest milestone, read from its file, so nobody has to report it twice."""
    folder = os.path.join(ROOT, "Notes", "milestones")
    files = [(int(m[1]), f) for f in (os.listdir(folder) if os.path.isdir(folder) else []) if (m := re.match(r"M(\d+)-.*\.md$", f))]
    if not files:
        return None
    number, name = max(files)
    try:
        with open(os.path.join(folder, name), encoding="utf-8-sig") as f:
            text = f.read()
        changed = datetime.fromtimestamp(os.path.getmtime(os.path.join(folder, name)), timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    except OSError:
        return None
    status, targets = re.search(r"^Status:\W*(\w+)", text, re.M), []
    for id, rest in re.findall(r"^### (T\d+) · (.+)$", text, re.M):
        title, _, state = rest.rpartition(" | ") if " | " in rest else (rest, "", "open")
        title, _, level = title.rpartition(" · ") if re.search(r" · (Must|Stretch)\s*$", title) else (title, "", "")
        word = (re.match(r"\W*(\w+)", state) or [0, "open"])[1].lower()
        if word == "closed" and "parked" in state.lower():
            word = "parked"
        targets.append({"id": id, "title": title.strip(), "must": level.strip() == "Must", "state": word})
    lines = re.findall(r"^- (.+(?:\n  .+)*)", text.partition("\n## Timeline")[2].partition("\n## ")[0], re.M)
    last = re.sub(r"[`*]|\s*\n\s*", lambda m: " " if "\n" in m[0] else "", lines[-1]) if lines else ""
    return {"name": f"MS{number}", "path": "Notes/milestones/" + name, "status": status[1].lower() if status else "", "changed": changed,
            "targets": targets, "last": last if len(last) <= 180 else last[:180].rsplit(" ", 1)[0] + " …"}


def closed(title, targets):
    """True when every target a task names ("T19 to T21", "T1, T7") is closed in the milestone file."""
    ids = set()
    for a, b in re.findall(r"\bT(\d+)(?:\s*(?:to|-|–)\s*T(\d+))?", title):
        ids |= {f"T{n}" for n in range(int(a), int(b or a) + 1)}
    return bool(ids) and all(targets.get(i) in ("closed", "parked") for i in ids)


def from_sources(data):
    """What the milestone file and the roster already say, so that no agent has to type it here as well."""
    m = data.get("milestone") or {}
    targets = {t["id"]: t["state"] for t in m.get("targets", [])}
    if m.get("status") in ("running", "review"):  # before that, a queue may be for the next milestone, which uses the same numbers
        for a in data["agents"]:
            a["queue"] = [t for t in a.get("queue", []) if not closed(t["title"], targets)]
    watch = next((a for a in data["agents"] if a["id"] == "milestone-watch"), None)
    if watch:
        try:
            with open(os.path.join(ROOT, "Notes/agents/roster.md"), encoding="utf-8") as f:
                on = re.search(r"^\|[^|]*stall check[^|]*\|.*\|\s*On\b", f.read(), re.M | re.I)
        except OSError:
            return
        watch.pop("waiting", None)
        if not on:
            watch["waiting"] = "a milestone run (off now)"


def refresh(data, quick=False):
    """The parts of the board that come from files rather than from commands. quick: the open page asks every 10 s, and
    checking every note that often would be wasteful, so it checks at most once a minute."""
    data["editor"] = editor(data)
    data["milestone"] = milestone()
    from_sources(data)
    for key in ("notes", "actions"):
        data[key] = [d for d in data.get(key, []) if os.path.isfile(full(d["path"]))]
    listed = {d["path"] for d in data["notes"] + data["actions"]}
    for key in ("reviewed", "held"):  # gone once the file is deleted or listed again
        data[key] = [d for d in data.get(key, []) if d["path"] not in listed and os.path.isfile(full(d["path"]))]
    listed |= {d["path"] for d in data["reviewed"] + data["held"]}
    found = []
    for folder, dirs, files in os.walk(os.path.join(ROOT, "Notes")):
        dirs[:] = [d for d in dirs if d != "dashboard"]
        found += [os.path.relpath(os.path.join(folder, f), ROOT).replace("\\", "/") for f in files if f.endswith((".md", ".html"))]
    data["unsorted"] = sorted(f for f in found if f not in listed)
    if quick and os.path.exists(STAMP) and time.time() - os.path.getmtime(STAMP) < 60:
        return None
    try:
        data["attention"] = notecheck.run(ROOT, data, ART)
    except (OSError, ValueError, subprocess.SubprocessError) as problem:  # never stop an agent updating its task over this
        return str(problem)
    with open(STAMP, "w"):
        pass


def save(data):
    data["updated"] = now()
    tmp = DATA + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write(HEAD + json.dumps(data, indent=1, ensure_ascii=False) + TAIL)
    for attempt in range(20):  # Windows refuses the swap while a browser is reading the file
        try:
            return os.replace(tmp, DATA)
        except PermissionError:
            time.sleep(0.1)
    sys.exit("could not replace data.js")


def collect(data, agent_id):
    """Takes ticked docs off the board and tells their agent, who decides whether the file can go."""
    for d in [d for d in data.get("actions", []) if d.get("ticked") and agent_id in (d["by"], "agent-manager")]:
        data["actions"].remove(d)
        data["reviewed"] = data.get("reviewed", []) + [{"path": d["path"], "by": d["by"], "at": now()}]
        print(f"reviewed by the user, off the board: {d['path']} (from {d['by']}). Delete the file if nothing needs it any more.")


def git(*args):
    out = subprocess.run(["git", "-C", ROOT, "-c", "core.quotepath=off", *args], capture_output=True, text=True, encoding="utf-8")
    if out.returncode > 1 or (out.returncode and args[0] != "grep"):  # grep answers 1 for "no match"
        sys.exit("git check failed, nothing deleted: " + out.stderr.strip())
    return out.stdout.splitlines()


def blockers(data, path, going):
    """Every reason this doc may not be deleted."""
    why = []
    if not path.startswith("Notes/") or not path.endswith((".md", ".html")) or path.startswith("Notes/agents/dashboard/"):
        return ["only .md and .html docs in Notes/ can be deleted this way"]
    if any(n["path"] == path for n in data.get("notes", [])):
        why.append("listed as a living note")
    if any(d["path"] == path and not d.get("ticked") for d in data.get("actions", [])):
        why.append("the user has not ticked it yet")
    if not git("ls-files", "--", path):
        why.append("never committed to git")
    elif git("status", "--porcelain", "--", path):
        why.append("has changes that are not committed")
    name = os.path.basename(path)
    stem = name.rsplit(".", 1)[0]
    word = re.escape(name)
    if "-" in stem:  # also catch mentions without the ending; a one-word name like "portrait" only counts with it
        word = rf"(?:{word}|{re.escape(stem)}(?!\.(?:md|html)))"
    found = git("grep", "--untracked", "-l", "-I", "-P", rf"(?<![\w-]){word}(?![\w-])", "--", ".", ":!Notes/agents/dashboard/data.js")
    found = [f for f in found if f not in going]
    if found:
        why.append("still mentioned in " + ", ".join(found))
    return why


def finish(agent):
    task = agent.pop("current", None)
    if task:
        task["end"] = now()
        agent.setdefault("done", []).append(task)
        agent["done"] = agent["done"][-60:]
    return task


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("cmd", choices=["start", "done", "queue", "drop", "wait", "size", "items", "add", "model", "remove",
                                   "deliver", "coming", "note", "unnote", "reserve", "sync", "tick", "delete", "check", "checked", "hold"])
    p.add_argument("args", nargs="*")
    p.add_argument("--min", type=int)
    p.add_argument("--pos", type=int)
    p.add_argument("--model", default="")
    p.add_argument("--reports", default="")
    p.add_argument("--group", default="standing", help="add: standing or feature. note: heading to list it under")
    p.add_argument("--kind", choices=["playtest", "plan", "other"], default="other")
    a = p.parse_args()
    need = {"sync": 0, "size": 0, "check": 0, "done": 1, "delete": 1, "remove": 1, "unnote": 1, "reserve": 1, "deliver": 3, "coming": 3}.get(a.cmd, 2)
    if a.cmd not in ("items", "delete", "check") and len(a.args) != need or not a.args and need:
        p.error(f"{a.cmd} needs {need} value(s), with quotes round any text. See --help")

    lock()
    try:
        data = load()
        before = json.dumps(data)
        by_id = {x["id"]: x for x in data["agents"]}

        def find(key):
            if key not in by_id:
                sys.exit(f"unknown agent '{key}'. Known: {', '.join(by_id)}. A new agent needs 'add' first.")
            return by_id[key]

        if a.cmd == "items":
            for pair in a.args:
                key, n = pair.split("=")
                find(key)["items"] = int(n)
                if not int(n):  # 0: no count on the card
                    del find(key)["items"]
            data["itemsAt"] = now()
        elif a.cmd == "add":
            if a.args[0] in by_id:
                sys.exit("agent already exists")
            data["agents"].append({"id": a.args[0], "name": a.args[1], "group": a.group, "model": a.model,
                                   "reports": a.reports, "queue": [], "done": []})
        elif a.cmd == "model":
            find(a.args[0])["model"] = a.args[1]
        elif a.cmd == "note":
            if a.group == "standing":
                sys.exit("note needs --group, e.g. " + ", ".join(sorted({n["group"] for n in data.get("notes", [])})))
            path = clean(a.args[0])
            old = next((n for n in data.get("notes", []) if n["path"] == path), {"checked": now(), "seen": notecheck.fingerprint(ROOT, path)})
            data["notes"] = [n for n in data.get("notes", []) if n["path"] != path] + [{**old, "path": path, "title": a.args[1], "group": a.group}]
        elif a.cmd == "unnote":
            data["notes"] = [n for n in data.get("notes", []) if n["path"] != a.args[0]]
        elif a.cmd == "delete":
            paths = [clean(x) for x in a.args]
            stops = [f"{x}: " + "; ".join(why) for x in paths if (why := blockers(data, x, paths))]
            if stops:
                sys.exit("Nothing deleted.\n" + "\n".join(stops))
            for x in paths:
                os.remove(full(x))
                print("deleted " + x)
        elif a.cmd == "checked":
            find(a.args[0])
            path = clean(a.args[1])
            note = next((n for n in data.get("notes", []) if n["path"] == path), None)
            if not note:
                sys.exit("not a listed living note: " + path)
            note.update(checked=now(), checkedBy=a.args[0], seen=notecheck.fingerprint(ROOT, path))
        elif a.cmd == "hold":
            path = clean(a.args[0])
            if any(d["path"] == path for d in data.get("notes", []) + data.get("actions", [])):
                sys.exit("already on the board as a living note or for the user's review: " + path)
            data["held"] = [d for d in data.get("held", []) if d["path"] != path] + [{"path": path, "until": a.args[1]}]
            data["reviewed"] = [d for d in data.get("reviewed", []) if d["path"] != path]  # kept on purpose, so not waiting for deletion
        elif a.cmd == "reserve":
            data["reserved"] = a.args[0]
        elif a.cmd == "tick":  # tick <path> on|off
            for d in data.get("actions", []):
                if d["path"] == a.args[0]:
                    d["ticked"] = a.args[1] == "on"
        elif a.cmd == "deliver":
            find(a.args[0])
            path = clean(a.args[1])
            data["actions"] = [d for d in data.get("actions", []) if d["path"] != path and not (a.kind == d["kind"] == "playtest")]
            data["actions"].append({"path": path, "title": a.args[2], "kind": a.kind, "by": a.args[0], "at": now()})
            data["coming"] = [c for c in data.get("coming", []) if c["title"] != a.args[2]]
            for c in data["coming"]:
                if c["by"] == a.args[0]:
                    print(f'still shown as coming: "{c["title"]}". If this was it: coming {c["by"]} "{c["title"]}" ""')
        elif a.cmd == "coming":
            find(a.args[0])
            data["coming"] = [c for c in data.get("coming", []) if c["title"] != a.args[1]]
            if a.args[2]:
                data["coming"].append({"title": a.args[1], "waits": a.args[2], "by": a.args[0], "at": now()})
        elif a.cmd not in ("sync", "size", "check"):
            agent = find(a.args[0])
            text = a.args[1] if len(a.args) > 1 else ""
            queue = agent.setdefault("queue", [])
            if a.cmd == "start":
                finish(agent)
                agent.pop("waiting", None)
                queued = next((t for t in queue if t["title"] == text), None)
                if queued:
                    queue.remove(queued)
                minutes = a.min if a.min is not None else (queued or {}).get("min")
                agent["current"] = {"title": text, "start": now(), "min": minutes}
            elif a.cmd == "done":
                if not finish(agent):
                    sys.exit("no current task")
            elif a.cmd == "queue":
                at = len(queue) if a.pos is None else max(0, a.pos - 1)
                queue.insert(at, {"title": text, "min": a.min})
            elif a.cmd == "drop":
                if not any(t["title"] == text for t in queue):
                    sys.exit("no queued task with that title")
                agent["queue"] = [t for t in queue if t["title"] != text]
            elif a.cmd == "wait":
                agent["waiting"] = text
                if not text:
                    del agent["waiting"]
            elif a.cmd == "remove":
                data["agents"].remove(agent)
        if a.cmd in ("start", "done", "queue", "wait", "deliver"):
            collect(data, a.args[0])
        me = measure(data)
        failed = refresh(data, quick=a.cmd in ("sync", "size"))
        if json.dumps(data) != before:
            save(data)
        if a.cmd == "check":
            if failed:
                sys.exit("the check could not run: " + failed)
            only = [clean(x) for x in a.args]
            found = [x for x in data["attention"] if not only or x["path"] in only]
            for x in found:
                print(f"{x['path']}: {x['why']}")
            if found:
                sys.exit(f"{len(found)} to fix")
            print("all clear")
        elif a.cmd != "sync":
            full_now, limit = (me or {}).get("tokens", 0), (me or {}).get("limit", data["tokenLimit"])
            if a.cmd == "size" and not full_now:
                sys.exit("unknown: only agents with a row in the roster are measured, and a helper is not")
            print(("ok" if a.cmd != "size" else f"context {full_now // 1000}k of {limit // 1000}k") +
                  (f". REFRESH DUE (context {full_now // 1000}k, limit {limit // 1000}k): do it at your next quiet moment, as your skill says" if full_now >= limit else ""))
    finally:
        os.remove(LOCK)


main()
