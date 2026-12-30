#!/usr/bin/env python3
"""Writes the places and mimetypes of Freesbee's icon theme
(config/icon-theme), so GTK and Qt apps, their file dialogs and Files draw
the same folders, files and trash as the desktop.

The art is the desktop's (shell/desktop-icons): soft honey folders, full
honey with a navy emblem for the user folders, a white sheet for files, the
grey bin. The emblems and the file types' glyphs are Phosphor's, as on the
desktop: Bold for a folder's emblem, Regular for a file's type. A file's type
colour goes on the sheet's folded corner, where it still reads at 16 px; a
theme icon cannot know the extension the desktop's badge shows.

Needs fontTools. Run it again after changing the desktop's art or the lists
here, and commit the SVG files:

    python3 tools/icon-theme.py <mahina>/assets/fonts
"""

import os
import re
import sys

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), os.pardir)
ART = os.path.join(ROOT, "shell", "desktop-icons")
OUT = os.path.join(ROOT, "config", "icon-theme")
NAVY = "#14283D"

# Phosphor code points, from Mahina's Icons.qml.
HOUSE, DESKTOP, FILE_TEXT, DOWNLOAD = 0xE2C2, 0xE560, 0xE23A, 0xE20C
MUSIC, IMAGE, FILM = 0xE340, 0xE2CA, 0xE792
TEXT, CODE, ARCHIVE, FILE_PDF = 0xE484, 0xE1BC, 0xE00C, 0xE702

# Icon name: emblem (None for a plain folder). The user folders are the XDG
# ones, as Files' sidebar has them.
PLACES = {
    "folder": None,
    "user-home": HOUSE,
    "user-desktop": DESKTOP,
    "folder-documents": FILE_TEXT,
    "folder-download": DOWNLOAD,
    "folder-music": MUSIC,
    "folder-pictures": IMAGE,
    "folder-videos": FILM,
}
# Icon name: (glyph on the sheet, colour). The generic names shared-mime-info gives each
# type (generic-icon), so every type falls back to one of them; the colours
# are the desktop's badges (DesktopIcons.qml).
MIMETYPES = {
    "text-x-generic": (TEXT, "#4A5462"),
    "image-x-generic": (IMAGE, "#2E7D3E"),
    "audio-x-generic": (MUSIC, "#C2417A"),
    "video-x-generic": (FILM, "#D9472F"),
    "application-pdf": (FILE_PDF, "#C4391F"),   # its PDF lettering says it
    "package-x-generic": (ARCHIVE, "#B86E08"),
    "text-x-script": (CODE, "#6E48D8"),
    "application-x-generic": (None, "#4A5462"),  # a blank sheet
}

HEADER = ("<!-- Freesbee's icon theme: written by tools/icon-theme.py from the desktop's art\n"
          "     and Phosphor Icons (MIT License, Copyright (c) 2020 Phosphor Icons). -->\n")


def glyph(font, codepoint, size, cx, cy, colour):
    """A Phosphor glyph as an SVG path, size units wide, centred on cx, cy."""
    name = font.getBestCmap()[codepoint]
    glyphs = font.getGlyphSet()
    em = font["head"].unitsPerEm
    ascent, descent = font["hhea"].ascent, font["hhea"].descent
    scale = size / em
    top = ascent - (ascent - descent - em) / 2
    pen = SVGPathPen(glyphs, ntos=lambda v: ("%.2f" % v).rstrip("0").rstrip("."))
    x, y = cx - size / 2, cy - size / 2
    glyphs[name].draw(TransformPen(pen, (scale, 0, 0, -scale, x, y + top * scale)))
    return f'  <path fill="{colour}" d="{pen.getCommands()}"/>\n'


def art(name):
    """The shapes inside one of the desktop's SVGs, without its comment."""
    with open(os.path.join(ART, name)) as f:
        body = f.read()
    body = re.sub(r"<!--.*?-->\s*", "", body, flags=re.S)
    return body[body.index(">") + 1:body.rindex("</svg>")].strip("\n") + "\n"


def write(context, name, body):
    path = os.path.join(OUT, context, name + ".svg")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64">\n'
                + HEADER + body + "</svg>\n")
    print(os.path.relpath(path, ROOT))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    bold = TTFont(os.path.join(sys.argv[1], "Phosphor-Bold.ttf"))
    regular = TTFont(os.path.join(sys.argv[1], "Phosphor-Regular.ttf"))

    # The emblem sits on the middle of the front, as PlaceIcon draws it.
    for name, emblem in PLACES.items():
        if emblem is None:
            write("places", name, art("folder.svg"))
        else:
            write("places", name, art("folder-place.svg") + glyph(bold, emblem, 19.2, 32, 37.8, NAVY))
    write("places", "user-trash", art("trash.svg"))
    write("places", "user-trash-full", art("trash-full.svg"))
    # Directories, for apps that look them up by type.
    write("mimetypes", "inode-directory", art("folder.svg"))

    sheet = art("document.svg")
    for name, (code, colour) in MIMETYPES.items():
        # The folded corner in the type's colour.
        corner = sheet.replace('fill="#E4E8EE"', f'fill="{colour}"')
        write("mimetypes", name, corner + (glyph(regular, code, 23, 32, 30, NAVY) if code else ""))


if __name__ == "__main__":
    main()
