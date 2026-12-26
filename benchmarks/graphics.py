# SPDX-License-Identifier: MIT
"""Verify generated graphics offline and optionally compare Google's WebP files."""
import argparse
import io
from PIL import Image, ImageDraw, features

import xcmplib as xc
from run import adapters
from webp_gallery import source


def generated():
    # Small palette, sharp edges and repeated tiles at two scales.
    tile = Image.new("RGBA", (16, 16))
    pen = ImageDraw.Draw(tile)
    pen.polygon([(1, 8), (7, 1), (14, 7), (14, 10), (8, 15), (1, 10)], "#25374e")
    pen.polygon([(2, 8), (7, 2), (13, 7), (8, 13)], "#36baa1")
    pen.polygon([(3, 8), (7, 3), (8, 8)], "#e1ffe2")
    yield "Pixel art", "Gem", tile
    sheet = Image.new("RGB", (192, 112), "#192334")
    for y in range(0, 112, 16):
        for x in range(0, 192, 16):
            if (x // 16 + y // 16) % 3:
                sheet.paste(tile, (x, y), tile)
    yield "Pixel art", "Tiles", sheet
    yield "Pixel art", "Tiles 3x", sheet.resize((576, 336), Image.Resampling.NEAREST)
    for mode in ("Binary", "Smooth", "Hidden RGB", "All clear"):
        im = Image.new("RGBA", (257, 129))
        pixels = []
        for y in range(im.height):
            for x in range(im.width):
                d = (x-128)**2 + (y-64)**2
                a = max(0, min(255, (3600-d)//10)) if mode == "Smooth" else 255*int(d < 3600)
                if mode == "All clear":
                    a = 0
                rgb = (x % 256, 2*y % 256, (x ^ y) % 256)
                if not a and mode in ("Binary", "Smooth"):
                    rgb = (0, 0, 0)
                pixels.append((*rgb, a))
        im.putdata(pixels)
        yield "Alpha", mode, im
    for theme, bg, fg in (("Dark", "#141923", "#d8e6fb"), ("Light", "#fafafa", "#23262b")):
        im = Image.new("RGB", (640, 360), bg)
        pen = ImageDraw.Draw(im)
        pen.rectangle((0, 0, 127, 359), "#355475")
        pen.text((16, 20), "Library", "white")
        for i in range(10):
            y = 24 + 32*i
            pen.text((144, y), f"Image {i+1:02}   1280 x 720", fg)
            pen.rectangle((320, y, 320+(i*91)%275, y+9), "#29ad95")
            pen.line((144, y+20, 620, y+20), "#596779")
        yield "Mock UI", theme, im


def google():
    for group, prefix in (("Lossless RGBA", ""), ("Lossy RGB", "photo"), ("Lossy RGBA", "alpha")):
        for i in range(1, 6):
            url, data = source(f"{prefix}{i}.webp")
            with Image.open(io.BytesIO(data)) as im:
                yield group, f"[{i}]({url})", im.copy()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--google", action="store_true")
    parser.add_argument("--native", action="store_true")
    args = parser.parse_args()
    codecs = [a for a in adapters(not args.native) if a[0] in ("r16", "a16", "png", "webp")]
    if len(codecs) != (2 if args.native else 4):
        raise RuntimeError("Pillow with WebP support required")
    names = " | ".join(k.upper() for k, _, _ in codecs)
    print("# Verified graphics · encoded bytes\n")
    print(f"Pillow {Image.__version__}, libwebp {features.version('webp')}. "
          "All sizes include headers. [Method](../README.md#graphics)\n")
    for cases in ([generated(), google()] if args.google else [generated()]):
        totals = {}
        print(f"| Group | Input | Pixels | {names} |")
        print("|---|---|---|" + "---:|" * len(codecs))
        for group, label, im in cases:
            image = xc.Image(im.tobytes(), *im.size, len(im.getbands()))
            sizes = []
            for key, encode, decode in codecs:
                packet = encode(image)
                if decode(packet) != image:
                    raise ValueError((group, label, key))
                sizes.append(len(packet))
            row = totals.setdefault(group, [0]*len(codecs))
            totals[group] = [a+b for a, b in zip(row, sizes)]
            print(f"| {group} | {label} | {im.width}×{im.height} | " +
                  " | ".join(f"{n:,}" for n in sizes) + " |")
        for group, sizes in totals.items():
            print(f"| **{group}** | Total | | " + " | ".join(f"{n:,}" for n in sizes) + " |")
        if args.google and "Pixel art" in totals:
            print()


if __name__ == "__main__":
    main()
