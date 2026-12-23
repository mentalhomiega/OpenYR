"""Draws the modern in-game interface's button icons and readout symbols into ui/.

Each icon sheet holds three square frames: normal, pressed and disabled. The modern panel's
sheets are HUD<side><code>.png at the gadgets' size and HUD<side><code>-large.png three times
as large; the classic panel art's are HUD<side><code>-classic-large.png. The styles:

  gloss    a glossy tile in the side's colour inside a steel rim, with a recessed glyph. The
           pressed frame is lit and one pixel lower. The disabled frame keeps the side's hue:
           a dark tile without the gloss and with a dim glyph, so it differs in brightness and
           in shape and still belongs to the set. The modern sheets' style.
  glass    a dark tile inside a rim in the side's colour, with a bright glyph. The pressed
           frame is the gloss style's lit tile. For a look whose tabs should read apart from
           the buttons (--tabs glass).
  flat     a flat tile in the side's colour with a bright glyph, the earlier modern style
           (--style flat).
  classic  the gloss tile with a grey disabled frame, after Yuri's Revenge's sidebar buttons.
           The classic sheets' style, which no option changes.

The game resizes a large sheet to the button's size on the screen. The readout symbols
(hudglyph-*-large.png) are single pictures used the same way.

    python tools/hudicons/make_hud_icons.py                    writes the shipped set into ui/
    python tools/hudicons/make_hud_icons.py --out <folder>     writes the modern sheets elsewhere
    python tools/hudicons/make_hud_icons.py --style flat --tabs glass --out <folder>
"""
import argparse
import math
import os
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageFont

SS = 8      # supersampling factor
LARGE = 3   # the large sheets' size, in multiples of the gadgets' size

SIDES = {
    'allied': {'base': (40, 110, 235), 'light': (150, 215, 255), 'dark': (10, 30, 120), 'glyph': (8, 22, 90), 'flat': (72, 128, 200)},
    'soviet': {'base': (205, 40, 30), 'light': (255, 170, 140), 'dark': (95, 10, 8), 'glyph': (70, 6, 6), 'flat': (196, 52, 40)},
    'yuri':   {'base': (150, 55, 215), 'light': (225, 170, 255), 'dark': (60, 15, 100), 'glyph': (45, 8, 75), 'flat': (150, 72, 196)},
}

def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))

def scaled(colour, factor):
    return tuple(max(0, min(255, int(round(v * factor)))) for v in colour)

def rounded_mask(w, h, r):
    m = Image.new('L', (w, h), 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, w - 1, h - 1), r, fill=255)
    return m

def gradient(w, h, top, bottom):
    img = Image.new('RGBA', (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        d.line((0, y, w, y), fill=lerp(top, bottom, y / max(1, h - 1)) + (255,))
    return img

def layer(mask, colour, alpha=255):
    img = Image.new('RGBA', mask.size, colour + (0,))
    img.putalpha(mask.point(lambda v: v * alpha // 255))
    return img


# ---- The classic look -------------------------------------------------------------------

def tile(w, h, side, radius=4):
    """A glossy bevelled tile in the side colour, w x h final pixels, as an RGBA image at SS scale."""
    c = SIDES[side]
    W, H, R = w * SS, h * SS, radius * SS
    # Steel rim.
    rim = gradient(W, H, (225, 230, 240), (70, 75, 90))
    rim.putalpha(rounded_mask(W, H, R))
    # Face with a vertical gradient: light at the top, the side colour, dark at the base.
    inset = SS * 1
    fw, fh = W - 2 * inset, H - 2 * inset
    face = Image.new('RGBA', (fw, fh))
    d = ImageDraw.Draw(face)
    for y in range(fh):
        t = y / (fh - 1)
        col = lerp(c['light'], c['base'], t / 0.45) if t < 0.45 else lerp(c['base'], c['dark'], (t - 0.45) / 0.55)
        d.line((0, y, fw, y), fill=col + (255,))
    face.putalpha(rounded_mask(fw, fh, max(R - inset, SS)))
    # Gloss: a soft white band over the top half.
    gloss = Image.new('L', (fw, fh), 0)
    ImageDraw.Draw(gloss).rounded_rectangle((SS, SS, fw - SS, fh * 0.48), max(R - inset - SS, SS), fill=70)
    gloss = gloss.filter(ImageFilter.GaussianBlur(SS * 0.6))
    white = Image.new('RGBA', (fw, fh), (255, 255, 255, 0))
    white.putalpha(ImageChops.multiply(gloss, face.getchannel('A')))
    face = Image.alpha_composite(face, white)
    rim.alpha_composite(face, (inset, inset))
    return rim

def recess(img, glyph_mask, side):
    """Sets a glyph into the tile: dark fill, a light lip below-right, a dark shadow above-left."""
    c = SIDES[side]
    off = max(1, SS // 2)
    lip = ImageChops.offset(glyph_mask, off, off)
    shadow = ImageChops.offset(glyph_mask, -off, -off)
    for mask, col, alpha in ((lip, c['light'], 200), (shadow, (0, 0, 0), 120), (glyph_mask, c['glyph'], 255)):
        img.alpha_composite(layer(mask, col, alpha))
    return img

def classic_pressed(img):
    """The pressed frame: lit, and one pixel lower, as a Yuri's Revenge button that is on."""
    lit = Image.eval(img.convert('RGB'), lambda v: min(255, v * 5 // 4 + 56)).convert('RGBA')
    lit.putalpha(img.getchannel('A'))
    out = Image.new('RGBA', img.size, (0, 0, 0, 0))
    out.alpha_composite(lit, (0, SS))
    return out

def classic_disabled(img):
    """The disabled frame: grey and dim."""
    grey = img.convert('L').point(lambda v: v * 3 // 5).convert('RGBA')
    grey.putalpha(img.getchannel('A'))
    return grey

def classic_frames(kind, size, side):
    normal = recess(tile(size, size, side), glyph(kind, size * SS, size * SS), side)
    return normal, classic_pressed(normal), classic_disabled(normal)


# ---- The gloss and glass styles -----------------------------------------------------------

def dark_tile(size, side, rim_top, rim_bottom, radius=4):
    """A tile without gloss: a rim shaded from top to bottom round a dark face in the side's hue."""
    c = SIDES[side]
    W, R = size * SS, radius * SS
    rim = gradient(W, W, rim_top, rim_bottom)
    rim.putalpha(rounded_mask(W, W, R))
    face = gradient(W - 2 * SS, W - 2 * SS, lerp(c['dark'], (0, 0, 0), 0.35), lerp(c['dark'], (0, 0, 0), 0.62))
    face.putalpha(rounded_mask(W - 2 * SS, W - 2 * SS, R - SS))
    rim.alpha_composite(face, (SS, SS))
    return rim

def gloss_disabled(kind, size, side):
    """The disabled frame in the side's hue: a dark tile, no gloss, and the glyph a dim shade of the hue."""
    c = SIDES[side]
    mask = glyph(kind, size * SS, size * SS)
    img = dark_tile(size, side, (96, 100, 110), (40, 43, 52))
    off = max(1, SS // 2)
    img.alpha_composite(layer(ImageChops.offset(mask, -off, -off), (0, 0, 0), 170))
    img.alpha_composite(layer(mask, lerp(c['base'], c['dark'], 0.45)))
    return img

def gloss_frames(kind, size, side):
    normal, pressed, _ = classic_frames(kind, size, side)
    return normal, pressed, gloss_disabled(kind, size, side)

def glass_frames(kind, size, side):
    c = SIDES[side]
    W = size * SS
    mask = glyph(kind, W, W)
    normal = dark_tile(size, side, lerp(c['base'], c['light'], 0.35), c['base'])
    normal.alpha_composite(layer(ImageChops.offset(mask, 0, SS), (0, 0, 0), 150))
    normal.alpha_composite(layer(mask, lerp(c['light'], (255, 255, 255), 0.6)))
    disabled = dark_tile(size, side, (70, 74, 84), (40, 43, 52))
    disabled.alpha_composite(layer(mask, lerp(c['dark'], (110, 114, 124), 0.5)))
    return normal, gloss_frames(kind, size, side)[1], disabled


# ---- The modern look --------------------------------------------------------------------

def flat_tile(size, rim, top, bottom, lip, radius=4):
    """A tile with a one-pixel rim, a face shaded from top to bottom and a one-pixel lip of light under the rim's top edge."""
    W, R = size * SS, radius * SS
    img = Image.new('RGBA', (W, W), rim + (0,))
    img.putalpha(rounded_mask(W, W, R))
    face = gradient(W - 2 * SS, W - 2 * SS, top, bottom)
    face.putalpha(rounded_mask(W - 2 * SS, W - 2 * SS, R - SS))
    img.alpha_composite(face, (SS, SS))
    if lip is not None:
        band = Image.new('L', (W, W), 0)
        ImageDraw.Draw(band).rounded_rectangle((SS, SS, W - SS - 1, W - SS - 1), R - SS, fill=255)
        inner = Image.new('L', (W, W), 0)
        ImageDraw.Draw(inner).rounded_rectangle((SS, 2 * SS, W - SS - 1, W - 1), R - SS, fill=255)
        img.alpha_composite(layer(ImageChops.subtract(band, inner), lip[:3], lip[3]))
    return img

def modern_frames(kind, size, side):
    c = SIDES[side]['flat']
    white = (255, 255, 255)
    W = size * SS
    mask = glyph(kind, W, W)

    normal = flat_tile(size, scaled(c, 0.30), scaled(c, 0.74), scaled(c, 0.46), lerp(c, white, 0.45) + (150,))
    normal.alpha_composite(layer(ImageChops.offset(mask, 0, SS), (0, 0, 0), 115))
    normal.alpha_composite(layer(mask, (242, 245, 250)))

    # Bright, with the glyph dark and one pixel lower: a button held down, a mode that is on, the tab shown.
    pressed = flat_tile(size, lerp(c, white, 0.85), lerp(c, white, 0.50), lerp(c, white, 0.72), None)
    shade = Image.new('L', (W, W), 0)
    ImageDraw.Draw(shade).rounded_rectangle((SS, SS, W - SS - 1, 2 * SS), 0, fill=255)
    pressed.alpha_composite(layer(shade, scaled(c, 0.5), 110))
    low = ImageChops.offset(mask, 0, SS)
    ImageDraw.Draw(low).rectangle((0, 0, W, SS - 1), fill=0)
    pressed.alpha_composite(layer(low, scaled(c, 0.16)))

    disabled = flat_tile(size, (52, 56, 64), (33, 36, 42), (26, 28, 33), None)
    disabled.alpha_composite(layer(mask, (96, 100, 108)))
    return normal, pressed, disabled


# ---- Glyphs ------------------------------------------------------------------------------

def glyph(kind, W, H):
    m = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(m)
    s = min(W, H)
    cx, cy = W / 2, H / 2
    u = s / 28.0  # glyphs are laid out on a 28-unit square
    def P(x, y):
        return (cx + (x - 14) * u, cy + (y - 14) * u)
    if kind == 'build':  # a house: a roof standing clear of the walls, and a door
        d.polygon([P(3.4, 13.6), P(14, 4.4), P(24.6, 13.6), P(22.6, 15.9), P(14, 8.5), P(5.4, 15.9)], fill=255)
        d.polygon([P(7.6, 15.6), P(14, 10.1), P(20.4, 15.6), P(20.4, 23), P(7.6, 23)], fill=255)
        d.rectangle((*P(12.1, 17.2), *P(15.9, 23)), fill=0)
    elif kind == 'defense':  # a shield: a rim round a solid heart
        def ring(scale):
            return [P(14 + (x - 14) * scale, 13.6 + (y - 13.6) * scale) for x, y in ((14, 4), (22.6, 7.2), (21.6, 16.4), (14, 24), (6.4, 16.4), (5.4, 7.2))]
        d.polygon(ring(1.0), fill=255)
        d.polygon(ring(0.74), fill=0)
        d.polygon(ring(0.48), fill=255)
    elif kind == 'infantry':  # a soldier
        d.ellipse((*P(11.2, 3.8), *P(16.8, 9.4)), fill=255)
        d.rounded_rectangle((*P(8.6, 10.4), *P(19.4, 17.4)), 2.4 * u, fill=255)
        d.rectangle((*P(10.2, 16), *P(13.3, 24)), fill=255)
        d.rectangle((*P(14.7, 16), *P(17.8, 24)), fill=255)
    elif kind == 'vehicle':  # a tank in profile
        d.rounded_rectangle((*P(4, 15), *P(24, 21)), 3 * u, fill=255)
        d.rounded_rectangle((*P(8, 11), *P(18, 15.5)), 1.5 * u, fill=255)
        d.rectangle((*P(17, 12.2), *P(25, 13.8)), fill=255)
        for x in (8, 12, 16, 20):
            d.ellipse((*P(x - 1.3, 16.7), *P(x + 1.3, 19.3)), fill=0)
    elif kind == 'repair':  # a wrench
        d.line((P(8, 20), P(18, 10)), fill=255, width=int(3.2 * u))
        d.ellipse((*P(15, 5), *P(23, 13)), fill=255)
        d.ellipse((*P(18.5, 6.5), *P(22.5, 10.5)), fill=0)
        d.polygon([P(19.5, 4.5), P(24, 9), P(21, 9), P(19.5, 7.5)], fill=0)
        d.ellipse((*P(5.5, 17.5), *P(10.5, 22.5)), fill=255)
    elif kind == 'sell':  # a dollar sign
        d.arc((*P(8, 6), *P(20, 15)), 90, 360, fill=255, width=int(2.6 * u))
        d.arc((*P(8, 13), *P(20, 22)), 270, 540, fill=255, width=int(2.6 * u))
        d.line((P(14, 3.5), P(14, 24.5)), fill=255, width=int(2.2 * u))
    elif kind == 'power':  # a lightning bolt
        d.polygon([P(16.5, 3.5), P(7.5, 15.5), P(13, 15.5), P(10.5, 24.5), P(20.5, 11.5), P(15, 11.5)], fill=255)
    elif kind == 'support':  # a lightning bolt inside a ring, for the superweapon tab
        d.ellipse((*P(3.5, 3.5), *P(24.5, 24.5)), outline=255, width=int(2 * u))
        d.polygon([P(15.5, 7), P(9.5, 15), P(13.2, 15), P(11.5, 21.5), P(18.5, 12.8), P(14.8, 12.8)], fill=255)
    elif kind == 'beacon':  # an arrow down onto a marker ring
        d.ellipse((*P(5, 16.5), *P(23, 24.5)), outline=255, width=int(2.4 * u))
        d.rectangle((*P(12.4, 3.5), *P(15.6, 13)), fill=255)
        d.polygon([P(8, 11.5), P(20, 11.5), P(14, 19)], fill=255)
    elif kind == 'options':  # a cog
        points = []
        for i in range(8):
            a = math.pi * 2 * i / 8
            for r, da in ((8, -0.36), (11, -0.2), (11, 0.2), (8, 0.36)):
                points.append(P(14 + r * math.cos(a + da), 14 + r * math.sin(a + da)))
        d.polygon(points, fill=255)
        d.ellipse((*P(9.8, 9.8), *P(18.2, 18.2)), fill=0)
    elif kind in ('team1', 'team2', 'team3'):  # the team number
        try:
            font = ImageFont.truetype('arialbd.ttf', int(19 * u))
        except OSError:
            font = ImageFont.load_default()
        d.text(P(14, 14.5), kind[-1], fill=255, font=font, anchor='mm')
    elif kind == 'typeselect':  # a grid of units, as Yuri's Revenge's button
        for gx in (8, 14, 20):
            for gy in (8, 14, 20):
                d.rounded_rectangle((*P(gx - 2.3, gy - 2.3), *P(gx + 2.3, gy + 2.3)), 1 * u, fill=255)
    elif kind == 'deploy':  # four arrows pointing out
        for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
            tip = P(14 + dx * 10, 14 + dy * 10)
            d.polygon([tip, P(14 + dx * 10, 14 + dy * 4), P(14 + dx * 4, 14 + dy * 10)], fill=255)
            d.line((P(14 + dx * 2.5, 14 + dy * 2.5), P(14 + dx * 7.5, 14 + dy * 7.5)), fill=255, width=int(2.6 * u))
    elif kind == 'attackmove':  # a crosshair
        d.ellipse((*P(6.5, 6.5), *P(21.5, 21.5)), outline=255, width=int(2.4 * u))
        for a, b in (((14, 3), (14, 10)), ((14, 18), (14, 25)), ((3, 14), (10, 14)), ((18, 14), (25, 14))):
            d.line((P(*a), P(*b)), fill=255, width=int(2.4 * u))
        d.ellipse((*P(12.3, 12.3), *P(15.7, 15.7)), fill=255)
    elif kind == 'guard':  # a shield with a bar
        d.polygon([P(14, 5), P(22, 8), P(21, 16), P(14, 23), P(7, 16), P(6, 8)], fill=255)
        d.polygon([P(14, 8.5), P(19, 10.3), P(18.4, 15.5), P(14, 19.5)], fill=0)
    elif kind == 'stop':  # an octagon
        pts = [P(14 + 9.5 * math.cos(math.pi / 8 + i * math.pi / 4), 14 + 9.5 * math.sin(math.pi / 8 + i * math.pi / 4)) for i in range(8)]
        d.polygon(pts, fill=255)
        d.rectangle((*P(9.5, 12.6), *P(18.5, 15.4)), fill=0)
    elif kind == 'planning':  # a route of waypoints ending in a flag
        d.line((P(5, 22), P(12, 15), P(17, 19), P(21, 11)), fill=255, width=int(2 * u), joint='curve')
        for x, y in ((5, 22), (12, 15), (17, 19)):
            d.ellipse((*P(x - 2.4, y - 2.4), *P(x + 2.4, y + 2.4)), fill=255)
        d.line((P(21, 4), P(21, 13)), fill=255, width=int(2 * u))
        d.polygon([P(21.5, 4), P(26, 6.3), P(21.5, 8.6)], fill=255)
    elif kind == 'cheer':  # a star
        pts = [P(14 + (10.5 if i % 2 == 0 else 4.4) * math.cos(-math.pi / 2 + i * math.pi / 5), 14.8 + (10.5 if i % 2 == 0 else 4.4) * math.sin(-math.pi / 2 + i * math.pi / 5)) for i in range(10)]
        d.polygon(pts, fill=255)
    elif kind == 'players':  # two people, the second behind the first
        def person(x, y, colour, grow=0.0):
            d.ellipse((*P(x - 3.4 - grow, y - 3.4 - grow), *P(x + 3.4 + grow, y + 3.4 + grow)), fill=colour)
            d.rounded_rectangle((*P(x - 6.2 - grow, y + 4.6 - grow), *P(x + 6.2 + grow, y + 17)), (4.6 + grow) * u, fill=colour)
        person(18.6, 7.4, 255)
        person(10.6, 10.0, 0, 1.4)
        person(10.6, 10.0, 255)
        d.rectangle((*P(0, 23.4), *P(28, 28)), fill=0)
    elif kind == 'up':
        d.polygon([P(14, 8), P(22, 19), P(6, 19)], fill=255)
    elif kind == 'down':
        d.polygon([P(6, 9), P(22, 9), P(14, 20)], fill=255)
    return m


# ---- Readout symbols ------------------------------------------------------------------

SYMBOL = 12  # the symbols are laid out on a 12-unit square

def symbol(kind):
    """A readout symbol with a soft dark edge, as an RGBA image at SS scale."""
    W = SYMBOL * SS
    m = Image.new('L', (W, W), 0)
    d = ImageDraw.Draw(m)
    u = SS
    def P(x, y):
        return (x * u, y * u)
    colour = (235, 235, 235)
    if kind == 'credits':  # a dollar sign
        colour = (255, 178, 64)
        d.arc((*P(3, 2.2), *P(9, 6.8)), 80, 360, fill=255, width=int(1.7 * u))
        d.arc((*P(3, 5.2), *P(9, 9.8)), 260, 540, fill=255, width=int(1.7 * u))
        d.rectangle((*P(5.3, 0.6), *P(6.7, 11.4)), fill=255)
    elif kind in ('power', 'power-short'):  # a lightning bolt, in two pieces when the base is short of power
        colour = (64, 208, 128) if kind == 'power' else (240, 64, 52)
        d.polygon([P(7.2, 0.8), P(2.4, 6.6), P(5.4, 6.6), P(4.2, 11.2), P(9.6, 5.0), P(6.4, 5.0)], fill=255)
        if kind == 'power-short':
            d.polygon([P(0, 6.9), P(12, 4.3), P(12, 6.1), P(0, 8.7)], fill=0)
    elif kind == 'up':
        d.polygon([P(6, 1.5), P(10.5, 6.5), P(7.4, 6.5), P(7.4, 10.5), P(4.6, 10.5), P(4.6, 6.5), P(1.5, 6.5)], fill=255)
    elif kind == 'down':
        d.polygon([P(6, 10.5), P(10.5, 5.5), P(7.4, 5.5), P(7.4, 1.5), P(4.6, 1.5), P(4.6, 5.5), P(1.5, 5.5)], fill=255)
    img = Image.new('RGBA', (W, W), (0, 0, 0, 0))
    edge = m.filter(ImageFilter.MaxFilter(2 * (SS // 2) + 1)).filter(ImageFilter.GaussianBlur(SS * 0.35))
    img.alpha_composite(layer(edge, (0, 0, 0), 170))
    img.alpha_composite(layer(m, colour))
    return img


# The file stem for each icon; the side's letter follows HUD.
ICONS = [('T0', 'build'), ('T1', 'defense'), ('T2', 'infantry'), ('T3', 'vehicle'), ('T4', 'support'),
         ('RP', 'repair'), ('SL', 'sell'), ('PW', 'power'), ('BC', 'beacon'), ('OP', 'options'), ('C1', 'team1'), ('C2', 'team2'), ('C3', 'team3'), ('TS', 'typeselect'), ('DP', 'deploy'),
         ('AM', 'attackmove'), ('GD', 'guard'), ('ST', 'stop'), ('PL', 'planning'), ('CH', 'cheer'),
         ('PR', 'players'), ('UP', 'up'), ('DN', 'down')]
LETTERS = {'allied': 'A', 'soviet': 'S', 'yuri': 'Y'}
SIZES = {'up': 24, 'down': 24}
SYMBOLS = ['credits', 'power', 'power-short', 'up', 'down']


def sheet(frames, size):
    out = Image.new('RGBA', (size * 3, size), (0, 0, 0, 0))
    for index, frame in enumerate(frames):
        out.alpha_composite(frame.resize((size, size), Image.LANCZOS), (index * size, 0))
    return out


STYLES = {'gloss': gloss_frames, 'glass': glass_frames, 'flat': modern_frames}
TABS = ('T0', 'T1', 'T2', 'T3', 'T4')


def write_modern(folder, style='gloss', tabs=None, large_only=False):
    """Writes the modern panel's sheets: every icon in one style, or the tabs in a style of their own."""
    for side, letter in LETTERS.items():
        for stem, kind in ICONS:
            size = SIZES.get(kind, 28)
            frames = STYLES[tabs if (tabs and stem in TABS) else style](kind, size, side)
            if not large_only:
                sheet(frames, size).save(os.path.join(folder, 'HUD%s%s.png' % (letter, stem)), optimize=True)
            sheet(frames, size * LARGE).save(os.path.join(folder, 'HUD%s%s-large.png' % (letter, stem)), optimize=True)


def write_classic(folder):
    for side, letter in LETTERS.items():
        for stem, kind in ICONS:
            size = SIZES.get(kind, 28)
            sheet(classic_frames(kind, size, side), size * LARGE).save(os.path.join(folder, 'HUD%s%s-classic-large.png' % (letter, stem)), optimize=True)


def write_symbols(folder):
    for kind in SYMBOLS:
        size = SYMBOL * LARGE
        symbol(kind).resize((size, size), Image.LANCZOS).save(os.path.join(folder, 'hudglyph-%s-large.png' % kind), optimize=True)


def main():
    parser = argparse.ArgumentParser(description='Draws the modern HUD icon sheets and readout symbols.')
    parser.add_argument('--style', choices=sorted(STYLES), default='gloss', help='the style of the modern sheets')
    parser.add_argument('--tabs', choices=sorted(STYLES), help='another style for the tab icons')
    parser.add_argument('--out', help='write only the modern large sheets into this folder, as a mod ships them')
    args = parser.parse_args()
    if args.out:
        os.makedirs(args.out, exist_ok=True)
        write_modern(args.out, args.style, args.tabs, large_only=True)
        return
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    folder = os.path.join(root, 'ui')
    write_modern(folder, args.style, args.tabs)
    write_classic(folder)
    write_symbols(folder)


if __name__ == '__main__':
    main()
