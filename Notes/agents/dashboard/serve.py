"""Shows the agent board at http://localhost:8765. Started by "Open dashboard.cmd". It listens on this PC only.
The user's phone gets in through Tailscale, a private link between their own devices, which passes its requests on to this server.

It hands out project files to the browser, keeps the board's data fresh while the page is open, and saves ticks.
All changes to the data go through dash.py, so this file can keep running when dash.py changes.
"""
import ctypes, http.server, json, mimetypes, os, shutil, subprocess, sys, time, urllib.parse, webbrowser

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
ART = os.path.abspath("F:/3D Modelling/Projects/Nomads")
PORT = 8765
HOSTS = {f"localhost:{PORT}", f"127.0.0.1:{PORT}"}
OPEN = ("Notes/", ".claude/skills/", ".agents/skills/", "nomads_v1/Saved/", "CLAUDE.md")  # nothing else is served
LINKS = {b"file:///F:/3D%20Modelling/Projects/Nomads/": b"/art/", b"file:///F:/UnrealProjects/Nomads/": b"/"}


def dash(*args):
    subprocess.run([sys.executable, os.path.join(HERE, "dash.py"), *args], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))


phone = {"names": set(), "checked": -60.0}


def allowed(host):
    """This PC's own address, or the exact name Tailscale gave it (asked at most once a minute). Keeps other websites from reaching in under another name."""
    host = (host or "").lower()
    if host in HOSTS:
        return True
    if host not in phone["names"] and time.monotonic() - phone["checked"] >= 60:
        phone["checked"] = time.monotonic()
        try:
            exe = shutil.which("tailscale") or r"C:\Program Files\Tailscale\tailscale.exe"
            out = subprocess.run([exe, "status", "--json"], stdin=subprocess.DEVNULL, capture_output=True, timeout=10,
                                 creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).stdout
            name = json.loads(out)["Self"]["DNSName"].rstrip(".").lower()
            phone["names"] = {name, name.split(".")[0]} if name else set()
        except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError):
            phone["names"] = set()  # not installed or signed out: this PC only
    return host in phone["names"]


class Page(http.server.BaseHTTPRequestHandler):
    def answer(self, code, body=b"", kind="text/plain; charset=utf-8", **headers):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        for k, v in headers.items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if not allowed(self.headers.get("Host")):
            return self.answer(403)
        path = urllib.parse.unquote(self.path.split("?")[0]).lstrip("/")
        if not path:
            return self.answer(302, Location="/Notes/agents/dashboard/index.html")
        base, name = (ART, path[4:]) if path.startswith("art/") else (ROOT, path)
        file = os.path.abspath(os.path.join(base, name))
        inside = os.path.relpath(file, base).replace("\\", "/")
        if inside.startswith("..") or (base == ROOT and not inside.startswith(OPEN)) or not os.path.isfile(file):
            return self.answer(404, b"Not found: " + path.encode())
        if file == os.path.join(HERE, "data.js"):
            dash("sync")
        with open(file, "rb") as f:
            body = f.read()
        kind = "text/plain" if file.endswith(".md") else mimetypes.guess_type(file)[0] or "application/octet-stream"
        if file.endswith(".js"):
            kind = "text/javascript"
        if kind == "text/html":  # a page shown over http may not open file:// links, so point them back here
            for old, new in LINKS.items():
                body = body.replace(old, new)
        self.answer(200, body, kind + ("; charset=utf-8" if kind.startswith("text/") else ""))

    def do_POST(self):
        origin = self.headers.get("Origin") or ""
        if not allowed(self.headers.get("Host")) or not origin.startswith("http://") or not allowed(origin[7:]):
            return self.answer(403)
        if self.path != "/tick":
            return self.answer(404)
        try:
            tick = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))))
            path, on = str(tick["path"]), bool(tick["on"])
        except (ValueError, KeyError, TypeError):
            return self.answer(400)
        dash("tick", path, "on" if on else "off")
        self.answer(200)

    def log_message(self, *args):  # started without a window, so there is nowhere to print
        pass


class Server(http.server.ThreadingHTTPServer):
    allow_reuse_address = False  # on Windows, True would let a second copy share the port


def main():
    try:
        server = Server(("127.0.0.1", PORT), Page)
    except OSError:
        server = None  # already running: only open the page
    if "--quiet" not in sys.argv:
        webbrowser.open(f"http://localhost:{PORT}")
    if server:
        server.serve_forever()


try:
    main()
except Exception as problem:  # there is no window to print in, so say it in a message box
    ctypes.windll.user32.MessageBoxW(None, f"The agent board could not start.\n\n{type(problem).__name__}: {problem}", "Nomads agent board", 0x10)
