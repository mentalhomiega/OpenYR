#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Writes the colours of the modern menu style's faction tints from one hue per faction.

    python tools/uitheme/make_tokens.py

This writes ui/themes/modern/tint-allied.rcss, tint-soviet.rcss and tint-yuri.rcss, and code/ui/uitinttable.inc, the
same recipe as a table for the tints a mod adds (code/ui/uitheme.cpp derives their colours at run time from the
accent colour the mod gives). Every colour of a tint is a --t- variable, so a mod adds a faction or recolours one by
changing a single hue.
"""

import colorsys
import os

HUES = {'allied': 214, 'soviet': 4, 'yuri': 272}
DESCRIPTIONS = {
    'allied': 'Allied blue',
    'soviet': 'Soviet red, a true red rather than a salmon',
    'yuri': "Yuri's purple",
}

# Each token is (saturation, lightness, alpha); the hue is the faction's. Tinted glass inside a bright
# faction-coloured frame.
RECIPE = {
    'ink': (.45, .030, 1), 'shade-top': (.50, .05, .50), 'shade-bottom': (.50, .03, .88),
    'panel': (.55, .075, .86), 'edge': (.80, .60, 1), 'edge-dim': (.45, .30, 1),
    'caption': (.70, .84, 1), 'text': (.30, .93, 1), 'text-hot': (0, 1, 1),
    'face-top': (.50, .19, 1), 'face-bottom': (.50, .14, 1),
    'hover-top': (.60, .29, 1), 'hover-bottom': (.60, .21, 1),
    'press-top': (.55, .09, 1), 'press-bottom': (.55, .13, 1),
    'accent': (.90, .66, 1), 'accent-strong': (.95, .84, 1),
    'disabled-top': (.10, .11, 1), 'disabled-bottom': (.10, .09, 1), 'disabled-edge': (.10, .21, 1),
    'disabled-text': (.10, .44, 1), 'disabled-check': (.30, .35, 1),
    'field': (.55, .040, .82), 'field-solid': (.55, .040, 1), 'field-list': (.55, .040, .60),
    'select': (.65, .29, 1), 'popup': (.55, .085, 1), 'tooltip': (.55, .085, .95),
    'track': (.45, .15, 1), 'rule': (.45, .20, 1), 'muted': (.30, .70, 1), 'stamp': (.30, .62, 1),
    'column': (.55, .05, .90), 'column-edge': (.50, .27, 1),
    'tab-top': (.50, .17, 1), 'tab-text': (.35, .80, 1), 'tab-active': (.60, .25, 1),
    'frame': (.80, .50, 1), 'backdrop': (.60, .07, .78),
}

# A red as light as the other hues' accents reads as salmon, so the bright tokens of a red hue are darker.
RED_LIGHTNESS = {'accent': -0.15, 'accent-strong': -0.14, 'edge': -0.10, 'frame': -0.06, 'caption': -0.04}

LICENCE = """/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
"""


def is_red(hue):
    return hue % 360 < 20 or hue % 360 > 345


def colour(hue, saturation, lightness, alpha):
    red, green, blue = colorsys.hls_to_rgb(hue / 360.0, lightness, saturation)
    text = '#%02x%02x%02x' % (round(red * 255), round(green * 255), round(blue * 255))
    if alpha < 1:
        text += '%02x' % round(alpha * 255)
    return text


def main():
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    for name, hue in HUES.items():
        lines = [LICENCE,
                 '/* The %s tint. Every colour of the modern menus for this tint is one of these variables;' % name.capitalize(),
                 '   theme.rcss and frames.rcss read them with var(). %s. Written by tools/uitheme/make_tokens.py from' % DESCRIPTIONS[name],
                 '   the hue %g; a mod recolours the menus by replacing this file, or adds a tint in its mod.ini. */' % hue,
                 # A document has no tint class for its first pass, so Yuri's colours stand for a screen with none.
                 'body,\nbody.theme-yuri' if name == 'yuri' else 'body.theme-%s' % name, '{']
        for token, (saturation, lightness, alpha) in RECIPE.items():
            if is_red(hue):
                lightness += RED_LIGHTNESS.get(token, 0)
            lines.append('\t--t-%s: %s;' % (token, colour(hue, saturation, lightness, alpha)))
        lines += ['}', '']
        path = os.path.join(folder, 'ui', 'themes', 'modern', 'tint-%s.rcss' % name)
        with open(path, 'w', newline='\r\n') as output:
            output.write('\n'.join(lines))

    table = ['// Written by tools/uitheme/make_tokens.py: the recipe of a faction tint, token by token.',
             '// {name, saturation, lightness, alpha, red lightness}. The hue is the tint\'s.']
    for token, (saturation, lightness, alpha) in RECIPE.items():
        values = [saturation, lightness, alpha, RED_LIGHTNESS.get(token, 0)]
        table.append('{"%s", %s},' % (token, ', '.join('%sf' % float(value) for value in values)))
    with open(os.path.join(folder, 'code', 'ui', 'uitinttable.inc'), 'w', newline='\r\n') as output:
        output.write('\n'.join(table) + '\n')


if __name__ == '__main__':
    main()
