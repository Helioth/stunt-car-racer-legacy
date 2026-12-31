#!/usr/bin/env python3
"""Compare what the test programs have drawn with what the original shows.

    compare.py FOLDER       (see CMakeLists.txt)

tests/reference/screens holds screenshots of the original, tests/reference/races its picture
every 60 updates of the recorded races.  In these, the pink pixels are not compared: the
wheels in front of the driver turn 50 times per second, on their own.
"""
import os
import sys

from PIL import Image, ImageChops

REFERENCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "reference")
PINK = (255, 0, 255)
PREVIEW_LINES = 150             # the text below the picture is not the same
RACE_DIFFERENCES = 10           # pixels, on the edges of the opponent's car


FOUR_BITS = [v & 0xF0 for v in range(256)] * 3     # of the colours of the Amiga


def not_black(picture):
    """white wherever one of the three colours is not 0"""
    red, green, blue = picture.split()
    return ImageChops.lighter(ImageChops.lighter(red, green), blue).point(lambda v: 255 if v else 0)


def differences(name, kind, folder, lines=200):
    files = os.path.join(REFERENCE, kind, name + ".png"), os.path.join(folder, name + ".ppm")
    original, drawn = (Image.open(file).convert("RGB") for file in files)
    if original.size != drawn.size:
        sys.exit(name + ": not the same size")
    original, drawn = (picture.crop((0, 0, picture.width, lines)) for picture in (original, drawn))
    different = not_black(ImageChops.difference(original.point(FOUR_BITS), drawn.point(FOUR_BITS)))
    compared = not_black(ImageChops.difference(original, Image.new("RGB", original.size, PINK)))
    return ImageChops.multiply(different, compared).histogram()[255]


def report(title, counts, limit):
    """counts: number of different pixels of each picture"""
    bad = ["%s (%d)" % item for item in sorted(counts.items()) if item[1] > limit]
    good = bool(counts) and not bad
    print("%-14s %-6s %d pictures, %.1f different pixels on average, %d at most%s"
          % (title, "good" if good else "FAILED", len(counts), sum(counts.values()) / max(len(counts), 1),
             max(counts.values(), default=0), ": " + ", ".join(bad) if bad else ""))
    return good


def names(kind):
    return [name[:-4] for name in os.listdir(os.path.join(REFERENCE, kind)) if name.endswith(".png")]


def main():
    folder = sys.argv[1]
    previews = [name for name in names("screens") if name[:5] == "track" and name[5:6].isdigit()]
    menus = [name for name in names("screens") if name not in previews]
    good = [
        report("screens", {name: differences(name, "screens", folder) for name in menus}, 0),
        report("previews", {name: differences(name, "screens", folder, PREVIEW_LINES) for name in previews}, 0),
        report("race pictures", {name: differences(name, "races", folder) for name in names("races")}, RACE_DIFFERENCES),
    ]
    sys.exit(0 if all(good) else 1)


if __name__ == "__main__":
    main()
