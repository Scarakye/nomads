"""Makes or refreshes the test copy of the project: a second folder in which agents only test (user's yes, 2026-12-23).

  python Notes/qa-harness/sync_test_copy.py

Run it from the real project after a good build, while nobody builds, holds the Editor or tests in the copy. It copies the
finished build, the assets, the code and the test scripts, and writes the copy's own path into its scripts, so that a test
started in the copy never writes into the real project. Git isn't involved: no .git folder, no LFS download.
Never edit anything in the copy: the next refresh overwrites it. Test results in its Saved folder stay.
"""
import os, re, subprocess, sys, time

SRC = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DST = SRC + "-test"
MARK = os.path.join(DST, "TEST-COPY.txt")  # only a folder with this file is ever cleared
# Not needed for testing. Listed for both folders: robocopy also deletes what is only in the copy, except in these.
SKIP = [".git", ".claude", ".agents", "Notes/agents", "nomads_v1/Intermediate", "nomads_v1/Saved", "nomads_v1/DerivedDataCache", "nomads_v1/Build"]
PATH = re.compile(rb"(UnrealProjects[\\/]+Nomads)(?![\w-])")


def stop(why):
    sys.exit("STOP: " + why)


def robocopy(src, dst, *more):
    r = subprocess.run(["robocopy", src, dst, "/MIR", "/R:2", "/W:2", "/NFL", "/NDL", "/NJH", "/NJS", "/NP", *more], capture_output=True, text=True, errors="replace")
    if r.returncode >= 8:  # below 8 = copied, or nothing to do
        stop(f"robocopy failed ({r.returncode}): {r.stdout.strip()[-600:]}")


if SRC.endswith("-test"):
    stop("this is the test copy. Run it from the real project.")
if os.path.isdir(DST) and os.listdir(DST) and not os.path.exists(MARK):
    stop(f"{DST} exists and wasn't made by this script.")
for root, name in ((SRC, "the real project"), (DST, "the test copy")):
    for lock in ("editor.lock", "build.lock"):
        if os.path.exists(os.path.join(root, "Notes/producer/locks", lock)):
            stop(f"{lock} is held in {name}.")
with open(os.path.join(SRC, "nomads_v1/Saved/Logs/build-latest.txt"), encoding="utf-8", errors="replace") as f:
    if "Result: Succeeded" not in f.read():
        stop("the last build didn't succeed.")

t = time.time()
os.makedirs(DST, exist_ok=True)
with open(MARK, "w", encoding="utf-8") as f:
    f.write("Test copy of the Nomads project, made by Notes/qa-harness/sync_test_copy.py.\nDon't work here: every refresh overwrites it.\n"
            f"Refreshed: {time.strftime('%Y-%m-%d %H:%M', time.gmtime())} UTC\n")
robocopy(SRC, DST, "/XD", *[os.path.normpath(os.path.join(r, d)) for d in SKIP for r in (SRC, DST)], "__pycache__",
         "/XF", "*.lock", "TEST-COPY.txt", "nomads_v1.exe", "nomads_v1.pdb", "nomads_v1.lib", "nomads_v1.exp", "*.patch_*")
robocopy(os.path.join(SRC, "nomads_v1", "Saved", "Config"), os.path.join(DST, "nomads_v1", "Saved", "Config"))  # Editor settings, same as in the real project

swapped = 0
for folder, _, names in os.walk(os.path.join(DST, "Notes")):
    for n in names:
        if n.endswith((".py", ".sh", ".ps1", ".json", ".cmd")):
            p = os.path.join(folder, n)
            with open(p, "rb") as f:
                old = f.read()
            new = PATH.sub(rb"\1-test", old)
            if new != old:
                with open(p, "wb") as f:
                    f.write(new)
                swapped += 1
os.makedirs(os.path.join(DST, "Notes/producer/locks"), exist_ok=True)
print(f"Test copy ready in {time.time() - t:.0f} s: {DST} · path changed in {swapped} files")
