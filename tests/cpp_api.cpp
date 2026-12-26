// SPDX-License-Identifier: MIT
#include "xcmplib.hpp"

int main() {
    const xcmp::Image input{2, 1, 4, {1, 2, 3, 0, 4, 5, 6, 255}, {0, 5}, {9}};
    for (auto engine : {XCMP_R16, XCMP_A16}) {
        auto image = xcmp::decode(xcmp::encode(input, engine));
        if (image.width != 2 || image.height != 1 || image.channels != 4 ||
            image.pixels != input.pixels || image.exif != input.exif || image.icc != input.icc)
            return 1;
    }
    try {
        xcmp::decode(xcmp::encode(input), 7);
        return 1;
    } catch (const std::invalid_argument&) {}
}
