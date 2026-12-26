# Browser comparison

Run `make demo` from the repository root with Emscripten, Node.js 22+ and
npm available. Serve `build/site/` over HTTP with WebAssembly and JavaScript
MIME types. The first build downloads the locked dependencies. All runtime
assets are served from the same site. No files are uploaded.

Run `CHROME_PATH=/path/to/chrome node demo/test.js` after building, or omit
the variable for a matching Playwright Chromium installation. The test
intercepts requests locally and checks both XPXL engines, PNG restoration,
all six codecs, sample images, export formats and a malformed packet.

## Interpretation

- Input limits are 8 MP and 64 MiB per file, 16,384 pixels per side,
  12 files and 12 MP per batch. Use trusted files. Only 8-bit XPXL is supported.
- Open XPXL selects RGBA and reports the initial decode separately.
  Choose PNG, BMP, lossless WebP, QOI, JPEG XL or lossy JPEG. JPEG
  flattens transparency over white. The image tool omits metadata. RGB drops alpha.
  Grayscale uses (77R + 150G + 29B + 128) shifted right by eight bits.
- The slider shows the selected input and decoded result. Matching results
  reuse the input buffer after a byte comparison. Orange indicates changed
  pixels on the black difference map. Failed comparisons have no download.
- R16 and A16 use the chosen channels. The comparison libraries take RGBA,
  expanding grayscale and adding opaque alpha where needed. File savings
  compare packet bytes with uploaded bytes, even for lossy source files.
  Synthetic samples have no source file size.
- Each result uses one warm-up and one measured encode and decode. Rates
  use decimal MB of selected raw data. Timing includes adapter copies and
  excludes file reading, display, pixel comparison and initial module loading.
  This interactive measurement differs from the native benchmark protocol.

## Credits

Coffee by Rachel Michetti (CC0). XCMPLib is MIT licensed.
The browser build includes [jSquash](https://github.com/jamsinclair/jSquash)
PNG, QOI and WebP modules and wasm-feature-detect (Apache 2.0), and
[dusrel-image](https://github.com/dusmamud/dusrel-image) JPEG XL (MIT).
The build copies package licenses and [native codec notices](licenses/) to
the site. Highway uses Apache 2.0. See the [lockfile](package-lock.json) for versions.


## Files

Compress any file up to 16 MiB or restore a trusted CMT2 file. This path
preserves the original bytes, including headers and metadata. The suggested
name comes from stripping the final .cmt from the selected filename.
The packet does not record filenames. Incompressible inputs may be stored
verbatim. Never execute restored files automatically.
