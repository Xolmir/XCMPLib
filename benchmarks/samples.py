# SPDX-License-Identifier: MIT
"""Fixed public photos and procedural 8-bit test images."""
import colorsys
import hashlib
import io
import math
from pathlib import Path
import random

from xcmplib import Image


def photos():
    from PIL import Image as PNG
    root = Path(__file__).parent / "corpus"
    for line in (root / "SHA256SUMS").read_text().splitlines():
        digest, name = line.split()
        data = (root / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"checksum mismatch for {name}")
        with PNG.open(io.BytesIO(data)) as im:
            yield name, Image(im.tobytes(), *im.size, len(im.getbands()))


def gradient():
    return Image(bytes(v for y in range(256) for x in range(256)
                       for v in (x, y, x ^ y, (x + y) % 256)), 256, 256, 4)


def perlin(x, y):
    def fade(t):
        return t**3 * (t * (6*t - 15) + 10)

    def dot(i, j):
        a = ((i * 73 + j * 151 + i * j * 97) % 256) * math.pi / 128
        return math.cos(a) * (x-i) + math.sin(a) * (y-j)

    i, j = int(x), int(y)
    u, v = fade(x-i), fade(y-j)
    a = dot(i, j) * (1-u) + dot(i+1, j) * u
    b = dot(i, j+1) * (1-u) + dot(i+1, j+1) * u
    return max(0, min(255, round(128 + 120 * (a * (1-v) + b * v))))


def mandelbrot(x, y):
    c = complex(x / 80 - 2.1, y / 96 - 1.33)
    z = 0j
    for i in range(64):
        z = z*z + c
        if abs(z) > 2:
            return i * 4
    return 0


def synthetic():
    yield "gradient", gradient()
    rng = random.Random(1601)
    patterns = {
        "solid": lambda x, y: 173,
        "horizontal": lambda x, y: x,
        "vertical": lambda x, y: y,
        "radial": lambda x, y: int(math.hypot(x-128, y-128)),
        "checker": lambda x, y: 255 * ((x//8 + y//8) % 2),
        "stripes": lambda x, y: (x//4 % 4) * 80,
        "white-noise": lambda x, y: rng.randrange(256),
        "low-noise": lambda x, y: 128 + rng.randrange(-3, 4),
        "perlin": lambda x, y: perlin(x/32, y/32),
        "xor": lambda x, y: x ^ y,
        "mandelbrot": mandelbrot,
        "sparse": lambda x, y: 255 * (rng.randrange(500) == 0),
        "palette": lambda x, y: 51 * rng.randrange(6),
        "tiles": lambda x, y: (x%32 * 41 + y%32 * 73) % 256,
    }
    for name, fn in patterns.items():
        gray = bytes(fn(x, y) for y in range(256) for x in range(256))
        yield name, Image(gray, 256, 256, 1)
        for channels in (3, 4):
            if name in ("white-noise", "low-noise"):
                data = bytes(fn(0, 0) for _ in range(len(gray) * channels))
            else:
                data = bytes(v for g in gray for v in (g, (3*g) % 256, 255-g, g)[:channels])
            yield name, Image(data, 256, 256, channels)
    for channels in (3, 4):
        row = bytes(v for x in range(256) for v in
                    (*[round(255*t) for t in colorsys.hsv_to_rgb(x/256, 1, 1)], 255)[:channels])
        yield "rainbow", Image(row * 256, 256, 256, channels)
    for name, alpha in [
        ("alpha-gradient", lambda x, y: x),
        ("binary-alpha", lambda x, y: 255 * (x > y)),
        ("random-alpha", lambda x, y: rng.randrange(256)),
        ("hidden-rgb", lambda x, y: 0),
        ("opaque", lambda x, y: 255),
    ]:
        yield name, Image(bytes(v for y in range(256) for x in range(256)
                                for v in (x, y, x ^ y, alpha(x, y))), 256, 256, 4)


def scaling():
    # 6 MiB provides enough work for twelve 512 KiB bands.
    yield "bands", Image(bytes(range(256)) * 24576, 2048, 1024, 3)
