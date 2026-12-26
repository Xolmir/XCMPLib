<!-- SPDX-FileCopyrightText: 2026 Xolmir -->
<!-- SPDX-License-Identifier: MIT -->

# XCMPLib user guide

[Installation](PLATFORMS.md) · [Benchmark suites](../benchmarks/README.md) · [Project overview](../README.md)

## Language bindings

[Go, Node.js, TypeScript, C#, Python, Rust, Java and Zig](../bindings/README.md) use the native
library directly. The [XPXL format notes](XPXL.md) describe the header,
storage codes, checksums and legacy packets. These are source integrations
for Linux. To build the Python wheel, run `uv build bindings/python`.

The [WebAssembly module](../bindings/wasm/README.md) also runs R16 and A16
in browsers, module workers and Node.js without a native library install.

## C++ and Python

The [C++17 wrapper](../include/xcmplib.hpp) owns pixels and metadata. Link it
against the native library. Invalid arguments and codec errors throw exceptions.

```cpp
#include <xcmplib.hpp>

int main() {
    xcmp::Image image{2, 1, 3, {255, 0, 0, 0, 0, 255}};
    auto packet = xcmp::encode(image);
    auto restored = xcmp::decode(packet);
    return restored.pixels == image.pixels ? 0 : 1;
}
```

The [Python module](../bindings/python/xcmplib.py) uses ctypes in the calling
process. Run this example from a Make build. An installed shared library on
the loader path also works without `XCMPLIB_LIBRARY`.

```sh
PYTHONPATH=bindings/python XCMPLIB_LIBRARY="$PWD/libxcmplib.so" python3 - <<'PY'
import xcmplib as xc

image = xc.Image(bytes([255, 0, 0, 0, 0, 255]), width=2, height=1, channels=3)
packet = xc.encode(image)
assert xc.decode(packet, max_bytes=1024) == image
PY
```

Both wrappers accept a decoded pixel byte limit. The limit excludes metadata,
codec workspace and copies. See [format limits](#format-and-limits).

## Command line

| Operation | Command |
| --- | --- |
| Encode with R16 | `./xcmp -e input.png output.xpxl` |
| Encode with A16 | `./xcmp -e -m a16 input.png output.xpxl` |
| Decode either engine | `./xcmp -d input.xpxl output.png` |
| Choose output by extension | `./xcmp -d input.xpxl output.bmp` |
| Write QOI to stdout | `./xcmp -d -f qoi input.xpxl - > output.qoi` |
| Check the selected CPU path | `./xcmp --simd` |

Run `./xcmp --help` for the formats in your build. The CLI detects the input
from its bytes, including on stdin. XPXL and XP16 store pixels without a
source file type. Decode uses the destination extension, with PNG as the
default for stdout and names without an extension. Override with `-f` or
`--format`. Unknown extensions fail. See [optional libraries](PLATFORMS.md#optional-image-formats).

| Still image | CLI support |
| --- | --- |
| PNG | 8 or 16 bits, optional EXIF and ICC |
| BMP | 24-bit BGR or 32-bit BGRA with standard byte order |
| QOI | 8-bit RGB or RGBA |
| JPEG (`.jpg`, `.jpeg`) | Lossy output, quality 95. Transparency is rejected. |
| WebP | Single frame, lossless output with exact RGB under transparency |
| TIFF (`.tif`, `.tiff`) | Single-page, top-left, stripped, contiguous unsigned gray, RGB or straight RGBA, 8 or 16 bits |
| JPEG XL (`.jxl`) | Single frame, integer samples, lossless 8 or 16-bit output |

Only PNG imports and exports EXIF and ICC. For other outputs, explicitly
use `--strip` if the packet has metadata. Non-PNG inputs use decoded samples
without orientation tags or color profiles. Gray expands to RGB for BMP,
QOI and WebP. WebP may omit an entirely opaque alpha plane. 16-bit packets
require PNG, TIFF or JPEG XL. Lossless outputs are decoded and checked
before writing. JPEG output is checked for readability and dimensions.

The long forms are `--encode`, `--decode`, `--engine`, `--strip` and `--help`. Options precede filenames. Use `--` to end option parsing, as in `./xcmp -e -- -photo.png photo.xpxl`. Named output files must be new. The CLI checks each image round trip before writing.

Use `-s` or `--strip` on encode or decode to omit EXIF and ICC, for example `./xcmp -es photo.png clean.xpxl`. Removing an ICC profile can change color rendering. Pixel bytes, including hidden RGB, remain intact. This option does not anonymize image content.

### Streaming raw pixels

Use [XPS1](XPS1.md) for incremental input and output with the C API
or CLI. Each strip carries at most 256 KiB of pixels. The final checksum
must pass before accepting the complete output.

```sh
./xcmp stream-encode 1024 768 3 < input.rgb > image.xps
./xcmp stream-decode < image.xps > restored.rgb
```

### Pipes

A single `-` selects stdin or stdout. These commands buffer a complete image in memory. When stdout carries binary data, diagnostics go to stderr.

```sh
./xcmp -e photo.png - | ./xcmp -d - restored.png
./xcmp -e photo.bmp - | ./xcmp -d -f qoi - - > restored.qoi
```

Shell redirection can overwrite files. Choose a fresh destination for `>`.

## Using the C API

Include [xcmplib.h](../include/xcmplib.h) and link with `-lxcmplib`. Supply interleaved, tightly packed 8-bit pixels in row order. The caller owns all buffers. This example encodes a small RGB image and verifies the decoded pixels.

```c
#include <xcmplib.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    xcmp_image image = {.width = 32, .height = 32, .channels = 3};
    uint8_t pixels[32 * 32 * 3] = {0};
    uint8_t restored[sizeof pixels];
    size_t capacity = xcmp_xpxl_bound(&image);
    if (!capacity) return 1;
    uint8_t *packet = malloc(capacity);
    if (!packet) return 1;

    size_t n = xcmp_xpxl_encode(&image, pixels, sizeof pixels,
                                XCMP_R16, packet, capacity);
    int ok = n && xcmp_xpxl_decode(packet, n, restored, sizeof restored)
               && memcmp(pixels, restored, sizeof pixels) == 0;
    free(packet);
    return ok ? 0 : 1;
}
```

Save the example as `example.c` and run it from the build directory.

```sh
cc -std=c11 -Iinclude example.c -L. -lxcmplib -o example
LD_LIBRARY_PATH=. ./example
```

For an existing packet, call `xcmp_xpxl_info` to obtain the required pixel buffer size and image description. Its EXIF and ICC pointers refer to bytes inside the packet. Keep that buffer alive while using them. Check the return value of `xcmp_xpxl_decode` before using any pixels. See [tests/api.c](../tests/api.c) for metadata and error handling.

The lower-level `xcmp_r16_*` functions work on planar prediction residuals and omit the XPXL header.

## How R16 works

The image filter predicts each sample from its neighbors and maps signed errors to unsigned bytes. For color images it also uses reversible color differences. R16 takes two adjacent error bytes from one row of a plane and splits their 16-bit value.

```text
word = (first << 8) | second
q    = word >> 4
r    = word & 15
word = (q << 4) | r
```

The split keeps all 16 bits. Compression comes from the probabilities assigned to the three symbols. The decoder first recovers the upper eight bits of the quotient, then the remainder, then the lower four bits of the quotient. The last step selects a frequency table according to whether the remainder is below four. An unpaired byte at the end of a row is coded on its own.

R16 groups eight consecutive prediction errors within a row. When a group contains only zeros, one rANS flag replaces four pairs. Otherwise the flag is followed by the usual pair symbols. The flag model uses the left and upper groups and, for color differences, the corresponding green group. A trailing partial group uses ordinary R16 coding.

Below 128 KiB of residuals, R16 uses flags when both zero and nonzero groups occur at least `max(64, floor(group_count / 256))` times. Otherwise it keeps the shorter of the two original frequency table representations.

Larger images always use flags and compact tables. R16 centers the color differences at 128 before prediction so small negative and positive values stay close. It estimates activity from the last two residuals in the row and three in the previous row. For color differences it also distinguishes green residuals of zero, 1–3 and 4 or more after ZigZag. A separate set of contexts models non-opaque alpha. For RGB planes totaling at least 6 MiB, the previous residual being zero selects a separate table.

R16 skips an entirely opaque alpha plane and restores it as 255 on decode. A16 uses adaptive coding on blocks of up to 64 KiB. Both encoders fall back to raw pixels when the encoded payload would be at least as large.

### Parallel processing

All bands share one frequency model. Each band starts a new rANS stream and resets the entropy context at its top edge. MED prediction still spans the entire image. The decoder restores the planes independently, then combines them into pixels.

The number of bands is the filtered byte count divided by 512 KiB, rounded up and capped by image height and the storage mode. The encoder writes a four-byte big-endian length before each band except the last. Each band begins with a four-byte rANS state. The decoder checks the lengths and final states.

Set `XCMP_THREADS` from 1 to 12 before starting a process to cap workers per call, including the calling thread. The default also respects the hardware concurrency reported by the runtime. Worker count never changes packet bytes. For example, use `XCMP_THREADS=1 ./xcmp -e input.png output.xpxl` when parallelizing across files.

## Format and limits

- XPXL accepts grayscale, RGB and RGBA with 8 bits per channel. Each dimension is limited to 65,535 pixels and the decoded pixel buffer to 512 MiB.
- The PNG adapter expands palettes and transparency. For 16-bit samples it writes XP16. Use xcmp-animation for animation. PNG compression settings and arbitrary ancillary chunks are not preserved.
- New `.xpxl` packets retain the `CPI2` signature. The header records dimensions, channels, storage code, EXIF and ICC lengths, and a pixel CRC32. Metadata and the payload follow, with a final CRC32 over the preceding bytes.
- Codes 7–8 use zero blocks, 9–10 add up to six bands, and 11–12 add centered chroma. Codes 13–14 allow up to twelve bands and use either separate alpha contexts for four stored planes or a zero/nonzero transition model for three. The even code in each of these pairs restores an omitted opaque alpha plane.
- Older readers reject unfamiliar storage codes. The current decoder retains codes 0–6 and legacy CPI1 support. R8 is available for historical tests only.
- Combined EXIF and ICC data is limited to 16 MiB. Non-PNG image files are limited to 536 MiB on input. These limits apply to data sizes. Peak memory includes working buffers and verification copies.

### Handling untrusted data

The format is experimental. Keep originals and use trusted inputs. CRC32 checks for corruption. It cannot authenticate a sender or detect malware. XPXL preserves metadata, which can include personal information.

For a service processing uploads, run the CLI in a separate unprivileged process with memory, CPU, time and output limits. Restrict filesystem and network access. Keep libpng and zlib updated.

## Tests

### Local tests

`make check-native` runs the C API tests. The full suite also requires Python 3.10+ and Pillow with LittleCMS support. Run `make -j4 check-sanitize` with Clang, compiler-rt and Python installed to exercise the C API and image CLI tests under AddressSanitizer and UndefinedBehaviorSanitizer in a temporary build.

```sh
make -j4 check
python3 tests/xpxl.py test images/ --limit 0 --engine r16 --repeat 3 --png none --csv run.csv
```

The benchmark checks decoded pixels and metadata and records complete packet sizes in a new CSV. New reports use row numbers. For local comparisons only, pass `--path-ids` to generate the stable path hashes required by [compare_r16.py](../tests/compare_r16.py). Keep local reports private. Historical `r16-plus` results refer to the encoder before zero-block coding.

On NEON-enabled AArch64 builds the forward MED predictor and remainder
packing use NEON by default. Set COMPACT_SIMD=scalar to disable them.
The Oracle timing report predates this path and used the portable build.

On x86-64 the image predictor selects AVX2 or SSE2 automatically. SSSE3 also accelerates remainder packing. These kernels use integer arithmetic. Set `COMPACT_SIMD` before startup to select `scalar`, `sse2`, `ssse3`, `avx2` or the experimental `avx512bw` image predictor. Unsupported requests fall back to scalar. Check the selection with `./xcmp --simd`. To compile without AVX2, run `make -j4 PORTABLE=1 check` in a separate clean checkout.

### Optional upstream samples

Run `python3 tests/public.py` to download 13 PNGs from [scikit-image v0.24.0](https://github.com/scikit-image/scikit-image/tree/v0.24.0/skimage/data). This opt-in test sends no local files and saves no images. It checks dimensions, mode, pixel bytes, EXIF and ICC after decoding both engines. The regular test suite runs offline.
