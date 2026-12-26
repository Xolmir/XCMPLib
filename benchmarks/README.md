# Reproducible lossless image measurements

## 100 museum images · RGB8

[Unscaled JPEG inputs](reports/originals.md) · [256 px inputs](reports/collection.md) · [Inputs, settings and reproduction](cma100/README.md) · [Per-image timings](reports/originals.json)

Run `make benchmark-originals` on Linux for the 100 unscaled source images.
Use `make benchmark-100` for the same works downsampled to 256 px. Each codec
runs in a separate process. These inputs and RSS measurements are separate
from the development suites below.

## Graphics

[Size report](reports/graphics.md) · [Generator](graphics.py) · [Google URLs and SHA-256](webp_sources.json)

`make check` verifies R16 and A16 on nine generated images offline.
`make benchmark-graphics` adds PNG level 6, lossless WebP method 4 with
exact RGB, and 15 downloads from Google's [photo](https://developers.google.com/speed/webp/gallery)
and [alpha galleries](https://developers.google.com/speed/webp/gallery2).
Use curl and Pillow 13.0.0 with WebP support to match the report.
The ignored cache is in `results/webp/`. Every decode must match dimensions,
channels and bytes, including hidden colors. Reported sizes include headers.
The original lossy downloads are excluded from lossless packet totals.

The generated cases cover a sprite, repeated tiles, nearest-neighbor scaling,
binary and soft alpha, hidden RGB, fully transparent pixels and two drawn
UI panels. The panels simulate screenshots. Fonts may vary by Pillow version.
The two sets of RGBA WebPs depict the same five subjects. Avoid treating
these related examples as independent samples.

## Google WebP gallery · five RGBA images

[Packet sizes by file](reports/webp.md) · [Reproduction script](webp_gallery.py)

Run `make benchmark-webp` with curl and a WebP-enabled Pillow build.
The first run downloads the five lossless gallery files into the ignored
`results/webp/` directory. Source hashes are checked on each run. This
comparison covers sizes only. Source files and re-encoded WebPs are reported
separately because the gallery may use different encoding settings.

## Development suites · six real images and 50 synthetic cases

[Local AMD Ryzen 5 5500](reports/local.md) · [Oracle Cloud ARM Neoverse-N1](reports/oracle.md) ·
[R16 diagnostics](reports/r16.csv)

These are measurements from two specific Linux environments. The Oracle VM
exposed two logical CPUs and reported Neoverse-N1 through lscpu. Its host SKU
is unknown. The local machine exposed twelve logical CPUs. Different builds,
memory systems and virtualization affect timings. Neither result predicts
performance on other machines.

## Reproduce

Run from the repository root with Python 3.10+ and Pillow. No network access
is used by the runner. WebP and QOI depend on Pillow support. Installing NumPy
and imagecodecs with libjxl enables JPEG XL. The checked-in local report used
Pillow 13.0.0, NumPy 2.5.5 and imagecodecs 2026.11.11. All six local codecs
were exercised. The Oracle report covers R16 and A16 only.

```sh
make -j4
make benchmark
make benchmark-real
make benchmark-synthetic
make benchmark-threads
make benchmark-metadata
make -s benchmark-full BENCH_ARGS='--report run.json' > run.csv
python3 benchmarks/report.py run.json > run.md
make -s benchmark-analysis > analysis.csv
```

Pass `PYTHON=/path/to/venv/bin/python` to Make to select an interpreter.
Use `BENCH_ARGS='--device lab --build gcc --repeat 7'` to label runs.
For a machine without Pillow, export public pixels locally with
`make benchmark BENCH_ARGS='--export-photos photos.zip'` and transfer that
archive alongside the scripts and matching library. Run
`make benchmark-full BENCH_ARGS='--native --raw photos.zip --report run.json'`
with a prebuilt library. The ZIP contains only bundled photo pixels and a
manifest. Both reports agree on all shared pixel hashes and encoded lengths.

## Method

- Verify the source hashes before reading PNGs. Decode once to the same
  tightly packed 8-bit bytes. Measure complete packets including headers.
  Every decode must reproduce dimensions, channel count, pixel bytes and any
  supplied metadata. A mismatch stops the run. Unsupported cases are omitted.
- One warm-up per codec, then five timed round trips in rotating order.
  Use medians and median absolute deviations (MAD) of wall time. The Python
  adapters, copies and allocation are timed. Disk reads, procedural generation
  and verification are outside the timer. RSS is the high-water mark of the
  whole Python process, including imports and buffers, not a per-codec figure.
- PNG uses level 6. WebP uses lossless method 4 and exact hidden RGB. QOI
  uses Pillow defaults. WebP and QOI skip grayscale to avoid channel conversion.
  WebP drops the alpha channel on fully opaque RGBA, so those rows are omitted.
  JPEG XL uses lossless effort 5 with one worker. XPXL defaults to a one-worker
  cap here. The scaling case uses a repeating byte ramp across 12 row bands.
  Worker caps do not guarantee the number of threads in use.
- Ratio is raw bytes / packet bytes. BPP counts bits per pixel. MB and MP
  use decimal units. Worker speedups use the one-worker median for that device.
  Photo and synthetic scores are kept separate. The metadata case uses fixed
  opaque EXIF/ICC test markers on the same RGBA gradient, only for XPXL.
- Synthetic inputs use 256 × 256 pixels and a fixed seed. The 50 cases cover
  gradients, Perlin and random noise, Mandelbrot, sparse pixels, repeated tiles,
  XOR, palettes and alpha patterns. See [samples.py](samples.py). The sources
  are a small exploratory corpus. They are also used for development.
- [Diagnostics](analyze.py) use the native MED filter. Entropies are empirical
  marginal bits per residual or per quotient/remainder symbol before context
  modeling and zero skipping. Odd final samples are excluded from pairs.
  Table bytes include padding. Body bytes include band lengths and rANS states.
  Raw fallback uses zero table bytes. Container bytes include checksums.

## Image provenance

Original files from [scikit-image v0.24.0](https://github.com/scikit-image/scikit-image/tree/v0.24.0/skimage/data).
See the [source credits](https://github.com/scikit-image/scikit-image/blob/v0.24.0/skimage/data/_fetchers.py),
[upstream hashes](https://github.com/scikit-image/scikit-image/blob/v0.24.0/skimage/data/_registry.py)
and [local checksums](corpus/SHA256SUMS). [CC0](https://creativecommons.org/publicdomain/zero/1.0/)
and public domain status apply to the images. MIT applies to the code.

| File | Credit | Status |
|---|---|---|
| [camera](corpus/camera.png) | Lav Varshney | CC0 |
| [coffee](corpus/coffee.png) | Rachel Michetti | CC0 |
| [brick](corpus/brick.png) | CC0Textures, Bricks25 | CC0 |
| [grass](corpus/grass.png) | linolafett, Grass-01 | CC0 |
| [gravel](corpus/gravel.png) | CC0Textures, Gravel04 | CC0 |
| [astronaut](corpus/astronaut.png) | NASA, Eileen Collins | Public domain |

## R16 update after the initial reports

The checked-in local and Oracle snapshots predate the frequency refinement. On the same six photos and fifty synthetic images, 11 outputs
shrank, 42 were unchanged and three grew by one byte each. The photos saved
57 bytes in total. The initial gradient stayed at 13,753 bytes. All 56 images
decoded exactly. These are development inputs.

To reproduce the peak memory check, run the following in a fresh process for
each sample. Use the matching bindings and native library from each revision.
The script prints packet bytes, process peak RSS in KiB at the end of encoding,
elapsed seconds and SHA-256. It then verifies a lossless decode.

```sh
XCMP_THREADS=4 PYTHONPATH=bindings/python XCMPLIB_LIBRARY="$PWD/libxcmplib.so" python3 benchmarks/memory.py
```

The baseline was a pre-release build outside the published history.
Five alternating runs per build on the local Ryzen 5 5500 with Python 3.14
and GCC 16.2.1 used a seeded 4096 × 3072 RGB noise image. Median peak RSS
fell from 257,440 to 231,236 KiB. All ten raw fallback packets matched.
This measures the whole Python process on one workload.

Both decoders read each other's 56 R16 packets byte-for-byte back to the
input pixels during development. The checked-in historical measurements
are retained for comparison. The new AVX-512 packing path was checked with
SIMDe 0.8.4 against scalar output for 0–1024 groups. Native AVX-512 speed
and correctness still need a machine with AVX-512F and AVX-512BW.
