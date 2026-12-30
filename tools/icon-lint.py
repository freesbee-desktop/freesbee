#!/usr/bin/env python3
"""Checks Freesbee app icons (freesbee-*.svg) against the rules in the
guidelines' design.md, "App icons".

    python3 tools/icon-lint.py [--strict] [icon.svg | dir ...]

With no paths it checks every freesbee-*.svg under the current directory.

With --strict, as CI runs it, any broken rule fails the run. Without it only
the 64 viewBox, the plate and the palette fail, and the drawing rules
(strokes, keylines, ink and honey) are warnings: for an icon still being
drawn.

The drawing rules are measured on a 256 px render, with rsvg-convert
(librsvg) or ImageMagick, whichever is installed; without either they are
skipped, with a note. Needs nothing beyond Python's standard library.

Copy this file unchanged from the guidelines' templates/ into a repository's
tools/; a change starts there.
"""

import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
import zlib

PLATE = "#1B3552"
PALETTE = {
    PLATE: "plate",
    "#14283D": "inset",
    "#FFFFFF": "white",
    "#EEF1F4": "paper",
    "#F5B700": "honey",
}
STROKES = {2.0, 3.0}         # 3 for outlines, 2 for inner detail
KEYLINES = {                 # width, height, on the 64 grid
    "square": (40, 40),
    "circle": (44, 44),
    "landscape": (44, 36),
    "portrait": (36, 44),
}
INK = (15.0, 30.0)           # share of the plate the glyph covers, %
HONEY = 100 / 3              # most of the glyph that may be honey, %
SIZE = 256                   # render size for the measurements


def colour(value):
    """A colour attribute in #RRGGBB upper case, or None for none and urls."""
    value = value.strip()
    if not value.startswith("#"):
        return None
    hex_ = value[1:]
    if len(hex_) in (3, 4):
        hex_ = "".join(c * 2 for c in hex_[:3])
    return "#" + hex_[:6].upper()


def attributes(element):
    """The element's presentation attributes, style="" included."""
    attrs = {k.split("}")[-1]: v for k, v in element.attrib.items()}
    for decl in attrs.get("style", "").split(";"):
        if ":" in decl:
            k, v = decl.split(":", 1)
            attrs[k.strip()] = v.strip()
    return attrs


def number(value, default=0.0):
    try:
        return float(re.sub(r"px$", "", value))
    except (TypeError, ValueError):
        return default


def check_structure(root):
    """Errors and warnings from the SVG itself."""
    errors, warnings = [], []
    if root.get("viewBox", "").split() != ["0", "0", "64", "64"]:
        errors.append(f'viewBox is "{root.get("viewBox")}", not "0 0 64 64"')

    shapes = [e for e in root.iter() if e.tag.split("}")[-1] in
              ("rect", "path", "circle", "ellipse", "polygon", "polyline", "line")]
    first = attributes(shapes[0]) if shapes else {}
    is_plate = (shapes and shapes[0].tag.endswith("rect")
                and number(first.get("x")) == 0 and number(first.get("y")) == 0
                and number(first.get("width")) == 64 and number(first.get("height")) == 64
                and number(first.get("rx")) == 16
                and colour(first.get("fill", "")) == PLATE)
    if not is_plate:
        errors.append(f'the first shape is not the plate: <rect width="64" height="64" rx="16" fill="{PLATE}"/>')

    seen = set()
    for element in root.iter():
        tag = element.tag.split("}")[-1]
        if tag in ("linearGradient", "radialGradient", "filter", "image"):
            errors.append(f"<{tag}>: icons are flat shapes in the palette")
        attrs = attributes(element)
        for key in ("fill", "stroke", "stop-color"):
            c = colour(attrs.get(key, ""))
            if c and c not in PALETTE and c not in seen:
                seen.add(c)
                errors.append(f"{key} {c} is not in the palette ({', '.join(PALETTE)})")
        if "stroke-width" in attrs and attrs.get("stroke", "none") != "none":
            width = number(attrs["stroke-width"], -1)
            if width not in STROKES:
                warnings.append(f"stroke-width {attrs['stroke-width']}: strokes are 3 (outlines) or 2 (detail)")
    return errors, sorted(set(warnings))


def render(path):
    """The icon as SIZE x SIZE RGBA rows, or None without a renderer."""
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, "icon.png")
        if shutil.which("rsvg-convert"):
            cmd = ["rsvg-convert", "-w", str(SIZE), "-h", str(SIZE), "-o", out, path]
        elif shutil.which("magick"):
            cmd = ["magick", "-background", "none", "-density", "384", path,
                   "-resize", f"{SIZE}x{SIZE}", "PNG32:" + out]
        else:
            return None
        subprocess.run(cmd, check=True, capture_output=True)
        with open(out, "rb") as f:
            return decode_png(f.read())


def decode_png(data):
    """RGBA rows from an 8-bit, non-interlaced RGB or RGBA PNG."""
    pos, idat, width = 8, b"", 0
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        chunk = data[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            width, height, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", chunk)
            if depth != 8 or ctype not in (2, 6) or interlace:
                raise ValueError("unsupported PNG")
            channels = 4 if ctype == 6 else 3
        elif kind == b"IDAT":
            idat += chunk
        pos += 12 + length
    raw = zlib.decompress(idat)
    stride = width * channels
    rows, prev = [], bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        kind, line = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride):
            a = line[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0
            if kind == 1:
                line[i] = (line[i] + a) & 255
            elif kind == 2:
                line[i] = (line[i] + b) & 255
            elif kind == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif kind == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        if channels == 3:
            line = bytearray(v for i in range(width) for v in (*line[i * 3:i * 3 + 3], 255))
        rows.append(line)
    return rows


def measure(rows):
    """Ink share of the plate, honey share of the ink, and the glyph box on
    the 64 grid: ink is what differs from the plate (the inset does not)."""
    plate = tuple(int(PLATE[i:i + 2], 16) for i in (1, 3, 5))
    inside = ink = honey = 0
    xs, ys = [], []
    for y, line in enumerate(rows):
        for x in range(len(line) // 4):
            r, g, b, a = line[x * 4:x * 4 + 4]
            if a < 128:
                continue
            inside += 1
            if abs(r - plate[0]) + abs(g - plate[1]) + abs(b - plate[2]) > 60:
                ink += 1
                xs.append(x)
                ys.append(y)
                if r > 200 and g > 150 and b < 80:
                    honey += 1
    if not ink:
        return 0.0, 0.0, (0.0, 0.0)
    scale = 64 / len(rows)
    box = ((max(xs) - min(xs) + 1) * scale, (max(ys) - min(ys) + 1) * scale)
    return ink / inside * 100, honey / ink * 100, box


def check_drawing(rows):
    ink, honey, (w, h) = measure(rows)
    warnings = []
    if not INK[0] <= ink <= INK[1]:
        warnings.append(f"ink {ink:.0f}% of the plate, not {INK[0]:.0f}–{INK[1]:.0f}%")
    if honey > HONEY:
        warnings.append(f"honey {honey:.0f}% of the glyph, more than a third")
    # The glyph fits a keyline and fills it, within 3 units.
    fits = [name for name, (kw, kh) in KEYLINES.items()
            if w <= kw + 1 and h <= kh + 1 and (w >= kw - 3 or h >= kh - 3)]
    if not fits:
        warnings.append(f"glyph {w:.0f} × {h:.0f} fills no keyline "
                        "(square 40, circle 44, landscape 44 × 36, portrait 36 × 44)")
    return warnings


def icons(paths):
    for path in paths or ["."]:
        if os.path.isdir(path):
            for top, dirs, files in os.walk(path):
                dirs[:] = sorted(d for d in dirs if not d.startswith(".") and d != "build")
                for name in sorted(files):
                    if name.startswith("freesbee-") and name.endswith(".svg"):
                        yield os.path.join(top, name)
        else:
            yield path


def main():
    args = sys.argv[1:]
    strict = "--strict" in args
    paths = [a for a in args if a != "--strict"]
    failed = checked = 0
    renderer = True
    for path in icons(paths):
        checked += 1
        try:
            root = ET.parse(path).getroot()
        except ET.ParseError as e:
            print(f"{path}: error: not valid SVG: {e}")
            failed += 1
            continue
        errors, warnings = check_structure(root)
        rows = render(path) if renderer else None
        if rows is None:
            renderer = False
        else:
            warnings += check_drawing(rows)
        if strict:
            errors, warnings = errors + warnings, []
        for e in errors:
            print(f"{path}: error: {e}")
        for w in warnings:
            print(f"{path}: warning: {w}")
        failed += bool(errors)
    if not renderer:
        print("note: no rsvg-convert or magick, so strokes were checked but not ink, honey or keylines")
    if not checked:
        sys.exit("no freesbee-*.svg found")
    if failed:
        sys.exit(f"{failed} of {checked} icon(s) break the rules")
    print(f"icons: {checked} ok")


if __name__ == "__main__":
    main()
