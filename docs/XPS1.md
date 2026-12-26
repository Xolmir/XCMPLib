# XPS1 incremental image streams

XPS1 carries tightly packed 8-bit grayscale, RGB or RGBA rows with known
dimensions. It is a separate experimental framing format. An existing XPXL
reader can decode individual strips after framing is removed. Ordinary XPXL
files retain their original whole-image semantics.

## Using the CLI

Feed exactly width × height × channels bytes. A successful decode produces
the same raw pixels. The CLI consumes one frame and requires EOF. Use new
output paths and discard all output on failure.

```sh
./xcmp stream-encode 1024 768 3 r16 < input.rgb > image.xps
./xcmp stream-decode < image.xps > restored.rgb
cmp input.rgb restored.rgb
```

The encoder defaults to R16 and also accepts a16. The CLI limits decoded
pixels to 512 MiB in either direction. No PNG headers, EXIF or ICC data
are included. Existing PNG and general file commands still buffer input.

## C API

See [xcmplib.h](../include/xcmplib.h) and [short-transfer tests](../tests/stream.c).
Pass a shape by value to xcmp_stream_encode. Pass a writable shape pointer
and decoded byte limit to xcmp_stream_decode. Both callbacks receive the
same user context. Return a positive transfer count up to the request size,
or zero to abort. A short transfer is retried. Use synchronous callbacks.
The decoded shape is available before the first write. The API consumes
exactly one frame on success and leaves subsequent bytes for the caller.

Input and output buffers scale with the strip size. Each codec may allocate
additional temporary workspace. An input error, callback failure, invalid
checksum or allocation failure returns zero. A successful call returns one.
Applications needing atomic output should stage it until the final check
passes. Checksums detect accidental errors and do not authenticate a sender.

## Wire layout

All integers are unsigned big-endian 32-bit values.

1. ASCII XPS1 followed by width, height and channels. Both dimensions
   must be in 1..65535. Channels must be 1, 3 or 4.
2. Each strip holds min(rows remaining, floor(262144 / (width × channels)))
   complete rows. Store a byte count followed by that many bytes of a CPI2
   [XPXL packet](XPXL.md), with the strip dimensions and no metadata.
   Each packet is verified before its pixels are delivered. Prediction and
   coding contexts restart per strip, which can change the compression ratio.
3. After the last strip, store zlib CRC32 over the 16-byte XPS1 header followed
   by the complete raw pixel sequence. This checks strip order and dimensions.
