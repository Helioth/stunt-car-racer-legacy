"""Pictures of the Amiga version of Stunt Car Racer: colours, planes and compression.

In the memory of the running game, a picture is made of 16 colours in the format of the
Atari ST (3 bits per component), then of 320 x 200 pixels in four planes, packed line by
line and plane by plane.
"""
import struct

WIDTH, HEIGHT = 320, 200


def st_colour(word):
    """Each 3-bit component is doubled, plus one when it is not zero."""
    out = []
    for shift in (8, 4, 0):
        c = (word >> shift) & 7
        c = c * 2 + (1 if c else 0)
        out.append(c * 17)
    return tuple(out)


def palette(memory, address):
    return [st_colour(w) for w in struct.unpack(">16H", memory[address:address + 32])]


def decrunch(memory, address):
    """For each line, 4 planes of 40 bytes, packed as PackBits does."""
    pixels = bytearray(WIDTH * HEIGHT)
    for y in range(HEIGHT):
        for plane in range(4):
            x = 0
            row = bytearray()
            while len(row) < 40:
                n = memory[address]
                address += 1
                if n >= 0x80:
                    n = 256 - n
                    if n == 128:
                        continue
                    row += bytes([memory[address]]) * (n + 1)
                    address += 1
                else:
                    row += memory[address:address + n + 1]
                    address += n + 1
            if len(row) != 40:
                raise ValueError("line %d, plane %d: %d bytes" % (y, plane, len(row)))
            for b in row:
                for bit in range(7, -1, -1):
                    if b >> bit & 1:
                        pixels[y * WIDTH + x] |= 1 << plane
                    x += 1
    return pixels, address


def st_picture(memory, address):
    """Atari ST screen: groups of 4 plane words for 16 pixels."""
    pixels = bytearray(WIDTH * HEIGHT)
    for y in range(HEIGHT):
        for g in range(20):
            words = struct.unpack(">4H", memory[address:address + 8])
            address += 8
            for i in range(16):
                pixels[y * WIDTH + g * 16 + i] = sum((words[p] >> (15 - i) & 1) << p for p in range(4))
    return pixels, address


def amiga_screen(memory, address, colours=4):
    """Four separate planes of 8000 bytes."""
    pixels = bytearray(WIDTH * HEIGHT)
    for plane in range(colours):
        for i in range(8000):
            b = memory[address + plane * 8000 + i]
            for bit in range(8):
                if b >> (7 - bit) & 1:
                    pixels[i * 8 + bit] |= 1 << plane
    return pixels
