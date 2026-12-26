# Build and install XCMPLib

Run from the source root. You need a C11 compiler, a C++17 compiler,
threads and zlib. The CLI also links libpng. A local build does not need
administrator privileges. Package installation may require them.

The full Linux suite ran on Arch x86-64. The other distributions below are
installation recipes. See [test coverage](../README.md#test-coverage) for
the distinction between native runs, cross-builds and hosted jobs.

## Optional image formats

PNG, BMP and QOI are in every CLI build. The [QOI implementation](../third_party/qoi/qoi.h)
is from [phoboslab/qoi](https://github.com/phoboslab/qoi) under the MIT license.
Make and CMake detect each additional codec independently with pkg-config.
The library and language bindings do not link these dependencies.

| Format | pkg-config | Ubuntu 24.04 | Arch | Homebrew |
| --- | --- | --- | --- | --- |
| JPEG | libturbojpeg >= 2 | libturbojpeg0-dev | libjpeg-turbo | jpeg-turbo |
| WebP | libwebp >= 1 | libwebp-dev | libwebp | webp |
| TIFF | libtiff-4 | libtiff-dev | libtiff | libtiff |
| JPEG XL | libjxl >= 0.7 | libjxl-dev | libjxl | jpeg-xl |

After installing packages or switching options, run `make clean && make -j4`
or reconfigure CMake. For a minimal CLI use `make clean && make MINIMAL=1`
or `cmake -S . -B build -DXCMP_EXTRA_FORMATS=OFF`. Check `xcmp --help`
for the enabled formats.

## Linux dependencies

**Debian and Ubuntu**

```sh
sudo apt update
sudo apt install build-essential pkg-config zlib1g-dev libpng-dev cmake python3-pil python3-venv
```

**Arch Linux**

```sh
sudo pacman -S --needed base-devel pkgconf zlib libpng cmake python-pillow
```

**Fedora**

```sh
sudo dnf install gcc gcc-c++ make pkgconf-pkg-config zlib-ng-compat-devel libpng-devel cmake python3-pillow
```

**openSUSE Tumbleweed**

```sh
sudo zypper install gcc gcc-c++ make pkg-config zlib-devel libpng16-devel cmake python3-Pillow
```

**Alpine** (run as root)

```sh
apk add build-base pkgconf zlib-dev libpng-dev cmake python3 py3-pillow
```

### Build and check

```sh
make -j4
./xcmp --simd
make -j4 check
```

The default outputs are `xcmp`, `libxcmplib.a` and `libxcmplib.so`.
For just the libraries use `make -j4 libxcmplib.a libxcmplib.so`.
The full suite needs Python 3.10+ with Pillow and LittleCMS. For the native
C subset use `make check-native`. For extra binding tools see the
[language guide](../bindings/README.md).

## CPU selection

Use `uname -m` to identify the current machine. Install packages for your
native architecture. Both Linux builds use the same Make targets.

| CPU | Default build | Runtime check |
|---|---|---|
| x86_64 | `make -j4` | `./xcmp --simd` reports the selected path, e.g. AVX2 or SSE2 |
| aarch64 / ARM64 | `make -j4` | On NEON builds run the parity test below |

```sh
PYTHONPATH=bindings/python XCMPLIB_LIBRARY="$PWD/libxcmplib.so" python3 tests/neon.py
```

To select scalar code for one invocation, run `COMPACT_SIMD=scalar ./xcmp --simd`.
To compile without architecture-specific intrinsics use a fresh source tree
or clean the prior Make build. Make cannot detect changes to compiler flags.

```sh
make clean
make -j4 PORTABLE=1 check
```

The AVX-512BW path is experimental. See [SIMD checks](GUIDE.md#local-tests).
Use `XCMP_THREADS=1` to cap workers for a process independently of SIMD.

## Linux user installation

Choose a dedicated prefix. This keeps the installed files in your home directory.

```sh
prefix="$HOME/.local/xcmplib"
make install PREFIX="$prefix"
export PATH="$prefix/bin:$PATH"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export LD_LIBRARY_PATH="$prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
pkg-config --cflags --libs xcmplib
xcmp --simd
```

The exports last for this shell. For Python you can also set
`XCMPLIB_LIBRARY="$prefix/lib/libxcmplib.so"` in the environment.
Use `pkg-config --static --libs xcmplib` for static dependencies.
Remove the Make installation with `make uninstall PREFIX="$HOME/.local/xcmplib"`.
For a package staging tree use `make install DESTDIR="$PWD/build/stage" PREFIX=/usr`.

## Linux CMake

CMake 3.16+ can build in a separate directory. Set the prefix at configure
time so the generated pkg-config file points to the right location.

```sh
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local/xcmplib" -DCMAKE_INSTALL_LIBDIR=lib
cmake --build build/linux -j4
(cd build/linux && ctest --output-on-failure)
cmake --install build/linux
```

Use the exports above. To use `lib64`, change the install directory and
both library paths. Append `-DXCMP_CLI=OFF` for a library-only build or
`-DXCMP_PORTABLE=ON` for a portable build.

## Windows x64

Open the **UCRT64** terminal in [MSYS2](https://www.msys2.org/).
Update with `pacman -Syu` and reopen UCRT64 if prompted. From the source root run

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,libpng,zlib}
cmake -S . -B build/win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/build/stage-win"
cmake --build build/win -j4
(cd build/win && ctest --output-on-failure)
cmake --install build/win
build/stage-win/bin/xcmp.exe -e benchmarks/corpus/coffee.png coffee.xpxl
build/stage-win/bin/xcmp.exe -d coffee.xpxl restored.png
```

Keep the MSYS2 UCRT64 bin directory on PATH for the runtime DLLs.
MSVC is unsupported. The cross-built x64 CLI passed a coffee image
round trip and 16-bit PNG pipe checks in Wine. See the
[Windows workflow](../.github/workflows/windows.yml) for native tests.

## macOS

Install the Command Line Tools with `xcode-select --install` if needed.
Use a native terminal and [Homebrew](https://brew.sh/). Check `uname -m`
for `arm64` on Apple silicon or `x86_64` on Intel. The Homebrew prefix
below follows the active installation.

```sh
brew install cmake libpng
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix libpng)" -DCMAKE_INSTALL_PREFIX="$HOME/.local/xcmplib"
cmake --build build/mac -j4
(cd build/mac && ctest --output-on-failure)
cmake --install build/mac
"$HOME/.local/xcmplib/bin/xcmp" --simd
```

For Python export `XCMPLIB_LIBRARY="$HOME/.local/xcmplib/lib/libxcmplib.dylib"`.
Only the ARM64 cross-link was checked locally. See the
[macOS workflow](../.github/workflows/macos.yml).

## WebAssembly

Follow the [Emscripten build](../bindings/wasm/README.md) for browsers and Node.js.
