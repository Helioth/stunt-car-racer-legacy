#!/usr/bin/env python3
"""Extract the pictures, the tracks and the sounds of the Amiga version from your own disk image.

    tools/extract_amiga.py --adf GAME.adf --rom KICK13.rom --emulator VAHeadless

The disk is packed and protected, so the game is started in vAmiga (headless) and the
memory of the emulated Amiga is copied twice: while the loading picture is shown, then
in the first menu. Everything is written in the folder data: the pictures as 16-colour
PNG files, the eight tracks as they are in memory, the sounds as 8-bit WAV files.
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile
import wave

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import amiga_format as amiga

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Addresses of the pictures in memory (16 colours, then the picture)
PICTURES = {
    "car": (0x20184, "packed"),
    "title": (0x23C32, "atari"),
    "preview": (0x2B974, "packed"),
    "hallfame": (0x30BD0, "packed"),
    "people": (0x35A76, "atari"),
    "wreck": (0x3D7B8, "packed"),
    "won": (0x4477E, "packed"),
    "lost": (0x4AF40, "packed"),
    "promotion": (0x50E4E, "packed"),
}
FONT = 0x1FE82                  # 96 characters of 8 x 8, starting at the space
LOADING_SCREEN = 0x78000        # four planes
LOADING_COLOURS = 0x410A        # Copper list, moves to the colour registers
GRAPHIC_INFO = 0x6A16C          # position and size of the 52 small pictures
GRAPHIC_POINTERS = 0x6A4AC
GRAPHICS = 52
SPRITES = range(37, 49)         # the wheels in front of the exhausts are hardware sprites
SPRITE_COLOURS = [16, 0, 15, 17]
ROADS = (0x1EF82, 0x1FE2C)      # the shapes of the sections, then the eight tracks
SOUNDS = {                      # address, bytes, period
    "chime": (0x0F4B8, 2436, 150),
    "wreck": (0x0FE3C, 9032, 180),
    "hitcar": (0x12184, 8014, 238),
    "grounded": (0x140D2, 3108, 400),
    "creak": (0x14CF6, 5170, 238),
    "smash": (0x16128, 8430, 280),
    "offroad": (0x18216, 7120, 500),
    "engine": (0x19DE6, 3172, 300),
}
PAULA_CLOCK = 3546895           # European Amiga
TRANSPARENT = 16
PINK = (0xCC, 0x88, 0x88)       # colour 17, only used by the sprites


def dump(args, folder):
    script = os.path.join(folder, "run.retrosh")
    names = [os.path.join(folder, n) for n in ("loading.bin", "menu.bin")]
    with open(script, "w") as f:
        f.write("regression setup A500_OCS_1MB %s\nregression run %s\n" % (args.rom, args.adf))
        f.write("wait 12\nmem save bin %s 0 524288\n" % names[0])
        f.write("wait 20\nmem save bin %s 0 524288\nshutdown\n" % names[1])
    subprocess.run([args.emulator, script], check=True, stdout=subprocess.DEVNULL, timeout=300)
    return [open(n, "rb").read() for n in names]


def save(folder, name, size, pixels, colours, transparent=None):
    image = Image.frombytes("P", size, bytes(pixels))
    image.putpalette([c for colour in colours for c in colour])
    options = {} if transparent is None else {"transparency": transparent}
    image.save(os.path.join(folder, name + ".png"), optimize=True, **options)
    print("%-10s %d x %d" % (name, *size))


def loading_colours(memory):
    words = struct.unpack(">32H", memory[LOADING_COLOURS:LOADING_COLOURS + 64])
    if list(words[::2]) != list(range(0x180, 0x1A0, 2)):
        raise SystemExit("The loading picture's colours are not where they should be.")
    return [tuple((c >> s & 15) * 17 for s in (8, 4, 0)) for c in words[1::2]]


def font(memory):
    """16 characters per row, 6 rows."""
    pixels = bytearray(128 * 48)
    for c in range(96):
        for y in range(8):
            row = memory[FONT + c * 8 + y]
            for x in range(8):
                pixels[(c // 16 * 8 + y) * 128 + c % 16 * 8 + x] = row >> (7 - x) & 1
    return pixels


def parts(memory):
    """The small pictures drawn over the cockpit, packed on shelves, and their positions."""
    boxes, x, y, shelf = [], 0, 0, 0
    for i in range(GRAPHICS):
        _, _, w, h, dx, dy, _, _ = struct.unpack(">8h", memory[GRAPHIC_INFO + i * 16:][:16])
        w, h = (w + 1) * 16, h + 1
        if x + w > 320:
            x, y, shelf = 0, y + shelf, 0
        address = struct.unpack(">I", memory[GRAPHIC_POINTERS + i * 4:][:4])[0]
        boxes.append((address, x, y, w, h, dx * 16, dy))
        x, shelf = x + w, max(shelf, h)
    height = y + shelf
    pixels = bytearray([TRANSPARENT]) * (320 * height)
    for number, (address, x, y, w, h, _, _) in enumerate(boxes):
        if number in SPRITES:
            for line in range(h - 1):       # the last line of the table is not in the sprite
                a, b = struct.unpack(">2H", memory[address + 4 + line * 4:][:4])
                for i in range(16):
                    pixels[(y + line) * 320 + x + i] = SPRITE_COLOURS[(a >> (15 - i) & 1) | (b >> (15 - i) & 1) << 1]
            continue
        for line in range(h):
            for group in range(w // 16):
                mask, *planes = struct.unpack(">5H", memory[address:address + 10])
                address += 10
                for i in range(16):
                    if not mask >> (15 - i) & 1:
                        pixels[(y + line) * 320 + x + group * 16 + i] = sum(
                            (planes[p] >> (15 - i) & 1) << p for p in range(4))
    return pixels, height, boxes


def save_sound(folder, name, samples, period):
    with wave.open(os.path.join(folder, name + ".wav"), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(1)
        f.setframerate(round(PAULA_CLOCK / period))
        f.writeframes(bytes(b ^ 0x80 for b in samples))
    print("%-10s %d bytes" % (name, len(samples)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--adf", required=True)
    parser.add_argument("--rom", required=True, help="Kickstart 1.3")
    parser.add_argument("--emulator", default="VAHeadless")
    parser.add_argument("--output", default=os.path.join(HERE, "data"))
    args = parser.parse_args()
    args.adf, args.rom = os.path.abspath(args.adf), os.path.abspath(args.rom)
    with tempfile.TemporaryDirectory() as folder:
        loading, menu = dump(args, folder)

    pictures, sounds = os.path.join(args.output, "pictures"), os.path.join(args.output, "sounds")
    os.makedirs(pictures, exist_ok=True)
    os.makedirs(sounds, exist_ok=True)
    save(pictures, "loading", (320, 200), amiga.amiga_screen(loading, LOADING_SCREEN), loading_colours(loading))
    for name, (address, kind) in PICTURES.items():
        read = amiga.decrunch if kind == "packed" else amiga.st_picture
        save(pictures, name, (320, 200), read(menu, address + 32)[0], amiga.palette(menu, address))
    save(pictures, "font", (128, 48), font(menu), [(0, 0, 0), (255, 255, 255)])
    with open(os.path.join(args.output, "roads.bin"), "wb") as f:
        f.write(menu[slice(*ROADS)])
    for name, (address, size, period) in SOUNDS.items():
        save_sound(sounds, name, menu[address:address + size], period)
    pixels, height, boxes = parts(menu)
    save(pictures, "parts", (320, height), pixels,
         amiga.palette(menu, PICTURES["car"][0]) + [(255, 0, 255), PINK], TRANSPARENT)
    print("\nPositions in parts.png, for AmigaScreen.cpp: x, y, width, height, then the place on the screen")
    for i, box in enumerate(boxes):
        print("\t{ %s },\t\t// %d" % (", ".join("%3d" % v for v in box[1:]), i))


if __name__ == "__main__":
    main()
