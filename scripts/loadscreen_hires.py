#!/usr/bin/env python3
"""Converts the loading pictures of your own Red Alert 2, Yuri's Revenge or Mental Omega install to
4x pictures for OpenYR, which draws them at the screen's resolution.

  python loadscreen_hires.py --user-dir <OpenYR user folder> --yr-game <Yuri's Revenge folder>
  python loadscreen_hires.py --user-dir <folder> --mo-game <Mental Omega folder> --mo-name MentalOmega

The pictures are read from the game folder's MIX files, enlarged with Real-ESRGAN (BSD-3-Clause) through
ONNX Runtime, and written as PNG files to <user folder>/HiRes/LoadScreens/, with a manifest.json. A mod's
pictures go to a folder of the mod's own name inside it, which --mo-name sets for Mental Omega. Nothing
is written to the game folder, and the converted pictures are your own copies of the game's art: do not
share them.

Needs Python 3.9 or later with: numpy, pillow, pycryptodome and onnxruntime (onnxruntime-directml for
--gpu directml). The model files are made once, on first use: the official Real-ESRGAN weights are
downloaded, checked against their SHA-256, and exported to ONNX, which needs torch and spandrel installed
for that one run (pip install torch spandrel). The ONNX files are cached in <user folder>/HiRes/models/.
"""

import argparse
import base64
import collections
import hashlib
import json
import os
import pathlib
import re
import struct
import sys
import time
import urllib.request
import zlib

FORMAT = 1
SCALE = 4

# The official Real-ESRGAN weights. Both models are BSD-3-Clause.
MODELS = {
    'general-x4v3': {
        'file': 'realesr-general-x4v3.pth',
        'url': 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesr-general-x4v3.pth',
        'sha256': '8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292',
    },
    'x4plus': {
        'file': 'RealESRGAN_x4plus.pth',
        'url': 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth',
        'sha256': '4fa0d38905f75ac06eb49a7951b426670021be3018265fd191d2125df9d682f1',
    },
}
DEFAULT_MODEL = 'general-x4v3'

# The picture and palette of each stock country, in the order of the rules' [Countries] list, and the observer's.
STOCK_COUNTRIES = [('LS800USTATES.SHP', 'MPLSU.PAL'), ('LS800KOREA.SHP', 'MPLSK.PAL'), ('LS800FRANCE.SHP', 'MPLSF.PAL'),
                   ('LS800GERMANY.SHP', 'MPLSG.PAL'), ('LS800UKINGDOM.SHP', 'MPLSUK.PAL'), ('LS800LIBYA.SHP', 'MPLSL.PAL'),
                   ('LS800IRAQ.SHP', 'MPLSI.PAL'), ('LS800CUBA.SHP', 'MPLSC.PAL'), ('LS800RUSSIA.SHP', 'MPLSR.PAL'),
                   ('LS800YURI.SHP', 'MPYLS.PAL')]
OBSERVER = ('LS800OBS.SHP', 'MPLSOBS.PAL')

# The two sets: the files that list their loading pictures, and the archives that are never searched for pictures.
SETS = {
    'yr': {'mission': ['MISSIONMD.INI', 'MISSION.INI'], 'rules': 'RULESMD.INI', 'stock_countries': True},
    'mo': {'mission': ['MISSIONMO.INI'], 'rules': 'RULESMO.INI', 'stock_countries': False},
}
NESTED_ARCHIVES = ['load.mix', 'loadmd.mix', 'local.mix', 'localmd.mix', 'conquer.mix', 'conqmd.mix', 'generic.mix', 'genermd.mix',
                   'cache.mix', 'cachemd.mix', 'ra2.mix', 'ra2md.mix']
SKIPPED_ARCHIVES = ('movie', 'movmd', 'movmo', 'theme', 'maps')

# Ranges the game's loading screens use for a picture's own size: a campaign picture is 800x520, a country's 800x600.
PICTURE_SIZES = {(800, 520), (800, 600)}


# ---------------------------------------------------------------------------------------------------------------------
# MIX archives

_KEY_BLOB = base64.b64decode('AihRvNoIbTn85FZRYNZRcT+i6KpU+maCsEqr3Q5q+LDB5tH7Tz2qQ38V')
_RSA_N = int.from_bytes(_KEY_BLOB[2:2 + _KEY_BLOB[1]], 'big')
_RSA_E = 65537
_RSA_BLOCK = (_RSA_N.bit_length() + 7) // 8
_RSA_PLAIN = (_RSA_N.bit_length() - 2) // 8


def mix_crc(name):
    """The id a MIX archive lists a file under: the CRC-32 of its upper case name, in the game's 4-byte chunks."""
    data = name.upper().encode('latin1')
    crc = 0
    whole = len(data) - len(data) % 4
    for at in range(0, whole, 4):
        crc = zlib.crc32(data[at:at + 4], crc)
    rest = len(data) % 4
    if rest:
        tail = bytearray(4)
        tail[0:rest] = data[whole:]
        tail[rest] = rest
        for at in range(rest + 1, 4):
            tail[at] = tail[0]
        crc = zlib.crc32(bytes(tail), crc)
    return crc & 0xFFFFFFFF


def _blowfish_decrypt(wrapped_key, data):
    from Crypto.Cipher import Blowfish
    plain = b''
    for at in range(0, 80, _RSA_BLOCK):
        block = pow(int.from_bytes(wrapped_key[at:at + _RSA_BLOCK], 'little'), _RSA_E, _RSA_N)
        plain += block.to_bytes(_RSA_BLOCK, 'little')[:_RSA_PLAIN]
    return Blowfish.new(plain[:56], Blowfish.MODE_ECB).decrypt(data[:len(data) - len(data) % 8])


class Mix:
    """A Westwood MIX archive held in memory. Reads the old layout, the unencrypted one and the encrypted one."""

    def __init__(self, data):
        self.data = data
        first, flags = struct.unpack_from('<HH', data, 0)
        if first != 0:
            count, _ = struct.unpack_from('<HI', data, 0)
            header = data[:6 + 12 * count]
            self.start = 6 + 12 * count
        else:
            offset = 4
            if flags & 2:
                wrapped = data[offset:offset + 80]
                offset += 80
                size = 8 + (6 + 12 * struct.unpack_from('<H', _blowfish_decrypt(wrapped, data[offset:offset + 8]), 0)[0] + 7) // 8 * 8 - 8
                head = _blowfish_decrypt(wrapped, data[offset:offset + size])
                count, _ = struct.unpack_from('<HI', head, 0)
                length = 6 + 12 * count
                length += (-length) % 8
                header = head[:length]
                self.start = offset + length
            else:
                # The index of an unencrypted archive is not padded to 8 bytes.
                count, _ = struct.unpack_from('<HI', data, offset)
                length = 6 + 12 * count
                header = data[offset:offset + length]
                self.start = offset + length
        self.entries = {}
        for index in range(count):
            crc, where, size = struct.unpack_from('<III', header, 6 + 12 * index)
            self.entries[crc] = (where, size)

    def get(self, name):
        """The bytes of the file of that name, or None when the archive has none."""
        entry = self.entries.get(mix_crc(name))
        if entry is None:
            return None
        return self.data[self.start + entry[0]:self.start + entry[0] + entry[1]]


class Finder:
    """Finds a file by name the way the game does: loose in the folder, else in its archives, newest first."""

    def __init__(self, folder):
        self.folder = pathlib.Path(folder)
        self.mixes = []
        names = sorted(f.name for f in self.folder.iterdir() if f.suffix.lower() == '.mix' and not f.name.lower().startswith(SKIPPED_ARCHIVES))
        # The expansion archives come first, the highest number first, then the Yuri's Revenge ones, then the rest.
        names.sort(key=lambda n: (0, [-ord(c) for c in n.lower()]) if n.lower().startswith('expand') else (1 if 'md' in n.lower() else 2, n.lower()))
        for name in names:
            try:
                mix = Mix((self.folder / name).read_bytes())
            except (ValueError, struct.error, ImportError) as error:
                print('skipping archive %s: %s' % (name, error), file=sys.stderr)
                continue
            self.mixes.append((name, mix))
            for inner in NESTED_ARCHIVES:
                data = mix.get(inner)
                if data:
                    try:
                        self.mixes.append((name + '/' + inner, Mix(data)))
                    except (ValueError, struct.error):
                        pass

    def find(self, name):
        """(where, bytes) of the first file of that name, or (None, None)."""
        loose = self.folder / name
        if loose.is_file():
            return 'loose', loose.read_bytes()
        for where, mix in self.mixes:
            data = mix.get(name)
            if data is not None:
                return where, data
        return None, None


# ---------------------------------------------------------------------------------------------------------------------
# Pictures, palettes and INI files

def read_palette(data):
    """A 256 colour palette file, 6 bits for each colour, as an array of 256 rows of red, green, blue."""
    import numpy
    if len(data) < 768:
        raise ValueError('a palette file is 768 bytes')
    values = numpy.frombuffer(data[:768], dtype=numpy.uint8).reshape(256, 3).astype(numpy.uint16)
    return ((values * 255 + 31) // 63).astype(numpy.uint8)


def read_shape(data):
    """The first frame of a SHP(TS) file as a canvas of palette indices, or None when the file is no such shape.
    Returns (indices, width, height)."""
    import numpy
    if len(data) < 8:
        return None
    zero, width, height, frames = struct.unpack_from('<HHHH', data, 0)
    if zero != 0 or width == 0 or height == 0 or frames == 0 or 8 + 24 * frames > len(data):
        return None
    x, y, frame_width, frame_height = struct.unpack_from('<4H', data, 8)
    flags = data[16]
    offset = struct.unpack_from('<I', data, 8 + 20)[0]
    canvas = numpy.zeros((height, width), numpy.uint8)
    if offset == 0 or frame_width == 0 or frame_height == 0 or x + frame_width > width or y + frame_height > height:
        return canvas, width, height
    frame = numpy.zeros((frame_height, frame_width), numpy.uint8)
    at = offset
    try:
        _fill_frame(data, frame, flags, at)
    except (struct.error, IndexError, ValueError):
        return None
    canvas[y:y + frame_height, x:x + frame_width] = frame
    return canvas, width, height


def _fill_frame(data, frame, flags, at):
    import numpy
    frame_height, frame_width = frame.shape
    if not flags & 2:
        frame[:] = numpy.frombuffer(data, numpy.uint8, frame_width * frame_height, at).reshape(frame_height, frame_width)
    else:
        for row in range(frame_height):
            line = struct.unpack_from('<H', data, at)[0]
            start, end = at + 2, at + line
            if flags & 1:
                column = 0
                where = start
                while where < end and column < frame_width:
                    value = data[where]
                    where += 1
                    if value == 0:
                        column += data[where]
                        where += 1
                    else:
                        frame[row, column] = value
                        column += 1
            else:
                frame[row, :end - start] = numpy.frombuffer(data, numpy.uint8, end - start, start)[:frame_width]
            at += line


def picture_rgb(shape_data, palette_data):
    """The first frame of a shape drawn with a palette, as a height x width x 3 array of 8 bit colour."""
    shape = read_shape(shape_data)
    if shape is None:
        raise ValueError('not a SHP(TS) file')
    indices, _, _ = shape
    return read_palette(palette_data)[indices]


def parse_ini(text):
    """An INI file as {section: {key: value}} with sections and keys in upper case, comments after ; removed.
    A repeated section adds to the first."""
    sections = collections.OrderedDict()
    current = None
    for line in text.splitlines():
        line = line.split(';')[0].strip()
        if line.startswith('[') and ']' in line:
            current = sections.setdefault(line[1:line.index(']')].strip().upper(), collections.OrderedDict())
        elif '=' in line and current is not None:
            key, value = line.split('=', 1)
            current[key.strip().upper()] = value.strip()
    return sections


def _read_ini(finder, names):
    for name in names:
        _, data = finder.find(name)
        if data is not None:
            return parse_ini(data.decode('latin1'))
    return {}


# ---------------------------------------------------------------------------------------------------------------------
# The list of pictures

Picture = collections.namedtuple('Picture', 'stem shape palette kind detail')


def mission_pictures(ini):
    """A campaign mission picture for each LS800BkgdName a mission section names with a LS800BkgdPal, once each."""
    found = collections.OrderedDict()
    for section, keys in ini.items():
        shape = keys.get('LS800BKGDNAME')
        palette = keys.get('LS800BKGDPAL')
        if shape and palette and shape.upper() not in found:
            found[shape.upper()] = Picture(os.path.splitext(shape)[0].lower(), shape.upper(), palette.upper(), 'mission', section)
    return list(found.values())


def country_pictures(rules, stock_countries):
    """A country picture for each country of the rules' [Countries] list: the File.LoadScreen it names, else the stock
    picture of its place when the set has the stock countries, plus the observer's."""
    found = collections.OrderedDict()
    names = [name for _, name in sorted(((int(k), v) for k, v in rules.get('COUNTRIES', {}).items() if k.isdigit()))]
    for place, name in enumerate(names):
        keys = rules.get(name.upper(), {})
        shape = keys.get('FILE.LOADSCREEN')
        palette = keys.get('FILE.LOADSCREENPAL')
        if not shape and stock_countries and place < len(STOCK_COUNTRIES):
            shape, palette = STOCK_COUNTRIES[place]
        if shape and palette and shape.upper() not in found:
            found[shape.upper()] = Picture(os.path.splitext(shape)[0].lower(), shape.upper(), palette.upper(), 'country', name)
    found.setdefault(OBSERVER[0], Picture('ls800obs', OBSERVER[0], OBSERVER[1], 'country', 'Observer'))
    return list(found.values())


def list_pictures(finder, set_name):
    """Every loading picture the set's mission list and rules name, mission pictures first, one for each file name."""
    settings = SETS[set_name]
    pictures = mission_pictures(_read_ini(finder, settings['mission']))
    pictures += country_pictures(_read_ini(finder, [settings['rules']]), settings['stock_countries'])
    unique = collections.OrderedDict()
    for picture in pictures:
        unique.setdefault(picture.stem, picture)
    return list(unique.values())


# ---------------------------------------------------------------------------------------------------------------------
# The upscaler

def file_sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as file:
        for block in iter(lambda: file.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def fetch_weights(model, folder):
    """The official weights of the model in the folder, downloaded when missing and checked against their SHA-256."""
    info = MODELS[model]
    path = pathlib.Path(folder) / info['file']
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        print('downloading %s' % info['url'], flush=True)
        part = path.with_suffix('.part')
        urllib.request.urlretrieve(info['url'], part)
        part.replace(path)
    found = file_sha256(path)
    if found != info['sha256']:
        raise SystemExit('%s does not match its expected SHA-256 (%s, expected %s); delete it and try again' % (path, found, info['sha256']))
    return path


def export_onnx(model, weights, target):
    """Makes the ONNX file of the model from its weights. Needs torch and spandrel; the result takes a picture of any size."""
    try:
        import torch
        from spandrel import ModelLoader
    except ImportError:
        raise SystemExit('The ONNX model %s is not made yet. Install torch and spandrel once (pip install torch spandrel) and run again.' % target.name)
    network = ModelLoader().load_from_file(str(weights)).model.eval()
    sample = torch.rand(1, 3, 64, 64)
    target.parent.mkdir(parents=True, exist_ok=True)
    torch.onnx.export(network, sample, str(target), input_names=['image'], output_names=['upscaled'], opset_version=17, dynamo=False,
                      dynamic_axes={'image': {2: 'height', 3: 'width'}, 'upscaled': {2: 'height', 3: 'width'}})


def ensure_onnx(model, model_folder):
    """The path of the model's ONNX file, made first when missing. A sidecar file keeps the file's SHA-256, which is checked on every use."""
    folder = pathlib.Path(model_folder)
    target = folder / ('realesrgan-%s.onnx' % model)
    sidecar = target.with_suffix('.onnx.sha256')
    if not target.exists() or not sidecar.exists():
        export_onnx(model, fetch_weights(model, folder), target)
        sidecar.write_text(file_sha256(target) + '\n')
    elif file_sha256(target) != sidecar.read_text().strip():
        raise SystemExit('%s does not match its recorded SHA-256; delete it to make it again' % target)
    return target


def tile_upscale(image, run_tile, scale=SCALE, tile=128, pad=16):
    """Enlarges a height x width x 3 uint8 picture by running a model over overlapping tiles. run_tile takes a float32 array of
    shape 1 x 3 x h x w with values from 0 to 1 and returns the same enlarged by scale. The picture is padded by reflection, so
    every tile has the same size, and each tile's pad is cut off again."""
    import numpy
    height, width, _ = image.shape
    rows = -(-height // tile)
    columns = -(-width // tile)
    padded = numpy.pad(image, ((pad, pad + rows * tile - height), (pad, pad + columns * tile - width), (0, 0)), mode='reflect')
    source = padded.astype(numpy.float32).transpose(2, 0, 1)[None] / 255.0
    output = numpy.zeros((3, rows * tile * scale, columns * tile * scale), numpy.float32)
    for row in range(rows):
        for column in range(columns):
            piece = source[:, :, row * tile:row * tile + tile + 2 * pad, column * tile:column * tile + tile + 2 * pad]
            result = run_tile(numpy.ascontiguousarray(piece))[0]
            inner = result[:, pad * scale:(pad + tile) * scale, pad * scale:(pad + tile) * scale]
            output[:, row * tile * scale:(row + 1) * tile * scale, column * tile * scale:(column + 1) * tile * scale] = inner
    output = output[:, :height * scale, :width * scale]
    return (numpy.clip(output, 0.0, 1.0).transpose(1, 2, 0) * 255.0 + 0.5).astype(numpy.uint8)


class OnnxUpscaler:
    """Real-ESRGAN through ONNX Runtime, on the CPU or, when asked and installed, on DirectML."""

    def __init__(self, onnx_path, gpu='none', tile=192):
        import onnxruntime
        available = onnxruntime.get_available_providers()
        providers = ['CPUExecutionProvider']
        if gpu == 'directml':
            if 'DmlExecutionProvider' not in available:
                raise SystemExit('--gpu directml needs onnxruntime-directml (pip install onnxruntime-directml) in place of onnxruntime')
            providers = ['DmlExecutionProvider', 'CPUExecutionProvider']
        options = onnxruntime.SessionOptions()
        self.tile = tile
        self.pad = 16
        size = tile + 2 * self.pad
        # Every tile has one size, which lets DirectML plan the model once.
        options.add_free_dimension_override_by_name('height', size)
        options.add_free_dimension_override_by_name('width', size)
        if gpu == 'directml':
            options.enable_mem_pattern = False
            options.execution_mode = onnxruntime.ExecutionMode.ORT_SEQUENTIAL
        self.session = onnxruntime.InferenceSession(str(onnx_path), options, providers=providers)
        self.provider = self.session.get_providers()[0]

    def __call__(self, image):
        return tile_upscale(image, lambda piece: self.session.run(None, {'image': piece})[0], SCALE, self.tile, self.pad)


# ---------------------------------------------------------------------------------------------------------------------
# The manifest and the run

def manifest_path(folder):
    return pathlib.Path(folder) / 'manifest.json'


def read_manifest(folder):
    try:
        data = json.loads(manifest_path(folder).read_text())
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) and data.get('format') == FORMAT else {}


def write_manifest(folder, model, model_sha256, pictures):
    """Writes the manifest of a folder: the model used and, for each picture, what it was made from."""
    document = {'format': FORMAT, 'tool': 'loadscreen_hires.py', 'scale': SCALE, 'model': model, 'model_sha256': model_sha256,
                'pictures': pictures}
    pathlib.Path(folder).mkdir(parents=True, exist_ok=True)
    manifest_path(folder).write_text(json.dumps(document, indent=1, sort_keys=True) + '\n')


def source_digest(shape_data, palette_data):
    """A digest of a picture's source files, which tells a later run whether the game's art changed."""
    return hashlib.sha256(shape_data + b'\0' + palette_data).hexdigest()


def current(manifest, stem, digest, model):
    """Whether the manifest says the picture was made from the same source with the same model."""
    entry = manifest.get('pictures', {}).get(stem)
    return bool(entry) and entry.get('source_sha256') == digest and manifest.get('model') == model


def save_png(path, rgb):
    from PIL import Image
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(rgb, 'RGB').save(str(path), optimize=False, compress_level=6)


def convert_set(finder, set_name, folder, upscaler, model, model_sha256, force=False, only=None, log=print):
    """Converts one set's pictures into the folder. Returns the number made and the seconds spent upscaling."""
    folder = pathlib.Path(folder)
    old = {} if force else read_manifest(folder)
    entries = dict(old.get('pictures', {})) if old.get('model') == model else {}
    made = 0
    spent = 0.0
    for picture in list_pictures(finder, set_name):
        if only and picture.stem not in only:
            continue
        shape_where, shape_data = finder.find(picture.shape)
        palette_where, palette_data = finder.find(picture.palette)
        if shape_data is None or palette_data is None:
            log('%s: %s is not in the game files, skipped' % (picture.stem, picture.shape if shape_data is None else picture.palette))
            continue
        digest = source_digest(shape_data, palette_data)
        target = folder / (picture.stem + '.png')
        if target.exists() and current({'pictures': entries, 'model': model}, picture.stem, digest, model):
            continue
        try:
            rgb = picture_rgb(shape_data, palette_data)
        except ValueError as error:
            log('%s: %s, skipped' % (picture.stem, error))
            continue
        if (rgb.shape[1], rgb.shape[0]) not in PICTURE_SIZES:
            log('%s: %dx%d is not a loading picture size, skipped' % (picture.stem, rgb.shape[1], rgb.shape[0]))
            continue
        started = time.time()
        save_png(target, upscaler(rgb))
        seconds = time.time() - started
        spent += seconds
        made += 1
        entries[picture.stem] = {'source': picture.shape, 'palette': picture.palette, 'kind': picture.kind, 'detail': picture.detail,
                                 'from': shape_where, 'source_sha256': digest, 'size': [rgb.shape[1] * SCALE, rgb.shape[0] * SCALE]}
        log('%s: %dx%d -> %dx%d in %.1f s' % (picture.stem, rgb.shape[1], rgb.shape[0], rgb.shape[1] * SCALE, rgb.shape[0] * SCALE, seconds))
    if made or not old:
        write_manifest(folder, model, model_sha256, entries)
    return made, spent


def main(argv=None):
    parser = argparse.ArgumentParser(description='Converts the loading pictures of your own game files to 4x PNGs for OpenYR.')
    parser.add_argument('--user-dir', required=True, help="OpenYR's user folder; the pictures go to HiRes/LoadScreens inside it")
    parser.add_argument('--yr-game', help="the folder of your Yuri's Revenge install (RA2 pictures are found in it too)")
    parser.add_argument('--mo-game', help='the folder of your Mental Omega install')
    parser.add_argument('--mo-name', default='MentalOmega', help="the folder name OpenYR knows the Mental Omega mod by (default MentalOmega)")
    parser.add_argument('--quality', action='store_true', help='use the slower x4plus model (about 20 times slower on a CPU)')
    parser.add_argument('--gpu', choices=['none', 'directml'], default='none', help='run the model on the GPU through DirectML')
    parser.add_argument('--tile', type=int, default=192, help='the size of the tiles the picture is cut into (default 192)')
    parser.add_argument('--only', nargs='*', help='convert only these pictures, by file name without extension, such as ls800a01')
    parser.add_argument('--force', action='store_true', help='make every picture again, even one the manifest says is current')
    args = parser.parse_args(argv)
    if not args.yr_game and not args.mo_game:
        parser.error('give --yr-game, --mo-game or both')

    model = 'x4plus' if args.quality else DEFAULT_MODEL
    user = pathlib.Path(args.user_dir)
    onnx = ensure_onnx(model, user / 'HiRes' / 'models')
    upscaler = OnnxUpscaler(onnx, args.gpu, args.tile)
    print('model %s on %s' % (model, upscaler.provider), flush=True)
    model_sha256 = file_sha256(onnx)

    started = time.time()
    total = 0
    only = set(name.lower() for name in args.only) if args.only else None
    for set_name, game, folder_name in (('yr', args.yr_game, ''), ('mo', args.mo_game, args.mo_name)):
        if not game:
            continue
        print('reading %s' % game, flush=True)
        folder = user / 'HiRes' / 'LoadScreens' / folder_name
        made, _ = convert_set(Finder(game), set_name, folder, upscaler, model, model_sha256, args.force, only)
        total += made
    print('%d pictures made in %.0f s' % (total, time.time() - started))
    return 0


if __name__ == '__main__':
    sys.exit(main())
