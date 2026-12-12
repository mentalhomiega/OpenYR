#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Draws the look of the modern in-game panels: the sprites of ui/hudframes.png and the rules of ui/hudlook.rcss.

    python tools/uitheme/make_hud_look.py                           writes the shipped look, Bracket, into ui/
    python tools/uitheme/make_hud_look.py --look plate --out <dir>  writes another look into a folder, as a mod

The build panel and the command bar link hudlook.rcss after hud.rcss and their own sheet, so it holds every rule
that is a matter of taste: the frames of the panel's parts, the wells of the readouts, the cameo slots and the
radar's frame. The layers it styles are in ui/hudpanel.rml and ui/hudcommandbar.rml. Each look is one entry of
LOOKS: the sprites it needs and its rules. A folder written with --out holds mod.ini, hudlook.rcss, hudframes.png
and the icon sheets of the look, so the game shows that look with -MOD=<dir> and the shipped files stay as they are.

The sprites are drawn here and come from no game file. A sprite an element tints (image-color) is white on
transparency; the steel sprites carry their own greys. The sheet is drawn at SCALE pixels per frame pixel, which
the @spritesheet rule declares as its resolution.
"""

import argparse
import os
import re
import sys
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'hudicons'))
from make_frames import SCALE, SUPER, shape  # noqa: E402
import make_hud_icons  # noqa: E402

K = SCALE * SUPER
WHITE = (255, 255, 255, 255)
CLEAR = (0, 0, 0, 0)


def canvas(size):
    return Image.new('RGBA', (size * K, size * K), CLEAR)


def finish(image):
    return image.resize((image.width // SUPER, image.height // SUPER), Image.LANCZOS)


def polygon(image, size, cut, inset, colour):
    ImageDraw.Draw(image).polygon([(x * K, y * K) for x, y in shape(size, cut, inset)], fill=colour)


def cut_line(size, cut, line, inset=0.0):
    """A cut-corner outline with a clear middle."""
    image = canvas(size)
    polygon(image, size, cut, inset, WHITE)
    hole = Image.new('L', image.size, 0)
    ImageDraw.Draw(hole).polygon([(x * K, y * K) for x, y in shape(size, cut, inset + line)], fill=255)
    image.paste(CLEAR, (0, 0), hole)
    return finish(image)


def cut_fill(size, cut):
    image = canvas(size)
    polygon(image, size, cut, 0, WHITE)
    return finish(image)


def solid(size):
    return Image.new('RGBA', (size * SCALE, size * SCALE), WHITE)


def box_line(size, line):
    """A plain rectangle's outline."""
    image = solid(size)
    ImageDraw.Draw(image).rectangle([line * SCALE, line * SCALE, (size - line) * SCALE - 1, (size - line) * SCALE - 1], fill=CLEAR)
    return image


def ticks(size, length, line):
    """Four corner marks, for a slot that waits for a cameo."""
    image = Image.new('RGBA', (size * SCALE, size * SCALE), CLEAR)
    pen = ImageDraw.Draw(image)
    far, long_, thick = size * SCALE, length * SCALE, line * SCALE
    for x in (0, far - long_):
        for y in (0, far - thick):
            pen.rectangle([x, y, x + long_ - 1, y + thick - 1], fill=WHITE)
    for x in (0, far - thick):
        for y in (0, far - long_):
            pen.rectangle([x, y, x + thick - 1, y + long_ - 1], fill=WHITE)
    return image


def steel_frame(size, cut, band):
    """A cut-corner band of brushed steel: light along its top, dark along its base, with a dark line on each side of it."""
    image = canvas(size)
    for y in range(image.height):
        t = y / (image.height - 1)
        level = round(168 - 96 * t)
        ImageDraw.Draw(image).line([(0, y), (image.width, y)], fill=(level, level + 4, level + 12, 255))
    mask = Image.new('L', image.size, 0)
    ImageDraw.Draw(mask).polygon([(x * K, y * K) for x, y in shape(size, cut, 0)], fill=255)
    ImageDraw.Draw(mask).polygon([(x * K, y * K) for x, y in shape(size, cut, band)], fill=0)
    image.putalpha(mask)
    edge = canvas(size)
    polygon(edge, size, cut, 0, (18, 20, 26, 255))
    hole = Image.new('L', image.size, 0)
    ImageDraw.Draw(hole).polygon([(x * K, y * K) for x, y in shape(size, cut, 0.5)], fill=255)
    ImageDraw.Draw(hole).polygon([(x * K, y * K) for x, y in shape(size, cut, band - 0.5)], fill=0)
    ImageDraw.Draw(hole).polygon([(x * K, y * K) for x, y in shape(size, cut, band)], fill=255)
    edge.paste(CLEAR, (0, 0), hole)
    image.alpha_composite(edge)
    return finish(image)


def bevel(size, raised):
    """A one pixel bevel round a clear middle: lit from the top left when raised, from the bottom right when sunk."""
    light, dark = (196, 202, 214, 230), (10, 12, 16, 235)
    first, second = (light, dark) if raised else (dark, light)
    image = Image.new('RGBA', (size * SCALE, size * SCALE), CLEAR)
    pen = ImageDraw.Draw(image)
    far, one = size * SCALE, SCALE
    pen.rectangle([0, far - one, far - 1, far - 1], fill=second)
    pen.rectangle([far - one, 0, far - 1, far - 1], fill=second)
    pen.rectangle([0, 0, far - 1, one - 1], fill=first)
    pen.rectangle([0, 0, one - 1, far - 1], fill=first)
    return image


# Each sprite: its name, the picture, and the edge its nine-slice keeps, in frame pixels.
def sprites_bracket():
    return [('chip-line', cut_line(18, 4, 1), 6), ('chip-fill', cut_fill(18, 4), 6), ('box-line', box_line(9, 1), 3), ('solid', solid(3), 1),
            ('ticks', ticks(18, 5, 1), 6)]


def sprites_plate():
    return [('plate', cut_fill(18, 5), 6), ('line1', cut_line(30, 7, 1), 10), ('solid', solid(3), 1)]


def sprites_steel():
    return [('steel-frame', steel_frame(30, 7, 3), 10), ('accent', cut_line(30, 7, 1, 3), 10), ('sunk', bevel(9, False), 3), ('raised', bevel(9, True), 3),
            ('solid', solid(3), 1)]


COMMON = '''
/* The layers a look gives its sprites. */
.chrome-trim
{
	display: none;
}
.well-fill
{
	decorator: ninepatch(solid, solid-inner);
}
.well-edge,
.well-accent,
.well-trim
{
	display: none;
}
'''

RULES_BRACKET = '''
/* Bracket: the panels stand in the cut-corner frame of the modern menus (hud.rcss), and so does every framed part
   inside them, in a thinner line. Nothing else is boxed: the buttons stand on the panel itself over a rule, the radar
   has one line in the side's colour, and a slot that waits for a cameo shows four corner marks. */
.strip
{
	background-color: transparent;
}
#header
{
	border-bottom: 1em #ffffff26;
}
/* A readout is a chip with the frame's cut corners: the well colour inside a line in the side's colour. */
.well-fill
{
	decorator: ninepatch(chip-fill, chip-fill-inner);
}
.well-accent
{
	display: block;
	decorator: ninepatch(chip-line, chip-line-inner);
}
/* The power bar keeps a plain well with a quiet line, since its pips fill the box. */
#power-well .well-fill
{
	decorator: ninepatch(solid, solid-inner);
}
#power-well .well-accent
{
	display: none;
}
#power-well .well-edge
{
	display: block;
	decorator: ninepatch(box-line, box-line-inner);
}
.cell
{
	border: 1em #000000d8;
	background-color: #000000a0;
}
.cell.empty
{
	border-color: #00000000;
	background-color: #00000040;
}
.cell.empty .cell-socket
{
	display: block;
	left: 0;
	top: 0;
	right: 0;
	bottom: 0;
	border-width: 0;
	decorator: ninepatch(ticks, ticks-inner);
	image-color: #ffffff78;
}
#bezel
{
	border-width: 1em;
	background-color: #000000;
}
.bracket
{
	display: none;
}
'''

RULES_PLATE = '''
/* Plate: one thin cut-corner line round the panel, and each group of parts on a dark plate of its own with the
   frame's cut corners, so the parts read over any ground. A readout has a bar in the side's colour at its left. */
.chrome-edge
{
	decorator: ninepatch(line1, line1-inner);
}
.strip
{
	background-color: transparent;
	decorator: ninepatch(plate, plate-inner);
	image-color: #000000c0;
}
#header
{
	border-bottom-width: 0;
}
.well-accent
{
	display: block;
	right: auto;
	width: 2em;
	decorator: ninepatch(solid, solid-inner);
}
.cell
{
	border: 1em #000000;
	background-color: #000000c8;
}
.cell.empty
{
	border-color: #000000;
	background-color: #000000a0;
}
.cell-socket
{
	display: none;
}
#bezel
{
	border-width: 1em;
	background-color: #000000;
}
'''

RULES_STEEL = '''
/* Steel: the panels stand in a band of brushed steel with the frame's cut corners, after the rims of the buttons,
   with a line in the side's colour inside it. The readouts and the radar are sunk into the panel and the cameo
   slots stand out of it, each by a one pixel bevel. */
.chrome-fill,
.chrome-edge,
.chrome-trim
{
	left: -2em;
	top: -2em;
	right: -2em;
	bottom: -2em;
}
.chrome-edge
{
	decorator: ninepatch(accent, accent-inner);
}
.chrome-trim
{
	display: block;
	decorator: ninepatch(steel-frame, steel-frame-inner);
}
.strip
{
	background-color: #00000060;
}
#header
{
	border-bottom: 1em #ffffff1c;
}
.well-trim
{
	display: block;
	decorator: ninepatch(sunk, sunk-inner);
}
.cell
{
	border-width: 0;
	background-color: #000000b0;
	decorator: ninepatch(raised, raised-inner);
}
.cell.empty
{
	background-color: #00000058;
	decorator: ninepatch(sunk, sunk-inner);
}
.cell-socket
{
	display: none;
}
#bezel
{
	border-width: 1em;
	background-color: #000000;
	decorator: ninepatch(sunk, sunk-inner);
}
.bracket
{
	display: none;
}
'''

# name: (title, sprites, rules, the style of the tab icons, or None for the buttons' own)
LOOKS = {
    'bracket': ('Bracket', sprites_bracket, RULES_BRACKET, None),
    'plate': ('Plate', sprites_plate, RULES_PLATE, 'glass'),
    'steel': ('Steel', sprites_steel, RULES_STEEL, None),
}

HEADER = '''/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
/* The look of the modern in-game panels, "%s". Written by tools/uitheme/make_hud_look.py --look %s; change the look
   there, or replace this file and hudframes.png from a mod. The build panel and the command bar read it after hud.rcss
   and their own sheet. Lengths are in em of the chrome's unit, one pixel of the game's frame (hud.rcss). */
@spritesheet hudframes
{
	src: hudframes.png;
	resolution: %dx;
%s}
'''


def write_look(name, folder):
    title, sprites, rules, _ = LOOKS[name]
    pictures = sprites()
    width = sum(picture.width for _, picture, _ in pictures) + (len(pictures) - 1) * 2
    sheet = Image.new('RGBA', (width, max(picture.height for _, picture, _ in pictures)), CLEAR)
    boxes = ''
    left = 0
    for sprite, picture, edge in pictures:
        sheet.paste(picture, (left, 0))
        boxes += '\t%s: %dpx 0px %dpx %dpx;\n' % (sprite, left, picture.width, picture.height)
        inner = edge * SCALE
        boxes += '\t%s-inner: %dpx %dpx %dpx %dpx;\n' % (sprite, left + inner, inner, picture.width - 2 * inner, picture.height - 2 * inner)
        left += picture.width + 2
    sheet.save(os.path.join(folder, 'hudframes.png'), optimize=True)
    # Each nine-slice keeps its sprite's edge at that many frame pixels, so a line of the sprite is whole window pixels.
    edges = {sprite: edge for sprite, _, edge in pictures}
    rules = re.sub(r'ninepatch\(([\w-]+), \1-inner\)', lambda found: 'ninepatch(%s, %s-inner, %dem)' % (found.group(1), found.group(1), edges[found.group(1)]), COMMON + rules)
    with open(os.path.join(folder, 'hudlook.rcss'), 'w', encoding='utf-8', newline='\n') as out:
        out.write(HEADER % (title, name, SCALE, boxes) + rules)


def main():
    parser = argparse.ArgumentParser(description='Draws the look of the modern in-game panels.')
    parser.add_argument('--look', choices=sorted(LOOKS), default='bracket')
    parser.add_argument('--out', help='write the look into this folder as a mod, with its icon sheets')
    args = parser.parse_args()
    if not args.out:
        write_look(args.look, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ui'))
        return
    os.makedirs(args.out, exist_ok=True)
    write_look(args.look, args.out)
    make_hud_icons.write_modern(args.out, 'gloss', LOOKS[args.look][3])
    with open(os.path.join(args.out, 'mod.ini'), 'w', encoding='utf-8', newline='\n') as out:
        out.write('[Mod]\nName=HUD look: %s\n' % LOOKS[args.look][0])


if __name__ == '__main__':
    main()
