// SPDX-License-Identifier: MIT
#pragma once
#include "../include/xcmplib.h"
#include "a16.hpp"
#include <stdexcept>
#include <string>

namespace cli {
using xcmp::Bytes;
struct Image {
    xcmp_image info{};
    Bytes pixels, exif, icc;
    bool wide = false;
};
inline void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
void read_other(const Bytes &data, Image &image);
void export_other(std::string format, xcmp_image info, const Bytes &pixels, bool wide, Bytes &out);
} // namespace cli
