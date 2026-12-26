XPXL interoperability vectors from the unchanged 628037a encoder.
Both files decode to 64 × 64 RGBA, pixel bytes 09 00 07 00 repeated 4096
times, EXIF bytes 78 00 79 and ICC bytes 69 63 63 (opaque test markers).
Keep these packets fixed across encoder changes. Tests cover embedded zeros,
hidden RGB and metadata ownership. MIT, same as the test code.
