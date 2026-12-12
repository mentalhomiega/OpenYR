#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Draws the small status glyphs of the lobbies into ui/glyphs.png: a padlock, a key, a play mark, a warning triangle and a
filled and an outlined star.

    python tools/uitheme/make_glyphs.py            writes ui/glyphs.png
    python tools/uitheme/make_glyphs.py out.png    writes another file

Every glyph is white on transparency, drawn by this script and from no game file or other art, so the image-color of the
element that shows it gives it the menu's colour. A glyph is a shape, never a colour, so it reads for a colour-blind player.
The sheet is drawn at SCALE pixels per dp, which the @spritesheet rule of ui/lobbyextras.rcss declares as its resolution. The
boxes that rule declares are the ones this script prints.
"""

import math
import os
import sys
from PIL import Image, ImageDraw

SCALE = 3       # sheet pixels per dp
SUPER = 4       # supersampling for smooth curves
CELL = 16       # a glyph's cell, in dp
WHITE = (255, 255, 255, 255)
CLEAR = (0, 0, 0, 0)


def lock(pen, k):
    # The shackle is a ring whose lower half the body hides; the keyhole is cut out of the body.
    pen.ellipse([4.2 * k, 1.2 * k, 11.8 * k, 9.5 * k], outline=WHITE, width=round(1.9 * k))
    pen.rounded_rectangle([2.5 * k, 7 * k, 13.5 * k, 15 * k], radius=1.2 * k, fill=WHITE)
    pen.ellipse([6.6 * k, 9.2 * k, 9.4 * k, 12 * k], fill=CLEAR)
    pen.rectangle([7.4 * k, 11 * k, 8.6 * k, 13.4 * k], fill=CLEAR)


def key(pen, k):
    pen.ellipse([1.5 * k, 4.5 * k, 8.5 * k, 11.5 * k], outline=WHITE, width=round(2 * k))
    pen.rectangle([8 * k, 7 * k, 15 * k, 9 * k], fill=WHITE)
    pen.rectangle([11.2 * k, 9 * k, 12.8 * k, 12.4 * k], fill=WHITE)
    pen.rectangle([13.6 * k, 9 * k, 15 * k, 11.4 * k], fill=WHITE)


def play(pen, k):
    pen.polygon([(3.5 * k, 1.5 * k), (14 * k, 8 * k), (3.5 * k, 14.5 * k)], fill=WHITE)


def warn(pen, k):
    pen.polygon([(8 * k, 1 * k), (15.6 * k, 14.6 * k), (0.4 * k, 14.6 * k)], fill=WHITE)
    pen.rectangle([7 * k, 5.6 * k, 9 * k, 10 * k], fill=CLEAR)
    pen.ellipse([6.9 * k, 10.9 * k, 9.1 * k, 13.1 * k], fill=CLEAR)


def star_points(k):
    # A five-pointed star centred in the cell, one point up.
    points = []
    for step in range(10):
        radius = (7.6 if step % 2 == 0 else 3.2) * k
        angle = math.radians(-90 + 36 * step)
        points.append((8 * k + radius * math.cos(angle), 8.6 * k + radius * math.sin(angle)))
    return points


def star(pen, k):
    pen.polygon(star_points(k), fill=WHITE)


def starline(pen, k):
    # The same star with its inside cut out, so the two read apart by shape and not by colour.
    pen.polygon(star_points(k), fill=WHITE)
    inner = [(8 * k + (x - 8 * k) * 0.45, 8.6 * k + (y - 8.6 * k) * 0.45) for x, y in star_points(k)]
    pen.polygon(inner, fill=CLEAR)


GLYPHS = {'lock': lock, 'key': key, 'play': play, 'warn': warn, 'star': star, 'starline': starline}


def draw(shape):
    k = SCALE * SUPER
    image = Image.new('RGBA', (CELL * k, CELL * k), CLEAR)
    shape(ImageDraw.Draw(image), k)
    return image.resize((CELL * SCALE, CELL * SCALE), Image.LANCZOS)


def main():
    default = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ui', 'glyphs.png')
    output = sys.argv[1] if len(sys.argv) > 1 else default
    size = CELL * SCALE
    sheet = Image.new('RGBA', (len(GLYPHS) * (size + 2) - 2, size), CLEAR)
    left = 0
    for name, shape in GLYPHS.items():
        sheet.paste(draw(shape), (left, 0))
        print('%s: %dpx %dpx %dpx %dpx' % (name, left, 0, size, size))
        left += size + 2
    sheet.save(output, optimize=True)


if __name__ == '__main__':
    main()
