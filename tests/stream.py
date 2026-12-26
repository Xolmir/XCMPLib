# SPDX-License-Identifier: MIT
from pathlib import Path
import random
import subprocess
import zlib

cli = Path(__file__).resolve().parents[1] / "xcmp"


def run(src, *args, ok=True):
    p = subprocess.run([cli, *args], input=src, capture_output=True, timeout=30)
    assert (p.returncode == 0) == ok, (args, p.stderr)
    return p.stdout


rng = random.Random(1601)
for w, h, c in [(1, 1, 1), (512, 512, 1), (1031, 401, 3), (65535, 3, 4)]:
    src = rng.randbytes(w*h*c)
    args = ["stream-encode", str(w), str(h), str(c)]
    packet = run(src, *args)
    assert packet[:4] == b"XPS1"
    assert packet[-4:] == zlib.crc32(src, zlib.crc32(packet[:16])).to_bytes(4, "big")
    assert run(packet, "stream-decode") == src
    run(src[:-1], *args, ok=False)
    run(src+b"!", *args, ok=False)
    for bad in [packet[:15], packet[:-1], packet+b"!", packet[:16]+b"\xff"*4,
                packet[:-1]+bytes([packet[-1]^1]), packet[:22]+bytes([packet[22]^1])+packet[23:]]:
        run(bad, "stream-decode", ok=False)
run(b"", "stream-encode", "0", "1", "1", ok=False)
print("XPS1 streaming OK")
