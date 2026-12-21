"""Explicit PIE controls for the gym. Importing this module changes nothing."""
import asyncio
from datetime import datetime
from pathlib import Path
import re
import struct
import zlib
import unreal as ue

INK = "/Game/Nomads/LookDev/M_NomadInk"
ZOOM = {"close": 1100, "standard": 2500, "far": 4600}
# Linear RGB. Match only known gym scenery, never resources, markers or units.
PALETTE = {
    "Ground": (.30, .45, .22), "Grass": (.19, .37, .12),
    "Tier": (.39, .51, .25), "Ramp": (.46, .39, .23),
    "Pit_Floor": (.26, .21, .15), "Pit_Ramp": (.40, .31, .20),
    "Water_Surface": (.12, .39, .44), "Water_Floor": (.12, .23, .25),
    "Canyon": (.40, .36, .30), "Wall": (.42, .39, .33),
    "TallWall": (.37, .34, .31), "Pillar": (.46, .43, .37),
    "Overhang": (.39, .37, .32), "UTrap": (.42, .39, .33),
}
# A real pause skips PlayerCameraManager::UpdateCamera (LevelTick), so camera grading
# set while paused never reaches the screen. Near-zero time dilation keeps it ticking.
FROZEN = 0.0001
GS = ue.GameplayStatics


def _world():
    w = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world()
    if not w or not re.search(r"/UEDPIE_\d+_Lvl_Gym\.", w.get_path_name()):
        raise RuntimeError("Requires a running in-editor Lvl_Gym PIE session")
    return w


def _camera(w):
    pawn = GS.get_player_pawn(w, 0)
    if not pawn or not hasattr(pawn, "zoom"):
        raise RuntimeError("No local Nomads camera pawn")
    cam = pawn.get_component_by_class(ue.CameraComponent)
    if not cam:
        raise RuntimeError("Camera component unavailable")
    return pawn, cam


def zoom(preset="standard"):
    pawn, _ = _camera(_world())
    # Zoom operates on a private interpolated target. Clamp to far first.
    step = pawn.get_editor_property("zoom_step")
    far = pawn.get_editor_property("max_arm_length")
    near = pawn.get_editor_property("min_arm_length")
    distance = ZOOM[preset]
    if step <= 0 or not near <= distance <= far:
        raise ValueError("Check camera zoom bounds and step")
    pawn.zoom(-far / step)
    pawn.zoom((far - distance) / step)
    return distance


def _post(cam, **values):
    settings = cam.get_editor_property("post_process_settings")
    for key, value in values.items():
        settings.set_editor_property("override_" + key, True)
        settings.set_editor_property(key, value)
    cam.set_editor_property("post_process_settings", settings)
    cam.set_post_process_blend_weight(1.0)


def grey(enabled=True):
    _, cam = _camera(_world())
    _post(cam, color_saturation=ue.Vector4(1, 1, 1, 0 if enabled else 1.04))
    return enabled


def _terrain(w):
    parent = ue.load_asset("/Engine/BasicShapes/BasicShapeMaterial")
    if not parent:
        raise RuntimeError("Missing BasicShapeMaterial")
    instances, counts = {}, {}
    for actor in GS.get_all_actors_of_class(w, ue.StaticMeshActor):
        label = actor.get_actor_label()
        kind = next((k for k in PALETTE if label.startswith("GYM_" + k)), None)
        if not kind or "POI" in label:
            continue
        mesh = actor.get_component_by_class(ue.StaticMeshComponent)
        if not mesh:
            continue
        if kind not in instances:
            mid = ue.MaterialLibrary.create_dynamic_material_instance(w, parent)
            mid.set_vector_parameter_value("Color", ue.LinearColor(*PALETTE[kind], 1))
            instances[kind] = mid
        for slot in range(mesh.get_num_materials()):
            mesh.set_material(slot, instances[kind])
        counts[kind] = counts.get(kind, 0) + 1
    return counts


def _lighting(w, sun, fill, softness):
    counts = {}
    for cls, component, strength, rgb in (
        (ue.DirectionalLight, ue.DirectionalLightComponent, sun, (1, .86, .68)),
        (ue.SkyLight, ue.SkyLightComponent, fill, (.72, .85, 1)),
    ):
        actors = GS.get_all_actors_of_class(w, cls)
        counts[cls.__name__] = len(actors)
        for actor in actors:
            light = actor.get_component_by_class(component)
            light.set_mobility(ue.ComponentMobility.MOVABLE)
            light.set_light_color(ue.LinearColor(*rgb, 1))
            light.set_intensity(strength)
            if cls == ue.DirectionalLight:
                light.set_light_source_angle(softness)
            else:
                light.recapture_sky()  # a static sky has no live capture once movable
    return counts


def outline(width=2.5, rgb=(.032, .043, .052)):
    """Overlay the existing animated sections. Width is in cm, zero disables."""
    w = _world()
    if not 0 <= width <= 10:
        raise ValueError("Use 0 to 10 cm")
    parent = ue.load_asset(INK) if width else None
    if width and not parent:
        raise RuntimeError("Run the separate outline setup outside PIE first")
    mid = None
    if parent:
        mid = ue.MaterialLibrary.create_dynamic_material_instance(w, parent)
        mid.set_scalar_parameter_value("Width", width)
        mid.set_vector_parameter_value("Ink", ue.LinearColor(*rgb, 1))
    count = 0
    for unit in GS.get_all_actors_of_class(w, ue.NomadsUnit):
        for part in unit.get_components_by_class(ue.SkeletalMeshComponent):
            old = part.get_overlay_material()
            if old and old.get_base_material().get_path_name() != INK + ".M_NomadInk":
                continue
            if part.get_skeletal_mesh_asset():
                part.set_overlay_material(mid)
                count += 1
    return count


def apply(sun=4.0, fill=1.2, softness=3.0, exposure=0.0, width=None):
    w = _world()
    _, cam = _camera(w)
    _post(cam, auto_exposure_bias=exposure, color_contrast=ue.Vector4(1, 1, 1, .96),
          color_saturation=ue.Vector4(1, 1, 1, 1.04),
          color_gain=ue.Vector4(1.025, 1, .98, 1))
    return dict(lights=_lighting(w, sun, fill, softness), terrain=_terrain(w),
                outlines=outline(width) if width is not None else "unchanged")


def _colour_fraction(path, step=7, tol=20):
    """Share of sampled pixels whose R/G/B spread exceeds tol. None if unreadable. Stdlib only."""
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    pos, idat, head = 8, [], None
    while pos + 8 <= len(data):
        size, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        pos += 12 + size
    if not head:
        return None
    w, h, depth, ctype, _, _, interlace = head
    bpp = {2: 3, 6: 4}.get(ctype)
    if depth != 8 or interlace or not bpp:
        return None
    raw, stride = zlib.decompress(b"".join(idat)), w * bpp
    prev, hit, total = bytearray(stride), 0, 0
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
        prev = row
        if y % step == 0:
            for x in range(0, w, step):
                r, g, b = row[x * bpp:x * bpp + 3]
                total += 1
                hit += max(r, g, b) - min(r, g, b) > tol
    return hit / total if total else None


def _grey_check(path, limit=0.02):
    try:
        fraction = _colour_fraction(path)
    except Exception:  # truncated or odd PNG: report, never crash the capture
        fraction = None
    if fraction is None:
        return dict(ok=None, warning="Could not measure 04_grey.png (needs 8-bit RGB/RGBA PNG)")
    ok = fraction <= limit
    return dict(ok=ok, coloured_fraction=round(fraction, 4),
                warning=None if ok else "04_grey.png is NOT grey: %.0f%% of sampled pixels are coloured" % (fraction * 100))


async def capture(preset="standard", width=None, settle=1.5, **tuning):
    """One fresh PIE per preset. Freeze (not pause) the world for identical framing."""
    w = _world()
    if GS.is_game_paused(w):
        raise RuntimeError("Start unpaused so zoom can settle")
    _, cam = _camera(w)
    if cam.get_editor_property("post_process_settings").get_editor_property("override_color_gain"):
        raise RuntimeError("Use fresh PIE for an untreated baseline")
    zoom(preset)
    dest = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
    dest /= "NomadsLook/" + datetime.now().strftime("%Y%m%d_%H%M%S_%f") + "_" + preset
    dest.mkdir(parents=True, exist_ok=False)

    async def wait(seconds):
        await asyncio.sleep(seconds)
        if _world() != w:
            raise RuntimeError("PIE session changed")

    async def shot(name):
        await wait(settle)
        target = dest / (name + ".png")
        ue.SystemLibrary.execute_console_command(w, 'Shot -NoSuffix filename="' + target.as_posix() + '"')
        last = -1
        for _ in range(100):
            await wait(.1)
            size = target.stat().st_size if target.exists() else 0
            if size and size == last:  # unchanged for one poll: write finished
                return
            last = size
        raise RuntimeError("No viewport PNG received at " + str(target))

    await wait(1.5)
    normal = GS.get_global_time_dilation(w)
    GS.set_global_time_dilation(w, FROZEN)
    try:
        await shot("01_baseline")
        receipt = apply(**tuning)
        await shot("02_after")
        if width:
            receipt["outlines"] = outline(width)
            await shot("03_outline")
        grey()
        await shot("04_grey")
        check = _grey_check(dest / "04_grey.png")
        warnings = [check["warning"]] if check["warning"] else []
        return dict(directory=str(dest), **receipt, grey_check=check, warnings=warnings)
    finally:
        if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world() == w:
            try:
                grey(False)
            finally:
                GS.set_global_time_dilation(w, normal)

