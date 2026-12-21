"""Run outside Unreal with python -B test_offline.py. No Editor required."""
import asyncio
from pathlib import Path
import struct
import sys
import zlib
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import MagicMock, patch

if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
    sys.modules["unreal"] = MagicMock()
    import NomadsLook as look
    from NomadsLook import setup_ink


class Checks(unittest.TestCase):
    def setUp(self):
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.ue = look.ue
        self.ue.reset_mock()
        self.ue.DirectionalLight.__name__ = 'DirectionalLight'
        self.ue.SkyLight.__name__ = 'SkyLight'
        self.world = MagicMock()
        self.world.get_path_name.return_value = "/Game/Maps/UEDPIE_0_Lvl_Gym.Lvl_Gym"
        self.get = self.ue.get_editor_subsystem.return_value.get_game_world
        self.get.side_effect = None
        self.get.return_value = self.world
        self.ue.Paths.convert_relative_path_to_full.return_value = self.temp.name
        look.GS.is_game_paused.return_value = False
        look.GS.get_global_time_dilation.return_value = 1.0
        look.GS.set_global_time_dilation.reset_mock()
        self.pawn = MagicMock()
        self.pawn.get_editor_property.side_effect = {
            "max_arm_length": 6000, "min_arm_length": 800, "zoom_step": 300}.__getitem__
        self.pawn.get_component_by_class.return_value.get_editor_property.return_value.get_editor_property.return_value = False
        look.GS.get_player_pawn.return_value = self.pawn
        look.GS.get_all_actors_of_class.return_value = []
        self.ue.SystemLibrary.execute_console_command.side_effect = None

    def test_world_guard(self):
        for path in [None, "/Game/Maps/Lvl_Gym.Lvl_Gym", "/Game/Maps/UEDPIE_0_Other.Other"]:
            self.get.return_value = self.world if path else None
            self.world.get_path_name.return_value = path
            for fn in [look.apply, look.outline, look.grey, look.zoom]:
                with self.assertRaises(RuntimeError):
                    fn()
        look.GS.get_player_pawn.assert_not_called()
        self.ue.load_asset.assert_not_called()

    def test_setup_guard(self):
        with self.assertRaises(ValueError):
            setup_ink.create()
        with self.assertRaises(RuntimeError):
            setup_ink.create(confirm=True)
        self.get.return_value = None
        self.ue.EditorAssetLibrary.does_asset_exist.return_value = True
        self.assertIn("unchanged", setup_ink.create(confirm=True))
        self.ue.AssetToolsHelpers.get_asset_tools.assert_not_called()

    def test_zoom(self):
        for preset, distance in look.ZOOM.items():
            look.zoom(preset)
            self.assertAlmostEqual(6000 - 300*self.pawn.zoom.call_args.args[0], distance)

    def test_palette(self):
        actors = [MagicMock() for _ in range(4)]
        for actor, label in zip(actors, ["GYM_Ground0", "GYM_Grass_01", "GYM_Water_POI", "Other"]):
            actor.get_actor_label.return_value = label
            actor.get_component_by_class.return_value.get_num_materials.return_value = 1
        look.GS.get_all_actors_of_class.return_value = actors
        self.assertEqual(look._terrain(self.world), {"Ground": 1, "Grass": 1})
        for actor in actors[2:]:
            actor.get_component_by_class.assert_not_called()

    @patch("asyncio.sleep")
    def test_capture(self, sleep):
        names = []
        def shot(w, cmd):
            self.assertIs(w, self.world)
            path = Path(cmd.split('"')[1])
            names.append(path.stem)
            path.write_bytes(b"mock")
        self.ue.SystemLibrary.execute_console_command.side_effect = shot
        result = asyncio.run(look.capture(width=2))
        self.assertEqual(names, ["01_baseline", "02_after", "03_outline", "04_grey"])
        look.GS.set_global_time_dilation.assert_any_call(self.world, look.FROZEN)
        look.GS.set_global_time_dilation.assert_called_with(self.world, 1.0)
        look.GS.set_game_paused.assert_not_called()  # a pause would stop camera grading
        self.assertFalse(result["grey_check"]["ok"] is True)  # b"mock" is not a PNG: must warn
        self.assertEqual(len(result["warnings"]), 1)

    @patch("asyncio.sleep")
    def test_timeout(self, sleep):
        with self.assertRaisesRegex(RuntimeError, "No viewport"):
            asyncio.run(look.capture())
        look.GS.set_global_time_dilation.assert_called_with(self.world, 1.0)

    @patch("asyncio.sleep")
    def test_changed_world(self, sleep):
        self.get.side_effect = [self.world, self.world, self.world, None, None]
        with self.assertRaises(RuntimeError):
            asyncio.run(look.capture())
        self.ue.SystemLibrary.execute_console_command.assert_not_called()
        look.GS.set_global_time_dilation.assert_called_once_with(self.world, look.FROZEN)

    def _png(self, name, pixels, width, ctype=2, kind=0):
        """Write an 8-bit PNG. kind selects the row filter (0 none, 1 sub, 2 up, 3 average, 4 paeth)."""
        bpp, height = {2: 3, 6: 4}[ctype], len(pixels) // width
        rows = [b"".join(bytes(px) + (b"\xff" if bpp == 4 else b"") for px in pixels[y*width:(y+1)*width])
                for y in range(height)]
        out, prev = b"", bytes(len(rows[0]))
        for row in rows:  # encode with the real filter so the decoder is exercised
            enc = bytearray(row)
            for i in range(len(row)):
                a = row[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = {0: 0, 1: a, 2: b, 3: (a + b) >> 1,
                        4: a if pa <= pb and pa <= pc else b if pb <= pc else c}[kind]
                enc[i] = (row[i] - pred) & 255
            out += bytes([kind]) + bytes(enc)
            prev = row
        def chunk(tag, body):
            return struct.pack(">I", len(body)) + tag + body + b"\0\0\0\0"  # CRC unused by decoder
        path = Path(self.temp.name) / name
        path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, ctype, 0, 0, 0))
                         + chunk(b"IDAT", zlib.compress(out)) + chunk(b"IEND", b""))
        return path

    def test_grey_check(self):
        ramp = [(v % 256,) * 3 for v in range(0, 4096, 7)]
        colour = [(200, 40, 40)] * len(ramp)
        for kind in range(5):
            for ctype in (2, 6):
                grey = self._png("g.png", ramp, 32, ctype, kind)
                self.assertEqual(look._colour_fraction(grey, step=1), 0.0)
                self.assertTrue(look._grey_check(grey)["ok"])
                bad = self._png("c.png", colour, 32, ctype, kind)
                self.assertEqual(look._colour_fraction(bad, step=1), 1.0)
                self.assertFalse(look._grey_check(bad)["ok"])
                self.assertIn("NOT grey", look._grey_check(bad)["warning"])
        junk = Path(self.temp.name) / "junk.png"
        junk.write_bytes(b"mock")
        self.assertIsNone(look._grey_check(junk)["ok"])


if __name__ == "__main__":
    unittest.main()

