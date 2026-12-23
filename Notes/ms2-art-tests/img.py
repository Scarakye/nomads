# PNG reader for the MS2 art analysers: Windows GDI+ + numpy, run with Blender's Python (the Editor's Python has no numpy):
#   "C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe" -B analyse_t8.py
# Same loader as Codex's nomads_v1/Saved/MS2Fog/measure.py. Pictures are float32 H x W x 3, RGB 0..255.
import ctypes as C, json, sys
import numpy as np

G = C.windll.gdiplus
_tok = C.c_size_t()
_par = (C.c_size_t * 4)(1, 0, 0, 0)
assert G.GdiplusStartup(C.byref(_tok), C.byref(_par), None) == 0


class _Locked(C.Structure):
    _fields_ = [("w", C.c_uint), ("h", C.c_uint), ("stride", C.c_int), ("format", C.c_int), ("addr", C.c_void_p), ("reserved", C.c_size_t)]


def image(path):
    handle = C.c_void_p()
    assert G.GdipLoadImageFromFile(str(path), C.byref(handle)) == 0, path
    try:
        r = _Locked()
        assert G.GdipBitmapLockBits(handle, None, 1, 0x26200A, C.byref(r)) == 0
        try:
            px = np.frombuffer(C.string_at(r.addr, r.stride * r.h), np.uint8).reshape(r.h, r.stride)
            return px[:, :4 * r.w].reshape(r.h, r.w, 4)[:, :, 2::-1].astype(np.float32)
        finally:
            G.GdipBitmapUnlockBits(handle, C.byref(r))
    finally:
        G.GdipDisposeImage(handle)


def lum(a):
    return 0.2126 * a[..., 0] + 0.7152 * a[..., 1] + 0.0722 * a[..., 2]


def sample(a, pts, rad=1):
    """Mean over a (2*rad+1)^2 box at each (x, y); None points (off screen) give nan."""
    h, w = a.shape[:2]
    out = []
    for p in pts:
        if p is None or not (rad <= p[0] < w - rad and rad <= p[1] < h - rad):
            out.append(np.full(a.shape[2:] or (), np.nan))
            continue
        out.append(a[p[1] - rad:p[1] + rad + 1, p[0] - rad:p[0] + rad + 1].mean(axis=(0, 1)))
    return np.array(out)


class Checks:
    def __init__(self):
        self.checks, self.numbers = {}, {}

    def ok(self, name, cond, detail=""):
        self.checks[name] = ("PASS" if cond else "FAIL") + (": " + str(detail) if detail != "" else "")

    def save(self, path):
        passed = sum(1 for v in self.checks.values() if v.startswith("PASS"))
        json.dump({"checks": self.checks, "numbers": self.numbers, "summary": "%d/%d picture checks passed" % (passed, len(self.checks))}, open(path, "w"), indent=1)
        print(passed, "/", len(self.checks), "picture checks passed ->", path)
