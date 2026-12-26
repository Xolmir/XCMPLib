// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * api.c
 *   Test C API buffer bounds, metadata, checksums and pixel recovery.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "xcmplib.h"
#include <assert.h>
#include <string.h>
static void test_image(unsigned engine) {
    static const uint8_t exif[] = {1, 0, 2}, icc[] = {4, 5};
    xcmp_image image = {128, 64, 4, exif, sizeof exif, icc, sizeof icc};
    uint8_t pixels[128 * 64 * 4], restored[sizeof pixels], packet[sizeof pixels + 31];
    memset(pixels, 255, sizeof pixels);
    assert(xcmp_xpxl_bound(&image) == sizeof packet);
    for (int alpha = 255; alpha >= 0; alpha -= 255) {
        pixels[sizeof pixels - 1] = alpha;
        size_t size = xcmp_xpxl_encode(&image, pixels, sizeof pixels, engine, packet, sizeof packet);
        assert(size && size < sizeof packet);
        xcmp_image info;
        assert(xcmp_xpxl_info(packet, size, &info) == sizeof pixels);
        assert(info.width == 128 && info.height == 64 && info.channels == 4);
        assert(info.exif_size == sizeof exif && !memcmp(info.exif, exif, sizeof exif));
        assert(info.icc_size == sizeof icc && !memcmp(info.icc, icc, sizeof icc));
        assert(!xcmp_xpxl_decode(packet, size, restored, sizeof restored - 1));
        assert(xcmp_xpxl_decode(packet, size, restored, sizeof restored));
        assert(!memcmp(pixels, restored, sizeof pixels));
        packet[size - 1] ^= 1;
        assert(!xcmp_xpxl_decode(packet, size, restored, sizeof restored));
        assert(!xcmp_xpxl_encode(&image, pixels, sizeof pixels, engine, packet, size - 1));
    }
}

static void test_zero_blocks(void) {
    enum { max_bytes = 31 * 256 * 4 };
    uint8_t pixels[max_bytes], restored[max_bytes], packet[max_bytes + 26];
    for (unsigned width = 8; width <= 31; ++width) {
        for (unsigned channels = 1; channels <= 4; ++channels) {
            if (channels == 2) continue;
            xcmp_image image = {width, 256, channels, NULL, 0, NULL, 0};
            size_t bytes = width * image.height * channels;
            for (unsigned y = 0; y < image.height; ++y) {
                for (unsigned x = 0; x < width; ++x) {
                    uint8_t *p = pixels + (y * width + x) * channels;
                    for (unsigned c = 0; c < channels; ++c)
                        p[c] = c == 3 ? 255 : y < 128 ? 0 : (uint8_t)(x + y + c);
                }
            }
            for (int transparent = 0; transparent <= (channels == 4); ++transparent) {
                if (transparent) pixels[bytes - 1] = 0;
                size_t n = xcmp_xpxl_encode(&image, pixels, bytes, XCMP_R16, packet, sizeof packet);
                assert(n > 26 && packet[5] == (channels == 4 && !transparent ? 8 : 7));
                assert(xcmp_xpxl_decode(packet, n, restored, bytes));
                assert(!memcmp(pixels, restored, bytes));
            }
        }
    }
}

static void test_bands(void) {
    enum { width = 1027, height = 779, max_bytes = width * height * 4 };
    static uint8_t pixels[max_bytes], restored[max_bytes], packet[max_bytes + 26];
    for (unsigned channels = 1; channels <= 4; ++channels) {
        if (channels == 2) continue;
        xcmp_image image = {width, height, channels, NULL, 0, NULL, 0};
        size_t bytes = width * height * channels;
        for (size_t i = 0; i < bytes; ++i)
            pixels[i] = channels == 4 && i % 4 == 3 ? 255 : (uint8_t)((i / 31) ^ (i / width));
        for (int mixed = 0; mixed <= (channels == 4); ++mixed) {
            if (mixed) pixels[bytes - 1] = 0;
            size_t n = xcmp_xpxl_encode(&image, pixels, bytes, XCMP_R16, packet, sizeof packet);
            assert(n > 26 && packet[5] == (channels == 1 ? 9 : channels == 3 ? 11 : mixed ? 13 : 12));
            assert(xcmp_xpxl_decode(packet, n, restored, bytes));
            assert(!memcmp(pixels, restored, bytes));
            assert(!xcmp_xpxl_decode(packet, n - 1, restored, bytes));
            assert(!xcmp_xpxl_decode(packet, n, restored, bytes - 1));
        }
    }
}

static void test_xp16(void) {
    const uint8_t exif[] = {9, 0, 1};
    xcmp_image im = {17, 13, 4, exif, sizeof exif, NULL, 0};
    uint8_t pixels[17*13*8], restored[sizeof pixels], packet[sizeof pixels+67];
    for (size_t i = 0; i < sizeof pixels; ++i) pixels[i] = (uint8_t)(17*i);
    assert(xcmp_xp16_bound(&im) == sizeof packet);
    for (unsigned engine = XCMP_R16; engine <= XCMP_A16; ++engine) {
        size_t n = xcmp_xp16_encode(&im, pixels, sizeof pixels, engine, packet, sizeof packet);
        xcmp_image info;
        assert(n && xcmp_xp16_info(packet, n, &info) == sizeof pixels);
        assert(info.exif_size == sizeof exif && !memcmp(info.exif, exif, sizeof exif));
        assert(!xcmp_xp16_decode(packet, n, restored, sizeof restored-1));
        assert(xcmp_xp16_decode(packet, n, restored, sizeof restored));
        assert(!memcmp(pixels, restored, sizeof pixels));
        packet[n-1] ^= 1;
        assert(!xcmp_xp16_decode(packet, n, restored, sizeof restored));
        assert(!xcmp_xp16_encode(&im, pixels, sizeof pixels, engine, packet, n-1));
    }
}

int main(void){
    test_bands();
    test_zero_blocks();
    test_xp16();
    xcmp_image edge = {32768, 4096, 4, NULL, 0, NULL, 0};
    assert(xcmp_xpxl_bound(&edge) == (512u << 20) + 26);
    edge.height++;
    assert(!xcmp_xpxl_bound(&edge));
    edge.height = 2048;
    assert(xcmp_xp16_bound(&edge) > (512u << 20));
    edge.height++;
    assert(!xcmp_xp16_bound(&edge));

    xcmp_image limits = {1, 1, 1, NULL, XCMP_MAX_METADATA_BYTES, NULL, 1};
    assert(!xcmp_xpxl_bound(&limits));
    limits.exif_size = SIZE_MAX;
    assert(!xcmp_xpxl_bound(&limits));
    limits.exif_size = 0;
    limits.width = limits.height = 65535;
    assert(!xcmp_xpxl_bound(&limits));
    test_image(XCMP_R16);
    test_image(XCMP_A16);
    uint8_t src[33*17*3], out[sizeof src], packet[3*sizeof src+65536];
    for(size_t i=0;i<sizeof src;++i)src[i]=(uint8_t)(i%37);
    assert(xcmp_r16_bound(33,17,3)<=sizeof packet);
    assert(!xcmp_r16_bound(0,17,3));
    assert(!xcmp_r16_encode(src,33,17,3,packet,1));
    size_t len=xcmp_r16_encode(src,33,17,3,packet,sizeof packet);
    assert(len && !xcmp_r16_decode(packet,len,33,17,3,out,sizeof out-1));
    assert(xcmp_r16_decode(packet,len,33,17,3,out,sizeof out));
    assert(!memcmp(src,out,sizeof out));
    return 0;
}
