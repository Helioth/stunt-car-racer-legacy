#!/usr/bin/env python3
"""Make data/icon.png, the icon of the window, from data/stuntcarracer.svg (needs Inkscape and Pillow)

The game reads pictures of 16 colours; the number after the last colour is transparent.
"""
import os
import subprocess
import tempfile

from PIL import Image

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
SIZE = 176
COLOURS = 16

with tempfile.TemporaryDirectory() as folder:
    drawn = os.path.join(folder, "icon.png")
    subprocess.run(["inkscape", "-w", str(SIZE), "-h", str(SIZE), os.path.join(DATA, "stuntcarracer.svg"), "-o", drawn],
                   check=True, stderr=subprocess.DEVNULL)
    picture = Image.open(drawn).convert("RGBA")
icon = picture.convert("RGB").quantize(COLOURS, dither=Image.Dither.NONE)
icon.putdata([number if alpha > 127 else COLOURS for number, alpha in zip(icon.getdata(), picture.getchannel("A").getdata())])
icon.putpalette(icon.getpalette()[:COLOURS * 3] + [0, 0, 0])
icon.save(os.path.join(DATA, "icon.png"), bits=8, transparency=COLOURS, optimize=True)
