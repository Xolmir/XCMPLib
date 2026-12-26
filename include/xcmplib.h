// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * xcmplib.h
 *   Public C API for XPXL images and R16 residual streams.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#ifndef XCMPLIB_H
#define XCMPLIB_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* XPXL uses interleaved 8-bit gray, RGB or RGBA pixels in row order.
 * Metadata is optional. On decode its pointers borrow storage from the
 * packet. Keep the packet alive until done with both views. */
/* Limits apply to decoded pixels and combined EXIF + ICC bytes. */
#define XCMP_MAX_PIXELS_BYTES (512u << 20)
#define XCMP_MAX_METADATA_BYTES (16u << 20)
enum { XCMP_R16 = 1, XCMP_A16 = 2 };
typedef struct {
    unsigned width, height, channels;
    const uint8_t *exif;
    size_t exif_size;
    const uint8_t *icc;
    size_t icc_size;
} xcmp_image;

/* All buffers are caller-owned and must not overlap. Zero means failure.
 * bound returns the largest packet size, encode the bytes written.
 * info returns the required pixel buffer size after checking the header.
 * decode verifies both checksums where available and returns 1 on success. */
size_t xcmp_xpxl_bound(const xcmp_image *image);
size_t xcmp_xpxl_encode(const xcmp_image *image, const uint8_t *pixels,
                        size_t length, unsigned engine, uint8_t *dst, size_t capacity);
size_t xcmp_xpxl_info(const uint8_t *packet, size_t length, xcmp_image *image);
int xcmp_xpxl_decode(const uint8_t *packet, size_t length, uint8_t *dst, size_t capacity);

/* XP16 uses two bytes per sample, most significant byte first.
 * The same limits and ownership rules as XPXL apply in bytes. */
size_t xcmp_xp16_bound(const xcmp_image *image);
size_t xcmp_xp16_encode(const xcmp_image *image, const uint8_t *pixels,
                        size_t length, unsigned engine, uint8_t *dst, size_t capacity);
size_t xcmp_xp16_info(const uint8_t *packet, size_t length, xcmp_image *image);
int xcmp_xp16_decode(const uint8_t *packet, size_t length, uint8_t *dst, size_t capacity);

/* XAN1 frame lookup returns the decoded byte count, or zero on error.
 * The returned packet borrows the original buffer. Decode it with
 * xcmp_xpxl_decode before using the pixels. Zero loop means infinite. */
typedef struct {
    unsigned count, loop, width, height, duration_ms;
    const uint8_t *packet;
    size_t packet_size;
} xcmp_frame;
size_t xcmp_animation_frame(const uint8_t *data, size_t length, unsigned index,
                            xcmp_frame *out);

/* XPS1 is an incremental, pixel-only stream of independent XPXL strips.
 * Read/write return bytes transferred (1..requested). Zero aborts.
 * The same user pointer is passed to both. Callbacks must not retain buffers.
 * Decode fills shape before the first pixel write, and consumes one frame.
 * Check the final return value before trusting any previously emitted data. */
typedef size_t (*xcmp_read_fn)(void *user, uint8_t *dst, size_t requested);
typedef size_t (*xcmp_write_fn)(void *user, const uint8_t *src, size_t requested);
typedef struct {
    unsigned width, height, channels;
} xcmp_shape;

int xcmp_stream_encode(xcmp_shape shape, unsigned engine, xcmp_read_fn read,
                       xcmp_write_fn write, void *user);
int xcmp_stream_decode(xcmp_shape *shape, size_t max_pixel_bytes, xcmp_read_fn read,
                       xcmp_write_fn write, void *user);

/* R16 stream API for planar prediction residuals, without a file header.
 * Caller supplies width*height*channels bytes, in 1, 3 or 4 planes.
 * Buffers must not overlap. Bounds and encoding return zero on error.
 * Decoding returns one on success. Use the XPXL container for metadata
 * and integrity checks. */
size_t xcmp_r16_bound(size_t width, size_t height, unsigned channels);
size_t xcmp_r16_encode(const uint8_t *src, size_t width, size_t height,
                       unsigned channels, uint8_t *dst, size_t capacity);
int xcmp_r16_decode(const uint8_t *src, size_t length, size_t width,
                    size_t height, unsigned channels, uint8_t *dst, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif
