// SPDX-License-Identifier: MIT
#include "../include/xcmplib.h"
#include <charconv>
#include <cstdio>
#include <cstring>

namespace {
size_t input(void *, uint8_t *dst, size_t n) { return std::fread(dst, 1, n, stdin); }
size_t output(void *, const uint8_t *src, size_t n) {
    size_t done = std::fwrite(src, 1, n, stdout);
    return std::fflush(stdout) ? 0 : done;
}
bool number(const char *arg, unsigned &v) {
    auto end = arg + std::strlen(arg);
    auto result = std::from_chars(arg, end, v);
    return result.ec == std::errc{} && result.ptr == end;
}
}

int stream_main(int argc, char **argv) {
    xcmp_shape shape{};
    int ok;
    if (argc == 2 && !std::strcmp(argv[1], "stream-decode")) {
        ok = xcmp_stream_decode(&shape, XCMP_MAX_PIXELS_BYTES, input, output, nullptr);
    } else if ((argc == 5 || argc == 6) && !std::strcmp(argv[1], "stream-encode") &&
               number(argv[2], shape.width) && number(argv[3], shape.height) &&
               number(argv[4], shape.channels)) {
        unsigned engine = argc == 5 || !std::strcmp(argv[5], "r16") ? XCMP_R16 :
                          !std::strcmp(argv[5], "a16") ? XCMP_A16 : 0;
        if (uint64_t(shape.width) * shape.height > XCMP_MAX_PIXELS_BYTES ||
            uint64_t(shape.width) * shape.height * shape.channels > XCMP_MAX_PIXELS_BYTES)
            return 1;
        ok = xcmp_stream_encode(shape, engine, input, output, nullptr);
    } else {
        std::fputs("Use stream-encode WIDTH HEIGHT CHANNELS [r16|a16] or stream-decode\n", stderr);
        return 1;
    }
    if (!ok || std::fgetc(stdin) != EOF || std::ferror(stdin) || std::fflush(stdout)) {
        std::fputs("Stream failed. Discard partial output.\n", stderr);
        return 2;
    }
    return 0;
}
