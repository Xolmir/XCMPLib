// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * xpxl.cpp
 *   Encode XPXL packets and decode current and legacy image formats.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "../include/xcmplib.h"
#include "a16.hpp"
#include "parallel.hpp"
#include <cstring>
#include <zlib.h>

extern "C" {
int px_gray(const uint8_t *, uint8_t *, unsigned, unsigned, int);
size_t r16_lean_encode(const uint8_t *, size_t, size_t, unsigned, uint8_t *, size_t, int *);
int r16_table_decode(const uint8_t *, size_t, size_t, size_t, unsigned, uint8_t *);
int r16_decode(const uint8_t *, size_t, size_t, size_t, unsigned, uint8_t *);
int r8_decode(const uint8_t *, size_t, size_t, size_t, unsigned, uint8_t *);
}

namespace xcmp {
Bytes encode_bands(const uint8_t *, size_t, size_t, unsigned, bool);
int decode_extended(const uint8_t *, size_t, size_t, size_t, unsigned, uint8_t *);
int decode_bands(const uint8_t *, size_t, size_t, size_t, unsigned, uint8_t *);
bool use_zero_blocks(const uint8_t *, size_t, size_t);
size_t encode_zero_blocks(const uint8_t *, size_t, size_t, unsigned, uint8_t *, size_t);
int decode_zero_blocks(const uint8_t *, size_t, size_t, size_t, unsigned, uint8_t *);
}

namespace {
using xcmp::Bytes;
enum Storage {
    Raw, R16, A16, R8, Opaque, Tables, OpaqueTables, ZeroBlocks, OpaqueZeroBlocks,
    Bands, OpaqueBands, Centered, OpaqueCentered, Extended, OpaqueExtended
};

bool has_opaque_alpha(unsigned code) {
    return code == Opaque || code == OpaqueTables || code == OpaqueZeroBlocks ||
           code == OpaqueBands || code == OpaqueCentered || code == OpaqueExtended;
}

size_t pixel_size(const xcmp_image &im) {
    if (!im.width || !im.height || im.width > 65535 || im.height > 65535 ||
        (im.channels != 1 && im.channels != 3 && im.channels != 4))
        return 0;
    uint64_t n = uint64_t(im.width) * im.height * im.channels;
    return n <= XCMP_MAX_PIXELS_BYTES ? n : 0;
}

uint64_t read_be(const uint8_t *p, unsigned n) {
    uint64_t v = 0;
    while (n--)
        v = (v << 8) | *p++;
    return v;
}
void write_be(uint8_t *p, unsigned n, uint32_t v) {
    while (n--) {
        p[n] = uint8_t(v);
        v >>= 8;
    }
}

// The residual buffer is private to the decoder. Restore each plane in
// place, then combine green and the two color differences directly in dst.
bool restore(Bytes &filtered, uint8_t *dst, const xcmp_image &im, bool opaque, int bias) {
    const size_t n = size_t(im.width) * im.height;
    if (im.channels == 1)
        return px_gray(filtered.data(), dst, im.width, im.height, 1);
    auto plane = [&](size_t c) {
        uint8_t *data = filtered.data() + c*n;
        return px_gray(data, data, im.width, im.height, 1);
    };
    unsigned channels = opaque ? 3 : im.channels;
    if (filtered.size() >= 512 * 1024) {
        if (!xcmp::parallel_for(channels, plane)) return false;
    } else {
        for (unsigned c = 0; c < channels; ++c)
            if (!plane(c)) return false;
    }
    for (size_t i = 0; i < n; ++i) {
        uint8_t g = filtered[i];
        dst[0] = uint8_t(g + filtered[n+i] - bias);
        dst[1] = g;
        dst[2] = uint8_t(g + filtered[2*n+i] - bias);
        if (im.channels == 4) dst[3] = opaque ? 255 : filtered[3*n+i];
        dst += im.channels;
    }
    return true;
}

bool transform(const uint8_t *src, uint8_t *dst, const xcmp_image &im, bool opaque, int bias) {
    unsigned w = im.width, h = im.height;
    size_t n = size_t(w) * h;
    if (im.channels == 1)
        return px_gray(src, dst, w, h, 0);
    unsigned channels = opaque ? 3 : im.channels;
    // One scratch plane suffices because MED filters each plane independently.
    Bytes plane(n);
    for (unsigned c = 0; c < channels; ++c) {
        const uint8_t *p = src;
        for (size_t i = 0; i < n; ++i, p += im.channels) {
            if (c == 0) plane[i] = p[1];
            else if (c == 3) plane[i] = p[3];
            else plane[i] = uint8_t(p[c == 1 ? 0 : 2] - p[1] + bias);
        }
        if (!px_gray(plane.data(), dst+c*n, w, h, 0)) return false;
    }
    return true;
}
} // namespace

size_t xcmp_xpxl_bound(const xcmp_image *im) {
    if (!im || im->exif_size > XCMP_MAX_METADATA_BYTES ||
        im->icc_size > XCMP_MAX_METADATA_BYTES - im->exif_size)
        return 0;
    size_t n = pixel_size(*im);
    uint64_t total = 26ull + n + im->exif_size + im->icc_size;
    return n && total <= SIZE_MAX ? total : 0;
}

size_t xcmp_xpxl_encode(const xcmp_image *im, const uint8_t *pixels, size_t n, unsigned engine,
                        uint8_t *dst, size_t cap) try {
    size_t bound = xcmp_xpxl_bound(im);
    if (!bound || !pixels || !dst || n != pixel_size(*im) || (im->exif_size && !im->exif) ||
        (im->icc_size && !im->icc) || (engine != XCMP_R16 && engine != XCMP_A16))
        return 0;

    bool opaque = engine == XCMP_R16 && im->channels == 4;
    for (size_t i = 3; opaque && i < n; i += 4)
        opaque = pixels[i] == 255;
    Bytes filtered(opaque ? n / 4 * 3 : n), payload;
    bool banded = engine == XCMP_R16 && filtered.size() >= 128 * 1024;
    // Center small signed color differences so MED sees -1 and +1 as neighbors.
    bool centered = banded && im->channels != 1;
    if (!transform(pixels, filtered.data(), *im, opaque, centered ? 128 : 0))
        return 0;
    Storage code = A16;
    if (engine == XCMP_A16) {
        payload = xcmp::a16_encode(filtered);
    } else if (banded) {
        unsigned planes = opaque ? 3 : im->channels;
        bool extended = planes == 4 || (planes == 3 && filtered.size() >= 6*1024*1024);
        payload = xcmp::encode_bands(filtered.data(), im->width, im->height, planes, extended);
        if (extended) code = opaque ? OpaqueExtended : Extended;
        else code = opaque ? OpaqueCentered : centered ? Centered : Bands;
    } else {
        int packed = 0;
        payload.resize(3 * filtered.size() + 65536);
        unsigned planes = opaque ? 3 : im->channels;
        size_t size;
        if (xcmp::use_zero_blocks(filtered.data(), filtered.size(), im->width)) {
            size = xcmp::encode_zero_blocks(filtered.data(), im->width, im->height, planes,
                                             payload.data(), payload.size());
            code = opaque ? OpaqueZeroBlocks : ZeroBlocks;
        } else {
            size = r16_lean_encode(filtered.data(), im->width, im->height, planes,
                                   payload.data(), payload.size(), &packed);
            code = opaque ? (packed ? OpaqueTables : Opaque) : (packed ? Tables : R16);
        }
        if (!size)
            return 0;
        payload.resize(size);
    }
    if (payload.size() >= n)
        code = Raw;
    size_t size = code == Raw ? n : payload.size();
    size_t total = bound - n + size;
    if (total > cap)
        return 0;
    memcpy(dst, "CPI2", 4);
    dst[4] = im->channels;
    dst[5] = code;
    write_be(dst + 6, 2, im->width);
    write_be(dst + 8, 2, im->height);
    write_be(dst + 10, 4, im->exif_size);
    write_be(dst + 14, 4, im->icc_size);
    write_be(dst + 18, 4, crc32_z(0, pixels, n));
    if (im->exif_size)
        memcpy(dst + 22, im->exif, im->exif_size);
    if (im->icc_size)
        memcpy(dst + 22 + im->exif_size, im->icc, im->icc_size);
    memcpy(dst + total - 4 - size, code == Raw ? pixels : payload.data(), size);
    write_be(dst + total - 4, 4, crc32_z(0, dst, total - 4));
    return total;
} catch (...) {
    return 0;
}

size_t xcmp_xpxl_info(const uint8_t *p, size_t len, xcmp_image *out) {
    if (!p || !out || len < 15 || memcmp(p, "CPI", 3))
        return 0;
    bool legacy = p[3] == '1';
    if (legacy ? p[5] > 1 : (p[3] != '2' || len < 27 || p[5] > OpaqueExtended))
        return 0;
    xcmp_image im{};
    im.channels = p[4];
    im.width = read_be(p + 6, 2);
    im.height = read_be(p + 8, 2);
    size_t n = pixel_size(im);
    if (!n || (p[5] >= Centered && im.channels == 1) || (has_opaque_alpha(p[5]) && im.channels != 4))
        return 0;
    size_t size = len - 14;
    if (!legacy) {
        im.exif_size = read_be(p + 10, 4);
        im.icc_size = read_be(p + 14, 4);
        if (!xcmp_xpxl_bound(&im) || im.exif_size + im.icc_size >= len - 26)
            return 0;
        im.exif = p + 22;
        im.icc = im.exif + im.exif_size;
        size = len - 26 - im.exif_size - im.icc_size;
    }
    if (p[5] ? size >= n : size != n)
        return 0;
    *out = im;
    return n;
}

int xcmp_xpxl_decode(const uint8_t *p, size_t len, uint8_t *dst, size_t cap) try {
    xcmp_image im{};
    size_t n = xcmp_xpxl_info(p, len, &im);
    if (!n || !dst || cap < n)
        return 0;
    bool legacy = p[3] == '1';
    if (!legacy && crc32_z(0, p, len - 4) != read_be(p + len - 4, 4))
        return 0;
    unsigned code = legacy && p[5] ? unsigned(R8) : p[5];
    size_t offset = legacy ? 14 : 22 + im.exif_size + im.icc_size;
    const uint8_t *body = p + offset;
    size_t size = len - offset - (legacy ? 0 : 4);
    if (code == Raw)
        memcpy(dst, body, n);
    else {
        bool opaque = has_opaque_alpha(code);
        Bytes filtered;
        if (code == A16) {
            if (size < 17 || memcmp(body, "CMT2\1", 5) || read_be(body + 5, 8) != n)
                return 0;
            filtered = xcmp::a16_decode(Bytes(body, body + size));
            if (filtered.size() != n)
                return 0;
        } else {
            filtered.resize(opaque ? n / 4 * 3 : n);
            auto decode = code >= Extended   ? xcmp::decode_extended
                        : code >= Bands      ? xcmp::decode_bands
                        : code >= ZeroBlocks ? xcmp::decode_zero_blocks
                        : code == R8         ? r8_decode
                        : code >= Tables     ? r16_table_decode
                                             : r16_decode;
            if (!decode(body, size, im.width, im.height, opaque ? 3 : im.channels, filtered.data()))
                return 0;
        }
        if (!restore(filtered, dst, im, opaque, code >= Centered ? 128 : 0))
            return 0;
    }
    return crc32_z(0, dst, n) == read_be(p + (legacy ? 10 : 18), 4);
} catch (...) {
    return 0;
}

// XP16 wraps two independently decodable CPI2 packets. The high-byte
// packet owns metadata. Pixel buffers use PNG byte order on every host.
size_t xcmp_xp16_bound(const xcmp_image *im) {
    const size_t bound = xcmp_xpxl_bound(im);
    if (!bound || pixel_size(*im) > XCMP_MAX_PIXELS_BYTES / 2) return 0;
    return bound + pixel_size(*im) + 26 + 12;
}

size_t xcmp_xp16_encode(const xcmp_image *im, const uint8_t *pixels, size_t n, unsigned engine,
                        uint8_t *dst, size_t cap) try {
    if (!xcmp_xp16_bound(im) || !pixels || !dst || n != 2 * pixel_size(*im) || cap < 12)
        return 0;
    Bytes plane(n / 2);
    size_t pos = 8;
    xcmp_image part = *im;
    memcpy(dst, "XP16", 4);
    for (unsigned i = 0; i < 2; ++i) {
        for (size_t j = 0; j < plane.size(); ++j) plane[j] = pixels[2*j+i];
        size_t size = xcmp_xpxl_encode(&part, plane.data(), plane.size(), engine,
                                       dst+pos, cap-pos-4);
        if (!size) return 0;
        if (!i) write_be(dst+4, 4, size);
        pos += size;
        part.exif_size = part.icc_size = 0;
    }
    write_be(dst+pos, 4, crc32_z(0, dst, pos));
    return pos + 4;
} catch (...) { return 0; }

size_t xcmp_xp16_info(const uint8_t *p, size_t len, xcmp_image *out) {
    if (!p || !out || len < 66 || memcmp(p, "XP16", 4)) return 0;
    size_t first = read_be(p+4, 4);
    if (first < 27 || first > len-39 || memcmp(p+8, "CPI2", 4) ||
        memcmp(p+8+first, "CPI2", 4)) return 0;
    xcmp_image hi{}, lo{};
    size_t n = xcmp_xpxl_info(p+8, first, &hi);
    if (!n || n > XCMP_MAX_PIXELS_BYTES/2 ||
        xcmp_xpxl_info(p+8+first, len-12-first, &lo) != n ||
        hi.width != lo.width || hi.height != lo.height || hi.channels != lo.channels ||
        lo.exif_size || lo.icc_size) return 0;
    *out = hi;
    return 2*n;
}

int xcmp_xp16_decode(const uint8_t *p, size_t len, uint8_t *dst, size_t cap) try {
    xcmp_image info{};
    size_t n = xcmp_xp16_info(p, len, &info);
    if (!n || !dst || n > cap || crc32_z(0, p, len-4) != read_be(p+len-4, 4)) return 0;
    size_t first = read_be(p+4, 4);
    Bytes plane(n / 2);
    for (unsigned i = 0; i < 2; ++i) {
        if (!xcmp_xpxl_decode(p+8+(i ? first : 0), i ? len-12-first : first,
                              plane.data(), plane.size())) return 0;
        for (size_t j = 0; j < plane.size(); ++j) dst[2*j+i] = plane[j];
    }
    return 1;
} catch (...) { return 0; }

// XAN1 stores full-canvas RGBA frames. Frame lookup borrows a checked
// packet slice without retaining a table of offsets or decoding other frames.
size_t xcmp_animation_frame(const uint8_t *p, size_t len, unsigned index,
                            xcmp_frame *out) {
    if (!p || !out || len < 16 || len > (512u << 20) || memcmp(p, "XAN1", 4)) return 0;
    unsigned count = read_be(p+4, 4);
    if (!count || count > 65535 || index >= count ||
        crc32_z(0, p, len-4) != read_be(p+len-4, 4)) return 0;
    xcmp_frame frame{};
    frame.count = count;
    frame.loop = read_be(p+8, 4);
    size_t pos = 12, size = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (len-4-pos < 8) return 0;
        unsigned ms = read_be(p+pos, 4);
        size_t n = read_be(p+pos+4, 4);
        pos += 8;
        if (ms > 65535 || n > len-4-pos || n < 27 || memcmp(p+pos, "CPI2", 4)) return 0;
        xcmp_image im{};
        size_t bytes = xcmp_xpxl_info(p+pos, n, &im);
        if (!bytes || im.channels != 4 || im.exif_size || im.icc_size ||
            uint64_t(bytes)*count > XCMP_MAX_PIXELS_BYTES) return 0;
        if (!i) {
            frame.width = im.width;
            frame.height = im.height;
        } else if (frame.width != im.width || frame.height != im.height) return 0;
        if (i == index) {
            frame.duration_ms = ms;
            frame.packet = p+pos;
            frame.packet_size = n;
            size = bytes;
        }
        pos += n;
    }
    if (pos != len-4) return 0;
    *out = frame;
    return size;
}
