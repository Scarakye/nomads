"""PIE capture helper for the terrain proof. Does NOT apply any look preset (the saved Lvl_Gym look is the fixed condition).
exec this file in execute_python, then: await run(tag, shots=[(name, yaw_deg, arm_cm), ...])
Each shot -> <tag>_<name>_colour.png and <tag>_<name>_grey.png. Restores time dilation and grey in finally.
"""
import asyncio, json
from datetime import datetime
from pathlib import Path
import unreal as ue
from NomadsLook import _world, _camera, _post, GS, FROZEN, _grey_check

FOCUS = ue.Vector(-1100, 2000, 150)   # ramp middle, in front of the plateau west face
DEST = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "NomadsLook" / "terrain_proof"


def _clear(cam):
    st = cam.get_editor_property("post_process_settings")
    st.set_editor_property("override_color_saturation", False)
    cam.set_editor_property("post_process_settings", st)


async def run(tag, shots, settle=1.2):
    w = _world()
    pawn, cam = _camera(w)
    DEST.mkdir(parents=True, exist_ok=True)
    out = []
    normal = GS.get_global_time_dilation(w)

    async def wait(s):
        await asyncio.sleep(s)
        if _world() != w:
            raise RuntimeError("PIE changed")

    async def snap(name):
        await wait(settle)
        f = DEST / (name + ".png")
        ue.SystemLibrary.execute_console_command(w, 'Shot -NoSuffix filename="' + f.as_posix() + '"')
        last = -1
        for _ in range(100):
            await wait(.1)
            sz = f.stat().st_size if f.exists() else 0
            if sz and sz == last:
                return str(f)
            last = sz
        raise RuntimeError("no PNG " + name)

    try:
        for name, yaw, arm in shots:
            pawn.reset_rotation()
            pawn.rotate(yaw, 0)
            pawn.focus_on_location(FOCUS, 0.05)
            step = pawn.get_editor_property("zoom_step"); far = pawn.get_editor_property("max_arm_length")
            pawn.zoom(-far / step); pawn.zoom((far - arm) / step)
            await wait(1.5)
            GS.set_global_time_dilation(w, FROZEN)
            _clear(cam)   # colour shot = saved level grade, no camera override
            c = await snap("%s_%s_colour" % (tag, name))
            _post(cam, color_saturation=ue.Vector4(1, 1, 1, 0))
            g = await snap("%s_%s_grey" % (tag, name))
            gc = _grey_check(Path(g))
            out.append([name, c, g, gc.get("ok") if isinstance(gc, dict) else gc])
            GS.set_global_time_dilation(w, normal)
    finally:
        if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world() == w:
            GS.set_global_time_dilation(w, normal)
            try:
                _clear(cam)
            except Exception:
                pass
    return json.dumps(out)
