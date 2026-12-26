// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * cli_io.hpp
 *   Read and write binary data through files or standard streams.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#pragma once

#include "a16.hpp"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace cli {
using File = std::unique_ptr<FILE, int (*)(FILE *)>;

inline bool standard(const char *path) { return std::strcmp(path, "-") == 0; }

inline File open_input(const char *path) {
    if (standard(path))
        return File(stdin, [](FILE *) { return 0; });
    File file(std::fopen(path, "rb"), std::fclose);
    if (!file)
        throw std::runtime_error("Cannot open input");
    return file;
}

inline xcmp::Bytes read_all(FILE *file, size_t limit) {
    xcmp::Bytes bytes;
    uint8_t block[65536];
    while (size_t n = std::fread(block, 1, sizeof block, file)) {
        if (n > limit - bytes.size())
            throw std::runtime_error("Input exceeds the configured byte limit");
        bytes.insert(bytes.end(), block, block + n);
    }
    if (std::ferror(file))
        throw std::runtime_error("Cannot read input");
    return bytes;
}

inline xcmp::Bytes read_all(const char *path, size_t limit) {
    return read_all(open_input(path).get(), limit);
}

inline void write_all(const char *path, const xcmp::Bytes &bytes) {
    bool pipe = standard(path);
    FILE *out = pipe ? stdout : std::fopen(path, "wbx");
    if (!out)
        throw std::runtime_error("Cannot create output (existing files are never overwritten)");
    bool ok = bytes.empty() || std::fwrite(bytes.data(), 1, bytes.size(), out) == bytes.size();
    if ((pipe ? std::fflush(out) : std::fclose(out)) || !ok) {
        if (!pipe)
            std::remove(path);
        throw std::runtime_error("Cannot write output");
    }
}
} // namespace cli
