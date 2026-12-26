// SPDX-License-Identifier: MIT
#pragma once
#include "xcmplib.h"
#include <stdexcept>
#include <vector>

namespace xcmp {
using Bytes = std::vector<uint8_t>;

struct Image {
    unsigned width, height, channels;
    Bytes pixels, exif{}, icc{};
};

inline Bytes encode(const Image& image, unsigned engine = XCMP_R16) {
    xcmp_image info{image.width, image.height, image.channels,
                    image.exif.data(), image.exif.size(), image.icc.data(), image.icc.size()};
    const auto capacity = xcmp_xpxl_bound(&info);
    if (!capacity || image.pixels.size() != size_t(image.width) * image.height * image.channels)
        throw std::invalid_argument("Invalid XPXL image");
    Bytes packet(capacity);
    const auto size = xcmp_xpxl_encode(&info, image.pixels.data(), image.pixels.size(),
                                       engine, packet.data(), packet.size());
    if (!size) throw std::runtime_error("XPXL encoding failed");
    packet.resize(size);
    return packet;
}

inline Image decode(const Bytes& packet, size_t max_bytes = XCMP_MAX_PIXELS_BYTES) {
    xcmp_image info{};
    const auto size = xcmp_xpxl_info(packet.data(), packet.size(), &info);
    if (!size || size > max_bytes) throw std::invalid_argument("Invalid or oversized XPXL image");
    Image image{info.width, info.height, info.channels, Bytes(size)};
    if (!xcmp_xpxl_decode(packet.data(), packet.size(), image.pixels.data(), size))
        throw std::runtime_error("XPXL decoding failed");
    if (info.exif_size) image.exif.assign(info.exif, info.exif + info.exif_size);
    if (info.icc_size) image.icc.assign(info.icc, info.icc + info.icc_size);
    return image;
}
} // namespace xcmp
