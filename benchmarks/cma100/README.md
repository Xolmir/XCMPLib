# CMA100 · 100 museum images

[Unscaled results](../reports/originals.md) · [Thumbnail results](../reports/collection.md) · [Source URLs and SHA-256](manifest.json) · [Unscaled rows](../reports/originals.json)

![All 100 inputs in manifest order](../../docs/cma100.jpg)

The [Cleveland Museum of Art](https://www.clevelandart.org/open-access) marked
these images [CC0](https://creativecommons.org/publicdomain/zero/1.0/).
There are 20 photographs and 10 objects each from ceramics, drawings, glass,
jewelry, paintings, prints, sculpture and textiles. Categories describe the
objects. Many of the images are studio photographs of artworks.

We requested up to 25 records per type from the museum API with
`has_image=1&cc0=1`, excluded selected subjects by title and took available
images in response order until each quota was full. Codec results played
no role in selection. This fixed sample does not cover screenshots, transparency or 16-bit data.

## Two resolutions of the same 100 works

The [web JPEGs](manifest.json) are the exact source files downloaded from the museum.
Their long edges range from 750 to 1,263 pixels. We apply EXIF orientation
and convert to RGB without resizing, giving 204,587,592 bytes of pixels.
The museum also distributes larger print JPEGs and archival TIFFs.
These are separate assets. The web benchmark measures lossless compression
of the decoded pixels, including any artifacts left by the source JPEG.

For the thumbnail comparison we read each web
JPEG with Pillow 13.0.0, applied EXIF orientation, converted to RGB,
called `thumbnail((256, 256), Image.Resampling.LANCZOS)`, cleared image
metadata and saved a PNG. Both source and derived file hashes are recorded.
Only the small PNGs are tracked. The unscaled run uses curl to download
about 34 MiB into the ignored `results/cma100/` cache on first use. It
checks every SHA-256 before reuse. A missing or changed upstream file
stops the run. The thumbnail comparison works offline.

## Repeat on Linux

Run from the repository root in a clean checkout with the
[build dependencies](../../docs/PLATFORMS.md), Python 3.13 and venv.
The pinned versions match the recorded run. Other versions may change results.

```sh
python3.13 -m venv build/bench
build/bench/bin/python -m pip install Pillow==13.0.0 numpy==2.5.5 imagecodecs==2026.11.11
make -j4 libxcmplib.so
make -s benchmark-originals PYTHON=build/bench/bin/python
build/bench/bin/python benchmarks/verify_collection.py --originals
python3 benchmarks/summary.py results/originals.json > results/originals.md
# Optional thumbnail comparison
make -s benchmark-100 PYTHON=build/bench/bin/python
python3 benchmarks/summary.py results/collection.json > results/collection.md
```

Save the Markdown beside its JSON so the relative links resolve.
The default run keeps new results out of the tracked reference files.

## Measurement protocol

The [runner](../collection.py) checks 100 distinct records, file hashes,
RGB dimensions and unique pixel hashes. It starts one fresh process at a time
in the order below. Each process reads one JPEG or PNG at a time. Codec inputs are
identical decoded RGB bytes. Size includes the complete encoded packet.
Neither JPEG reconstruction nor source metadata is measured.

| Packet | Adapter | Configuration |
|---|---|---|
| XPXL R16 and A16 | Python ctypes | One worker, default Make flags, GCC 16.2.1, AVX2 on the recorded host |
| PNG | Pillow, zlib 1.4 | Level 6 |
| WebP | Pillow, libwebp 1.6.0 | Lossless, exact, method 4 |
| QOI | imagecodecs, qoi 4461cc3 | Default |
| JPEG XL | imagecodecs, libjxl 0.13.0 | Lossless, effort 5, one thread |

Each image gets one warm-up and five timed round trips per codec. Every
decode must match bytes, dimensions and channel count. Packet length must
stay constant. The [unscaled](../reports/originals.json) and [thumbnail](../reports/collection.json) files record median and
median absolute deviation in nanoseconds for each direction. Totals sum
medians. Rates divide raw bytes by those totals. Disk reads, input image
decoding and verification are outside the timers. Python calls, copies and
allocations are included. These are application timings at specific settings.
Adapter overhead, fixed run order and CPU frequency can affect rankings.
Other builds and tests ran during part of the unscaled measurement.
Both XPXL engines started with the old 256 MiB build. All 100 images
fit within that limit. The archival checks below use the 512 MiB build.

Linux reports resident memory through `/proc/self/status`. The baseline is
VmRSS after loading the adapter and manifest. VmHWM is the peak over that
codec process, including imports, image loading, buffers and verification.
The difference cannot isolate the codec's own allocations.

## Archival TIFF spot checks

Two larger museum downloads were checked separately from both timed suites.
These checks use RGB8 with no metadata. The files are available from the
museum and are excluded from the repository.

| Source | Dimensions | Pixel bytes | Result |
|---|---:|---:|---|
| [1991.1](https://openaccess-cdn.clevelandart.org/1991.1/1991.1_full.tif) | 4,992 × 5,540 | 82,967,040 | R16 encoded 18,878,341 bytes and decoded every pixel exactly |
| [1962.154](https://openaccess-cdn.clevelandart.org/1962.154/1962.154_full.tif) | 10,948 × 10,314 | 338,753,016 | R16 encoded 59,237,828 bytes and decoded every pixel exactly |

For both files we passed the unscaled Pillow RGB bytes to the Python
binding and checked that `xc.decode(xc.encode(image)) == image`. The second input exceeds the previous 256 MiB limit and fits the current 512 MiB limit. SHA-256 of the two downloads in table order

```text
b1e9da57bb0420dbb3335ac97dae9a3bf2c12fd435794f9554e6134c2b275655
4093834f3699533c992c9c9817d24a53019f4e21c70a0e6abafc156ce60b74a8
```
