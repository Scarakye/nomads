"""Stages part of a diff: takes <from>'s text and puts in every hunk of <from>..<to> except those matching a regex.
Index only, never the files on disk. Hunks go in at their line in <from>, so skipping one can't shift the others
(git apply --unidiff-zero does shift them, silently). Files whose index differs from <from> are refused.
usage: stage_hunks.py <from> <to> <drop regex> <path>..."""
import re, subprocess, sys

old, new, drop = sys.argv[1:4]


def git(*a, inp=None):
    return subprocess.run(["git", *a], input=inp, capture_output=True, check=True).stdout


files = git("diff", "--name-only", "--diff-filter=M", old, new, "--", *sys.argv[4:]).decode().split("\n")
for path in filter(None, files):
    if git("rev-parse", f"{old}:{path}") != git("rev-parse", f":{path}"):
        sys.exit(f"REFUSED: the index of {path} is not {old}")
    lines = git("cat-file", "blob", f"{old}:{path}").split(b"\n")
    target = git("cat-file", "blob", f"{new}:{path}").split(b"\n")
    diff = git("diff", "-U0", old, new, "--", path)
    skipped = 0
    for m in reversed(list(re.finditer(rb"(?m)^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", diff))):
        a, an, b, bn = (int(x) if x else 1 for x in m.groups())
        start = a - 1 if an else a  # a pure insertion names the line it follows
        minus = lines[start:start + an]
        plus = target[b - 1:b - 1 + bn] if bn else []
        if re.search(drop.encode(), b"\n".join(minus + plus)):
            skipped += 1
            continue
        lines[start:start + an] = plus
    blob = git("hash-object", "-w", "--stdin", inp=b"\n".join(lines)).decode().strip()
    mode = git("ls-files", "-s", "--", path).split()[0].decode()
    git("update-index", "--cacheinfo", f"{mode},{blob},{path}")
    print(f"{path.split('/')[-1]}: staged, {skipped} hunks left out")
