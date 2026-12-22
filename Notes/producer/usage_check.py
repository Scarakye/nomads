"""Says whether Claude has hit a usage limit, and how much of its own limit Codex has used. Reads only the logs both tools write on this PC.

  python Notes/producer/usage_check.py

  CLAUDE: OK                          no limit is active
  CLAUDE: LIMIT until 00:30 UTC ...   Claude threads have stopped until then
  CODEX: 4% used ...                  of its fullest limit, as of its last turn

Claude's remaining percentage isn't in any log, so a limit shows only once a thread has run into it.
"""
import argparse, glob, json, os, time
from datetime import datetime, timezone

HOME = os.path.expanduser("~")
p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument("--claude", default=os.path.join(HOME, ".claude", "projects", "F--UnrealProjects-Nomads"), help="log folder (for tests)")
p.add_argument("--codex", default=os.path.join(HOME, ".codex", "sessions"), help="log folder (for tests)")
a = p.parse_args()
now = time.time()


def recent(folder, days):
    files = [f for f in glob.glob(os.path.join(folder, "**", "*.jsonl"), recursive=True) if now - os.path.getmtime(f) < days * 86400]
    return sorted(files, key=os.path.getmtime, reverse=True)


def rows(files, mark):
    for name in files:
        with open(name, encoding="utf-8", errors="replace") as f:
            for line in f:
                if mark in line:
                    try:
                        yield json.loads(line)
                    except ValueError:  # a line that is still being written
                        pass


def utc(stamp):
    return datetime.fromtimestamp(stamp, timezone.utc).strftime("%Y-%m-%d %H:%M UTC")


if not os.path.isdir(a.claude):
    print("CLAUDE: UNKNOWN, no log folder at " + a.claude)
else:
    ends = {}
    for row in rows(recent(a.claude, 8), '"isApiErrorMessage":true'):
        limit = row.get("quotaLimits") or {}
        if limit.get("status") == "rejected" and limit.get("resetsAt", 0) > now:
            ends[limit["resetsAt"]] = limit.get("rateLimitType", "limit")
    print(f"CLAUDE: LIMIT until {utc(max(ends))} ({ends[max(ends)]})" if ends else "CLAUDE: OK")

last = max(((r["timestamp"], r["payload"]["rate_limits"]) for r in rows(recent(a.codex, 8)[:10], '"rate_limits":{')
            if (r.get("payload") or {}).get("rate_limits")), key=lambda x: x[0], default=None)
windows = [w for w in (last[1].get("primary"), last[1].get("secondary")) if w and w.get("resets_at", 0) > now] if last else []
if windows:
    top = max(windows, key=lambda w: w["used_percent"])
    print(f"CODEX: {top['used_percent']:.0f}% used, resets {utc(top['resets_at'])} (read {last[0][:16].replace('T', ' ')} UTC)")
else:
    print("CODEX: UNKNOWN, no recent reading")
