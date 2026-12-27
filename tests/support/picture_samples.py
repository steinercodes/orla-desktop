"""Pictures for tests, drawn here: nobody took them, and nothing of the person is in them.

Usage: picture_samples.py HOME CONFIG DATA
"""

import math
from pathlib import Path
import struct
import sys

import cairo

# Of a coast: the sky, the sea and the sand, which tell up from down, and the sun on the left, which tells the sides.
PALETTES = {
    "Farol": ((.98, .80, .62), (.27, .42, .55), (.86, .68, .52)),
    "Trilha": ((.70, .86, .92), (.20, .48, .40), (.58, .62, .40)),
    "Praia 9": ((.62, .84, .95), (.07, .50, .60), (.93, .84, .68)),
    "Praia 10": ((.96, .62, .52), (.35, .24, .45), (.42, .30, .38)),
}


def draw(width, height, palette):
    surface = cairo.ImageSurface(cairo.FORMAT_RGB24, width, height)
    paint = cairo.Context(surface)
    sky, sea, sand = palette
    for top, bottom, color in ((0, .5, sky), (.5, .75, sea), (.75, 1, sand)):
        paint.set_source_rgb(*color)
        paint.rectangle(0, height * top, width, height * (bottom - top) + 1)
        paint.fill()
    paint.set_source_rgb(1, .96, .84)
    paint.arc(width * .25, height * .25, min(width, height) * .1, 0, 2 * math.pi)
    paint.fill()
    surface.flush()
    return surface


def color_blocks(surface):
    """The color in the middle of each square of 8 points, as YCbCr."""
    width, height, stride, data = surface.get_width(), surface.get_height(), surface.get_stride(), bytes(surface.get_data())
    known = {}
    for y in range(0, height, 8):
        for x in range(0, width, 8):
            start = min(y + 4, height - 1) * stride + min(x + 4, width - 1) * 4
            point = data[start:start + 3]
            if point not in known:
                blue, green, red = point
                known[point] = tuple(round(value - 128) for value in (
                    .299 * red + .587 * green + .114 * blue, 128 - .168736 * red - .331264 * green + .5 * blue,
                    128 + .5 * red - .418688 * green - .081312 * blue))
            yield known[point]


def jpeg(path, width, height, palette=PALETTES["Farol"], orientation=1):
    """In squares of one color each, which needs no library. "orientation" is the one of Exif: 6 for a camera that was
    held on its side."""
    def part(kind, content):
        return bytes([0xFF, kind]) + struct.pack(">H", len(content) + 2) + content

    # One code of 4 bits for each length of a number, from 0 to 11, and one of 1 bit for the end of a square.
    lengths = part(0xC4, bytes([0x00]) + bytes([0, 0, 0, 12] + [0] * 12) + bytes(range(12)))
    ends = part(0xC4, bytes([0x10]) + bytes([1] + [0] * 15) + bytes([0]))
    frame = struct.pack(">BHHB", 8, height, width, 3) + bytes([1, 0x11, 0, 2, 0x11, 0, 3, 0x11, 0])
    head = b"\xff\xd8"
    if orientation != 1:
        entry = b"MM\0*\0\0\0\x08" + struct.pack(">HHHIHHI", 1, 0x0112, 3, 1, orientation, 0, 0)
        head += part(0xE1, b"Exif\0\0" + entry)
    head += part(0xDB, bytes([0]) + bytes([8] * 64)) + part(0xC0, frame) + lengths + ends
    head += part(0xDA, bytes([3, 1, 0, 2, 0, 3, 0, 0, 63, 0]))
    bits, before = [], [0, 0, 0]
    for block in color_blocks(draw(width, height, palette)):
        for channel, value in enumerate(block):
            # Eight times the value, over the 8 of the table.
            step, before[channel] = value - before[channel], value
            length = abs(step).bit_length()
            bits.append(f"{length:04b}")
            if length:
                bits.append(f"{step if step > 0 else step + (1 << length) - 1:0{length}b}")
            bits.append("0")
    text = "".join(bits)
    text += "1" * (-len(text) % 8)
    data = int(text, 2).to_bytes(len(text) // 8, "big").replace(b"\xff", b"\xff\0")
    Path(path).write_bytes(head + data + b"\xff\xd9")


def png(path, width, height, palette=PALETTES["Trilha"]):
    draw(width, height, palette).write_to_png(str(path))


def gif(path, colors=((200, 60, 50), (40, 90, 200)), side=16):
    """One that moves: each frame has only one color."""
    data = b"GIF89a" + struct.pack("<HHBBB", side, side, 0x80 | 0, 0, 0)
    data += bytes(colors[0]) + bytes(colors[1])
    data += b"\x21\xff\x0bNETSCAPE2.0\x03\x01\0\0\0"
    for index in range(2):
        # Two bits for each point, and a clear code before each of them, so that nothing has to be compressed.
        codes = [4, *(code for _ in range(side * side) for code in (index, 4)), 5]
        bits = count = 0
        packed = bytearray()
        for code in codes:
            bits |= code << count
            count += 3
            while count >= 8:
                packed.append(bits & 255)
                bits >>= 8
                count -= 8
        packed.append(bits & 255)
        blocks = b"".join(bytes([len(part)]) + part for part in (packed[i:i + 255] for i in range(0, len(packed), 255)))
        data += b"\x21\xf9\x04\x04" + struct.pack("<H", 20) + b"\0\0"
        data += b"\x2c" + struct.pack("<HHHHB", 0, 0, side, side, 0) + b"\x02" + blocks + b"\0"
    Path(path).write_bytes(data + b";")


def fill(home, config=None):
    """A folder of pictures, with others inside of it, and one of downloads."""
    home = Path(home)
    pictures = home / "Imagens"
    for folder in (pictures / "Viagem", pictures / ".oculta", home / "Downloads"):
        folder.mkdir(parents=True, exist_ok=True)
    if config:
        Path(config).mkdir(parents=True, exist_ok=True)
        with (Path(config) / "user-dirs.dirs").open("a") as names:
            names.write(f'XDG_PICTURES_DIR="{pictures}"\nXDG_DOWNLOAD_DIR="{home / "Downloads"}"\n')
    jpeg(pictures / "Farol.jpg", 1200, 800)
    jpeg(pictures / "Praia 10.jpg", 800, 1200, PALETTES["Praia 10"])
    jpeg(pictures / "Viagem/Praia 9.jpg", 1600, 900, PALETTES["Praia 9"])
    png(pictures / "Viagem/Trilha com um nome bem comprido, que não cabe na miniatura.png", 900, 900)
    jpeg(pictures / ".oculta/Nunca.jpg", 40, 40)
    jpeg(home / "Downloads/De fora.jpg", 640, 480, PALETTES["Trilha"])
    (home / "Downloads/Texto.txt").write_text("Isto não é uma imagem.\n")


def like_the_prototype(home, config):
    """The home that tests/visual/make_gallery_reference.py measured, and some others in the folder of downloads."""
    home = Path(home)
    pictures, downloads = home / "Imagens", home / "Downloads"
    for folder in (pictures, downloads):
        folder.mkdir(parents=True, exist_ok=True)
    (Path(config) / "user-dirs.dirs").write_text(f'XDG_PICTURES_DIR="{pictures}"\nXDG_DOWNLOAD_DIR="{downloads}"\n')
    for name in ("Uma fotografia com um nome bem comprido, que não cabe na miniatura", "Praia 10", "Praia 9"):
        png(pictures / f"{name}.png", 60, 90, PALETTES.get(name, PALETTES["Trilha"]))
    jpeg(downloads / "Larga.jpg", 3000, 1000)
    jpeg(downloads / "Alta.jpg", 1000, 3000, PALETTES["Praia 10"])
    jpeg(downloads / "De lado.jpg", 1200, 800, PALETTES["Praia 9"], orientation=6)
    gif(downloads / "Viva.gif")
    (downloads / "Quebrada.jpg").write_bytes(b"\xff\xd8\xff\xe0" + bytes(400))
    (downloads / "Texto.txt").write_text("Isto não é uma imagem.\n")


if __name__ == "__main__":
    like_the_prototype(*sys.argv[1:3])
