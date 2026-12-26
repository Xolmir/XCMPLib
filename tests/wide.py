# SPDX-License-Identifier: MIT
"""Verify every byte of 16-bit PNG samples without RGB downconversion."""
from pathlib import Path
import struct
import subprocess
import zlib
import xcmplib as xc

cli = Path(__file__).resolve().parents[1] / "xcmp"


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag+data))


def convert(*args, data):
    return subprocess.check_output([cli, *args, "-", "-"], input=data)


for channels, color in [(1, 0), (3, 2), (4, 6)]:
    width, height = 257, 11
    pixels = bytes((i * 73 + i // 13) % 256 for i in range(width*height*channels*2))
    stride = width * channels * 2
    raw = b"".join(b"\0"+pixels[i:i+stride] for i in range(0, len(pixels), stride))
    ihdr = struct.pack(">IIBBBBB", width, height, 16, color, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) +
           chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
    for engine in ("r16", "a16"):
        packet = convert("-e", "-m", engine, data=png)
        assert packet.startswith(b"XP16")
        assert xc.decode(packet).pixels == pixels
        restored = convert("-d", data=packet)
        assert restored[16:29] == ihdr
        assert convert("-e", "-m", engine, data=restored) == packet
        for bad in (packet[:32], packet[:-1], packet[:4]+b"\xff"*4+packet[8:]):
            assert subprocess.run([cli, "-d", "-", "-"], input=bad, capture_output=True).returncode
print("XP16 PNG round trips OK")
