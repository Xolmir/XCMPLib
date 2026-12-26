# XPXL container and storage codes

This describes the experimental Linux reader and writer in [xpxl.cpp](../src/xpxl.cpp).
The file extension is .xpxl. A packet occupies one complete buffer. All header
integers are unsigned and big-endian. Offsets count bytes from zero.

| Offset | Bytes | CPI2 field |
|---:|---:|---|
| 0 | 4 | ASCII CPI2 |
| 4 | 1 | Channel count C, 1 (gray), 3 (RGB) or 4 (RGBA) |
| 5 | 1 | Storage code |
| 6 | 2 | Width W, 1–65535 |
| 8 | 2 | Height H, 1–65535 |
| 10 | 4 | EXIF length E |
| 14 | 4 | ICC length I |
| 18 | 4 | zlib CRC32 of the original interleaved pixels |
| 22 | E | Opaque EXIF bytes |
| 22+E | I | Opaque ICC bytes |
| 22+E+I | P | Payload |
| 22+E+I+P | 4 | zlib CRC32 of all preceding packet bytes |

P = packet length − 26 − E − I. Require 1 ≤ P ≤ W×H×C ≤ 512 MiB,
E+I ≤ 16 MiB and exact equality P = W×H×C only for raw storage.
Channels are unsigned 8-bit, tightly interleaved in row order. RGB under
zero alpha is significant. CRCs detect corruption and do not authenticate.
The info API checks structure only. Verify decode before consuming pixels.

| Code | Body |
|---:|---|
| 0 | Raw interleaved pixels |
| 1 | R16 sparse tables |
| 2 | A16 CMT2 version 1, 8-byte big-endian residual length at body offset 5 |
| 3 | Legacy R8 |
| 4 | As 1, implicit alpha |
| 5, 6 | R16 compact tables |
| 7, 8 | Compact tables and zero groups |
| 9, 10 | Shared tables and up to six row bands |
| 11, 12 | As 9, with centered color differences |
| 13, 14 | Centered differences, extended contexts and up to twelve bands |

For paired codes the even code omits a constant 255 alpha plane. These and
code 4 require RGBA and restore alpha after decoding. Codes 11–14 require color.
The code in the packet determines the decoder even when encoding requested a
specific engine. Either encoder can fall back to raw.

## R16 reader notes

Color planes are G, R−G+bias, B−G+bias, then alpha if stored, modulo 256.
Bias is 128 for centered storage and zero otherwise. The reversible MED
filter in [filters.c](../src/filters.c) ZigZag maps prediction errors.
Each adjacent pair in one plane row forms a big-endian word. The quotient
is the upper 12 bits and the remainder the lower four. An odd final sample
is encoded separately. Zero flags cover complete groups of eight errors.

[Table coding](../src/r16_tables.hpp) uses MSB-first packed bits with final
zero padding. Normalized frequencies sum to 4096 for each occupied table.
[Band coding](../src/r16_bands.hpp) shares one table set. For S stored
samples use min(H, band limit, ceil(S/524288)) bands. Band i begins at row
floor(i×H/count). A four-byte big-endian length precedes each stream except
the last, which consumes the remaining bytes. Each stream starts with a
four-byte rANS state. Entropy contexts reset at band boundaries. Prediction
continues across boundaries. The linked implementation defines symbol order,
normalization and state updates for this experimental revision.

## Compatibility

CPI1 uses the same offsets up to byte 9, then a pixel CRC32 at 10 and payload
at 14. It has no metadata or trailing CRC. Legacy codes 0 and 1 select raw
and R8. Unknown signatures or codes fail. Keep [test packets](../bindings/fixtures/)
unchanged when extending the format. New readers should test historical data.
