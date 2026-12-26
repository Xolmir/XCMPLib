# High-depth images and animation

These experimental containers reuse complete XPXL packets. All integers
are unsigned and big-endian. Decoders reject invalid checksums. Keep originals.

## XP16

Use the normal PNG commands for 16-bit grayscale, RGB48 and RGBA64.

```sh
./xcmp -e input16.png output.xp16
./xcmp -d output.xp16 restored16.png
```

The CLI detects depth on input. Grayscale plus alpha expands to RGBA.
The C API uses xcmp_xp16_bound, xcmp_xp16_encode, xcmp_xp16_info and
xcmp_xp16_decode. Buffers contain interleaved samples, high byte first.
The 512 MiB limit includes both bytes per sample. Python accepts
`xc.encode(image, depth=16)`. Decode detects XP16 automatically and
`image.depth` reports 8 or 16. Other language wrappers still expose 8-bit XPXL.

| Offset | Contents |
|---|---|
| 0 | ASCII XP16 |
| 4 | 32-bit length H |
| 8 | H bytes of CPI2, high bytes with optional EXIF and ICC |
| 8+H | CPI2 low bytes without metadata, through four bytes before EOF |
| Last 4 | zlib CRC32 of all previous bytes |

The two packets must have identical dimensions and channels. Each sample is
reconstructed as 256 times its high byte plus its low byte. The packet adds
at most 64 bytes to uncompressed samples plus metadata. This is a byte-plane
representation. Prediction runs independently on the two planes.

## XAN1

Install the [Python binding](../bindings/python/README.md) with its animation
extra and the matching shared library. From a Make checkout on Linux:

```sh
export XCMPLIB_LIBRARY="$PWD/libxcmplib.so"
python -m pip install './bindings/python[animation]'
xcmp-animation encode input.gif clip.xan
xcmp-animation decode clip.xan restored.png
```

The animation tool imports Pillow-rendered GIF, APNG and animated WebP
frames. It stores 8-bit RGBA canvases and writes APNG. APNG poster images
are skipped. Frame durations are rounded to integer milliseconds (0–65535).
Zero plays means repeat forever. GIF repeat counts are converted to total
plays. Palette indices, original disposal instructions, source file bytes
and metadata are outside the format. WebP requires a Pillow build with WebP.
The ordinary PNG CLI rejects animations to avoid silently losing frames.

The Python module xcmp_animation exposes encode, decode, import_image and
write_apng. Encode consumes pairs of xcmplib.Image and duration in milliseconds.
Decode returns a list of pairs and a play count. The native C reader
xcmp_animation_frame returns one borrowed packet and the required pixel size.
It scans the container and checks the outer CRC. Decode the returned packet
with xcmp_xpxl_decode before using it. Keep the source alive throughout.

| Field | Encoding |
|---|---|
| Signature | ASCII XAN1 |
| Count and plays | Two 32-bit fields, 1–65535 frames |
| Each frame | 32-bit duration, 32-bit packet length, one CPI2 packet |
| Trailer | 32-bit zlib CRC32 of all previous bytes |

Frames have equal dimensions, four channels and no EXIF or ICC. There is no
interframe dependency. Total decoded pixels are capped at 512 MiB. File size
is capped at 512 MiB. Temporary allocations can increase peak memory.
