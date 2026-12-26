// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * image_cli.cpp
 *   Convert between still images and XPXL and verify pixels and metadata.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "../include/xcmplib.h"
#include "cli_io.hpp"
#include "image_formats.hpp"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <png.h>
#include <stdexcept>
#include <string>

namespace {
using xcmp::Bytes;
using cli::Image;
using cli::check;

// Reject the input instead of silently discarding bad ancillary chunks.
void warning(png_structp png, const char *message) { png_error(png, message); }
int chunk(png_structp, png_unknown_chunkp data) {
    // A lowercase first letter marks an ancillary chunk. Consume it here
    // so libpng does not retain private extensions we cannot reproduce.
    if (memcmp(data->name, "acTL", 4) == 0 || !(data->name[0] & 0x20))
        return -1;
    return 1;
}

struct Png {
    bool writing;
    png_structp p;
    png_infop info;
    explicit Png(bool write)
        : writing(write),
          p(write ? png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, warning)
                  : png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, warning)),
          info(p ? png_create_info_struct(p) : nullptr) {}
    ~Png() {
        if (writing)
            png_destroy_write_struct(&p, &info);
        else
            png_destroy_read_struct(&p, &info, nullptr);
    }
};

struct Input {
    const uint8_t *data;
    size_t remaining;
};

void read_memory(png_structp png, png_bytep dst, png_size_t len) {
    auto &source = *static_cast<Input *>(png_get_io_ptr(png));
    if (len > source.remaining) png_error(png, "Truncated PNG");
    memcpy(dst, source.data, len);
    source.data += len;
    source.remaining -= len;
}

void read_png(FILE *file, Image &image, bool strip = false, const Bytes *bytes = nullptr) {
    Png png(false);
    auto p = png.p;
    auto info = png.info;
    check(info, "Cannot initialize PNG reader");
    if (setjmp(png_jmpbuf(p)))
        throw std::runtime_error("Invalid or unsupported PNG");
    Input source{};
    if (bytes) {
        source = {bytes->data(), bytes->size()};
        png_set_read_fn(p, &source, read_memory);
    } else {
        png_init_io(p, file);
    }
    png_set_read_user_chunk_fn(p, nullptr, chunk);
    png_set_user_limits(p, 65535, 65535);
    png_set_chunk_malloc_max(p, XCMP_MAX_METADATA_BYTES);
    png_set_chunk_cache_max(p, 128);
    if (strip) {
        // Route these ancillary chunks to the discard callback before parsing them.
        static const png_byte metadata[] = "iCCP\0eXIf";
        png_set_keep_unknown_chunks(p, PNG_HANDLE_CHUNK_NEVER, metadata, 2);
    }
    png_read_info(p, info);
    auto &im = image.info;
    im.width = png_get_image_width(p, info);
    im.height = png_get_image_height(p, info);
    image.wide = png_get_bit_depth(p, info) == 16;
    int type = png_get_color_type(p, info);
    png_set_expand(p);
    if (type == PNG_COLOR_TYPE_GRAY_ALPHA ||
        (type == PNG_COLOR_TYPE_GRAY && png_get_valid(p, info, PNG_INFO_tRNS)))
        png_set_gray_to_rgb(p);
    int passes = png_set_interlace_handling(p);
    png_read_update_info(p, info);
    im.channels = png_get_channels(p, info);
    size_t bound = image.wide ? xcmp_xp16_bound(&im) : xcmp_xpxl_bound(&im);
    check(bound, "Invalid PNG dimensions or channels");
    size_t stride = size_t(im.width) * im.channels * (image.wide ? 2 : 1);
    check(stride == png_get_rowbytes(p, info), "Invalid PNG stride");
    image.pixels.resize(stride * im.height);
    for (int pass = 0; pass < passes; ++pass)
        for (unsigned y = 0; y < im.height; ++y)
            png_read_row(p, image.pixels.data() + stride * y, nullptr);
    png_read_end(p, info);

    png_uint_32 len;
    png_bytep data;
    if (png_get_eXIf_1(p, info, &len, &data)) {
        check(len <= XCMP_MAX_METADATA_BYTES - 6, "EXIF exceeds the XPXL limit");
        image.exif = {'E', 'x', 'i', 'f', 0, 0};
        image.exif.insert(image.exif.end(), data, data + len);
        im.exif = image.exif.data();
        im.exif_size = image.exif.size();
    }
    png_charp name;
    int compression;
    if (png_get_iCCP(p, info, &name, &compression, &data, &len)) {
        check(len <= XCMP_MAX_METADATA_BYTES && im.exif_size <= XCMP_MAX_METADATA_BYTES - len,
              "PNG metadata exceeds the XPXL limit");
        image.icc.assign(data, data + len);
        im.icc = image.icc.data();
        im.icc_size = image.icc.size();
    }
}

void append(png_structp p, png_bytep data, png_size_t n) {
    auto &out = *static_cast<Bytes *>(png_get_io_ptr(p));
    try {
        out.insert(out.end(), data, data + n);
        return;
    } catch (...) {
    }
    png_error(p, "PNG output too large");
}

void write_png(const xcmp_image &im, const Bytes &pixels, Bytes &out, bool wide) {
    Png png(true);
    auto p = png.p;
    auto info = png.info;
    check(info, "Cannot initialize PNG writer");
    if (setjmp(png_jmpbuf(p)))
        throw std::runtime_error("Cannot represent image or metadata in PNG");
    png_set_write_fn(p, &out, append, nullptr);
    int type = im.channels == 1   ? PNG_COLOR_TYPE_GRAY
               : im.channels == 3 ? PNG_COLOR_TYPE_RGB
                                  : PNG_COLOR_TYPE_RGBA;
    png_set_IHDR(p, info, im.width, im.height, wide ? 16 : 8, type, PNG_INTERLACE_NONE, 0, 0);
    if (im.exif_size) {
        check(im.exif_size > 6 && !memcmp(im.exif, "Exif\0\0", 6), "Unsupported EXIF header");
        png_set_eXIf_1(p, info, im.exif_size - 6, const_cast<png_bytep>(im.exif + 6));
    }
    if (im.icc_size)
        png_set_iCCP(p, info, "ICC", 0, im.icc, im.icc_size);
    png_write_info(p, info);
    for (unsigned y = 0; y < im.height; y++)
        png_write_row(p, pixels.data() + size_t(y) * im.width * im.channels * (wide ? 2 : 1));
    png_write_end(p, nullptr);
}

void strip_metadata(xcmp_image &info) {
    info.exif = info.icc = nullptr;
    info.exif_size = info.icc_size = 0;
}

void verify(const Image &image, const xcmp_image &im, const Bytes &pixels) {
    check(image.info.width == im.width && image.info.height == im.height &&
              image.info.channels == im.channels && image.pixels == pixels &&
              image.exif.size() == im.exif_size && image.icc.size() == im.icc_size &&
              (!im.exif_size || !memcmp(image.exif.data(), im.exif, im.exif_size)) &&
              (!im.icc_size || !memcmp(image.icc.data(), im.icc, im.icc_size)),
          "Image verification failed");
}
} // namespace

int image_main(bool encode, bool strip, unsigned engine, const char *input_path, const char *output_path, const char *format) {
    Image image;
    Bytes packet, pixels, png;
    if (encode) {
        auto file = cli::open_input(input_path);
        int first = std::fgetc(file.get());
        check(first != EOF && std::ungetc(first, file.get()) != EOF, "Cannot read image signature");
        if (first == 0x89) {
            read_png(file.get(), image, strip);
        } else {
            cli::read_other(cli::read_all(file.get(), XCMP_MAX_PIXELS_BYTES + XCMP_MAX_METADATA_BYTES +
                                                        (8u << 20)), image);
        }
        packet.resize((image.wide ? xcmp_xp16_bound : xcmp_xpxl_bound)(&image.info));
        size_t n = (image.wide ? xcmp_xp16_encode : xcmp_xpxl_encode)(&image.info, image.pixels.data(), image.pixels.size(), engine,
                                    packet.data(), packet.size());
        check(n, "Cannot encode XPXL");
        packet.resize(n);
    } else {
        packet = cli::read_all(input_path, XCMP_MAX_PIXELS_BYTES + XCMP_MAX_METADATA_BYTES + 64);
    }
    xcmp_image info{};
    bool wide = packet.size() >= 4 && !memcmp(packet.data(), "XP16", 4);
    pixels.resize((wide ? xcmp_xp16_info : xcmp_xpxl_info)(packet.data(), packet.size(), &info));
    check((wide ? xcmp_xp16_decode : xcmp_xpxl_decode)(packet.data(), packet.size(), pixels.data(), pixels.size()),
          "Invalid XPXL packet");
    if (!encode) {
        if (strip)
            strip_metadata(info);
        std::string name(output_path);
        auto dot = name.find_last_of('.');
        auto slash = name.find_last_of("/\\");
        std::string ext = format ? format : dot != std::string::npos &&
            (slash == std::string::npos || dot > slash) ? name.substr(dot + 1) : "png";
        for (auto &ch : ext) ch = std::tolower(static_cast<unsigned char>(ch));
        if (ext == "png") {
            write_png(info, pixels, png, wide);
            read_png(nullptr, image, false, &png);
            verify(image, info, pixels);
        } else {
            cli::export_other(ext, info, pixels, wide, png);
        }
    } else {
        verify(image, info, pixels);
    }
    const Bytes &out = encode ? packet : png;
    cli::write_all(output_path, out);
    if (!cli::standard(output_path))
        std::cout << out.size() << " bytes\n";
    return 0;
}
