#!/usr/bin/env python3
"""Writes the title bar buttons of Freesbee's labwc themes: freesbee
(config/labwc-theme) and freesbee-dark (config/labwc-theme-dark).

The icons are Phosphor's, as in Freesbee's apps: the glyphs are taken from
Mahina's Phosphor-Regular.ttf, the weight of every other glyph in a window,
and saved as SVG, one file per button for the focused window ("-active") and the
others ("-inactive"), in each theme's colors. labwc draws an SVG over the whole button (window.button.width ×
height in themerc), so the glyph is drawn at ICON px in the middle of BUTTON.

The hover icons ("_hover") have the hover background behind the glyph. Without
them labwc paints window.button.hover.bg.color over the icon, which hides it
unless that color is see-through.

Needs fontTools. Run it again after changing a color or size here or in
the themercs, and commit the SVG files:

    python3 tools/labwc-theme-icons.py <mahina>/assets/fonts/Phosphor-Regular.ttf
"""

import os
import sys

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

BUTTON = 26          # window.button.width and height in themerc
ICON = 20            # the glyph's size inside it: FreesbeeTheme.iconMd, as for any button
HOVER_RADIUS = 6     # window.button.hover.bg.corner-radius in the themercs
THEMES = {           # directory under config/: the theme's colors
    "labwc-theme": {
        # window.(in)active.button.unpressed.image.color in its themerc
        "active": "#2E3846",
        "inactive": "#9AA3AE",
        # The hover background, and the glyph on it in either window.
        "hover": "#D5DAE1",
        "hover_glyph": "#2E3846",
    },
    "labwc-theme-dark": {
        "active": "#C3CBD5",
        "inactive": "#6B7480",
        "hover": "#2A3A50",
        "hover_glyph": "#EEF1F4",
    },
}
BUTTONS = {          # labwc's name: (Phosphor's code point in Mahina's Icons.qml,
                     #                downward shift in font units)
    "iconify": (0xE32A, 352),     # minus, moved down to the bottom: the window
                                  # goes down to the bottom bar
    "max": (0xE0A6, 0),           # arrowsOutSimple: the window grows to the screen
    "max_toggled": (0xE09E, 0),   # arrowsInSimple: maximized, shrink it back
    "close": (0xE4F6, 0),         # x
}

CONFIG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), os.pardir, "config")


def glyph_path(font, codepoint, shift=0):
    """The glyph's outline as SVG path data, ICON px wide, centered in BUTTON
    (moved down by shift font units)."""
    name = font.getBestCmap()[codepoint]
    glyphs = font.getGlyphSet()
    em = font["head"].unitsPerEm
    ascent = font["hhea"].ascent
    descent = font["hhea"].descent
    scale = ICON / em
    offset = (BUTTON - ICON) / 2
    # Font units go up from the baseline; SVG goes down from the top. The em
    # box spans ascent to descent, which Phosphor sets to exactly one em.
    top = ascent - (ascent - descent - em) / 2
    pen = SVGPathPen(glyphs, ntos=lambda v: ("%.3f" % v).rstrip("0").rstrip("."))
    glyphs[name].draw(TransformPen(pen, (scale, 0, 0, -scale, offset, offset + (top + shift) * scale)))
    return pen.getCommands()


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    font = TTFont(sys.argv[1])
    for theme, colors in THEMES.items():
        for button, (codepoint, shift) in BUTTONS.items():
            write_button(theme, colors, button, glyph_path(font, codepoint, shift))


def write_button(theme, colors, button, path):
    for state in ("active", "inactive"):
        for hover in (False, True):
            background = (
                f'  <rect width="{BUTTON}" height="{BUTTON}" rx="{HOVER_RADIUS}" fill="{colors["hover"]}"/>\n'
                if hover else ""
            )
            svg = (
                '<?xml version="1.0" encoding="UTF-8"?>\n'
                "<!-- Freesbee's labwc theme: written by tools/labwc-theme-icons.py from\n"
                "     Phosphor Icons (MIT License, Copyright (c) 2020 Phosphor Icons). -->\n"
                f'<svg xmlns="http://www.w3.org/2000/svg" width="{BUTTON}" height="{BUTTON}" '
                f'viewBox="0 0 {BUTTON} {BUTTON}">\n'
                f"{background}"
                # On hover the glyph is the same in either window, so it
                # shows on the hover background.
                f'  <path fill="{colors["hover_glyph"] if hover else colors[state]}" d="{path}"/>\n'
                "</svg>\n"
            )
            name = f"{button}_hover-{state}.svg" if hover else f"{button}-{state}.svg"
            out = os.path.join(CONFIG_DIR, theme, name)
            with open(out, "w") as f:
                f.write(svg)
            print(os.path.relpath(out))


if __name__ == "__main__":
    main()
