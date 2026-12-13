"""Checks loadscreen_hires.py without game files or a model: archives, shapes and palettes are generated here.

  python3 -I -m unittest discover -s scripts -p "test_loadscreen_hires.py"
"""

import json
import pathlib
import struct
import sys
import tempfile
import unittest

import numpy

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import loadscreen_hires as tool  # noqa: E402


def make_mix(files, padded=False):
    """An unencrypted archive of the TS layout: flags 0, then the index, then the files."""
    names = list(files)
    body = b''
    index = b''
    for name in names:
        index += struct.pack('<III', tool.mix_crc(name), len(body), len(files[name]))
        body += files[name]
    header = struct.pack('<HI', len(names), len(body)) + index
    if padded:
        header += b'\0' * ((-len(header)) % 8)
    return struct.pack('<I', 0) + header + body


def make_old_mix(files):
    body = b''
    index = b''
    for name, data in files.items():
        index += struct.pack('<III', tool.mix_crc(name), len(body), len(data))
        body += data
    return struct.pack('<HI', len(files), len(body)) + index + body


def make_shape(canvas, compressed=False, transparent_zero=False):
    """A one frame SHP(TS) holding the whole canvas."""
    height, width = canvas.shape
    flags = 0
    if compressed:
        flags = 3 if transparent_zero else 2
    if flags & 2:
        rows = b''
        for row in canvas:
            if flags & 1:
                line = b''
                column = 0
                while column < width:
                    if row[column] == 0:
                        run = 1
                        while column + run < width and row[column + run] == 0 and run < 255:
                            run += 1
                        line += bytes([0, run])
                        column += run
                    else:
                        line += bytes([row[column]])
                        column += 1
            else:
                line = bytes(row)
            rows += struct.pack('<H', len(line) + 2) + line
        pixels = rows
    else:
        pixels = bytes(canvas.tobytes())
    header = struct.pack('<HHHH', 0, width, height, 1)
    frame = struct.pack('<4HB3xIII', 0, 0, width, height, flags, 0, 0, 8 + 24)
    return header + frame + pixels


def make_palette():
    palette = bytearray()
    for index in range(256):
        palette += bytes([index % 64, (index * 2) % 64, (index * 3) % 64])
    return bytes(palette)


class MixTests(unittest.TestCase):
    def test_reads_unencrypted_archive_without_index_padding(self):
        files = {'A.SHP': b'one', 'B.PAL': b'twotwo', 'C.INI': b'x'}
        mix = tool.Mix(make_mix(files))
        for name, data in files.items():
            self.assertEqual(mix.get(name), data)
        self.assertIsNone(mix.get('MISSING.SHP'))

    def test_reads_old_layout(self):
        files = {'A.SHP': b'one', 'B.PAL': b'two'}
        mix = tool.Mix(make_old_mix(files))
        self.assertEqual(mix.get('b.pal'), b'two')

    def test_name_ids_ignore_case(self):
        self.assertEqual(tool.mix_crc('ls800a01.shp'), tool.mix_crc('LS800A01.SHP'))
        self.assertNotEqual(tool.mix_crc('A.SHP'), tool.mix_crc('B.SHP'))

    def test_finder_prefers_loose_then_newest_archive(self):
        with tempfile.TemporaryDirectory() as folder:
            root = pathlib.Path(folder)
            (root / 'ra2.mix').write_bytes(make_mix({'X.INI': b'old'}))
            (root / 'expandmo99.mix').write_bytes(make_mix({'X.INI': b'new'}))
            self.assertEqual(tool.Finder(root).find('X.INI')[1], b'new')
            (root / 'X.INI').write_bytes(b'loose')
            self.assertEqual(tool.Finder(root).find('X.INI'), ('loose', b'loose'))

    def test_finder_reads_nested_archives(self):
        inner = make_mix({'LS800A01.SHP': b'shape'})
        with tempfile.TemporaryDirectory() as folder:
            (pathlib.Path(folder) / 'ra2md.mix').write_bytes(make_mix({'loadmd.mix': inner}))
            where, data = tool.Finder(folder).find('LS800A01.SHP')
            self.assertEqual((where, data), ('ra2md.mix/loadmd.mix', b'shape'))


class PictureTests(unittest.TestCase):
    def setUp(self):
        self.canvas = (numpy.arange(40 * 30).reshape(30, 40) % 251 + 1).astype(numpy.uint8)

    def test_shape_round_trips_in_every_storage(self):
        for compressed in (False, True):
            indices, width, height = tool.read_shape(make_shape(self.canvas, compressed))
            self.assertEqual((width, height), (40, 30))
            self.assertTrue((indices == self.canvas).all())

    def test_run_length_shape_keeps_zero_runs(self):
        canvas = self.canvas.copy()
        canvas[:, 5:15] = 0
        indices, _, _ = tool.read_shape(make_shape(canvas, True, True))
        self.assertTrue((indices == canvas).all())

    def test_rejects_data_that_is_no_shape(self):
        self.assertIsNone(tool.read_shape(b'not a shape at all'))
        self.assertIsNone(tool.read_shape(b''))

    def test_palette_widens_six_bit_colour(self):
        palette = tool.read_palette(make_palette())
        self.assertEqual(tuple(palette[0]), (0, 0, 0))
        self.assertEqual(tuple(palette[21]), (85, 170, 255))
        with self.assertRaises(ValueError):
            tool.read_palette(b'short')

    def test_picture_rgb_applies_palette(self):
        rgb = tool.picture_rgb(make_shape(self.canvas), make_palette())
        self.assertEqual(rgb.shape, (30, 40, 3))
        self.assertEqual(tuple(rgb[0, 1]), tuple(tool.read_palette(make_palette())[self.canvas[0, 1]]))


class ListTests(unittest.TestCase):
    MISSIONS = """
[SOV01UMD.MAP]
LS800BkgdName=LS800S01.SHP
LS800BkgdPal=LS800S01.PAL ; comment
[SOV02UMD.MAP]
LS800BkgdName=LS800S01.SHP
LS800BkgdPal=LS800S01.PAL
[NOPAL.MAP]
LS800BkgdName=LS800X.SHP
"""
    RULES = """
[Countries]
0=Americans
1=Mine
[Americans]
Name=x
[Mine]
File.LoadScreen=lsmine.shp
File.LoadScreenPAL=mplsm.pal
"""

    def test_mission_pictures_need_a_palette_and_are_listed_once(self):
        pictures = tool.mission_pictures(tool.parse_ini(self.MISSIONS))
        self.assertEqual([(p.stem, p.palette) for p in pictures], [('ls800s01', 'LS800S01.PAL')])

    def test_countries_take_their_own_picture_else_the_stock_one(self):
        pictures = tool.country_pictures(tool.parse_ini(self.RULES), True)
        self.assertEqual([(p.stem, p.palette) for p in pictures],
                         [('ls800ustates', 'MPLSU.PAL'), ('lsmine', 'MPLSM.PAL'), ('ls800obs', 'MPLSOBS.PAL')])

    def test_a_set_without_stock_countries_lists_only_named_pictures(self):
        pictures = tool.country_pictures(tool.parse_ini(self.RULES), False)
        self.assertEqual([p.stem for p in pictures], ['lsmine', 'ls800obs'])


class TileTests(unittest.TestCase):
    def test_tiling_matches_one_pass(self):
        rng = numpy.random.default_rng(1)
        image = rng.integers(0, 256, (70, 110, 3), dtype=numpy.uint8)

        def nearest(piece):
            return piece.repeat(4, axis=2).repeat(4, axis=3)

        result = tool.tile_upscale(image, nearest, tile=32, pad=8)
        self.assertEqual(result.shape, (280, 440, 3))
        self.assertTrue((result == image.repeat(4, axis=0).repeat(4, axis=1)).all())


class RunTests(unittest.TestCase):
    def game_folder(self, root):
        shape = make_shape((numpy.arange(800 * 520).reshape(520, 800) % 200 + 1).astype(numpy.uint8), True)
        inner = make_mix({'LS800S01.SHP': shape, 'LS800S01.PAL': make_palette()})
        ini = ('[SOV01UMD.MAP]\nLS800BkgdName=LS800S01.SHP\nLS800BkgdPal=LS800S01.PAL\n').encode()
        (root / 'ra2md.mix').write_bytes(make_mix({'loadmd.mix': inner, 'MISSIONMD.INI': ini}))

    def test_converts_skips_current_pictures_and_writes_a_manifest(self):
        calls = []

        def fake_upscaler(rgb):
            calls.append(rgb.shape)
            return rgb.repeat(4, axis=0).repeat(4, axis=1)

        with tempfile.TemporaryDirectory() as folder:
            root = pathlib.Path(folder)
            self.game_folder(root)
            target = root / 'out' / 'HiRes' / 'LoadScreens'
            made, _ = tool.convert_set(tool.Finder(root), 'yr', target, fake_upscaler, 'general-x4v3', 'abc', log=lambda text: None)
            self.assertEqual(made, 1)
            self.assertEqual(calls, [(520, 800, 3)])
            manifest = json.loads((target / 'manifest.json').read_text())
            self.assertEqual(manifest['model'], 'general-x4v3')
            entry = manifest['pictures']['ls800s01']
            self.assertEqual((entry['size'], entry['source'], entry['palette']), ([3200, 2080], 'LS800S01.SHP', 'LS800S01.PAL'))
            from PIL import Image
            with Image.open(target / 'ls800s01.png') as made_picture:
                self.assertEqual(made_picture.size, (3200, 2080))

            again, _ = tool.convert_set(tool.Finder(root), 'yr', target, fake_upscaler, 'general-x4v3', 'abc', log=lambda text: None)
            self.assertEqual(again, 0)
            other, _ = tool.convert_set(tool.Finder(root), 'yr', target, fake_upscaler, 'x4plus', 'abc', log=lambda text: None)
            self.assertEqual(other, 1)

    def test_skips_a_picture_the_game_files_lack(self):
        with tempfile.TemporaryDirectory() as folder:
            root = pathlib.Path(folder)
            (root / 'ra2md.mix').write_bytes(make_mix({'MISSIONMD.INI': b'[A.MAP]\nLS800BkgdName=NONE.SHP\nLS800BkgdPal=NONE.PAL\n'}))
            messages = []
            made, _ = tool.convert_set(tool.Finder(root), 'yr', root / 'out', lambda rgb: rgb, 'general-x4v3', 'abc', log=messages.append)
            self.assertEqual(made, 0)
            self.assertTrue(any('not in the game files' in message for message in messages))


if __name__ == '__main__':
    unittest.main()
