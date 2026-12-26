# Roadmap

XCMPLib is an experiment in reversible coding. The goal is to understand
tradeoffs and make the codec easy to try. R16 remains the default. A16 is
explicitly selectable. There is no planned automatic per-block engine switch.

## Next contributions

1. Keep [XPXL documentation](docs/XPXL.md) and fixed packets in sync with
   decoder support. Expand test vectors for legacy storage codes.
2. Validate the Go module path at publication. Prepare distribution packages
   for Node.js, .NET and Python with matching native builds. Test the additional language bindings on more platforms.
3. Complement [100 CC0 web images and their thumbnails](benchmarks/cma100/README.md) with full-resolution
   photos, screenshots and transparent artwork. Measure native allocations
   separately from the per-codec Python process peaks.
4. Add hardware checks for AVX-512BW. Measure NEON performance,
   small images, alpha statistics and memory use. Measure before changing
   defaults or the 12-worker cap.

## Later

- Extend XPS1 beyond raw pixel strips. Add allocator hooks and error codes.
- Confirm native Windows and macOS results. Extend binary packaging.
- Explore joint 16-bit prediction and interframe coding. Keep audio and video experiments separate.

## Local validation

Start with a clean checkout. Run `make -j4 check` and `make benchmark`.
Repeat with `make -j4 PORTABLE=1 check` in another clean tree. Make does not
track changes to compiler flags. Run `make check-sanitize` for the native C
and general codec subset. Test CMake with CTest as described in the README.
Keep private measurements outside the repository. Publish only results that
can be reproduced with public inputs.
