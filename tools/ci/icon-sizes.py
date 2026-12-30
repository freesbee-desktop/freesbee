#!/usr/bin/env python3
"""Fails when a glyph (Icon { }) in Freesbee's QML is given a size as a
number, not one of FreesbeeTheme's tokens (iconXs 12, iconSm 16, iconMd 20,
iconLg 24, iconXl 32, iconHero 40). Sizes worked out from something else,
such as an app icon's own size, are left alone.

    python3 tools/ci/icon-sizes.py [dir ...]    (default: shell ui apps tools)
"""

import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), os.pardir, os.pardir)
ICON = re.compile(r"(?<![\w.])Icon\s*\{")
SIZE = re.compile(r"(?:^|[\s;{])size\s*:\s*([0-9.]+)\s*(?:$|[;}])")


def literal_sizes(text):
    """(line, size) for each Icon block whose own size: is a number."""
    found = []
    for match in ICON.finditer(text):
        depth, i = 1, match.end()
        start = i
        # The block's own lines: skip what nested blocks hold.
        own = []
        while i < len(text) and depth:
            c = text[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
            elif depth == 1:
                own.append((i, c))
            i += 1
        body = "".join(c for _, c in own)
        offsets = [p for p, _ in own]
        for line in re.finditer(r"[^\n]*", body):
            size = SIZE.search(line.group(0))
            if size and line.group(0).strip():
                at = offsets[line.start()] if line.start() < len(offsets) else start
                found.append((text.count("\n", 0, at) + 1, size.group(1)))
    return found


def main():
    dirs = sys.argv[1:] or ["shell", "ui", "apps", "tools"]
    bad = 0
    for top in dirs:
        for path, _, files in os.walk(os.path.join(ROOT, top)):
            for name in sorted(files):
                if not name.endswith(".qml"):
                    continue
                file = os.path.join(path, name)
                with open(file, encoding="utf-8") as f:
                    for line, size in literal_sizes(f.read()):
                        print(f"{os.path.relpath(file, ROOT)}:{line}: Icon size {size}: "
                              "use FreesbeeTheme.iconXs/Sm/Md/Lg/Xl/Hero")
                        bad += 1
    if bad:
        sys.exit(f"{bad} glyph size(s) outside the scale")
    print("icon sizes: ok")


if __name__ == "__main__":
    main()
