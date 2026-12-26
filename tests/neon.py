# SPDX-License-Identifier: MIT
"""Run with Python and the native shared library on AArch64 Linux."""
import ctypes as ct
import os
import random

import xcmplib as xc

lib = xc._lib
lib.manual_simd_name.restype = ct.c_char_p
assert lib.manual_simd_name() == b"neon"
assert lib.manual_avx2() == 0
rng = random.Random(1600)
for width in [*range(1, 68), 127, 128, 129, 257, 1025]:
    src = rng.randbytes(4 * width)
    packed = ct.create_string_buffer(width)
    lib.pack_remainders(src, packed, width)
    assert packed.raw == bytes((a & 15)*16 + (b & 15)
                               for a, b in zip(src[1::4], src[3::4]))
    for channels in (1, 3, 4):
        height = 9 if width < 1000 else 513
        row = rng.randbytes(width * channels)
        data = row * (height-3) + rng.randbytes(len(row)*3)
        image = xc.Image(data, width, height, channels)
        os.environ["COMPACT_SIMD"] = "scalar"
        assert lib.manual_simd_name() == b"scalar"
        expected = xc.encode(image)
        os.environ["COMPACT_SIMD"] = "neon"
        packet = xc.encode(image)
        assert packet == expected and xc.decode(packet) == image
print("NEON and scalar packets match")
