#!/usr/bin/env python3
"""Make the other files of the icon from data/stuntcarracer.svg (needs Inkscape and Pillow)

data/icon.png               the icon of the window.  The game reads pictures of 16 colours; the number
                            after the last colour is transparent
packaging/stuntcarracer.icns   the icon of the application on macOS, with the margins and the round
                            corners which this system wants
"""
import os
import subprocess
import tempfile

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
DRAWING = os.path.join(ROOT, "data", "stuntcarracer.svg")
SIZE = 176
COLOURS = 16
MAC_SIZE, MAC_SQUARE, MAC_CORNER = 1024, 824, 185      # pixels: the whole picture, what is drawn, its round corners


def draw(svg, size):
    with tempfile.TemporaryDirectory() as folder:
        source, drawn = os.path.join(folder, "icon.svg"), os.path.join(folder, "icon.png")
        with open(source, "w", encoding="utf-8") as file:
            file.write(svg)
        subprocess.run(["inkscape", "-w", str(size), "-h", str(size), source, "-o", drawn], check=True, stderr=subprocess.DEVNULL)
        return Image.open(drawn).convert("RGBA")


with open(DRAWING, encoding="utf-8") as file:
    drawing = file.read()

picture = draw(drawing, SIZE)
icon = picture.convert("RGB").quantize(COLOURS, dither=Image.Dither.NONE)
icon.putdata([number if alpha > 127 else COLOURS for number, alpha in zip(icon.getdata(), picture.getchannel("A").getdata())])
icon.putpalette(icon.getpalette()[:COLOURS * 3] + [0, 0, 0])
icon.save(os.path.join(ROOT, "data", "icon.png"), bits=8, transparency=COLOURS, optimize=True)

units = 22 / MAC_SQUARE                                 # the drawing is 22 units wide
margin, whole = (MAC_SIZE - MAC_SQUARE) / 2 * units, MAC_SIZE * units
mac = drawing.replace('viewBox="0 0 22 22"', 'viewBox="%g %g %g %g"' % (-margin, -margin, whole, whole))
mac = mac.replace('rx="4"', 'rx="%g"' % (MAC_CORNER * units))
draw(mac, MAC_SIZE).save(os.path.join(ROOT, "packaging", "stuntcarracer.icns"))
