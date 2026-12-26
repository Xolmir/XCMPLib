// SPDX-License-Identifier: MIT
#include "../include/xcmplib.h"
#include <algorithm>
#include <cstring>
#include <vector>
#include <zlib.h>

namespace {
constexpr size_t target = 256u << 10;
using Bytes = std::vector<uint8_t>;

template<class Callback, class Byte>
bool transfer(Callback fn, void *user, Byte *p, size_t remaining) {
    while (remaining) {
        size_t n = fn(user, p, remaining);
        if (!n || n > remaining) return false;
        p += n;
        remaining -= n;
    }
    return true;
}

void put(uint8_t *p, unsigned v) {
    for (int i = 3; i >= 0; --i, v >>= 8) p[i] = uint8_t(v);
}

unsigned get(const uint8_t *p) {
    unsigned value = 0;
    for (int i = 0; i < 4; ++i) value = value * 256 + p[i];
    return value;
}

bool valid(xcmp_shape shape, size_t limit) {
    return shape.width && shape.width <= 65535 && shape.height && shape.height <= 65535 &&
           (shape.channels == 1 || shape.channels == 3 || shape.channels == 4) &&
           uint64_t(shape.width) * shape.height * shape.channels <= limit;
}

// The outer CRC protects dimensions and strip order. Each inner XPXL packet
// is checked before delivering pixels to the caller.
bool process(xcmp_shape *shape, size_t limit, unsigned engine, bool encoding,
             xcmp_read_fn read, xcmp_write_fn write, void *user) {
    if (!shape || !read || !write) return false;
    uint8_t header[16] = {'X','P','S','1'};
    if (encoding) {
        if (!valid(*shape, SIZE_MAX) || (engine != XCMP_R16 && engine != XCMP_A16))
            return false;
        put(header+4, shape->width);
        put(header+8, shape->height);
        put(header+12, shape->channels);
        if (!transfer(write, user, header, sizeof header)) return false;
    } else {
        if (!transfer(read, user, header, sizeof header) || std::memcmp(header, "XPS1", 4))
            return false;
        xcmp_shape parsed{get(header+4), get(header+8), get(header+12)};
        if (!valid(parsed, limit)) return false;
        *shape = parsed;
    }
    const xcmp_shape image = *shape;
    const size_t stride = image.width * image.channels;
    const unsigned rows = unsigned(target / stride);
    uLong checksum = crc32_z(0, header, sizeof header);
    Bytes pixels, packet;
    uint8_t word[4];
    for (unsigned y = 0; y < image.height; y += rows) {
        const unsigned h = std::min(rows, image.height - y);
        pixels.resize(stride * h);
        if (encoding) {
            if (!transfer(read, user, pixels.data(), pixels.size())) return false;
            xcmp_image strip{};
            strip.width = image.width;
            strip.height = h;
            strip.channels = image.channels;
            packet.resize(xcmp_xpxl_bound(&strip));
            size_t n = xcmp_xpxl_encode(&strip, pixels.data(), pixels.size(), engine,
                                        packet.data(), packet.size());
            if (!n) return false;
            put(word, unsigned(n));
            if (!transfer(write, user, word, 4) || !transfer(write, user, packet.data(), n))
                return false;
        } else {
            if (!transfer(read, user, word, 4)) return false;
            size_t n = get(word);
            if (n < 27 || n > pixels.size()+26) return false;
            packet.resize(n);
            if (!transfer(read, user, packet.data(), n) || std::memcmp(packet.data(), "CPI2", 4))
                return false;
            xcmp_image strip{};
            if (xcmp_xpxl_info(packet.data(), n, &strip) != pixels.size() ||
                strip.width != image.width || strip.height != h || strip.channels != image.channels ||
                strip.exif_size || strip.icc_size ||
                !xcmp_xpxl_decode(packet.data(), n, pixels.data(), pixels.size()))
                return false;
            if (!transfer(write, user, pixels.data(), pixels.size())) return false;
        }
        checksum = crc32_z(checksum, pixels.data(), pixels.size());
    }
    if (!encoding) return transfer(read, user, word, 4) && get(word) == checksum;
    put(word, unsigned(checksum));
    return transfer(write, user, word, 4);
}
}

int xcmp_stream_encode(xcmp_shape shape, unsigned engine, xcmp_read_fn read,
                       xcmp_write_fn write, void *user) try {
    return process(&shape, SIZE_MAX, engine, true, read, write, user);
} catch (...) { return 0; }

int xcmp_stream_decode(xcmp_shape *shape, size_t limit, xcmp_read_fn read,
                       xcmp_write_fn write, void *user) try {
    return process(shape, limit, 0, false, read, write, user);
} catch (...) { return 0; }
