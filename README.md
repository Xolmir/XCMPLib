<!-- SPDX-FileCopyrightText: 2026 Xolmir -->
<!-- SPDX-License-Identifier: MIT -->

![XCMPLib · lossless image codec](docs/social-preview.png)

[![Linux](https://github.com/Xolmir/XCMPLib/actions/workflows/test.yml/badge.svg?branch=main)](https://github.com/Xolmir/XCMPLib/actions/workflows/test.yml)
[![Bindings](https://github.com/Xolmir/XCMPLib/actions/workflows/bindings.yml/badge.svg?branch=main)](https://github.com/Xolmir/XCMPLib/actions/workflows/bindings.yml)
[![Windows](https://github.com/Xolmir/XCMPLib/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/Xolmir/XCMPLib/actions/workflows/windows.yml)
[![macOS](https://github.com/Xolmir/XCMPLib/actions/workflows/macos.yml/badge.svg?branch=main)](https://github.com/Xolmir/XCMPLib/actions/workflows/macos.yml)

[![Graphics](https://github.com/Xolmir/XCMPLib/actions/workflows/graphics.yml/badge.svg?branch=main)](https://github.com/Xolmir/XCMPLib/actions/workflows/graphics.yml)
[![License MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![Experimental v0.1.0](https://img.shields.io/badge/v0.1.0-experimental-orange)](CHANGELOG.md)

# XCMPLib

An experimental lossless image codec written in C and C++. **R16** predicts
pixels and codes pairs of prediction errors. **A16** adapts its model as it
reads each block. Both store grayscale, RGB or RGBA pixels in XPXL packets.

[Browser demo](https://xolmir.github.io/XCMPLib/) · [Try it](#quick-start) · [Install](docs/PLATFORMS.md) · [Languages](#languages) · [Tests](#test-coverage) · [Format](docs/XPXL.md) · [Roadmap](ROADMAP.md)

## Six codecs on 100 images

Every decoder recovered the same **204,587,592 RGB bytes**. We decoded
[100 CC0 museum web JPEGs](benchmarks/cma100/README.md) at their original
dimensions (750–1,263 px on the long edge). The inputs already contain JPEG
artifacts. This test preserves the decoded pixels. The museum's larger
[archival TIFFs](benchmarks/cma100/README.md#archival-tiff-spot-checks)
are covered separately.

AMD Ryzen 5 5500 · Arch Linux x86-64 · GCC 16.2.1 · AVX2 · one XCMPLib worker

| Codec | Bytes | Encode ms | Decode ms | Peak MiB |
|---|---:|---:|---:|---:|
| **R16** | **55,554,153** | **2,078.36** | **2,739.65** | **48.23** |
| A16 | 57,862,349 | 40,037.83 | 40,831.77 | 84.62 |
| PNG | 88,668,557 | 14,299.35 | 1,310.11 | 44.77 |
| WebP | 58,803,144 | 25,988.52 | 939.38 | 94.77 |
| QOI | 96,996,834 | 432.33 | 351.72 | 59.19 |
| JPEG XL | 54,720,490 | 25,551.79 | 8,868.41 | 104.13 |

In the six-codec museum run, times sum the median of five trials per image after one warm-up. Peak RSS
covers a fresh process per codec, including Python, adapters and buffers.
All 3,600 museum round trips passed. These numbers describe this machine and these
settings. The [full report](benchmarks/reports/originals.md) includes
throughput, compression ratios, baseline RAM and every image size.

[Inspect the inputs](docs/cma100.jpg) · [Reproduce](benchmarks/cma100/README.md) · [Raw timings](benchmarks/reports/originals.json)

### How the input changes the result

All comparisons start from identical decoded pixels within each row.
WebP uses lossless mode, exact RGB and method 4. Sizes include the full packet.

| Inputs | R16 bytes | WebP bytes | Smaller packet count |
|---|---:|---:|---|
| [100 museum JPEGs, RGB](benchmarks/reports/originals.md) | 55,554,153 | 58,803,144 | R16 on 99/100 |
| [Same works at 256 px](benchmarks/reports/collection.md) | 5,389,134 | 5,203,358 | WebP on 89/100 |
| [5 Google lossless WebPs, RGBA](benchmarks/reports/webp.md) | 455,303 | 411,150 | WebP on 5/5 |

These samples differ in content, resolution and channels. They cannot
establish a general ranking or isolate the effect of the source format.
The WebP gallery row uses freshly encoded packets. The five downloaded
WebP files total 395,520 bytes with their original settings.

### Pixel art, transparency and UI

The [graphics suite](benchmarks/reports/graphics.md) compares the same
decoded pixels with four lossless encoders. Each row totals packet bytes.
The last two sets start from lossy Google files. Only the re-encoding is
lossless. The alpha versions share subjects with the five lossless samples.

| Inputs | R16 | A16 | PNG | WebP |
|---|---:|---:|---:|---:|
| 3 pixel art examples | 15,646 | 15,757 | 5,635 | 724 |
| 4 transparency patterns | 25,741 | 13,195 | 12,235 | 8,114 |
| 2 generated UI panels | 21,241 | 24,586 | 29,358 | 4,028 |
| 5 Google lossless RGBA | 455,303 | 507,056 | 606,306 | 411,150 |
| 5 Google lossy RGB | 3,002,584 | 3,159,560 | 4,860,507 | 3,215,088 |
| 5 Google lossy RGBA | 516,616 | 571,687 | 725,300 | 525,746 |

The repeated tiles strongly favor WebP. On the fully transparent image
with varied hidden RGB, PNG used 886 bytes and R16 used 6,782.
[Run these checks](benchmarks/README.md#graphics).

On the separate 256×256 RGBA gradient
in `make benchmark`, PNG used **1,606 bytes**, A16 used **3,591** and
R16 used **13,753**.

### Other measurements

The [Ryzen 5 5500](benchmarks/reports/local.md) and
[Oracle Cloud ARM64](benchmarks/reports/oracle.md) reports cover six real
images and 50 synthetic cases on an earlier R16 revision. The Oracle VM
exposed two Neoverse-N1 CPUs and ran a portable build. Its 81.5 MiB peak
covers the whole suite. There is no ARM measurement for the table above.
See [benchmark methods](benchmarks/README.md) for thread scaling and metadata.

## Quick start

From the source root on Linux with Make, C11, C++17, libpng and zlib installed
([dependency commands](docs/PLATFORMS.md#linux-dependencies)) run

```sh
make -j4
./xcmp -e benchmarks/corpus/coffee.png coffee.xpxl
./xcmp -d coffee.xpxl restored.png
```

The CLI reads and writes PNG, BMP and QOI. [Optional packages](docs/PLATFORMS.md#optional-image-formats)
enable JPEG, WebP, TIFF and JPEG XL. Run `./xcmp --help` to check your build.
Decode selects the output extension or accepts `-f`, for example
`./xcmp -d -f bmp coffee.xpxl - > coffee.bmp`. JPEG output is lossy.
See [format limits and metadata](docs/GUIDE.md#command-line).

The restored PNG has the same pixels. Its compressed bytes and ancillary
chunks may differ. Keep your originals while the formats are experimental.

| Target | Build path |
|---|---|
| Debian, Ubuntu, Arch, Fedora, openSUSE, Alpine | [Packages and local install](docs/PLATFORMS.md#linux-dependencies) |
| Linux x86-64 or ARM64 | [SIMD, NEON and portable builds](docs/PLATFORMS.md#cpu-selection) |
| Windows x64 | [MSYS2 UCRT64 and Ninja](docs/PLATFORMS.md#windows-x64) |
| macOS Apple silicon or Intel | [Homebrew and CMake](docs/PLATFORMS.md#macos) |

## Browser demo

[Demo source](demo/) · [WebAssembly build](bindings/wasm/README.md)

Compare R16, A16, PNG, WebP, QOI and JPEG XL in the [live demo](https://xolmir.github.io/XCMPLib/).
Paste images with Ctrl+V or ⌘V, or open XPXL and choose PNG, BMP, WebP, QOI, JPEG XL or lossy JPEG.
Batch image measurements can be exported as CSV or JSON.
The browser checks decoded pixels and shows a difference map. Canvas may
change hidden RGB when reading JPEG or WebP. For build instructions and
measurement details see the [demo guide](demo/README.md).

## Languages

These are source integrations. The native wrappers call the library in the
same process. WebAssembly builds the codec into a module.

| Interface | Samples | Start here |
|---|---|---|
| C, CLI | 8 or 16 bit | [C API](docs/GUIDE.md#using-the-c-api) · [CLI](docs/GUIDE.md#command-line) |
| Python | 8 or 16 bit | [ctypes](bindings/README.md#python) · [XP16](docs/EXTENSIONS.md#xp16) |
| C++17 | 8 bit | [Header and example](docs/GUIDE.md#c-and-python) |
| Go, C# | 8 bit | [cgo](bindings/README.md#go) · [.NET](bindings/dotnet/) |
| JavaScript, TypeScript | 8 bit | [Node.js addon and types](bindings/README.md#nodejs-and-typescript) |
| Rust, Java, Zig | 8 bit | [Cargo, JNI and Zig](bindings/README.md#rust-java-and-zig) |
| Browser and Node.js | 8 bit | [WebAssembly](bindings/wasm/README.md) |

## Test coverage

The badges above link to GitHub Actions on `main`. Open a run to see each
job and failed step. The table summarizes local and hosted checks.

| Workflow | Evidence |
|---|---|
| [Graphics](.github/workflows/graphics.yml) | 96 local round trips passed across 15 Google WebPs and 9 generated inputs. |
| [Linux](.github/workflows/test.yml) | Arch x86-64 native and portable suites passed. CTest 4/4, ASan and UBSan subsets passed. |
| [Linux ARM64](.github/workflows/test.yml) | Earlier Oracle NEON packet checks passed. The hosted job uses Ubuntu ARM64. |
| [Bindings](.github/workflows/bindings.yml) | Go, Node.js, C#, Python, Rust, Java, Zig and Wasm tests passed on Linux. The TypeScript example passed strict type checking. |
| [Windows](.github/workflows/windows.yml) | [Native Windows x64](https://github.com/Xolmir/XCMPLib/actions/runs/51948811384) passed CTest and PNG pipes. |
| [macOS](.github/workflows/macos.yml) | [Native macOS](https://github.com/Xolmir/XCMPLib/actions/runs/51948811419) passed CTest, PNG pipes and Python tests. |

[Run tests locally](docs/GUIDE.md#tests) · [Check binding fixtures](bindings/README.md#integration-tests)

## How R16 works

Suppose two neighboring prediction errors map to bytes `1F A7`. R16
splits the word `0x1FA7` into quotient `0x1FA` and remainder `7`.
Shifting the quotient left four bits and adding the remainder restores
all 16 bits. Compression comes from assigning shorter codes to likely
symbols and using a single flag for groups of eight zero errors.

[Prediction and coding](docs/GUIDE.md#how-r16-works) · [Worker limits](docs/GUIDE.md#parallel-processing) · [Streaming](docs/XPS1.md) · [16-bit images and animation](docs/EXTENSIONS.md)

### What happens if pixels or packets change?

Editing pixels and encoding again preserves the edited image, including
colors under transparent pixels. An existing packet still contains the
previous image. XPXL checks CRC32 on the packet and on the decoded pixels.
Discard output if decoding fails. These checks provide no repair or sender
authentication. [Format details](docs/XPXL.md)

XPXL limits decoded pixels to 512 MiB and combined EXIF and ICC data to
16 MiB. Workspace and copies require additional memory. Use trusted inputs.
[Format limits and compatibility](docs/GUIDE.md#format-and-limits)

## Credits

Code © 2026 Xolmir · [MIT](LICENSE) · [Changes](CHANGELOG.md).
AI tools assisted development, testing and documentation.
[Development images](benchmarks/README.md#image-provenance) are CC0 or
public domain. The banner adapts Frederic Edwin Church’s
[Twilight in the Wilderness](https://www.clevelandart.org/art/1965.233),
Cleveland Museum of Art, CC0.
