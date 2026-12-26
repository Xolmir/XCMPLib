# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# xpxl_simd.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Check deterministic XPXL output across processes and SIMD choices."""
import os
import random
import subprocess
import sys
import zlib

import resim as r
import xpxl

def sample(mode):
    if mode == 'bands':
        w,h = 1027,1541
        row = bytes((i//9)%256 for i in range(4*w))
        return (row*h,w,h,4),(b'EXIF',b'ICC')
    rng = random.Random(1539)
    w,h = 257,83
    raw = bytes(rng.randrange(16) if i%4!=3 else 255 for i in range(4*w*h))
    if mode == 'current':
        raw = bytes((7, 3, 9, 255)) * (w*40) + raw[4*w*40:]
    return (raw,w,h,4),(b'EXIF',b'ICC')


def encode(mode):
    src, meta = sample(mode)
    if mode in ('current', 'bands'):
        packet = xpxl.pack(src, meta)[0]
        assert packet[5] == (13 if mode == 'bands' else 8)
    else:
        packet = r.pack(src, meta, mode)[0]
    assert xpxl.unpack(packet) == (src, meta)
    return packet


def check_bands():
    opaque = (bytes((1, 255, 2, 255)) * (2049*1025), 2049, 1025, 4)
    packet = xpxl.pack(opaque)[0]
    assert packet[5] == 14 and xpxl.unpack(packet) == (opaque, (b'', b''))
    expected = encode('bands')
    for workers in (1, 2, 3, 4, 5, 6, 12):
        env = dict(os.environ, XCMP_THREADS=str(workers),
                   COMPACT_SIMD='scalar' if workers == 1 else 'avx2')
        packet = subprocess.check_output([sys.executable, __file__, 'bands'], env=env)
        assert packet == expected

    # Keep the outer CRC valid so the entropy decoder sees the broken tail.
    for body in (expected[:-5], expected[:-4]+b'\0'):
        packet = body + zlib.crc32(body).to_bytes(4, 'big')
        try:
            xpxl.unpack(packet)
        except ValueError:
            continue
        raise AssertionError('Accepted an incomplete or overlong band')


if __name__ == '__main__':
    if len(sys.argv) > 1:
        sys.stdout.buffer.write(encode(sys.argv[1]))
    else:
        check_bands()
        for mode in ('current', 'r16', 'r16-alpha', 'r16-table', 'r16-plus', 'r16-lean'):
            expected = encode(mode)
            for simd in ('scalar', 'neon', 'sse2', 'ssse3', 'avx2', 'avx512bw'):
                packet = subprocess.check_output([sys.executable, __file__, mode],
                                                 env=dict(os.environ, COMPACT_SIMD=simd))
                assert packet == expected and xpxl.unpack(packet) == sample(mode)
        print('XPXL packet parity OK')
