#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Draws the nine-slice frames of the modern menu style and the in-game panels into ui/pframes.png.

    python tools/uitheme/make_frames.py            writes ui/pframes.png
    python tools/uitheme/make_frames.py out.png    writes another file

Every frame is grey on transparency, drawn by this script and from no game file: the line is white and the fill a
dark grey, so the image-color of the element that shows it gives the line the faction's colour and the fill a dark
shade of it. The sheet is drawn at SCALE pixels per dp, which the @spritesheet rules declare as their resolution
(ui/themes/modern/frames.rcss for the menus, ui/hud.rcss for the in-game panels). The sprite boxes in those rules are
the ones this script prints; change CUT, LINE or the fills freely, but change a size only together with the boxes.
"""

import os
import sys
from PIL import Image, ImageDraw

SCALE = 3       # sheet pixels per dp
SUPER = 4       # supersampling for smooth diagonals

# name: (size, cut, line, gap, fill grey, fill alpha, bar), lengths in dp. The cut is the corner taken off at the
# top right and the bottom left; the gap is a dark line inside the bright one; the bar is a solid strip at the left.
FRAMES = {
    'panel':   (60, 16, 2, 1, 0.115, 0.90, 0),
    'card':    (30, 6, 1, 0, 0.075, 0.70, 0),
    'btn':     (30, 7, 1, 0, 0.30, 1.0, 0),
    'btn-on':  (30, 7, 1, 0, 0.13, 1.0, 0),
    'btn-pri': (30, 7, 1, 0, 0.55, 1.0, 5),
    # The in-game panels' frame with a clear middle, and the shape of its fill in white, for a fill the game colours
    # itself at the Sidebar opacity.
    'hud-line': (30, 7, 2, 1, 0.0, 0.0, 0),
    'hud-fill': (30, 7, 0, 0, 1.0, 1.0, 0),
}


# The panel's frame over a solid fill, for a window that stands on a panel. It follows the stripe on the sheet, so the boxes above keep their places.
WINDOW = (60, 16, 2, 1, 0.075, 1.0, 0)


# The color stripe at a button's left: the inside of the 'btn' frame up to where the cut corner ends, in white. Sheet pixels.
STRIPE_WIDTH = 22


def shape(size, cut, inset):
    c = max(cut - inset * 0.586, 0)
    low, high = inset, size - inset
    return [(low, low), (high - c, low), (high, low + c), (high, high), (low + c, high), (low, high - c)]


def draw(size, cut, line, gap, grey, alpha, bar):
    k = SCALE * SUPER
    image = Image.new('RGBA', (size * k, size * k), (0, 0, 0, 0))
    pen = ImageDraw.Draw(image)

    def fill(inset, colour):
        pen.polygon([(x * k, y * k) for x, y in shape(size, cut, inset)], fill=colour)

    fill(0, (255, 255, 255, 255))
    if gap:
        fill(line, (0, 0, 0, 235))
    # The fill replaces what is under it, so a translucent fill shows the screen and not the line's white.
    level = round(grey * 255)
    mask = Image.new('L', image.size, 0)
    ImageDraw.Draw(mask).polygon([(x * k, y * k) for x, y in shape(size, cut, line + gap)], fill=255)
    image.paste((level, level, level, round(alpha * 255)), (0, 0), mask)
    if bar:
        pen = ImageDraw.Draw(image)
        pen.rectangle([0, 0, bar * k - 1, (size - cut) * k], fill=(255, 255, 255, 255))
    return image.resize((size * SCALE, size * SCALE), Image.LANCZOS)


def draw_stripe():
    size, cut, line = FRAMES['btn'][:3]
    k = SCALE * SUPER
    image = Image.new('RGBA', (size * k, size * k), (255, 255, 255, 0))
    ImageDraw.Draw(image).polygon([(x * k, y * k) for x, y in shape(size, cut, line)], fill=(255, 255, 255, 255))
    return image.resize((size * SCALE, size * SCALE), Image.LANCZOS).crop((0, 0, STRIPE_WIDTH, size * SCALE))


def main():
    default = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ui', 'pframes.png')
    output = sys.argv[1] if len(sys.argv) > 1 else default
    width = sum(frame[0] for frame in FRAMES.values()) * SCALE + len(FRAMES) * 2 + STRIPE_WIDTH + 2 + WINDOW[0] * SCALE
    height = max(frame[0] for frame in FRAMES.values()) * SCALE
    sheet = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    left = 0
    for name, frame in FRAMES.items():
        sheet.paste(draw(*frame), (left, 0))
        print('%s: %dpx %dpx %dpx %dpx' % (name, left, 0, frame[0] * SCALE, frame[0] * SCALE))
        left += frame[0] * SCALE + 2
    stripe = draw_stripe()
    sheet.paste(stripe, (left, 0))
    print('btn-stripe: %dpx %dpx %dpx %dpx' % (left, 0, stripe.width, stripe.height))
    left += stripe.width + 2
    sheet.paste(draw(*WINDOW), (left, 0))
    print('window: %dpx %dpx %dpx %dpx' % (left, 0, WINDOW[0] * SCALE, WINDOW[0] * SCALE))
    sheet.save(output, optimize=True)


if __name__ == '__main__':
    main()
