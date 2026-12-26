# SPDX-License-Identifier: MIT
"""Lossless XPXL frame sequences. Pillow is only required for image import."""
import argparse
from pathlib import Path
import struct
import zlib

import xcmplib as xc

MAX_BYTES = 512 << 20
MAX_FILE = 512 << 20


def encode(frames, loop=0, engine="r16"):
    """Consume (Image, duration_ms) pairs. Loop is total plays, zero means infinite."""
    out = bytearray(struct.pack(">4sII", b"XAN1", 0, loop))
    count = 0
    for image, ms in frames:
        if not count:
            shape = image.width, image.height
        count += 1
        if ((image.width, image.height) != shape or image.channels != 4 or
                image.exif or image.icc or not 0 <= ms <= 65535 or count > 65535 or
                count * len(image.pixels) > MAX_BYTES):
            raise ValueError("Invalid animation shape, metadata, duration or size")
        packet = xc.encode(image, engine)
        if len(out) + 8 + len(packet) + 4 > MAX_FILE:
            raise ValueError("Animation exceeds file limit")
        out.extend(struct.pack(">II", ms, len(packet)))
        out.extend(packet)
    if not count:
        raise ValueError("Empty animation")
    struct.pack_into(">I", out, 4, count)
    out.extend(struct.pack(">I", zlib.crc32(out)))
    return bytes(out)


def decode(data, max_bytes=MAX_BYTES):
    """Return (list of (Image, milliseconds), loop) after verifying every packet."""
    if not 16 <= len(data) <= MAX_FILE:
        raise ValueError("Invalid animation length")
    magic, count, loop = struct.unpack_from(">4sII", data)
    if (magic != b"XAN1" or not 1 <= count <= 65535 or
            zlib.crc32(memoryview(data)[:-4]) != int.from_bytes(data[-4:], "big")):
        raise ValueError("Invalid XAN1 header or checksum")
    frames = []
    pos = 12
    limit = min(max_bytes, MAX_BYTES) // count
    for _ in range(count):
        if pos+8 > len(data)-4:
            raise ValueError("Missing frame")
        ms, size = struct.unpack_from(">II", data, pos)
        pos += 8
        if (ms > 65535 or not 27 <= size <= limit+26 or pos+size > len(data)-4 or
                data[pos:pos+4] != b"CPI2"):
            raise ValueError("Invalid frame length or duration")
        im = xc.decode(data[pos:pos+size], max_bytes=limit)
        if im.channels != 4 or im.exif or im.icc or (frames and frames[0][0][1:3] != im[1:3]):
            raise ValueError("Invalid frame layout")
        frames.append((im, ms))
        pos += size
    if pos != len(data)-4:
        raise ValueError("Trailing bytes")
    return frames, loop


def import_image(path, engine="r16"):
    from PIL import Image
    with Image.open(path, formats=["PNG", "GIF", "WEBP"]) as src:
        if src.format == "PNG":
            with open(path, "rb") as stream:
                if stream.read(25)[24:25] == b"\x10":
                    raise ValueError("16-bit animation import is unsupported")
        loop = src.info.get("loop", 1)
        if src.format == "GIF" and "loop" in src.info and loop:
            loop += 1
        first = int(bool(src.info.get("default_image")))
        if (src.n_frames-first)*src.width*src.height*4 > MAX_BYTES:
            raise ValueError("Animation exceeds decoded byte limit")

        def frames():
            for i in range(first, src.n_frames):
                src.seek(i)
                pixels = src.convert("RGBA").tobytes()
                yield xc.Image(pixels, *src.size, 4), round(src.info.get("duration", 0))

        return encode(frames(), loop, engine)


def write_apng(data, dest):
    """Full-canvas SOURCE frames preserve repeats and RGB under zero alpha."""
    frames, loop = decode(data)
    width, height = frames[0][0][1:3]

    def chunk(tag, body):
        dest.write(struct.pack(">I", len(body)))
        dest.write(tag)
        dest.write(body)
        dest.write(struct.pack(">I", zlib.crc32(body, zlib.crc32(tag))))

    dest.write(b"\x89PNG\r\n\x1a\n")
    chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    chunk(b"acTL", struct.pack(">II", len(frames), loop))
    seq = 0
    stride = 4*width
    for i, (im, ms) in enumerate(frames):
        chunk(b"fcTL", struct.pack(">IIIIIHHBB", seq, width, height, 0, 0, ms, 1000, 0, 0))
        seq += 1
        raw = bytearray((stride+1)*height)
        for y in range(height):
            start = y*(stride+1)+1
            raw[start:start+stride] = im.pixels[y*stride:(y+1)*stride]
        compressed = zlib.compress(raw)
        if i:
            chunk(b"fdAT", struct.pack(">I", seq)+compressed)
            seq += 1
        else:
            chunk(b"IDAT", compressed)
    chunk(b"IEND", b"")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["encode", "decode"])
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--engine", choices=["r16", "a16"], default="r16")
    args = parser.parse_args()
    if args.input.stat().st_size > MAX_FILE:
        parser.error("Input exceeds file limit")
    data = import_image(args.input, args.engine) if args.mode == "encode" else args.input.read_bytes()
    with args.output.open("xb") as dst:
        try:
            if args.mode == "encode":
                dst.write(data)
            else:
                write_apng(data, dst)
        except Exception:
            dst.close()
            args.output.unlink()
            raise


if __name__ == "__main__":
    main()
