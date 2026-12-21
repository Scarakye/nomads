"""Outline continuity review captures (Notes/art-outline-continuity-plan.md). For the Advisor's art review only.
Importing changes nothing; nothing is saved to the project (PNG files only, under Saved/NomadsLook/).

In the Editor, in a running Lvl_Gym PIE:
    import NomadsLook.outline_review as r
    result = await r.review()          # one frozen all-Dog unit, 4 yaw angles x 4 variants
Variants per angle (same camera, unit pose, exposure; eye adaptation off, Dog shadows off):
    A_off      outline off (ink-off reference)
    B_5cm      current implementation (MI_NomadInk, smoothed hull, 5 cm)
    C_bright   same hull, bright magenta ink (shows every hull stroke, including hidden-looking ones)
    H_hidden   the Dog's 7 parts hidden (used only to build the flat silhouette mask: A minus H)
Then, in plain Python (no Editor):  python -I -B outline_review.py mockup <folder>
    writes D_band_<r>px.png = A_off with a flat outside-only band (r px) around the Dog's ONE merged mask.
Everything the capture changes is restored in `finally`.
"""
import asyncio
from datetime import datetime
from pathlib import Path
import struct
import sys
import zlib

BAND_INK = (30, 38, 44)
BAND_RADII = (1, 2, 3, 4, 6)
YAWS = (0, 90, 180, 270)


async def review(arm=300.0, settle=1.2, widths=None):
    import unreal as ue
    import NomadsLook as look
    w = look._world()
    GS = ue.GameplayStatics
    pawn, _ = look._camera(w)
    unit = parts = None
    best = -1
    for u in GS.get_all_actors_of_class(w, ue.NomadsUnit):
        comps = [p for p in u.get_components_by_class(ue.SkeletalMeshComponent) if p.get_skeletal_mesh_asset()]
        dogs = sum("_Dog_" in p.get_skeletal_mesh_asset().get_name() for p in comps)
        if len(comps) == 7 and dogs > best:  # prefer all-Dog; otherwise the most Dog parts (Dog head first)
            best = dogs + (0.5 if any("Dog_Head" in p.get_skeletal_mesh_asset().get_name() for p in comps) else 0)
            unit, parts = u, comps
    if not unit:
        raise RuntimeError("No unit with 7 visible parts found")
    dest = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
    dest = dest / "NomadsLook" / ("outlinereview_" + datetime.now().strftime("%Y%m%d_%H%M%S"))
    dest.mkdir(parents=True)
    bright = ue.MaterialLibrary.create_dynamic_material_instance(w, ue.load_asset(look.INK.replace("M_NomadInk", "MI_NomadInk")))
    bright.set_vector_parameter_value("Ink", ue.LinearColor(1.0, 0.0, 1.0, 1))
    if widths:
        bright.set_scalar_parameter_value("Width", widths)
    old_yaw = unit.get_actor_rotation()
    old_arm = pawn.get_editor_property("min_arm_length")
    old_shadow = [p.get_editor_property("cast_shadow") for p in parts]
    normal = GS.get_global_time_dilation(w)
    cvar = lambda cmd: ue.SystemLibrary.execute_console_command(w, cmd)

    async def wait(s):
        await asyncio.sleep(s)
        if look._world() != w:
            raise RuntimeError("PIE session changed")

    async def shot(name):
        await wait(settle)
        target = dest / (name + ".png")
        cvar('Shot -NoSuffix filename="' + target.as_posix() + '"')
        last = -1
        for _ in range(100):
            await wait(.1)
            size = target.stat().st_size if target.exists() else 0
            if size and size == last:
                return
            last = size
        raise RuntimeError("No PNG at " + str(target))

    try:
        # Camera: close on the unit, steady. Normal time first so the zoom interpolation settles, then freeze.
        pawn.set_editor_property("min_arm_length", min(old_arm, arm))
        step, far = pawn.get_editor_property("zoom_step"), pawn.get_editor_property("max_arm_length")
        pawn.zoom(-far / step)
        pawn.zoom((far - arm) / step)
        for _ in range(3):
            loc = unit.get_actor_location()
            pawn.set_actor_location(ue.Vector(loc.x, loc.y, pawn.get_actor_location().z), False, True)
            await wait(1.5)
        cvar("ShowFlag.EyeAdaptation 0")
        for p in parts:
            p.set_cast_shadow(False)
        GS.set_global_time_dilation(w, look.FROZEN)
        for yaw in YAWS:
            unit.set_actor_rotation(ue.Rotator(roll=0, pitch=0, yaw=yaw), False)
            tag = "yaw%03d_" % yaw
            cvar("nomads.Outline 0")
            await shot(tag + "A_off")
            cvar("nomads.Outline 1")
            await shot(tag + "B_5cm")
            for p in parts:
                p.set_overlay_material(bright)
            await shot(tag + "C_bright")
            for p in parts:
                p.set_overlay_material(None)  # the rig re-assigns the shared instance next frame
            cvar("nomads.Outline 0")
            for p in parts:
                p.set_visibility(False)
            await shot(tag + "H_hidden")
            for p in parts:
                p.set_visibility(True)
        return dict(directory=str(dest), unit=unit.get_actor_label(), files=len(list(dest.glob("*.png"))))
    finally:
        if look._world() == w:
            GS.set_global_time_dilation(w, normal)
            cvar("ShowFlag.EyeAdaptation 1")
            for p, s in zip(parts, old_shadow):
                p.set_cast_shadow(s)
                p.set_visibility(True)
                p.set_overlay_material(None)
            unit.set_actor_rotation(old_yaw, False)
            pawn.set_editor_property("min_arm_length", old_arm)
            cvar("nomads.Outline 1")


# ---- offline mock-up (stdlib only) --------------------------------------------------------------

def read_png(path):
    data = Path(path).read_bytes()
    pos, idat, head = 8, [], None
    while pos + 8 <= len(data):
        size, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        pos += 12 + size
    w, h, depth, ctype = head[:4]
    bpp = {2: 3, 6: 4}[ctype]
    assert depth == 8 and not head[6]
    raw, stride = zlib.decompress(b"".join(idat)), w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        base = y * (stride + 1)
        kind, row = raw[base], bytearray(raw[base + 1:base + 1 + stride])
        for i in range(stride):
            a = row[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if kind == 1:
                row[i] = (row[i] + a) & 255
            elif kind == 2:
                row[i] = (row[i] + b) & 255
            elif kind == 3:
                row[i] = (row[i] + ((a + b) >> 1)) & 255
            elif kind == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(row)
        prev = row
    return w, h, bpp, rows


def write_png(path, w, h, bpp, rows):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xffffffff)
    raw = b"".join(b"\x00" + bytes(r) for r in rows)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2 if bpp == 3 else 6, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def mask_from(a_path, h_path, threshold=30):
    """Pixels that change when the Dog is hidden = the Dog's one merged visible silhouette."""
    w, h, bpp, ra = read_png(a_path)
    _, _, _, rh = read_png(h_path)
    mask = set()
    for y in range(h):
        a, b = ra[y], rh[y]
        for x in range(w):
            i = x * bpp
            if abs(a[i] - b[i]) + abs(a[i + 1] - b[i + 1]) + abs(a[i + 2] - b[i + 2]) > threshold:
                mask.add((x, y))
    return mask


def band(mask, radius):
    offsets = [(dx, dy) for dx in range(-radius, radius + 1) for dy in range(-radius, radius + 1)
               if dx * dx + dy * dy <= radius * radius + radius]
    out = set()
    for (x, y) in mask:
        for dx, dy in offsets:
            out.add((x + dx, y + dy))
    return out - mask


def mockup(folder):
    folder = Path(folder)
    for a_path in sorted(folder.glob("yaw*_A_off.png")):
        tag = a_path.name.split("_A_off")[0]
        mask = mask_from(a_path, folder / (tag + "_H_hidden.png"))
        w, h, bpp, rows = read_png(a_path)
        for r in BAND_RADII:
            out = [bytearray(row) for row in rows]
            for (x, y) in band(mask, r):
                if 0 <= x < w and 0 <= y < h:
                    out[y][x * bpp:x * bpp + 3] = bytes(BAND_INK)
            write_png(folder / ("%s_D_band_%dpx.png" % (tag, r)), w, h, bpp, out)
        print(tag, "mask pixels:", len(mask))


if __name__ == "__main__" and len(sys.argv) == 3 and sys.argv[1] == "mockup":
    mockup(sys.argv[2])


def jitter_report(folder, threshold=30):
    """Frame-to-frame pixel changes of a stationary scene. python -I -B outline_review.py jitter <folder>"""
    folder = Path(folder)
    names = sorted({p.name.rsplit("_", 1)[0] for p in folder.glob("*_0.png")})
    for name in names:
        frames = [read_png(p) for p in sorted(folder.glob(name + "_[0-9].png"))]
        counts = []
        for (w, h, bpp, a), (_, _, _, b) in zip(frames, frames[1:]):
            n = 0
            for y in range(h):
                ra, rb = a[y], b[y]
                for x in range(0, w * bpp, bpp):
                    if abs(ra[x] - rb[x]) + abs(ra[x + 1] - rb[x + 1]) + abs(ra[x + 2] - rb[x + 2]) > threshold:
                        n += 1
            counts.append(n)
        print(name, "changed pixels between consecutive frames:", counts)


if __name__ == "__main__" and len(sys.argv) == 3 and sys.argv[1] == "jitter":
    jitter_report(sys.argv[2])
