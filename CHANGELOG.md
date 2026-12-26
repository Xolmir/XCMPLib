# Changelog

## v0.2.0 · Experimental

- Remove standalone file compression from the CLI, browser demo and WebAssembly
  wrapper. Use commit `ed959e5` to restore older standalone CMT2 files.
  A16 image packets remain compatible.
- Add BMP, QOI and optional JPEG, WebP, TIFF and JPEG XL to the CLI.
- Accept pasted images in the demo with selectable pixel limits.

- Compare six codecs in the browser, open XPXL images, choose an export format
  and download batch results as CSV or JSON.

## v0.1.0 · Experimental

- Raise the decoded pixel limit to 512 MiB. Readers built with the previous
  256 MiB limit reject larger images. Applications can set a lower decode
  budget. Peak working memory can exceed the pixel limit.
- Add an opt-in unscaled museum benchmark with a local, hash-checked cache.

- Add XP16 high-depth PNG, timed XAN1 frames and APNG export.
- Add Rust, Java and Zig source bindings and Windows and macOS build jobs.
- Reuse encoder buffers, refine R16 normalized frequencies and add opt-in
  AVX-512 remainder packing. Existing XPXL packets remain readable.


- Add XPS1 raw pixel streaming to C and the CLI. Existing XPXL packets are unchanged.
- Enable AArch64 NEON prediction and remainder packing with a scalar fallback.
- Add a single-threaded WebAssembly module for R16 and A16.

- Build static and shared Linux libraries with Make or CMake. Stage Linux
  headers, CLI and pkg-config metadata for packaging.
- Encode and decode XPXL in C++17 and Python through the C API.
- Add Go, Node.js with TypeScript declarations, C# and a Python wheel.
  Verify bindings against fixed R16 and A16 packets.
- Document XPXL storage codes and compatibility.
- Verify six public images and fifty procedural inputs. Include measurements
  from specific x86-64 and ARM64 Linux machines and R16 statistics.
- The XPXL wire format remains unchanged. New encoder output may differ.
