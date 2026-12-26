// SPDX-License-Identifier: MIT
#include "image_formats.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <iostream>
#include <memory>
#define QOI_IMPLEMENTATION
#define QOI_NO_STDIO
#include "../third_party/qoi/qoi.h"
#ifdef HAVE_JPEG
#include <turbojpeg.h>
#endif
#ifdef HAVE_WEBP
#include <webp/encode.h>
#include <webp/decode.h>
#endif
#ifdef HAVE_TIFF
#include <tiffio.h>
#endif
#ifdef HAVE_JXL
#include <jxl/decode_cxx.h>
#include <jxl/encode_cxx.h>
#endif

const char *image_formats() {
    return "png bmp qoi"
#ifdef HAVE_JPEG
           " jpeg"
#endif
#ifdef HAVE_WEBP
           " webp"
#endif
#ifdef HAVE_TIFF
           " tiff"
#endif
#ifdef HAVE_JXL
           " jxl"
#endif
        ;
}

namespace cli {
namespace {
void allocate(Image &img, unsigned w, unsigned h, unsigned c, bool wide = false) {
    auto &i = img.info;
    i.width = w;
    i.height = h;
    i.channels = c;
    img.wide = wide;
    check((wide ? xcmp_xp16_bound : xcmp_xpxl_bound)(&i), "Invalid image dimensions or channels");
    img.pixels.resize(size_t(w) * h * c * (wide ? 2 : 1));
}
uint32_t word(const uint8_t *p) {
    return p[0] | unsigned(p[1]) << 8 | unsigned(p[2]) << 16 | unsigned(p[3]) << 24;
}
void read_bmp(const Bytes &b, Image &img) {
    check(b.size() >= 54, "Truncated BMP");
    auto at = [&](size_t n) { return word(b.data() + n); };
    unsigned pos = at(10), dib = at(14), w = at(18), h = at(22), type = at(30);
    bool top = h >> 31;
    if (top)
        h = 0u - h;
    bool rgba = at(26) == 0x200001;
    check(dib >= 40 && pos <= b.size() && dib <= pos && pos - dib >= 14 &&
              (rgba || at(26) == 0x180001) &&
              (type == 0 || (rgba && type == 3 && pos >= 66 && at(54) == 0xff0000 && at(58) == 0xff00 &&
                             at(62) == 255)),
          "Unsupported BMP layout");
    unsigned c = rgba ? 4 : 3;
    check(w <= 65535 && h <= 65535, "Oversized BMP");
    size_t stride = (w * c + 3) & ~3u;
    check(stride * h <= b.size() - pos, "Truncated BMP pixels");
    allocate(img, w, h, c);
    for (unsigned y = 0; y < h; y++) {
        auto src = b.data() + pos + stride * (top ? y : h - 1 - y);
        auto dst = img.pixels.data() + size_t(y) * w * c;
        for (unsigned x = 0; x < w; x++, src += c, dst += c) {
            dst[0] = src[2];
            dst[1] = src[1];
            dst[2] = src[0];
            if (rgba)
                dst[3] = src[3];
        }
    }
}
void write_bmp(const xcmp_image &i, const Bytes &pixels, Bytes &out) {
    unsigned c = i.channels, off = c == 4 ? 122 : 54, stride = (i.width * c + 3) & ~3u;
    out.resize(off + size_t(stride) * i.height);
    auto put = [&](size_t n, unsigned v) {
        for (unsigned s = 0; s < 4; s++)
            out[n + s] = v >> (8 * s);
    };
    out[0] = 'B';
    out[1] = 'M';
    put(2, out.size());
    put(10, off);
    put(14, off - 14);
    put(18, i.width);
    put(22, 0u - i.height);
    put(26, (c * 8 << 16) | 1);
    put(34, out.size() - off);
    if (c == 4) {
        put(30, 3);
        put(54, 0xff0000);
        put(58, 0xff00);
        put(62, 255);
        put(66, 0xff000000);
        put(70, 0x73524742);
    }
    for (unsigned y = 0; y < i.height; y++) {
        auto dst = out.data() + off + size_t(y) * stride;
        auto src = pixels.data() + size_t(y) * i.width * c;
        for (unsigned x = 0; x < i.width; x++, src += c, dst += c) {
            dst[0] = src[2];
            dst[1] = src[1];
            dst[2] = src[0];
            if (c == 4)
                dst[3] = src[3];
        }
    }
}
void read_qoi(const Bytes &b, Image &img) {
    check(b.size() >= 22 && !memcmp(b.data() + b.size() - 8, "\0\0\0\0\0\0\0\1", 8), "Invalid QOI");
    int p = 4;
    auto w = qoi_read_32(b.data(), &p);
    auto h = qoi_read_32(b.data(), &p);
    check(w <= 65535 && h <= 65535 && (b[12] == 3 || b[12] == 4), "Invalid QOI header");
    // The reference decoder otherwise repeats the last pixel on premature EOF.
    size_t remaining = size_t(w) * h, end = b.size() - 8;
    for (size_t k = 14; k < end;) {
        unsigned op = b[k++];
        size_t count = op >= 192 && op < 254 ? op - 191 : 1;
        k += op == 255 ? 4 : op == 254 ? 3 : (op >> 6) == 2 ? 1 : 0;
        check(k <= end && count <= remaining, "Invalid QOI chunk");
        remaining -= count;
    }
    check(!remaining, "Truncated QOI");
    allocate(img, w, h, b[12]);
    qoi_desc desc{};
    std::unique_ptr<void, decltype(&free)> decoded(qoi_decode(b.data(), b.size(), &desc, 0), free);
    check(decoded != nullptr, "Invalid QOI");
    memcpy(img.pixels.data(), decoded.get(), img.pixels.size());
}
#ifdef HAVE_JPEG
void read_jpeg(const Bytes &b, Image &img) {
    std::unique_ptr<void, decltype(&tjDestroy)> decoder(tjInitDecompress(), tjDestroy);
    int w, h, sub, color;
    check(decoder && !tjDecompressHeader3(decoder.get(), b.data(), b.size(), &w, &h, &sub, &color),
          "Invalid JPEG");
    bool gray = color == TJCS_GRAY;
    allocate(img, w, h, gray ? 1 : 3);
    check(!tjDecompress2(decoder.get(), b.data(), b.size(), img.pixels.data(), w, 0, h,
                         gray ? TJPF_GRAY : TJPF_RGB, 0),
          "JPEG decoding failed");
}
void write_jpeg(const xcmp_image &i, const Bytes &p, Bytes &out) {
    std::unique_ptr<void, decltype(&tjDestroy)> encoder(tjInitCompress(), tjDestroy);
    bool gray = i.channels == 1;
    unsigned long n = 0;
    unsigned char *buf = nullptr;
    check(encoder != nullptr, "JPEG initialization failed");
    int rc = tjCompress2(encoder.get(), p.data(), i.width, 0, i.height,
                         gray              ? TJPF_GRAY
                         : i.channels == 4 ? TJPF_RGBA
                                           : TJPF_RGB,
                         &buf, &n, gray ? TJSAMP_GRAY : TJSAMP_444, 95, 0);
    std::unique_ptr<unsigned char, decltype(&tjFree)> data(buf, tjFree);
    check(!rc, "JPEG encoding failed");
    out.assign(buf, buf + n);
}
#endif
#ifdef HAVE_WEBP
void read_webp(const Bytes &b, Image &img) {
    WebPBitstreamFeatures f{};
    check(WebPGetFeatures(b.data(), b.size(), &f) == VP8_STATUS_OK && !f.has_animation,
          "Invalid or animated WebP");
    allocate(img, f.width, f.height, f.has_alpha ? 4 : 3);
    check((f.has_alpha ? WebPDecodeRGBAInto : WebPDecodeRGBInto)(
              b.data(), b.size(), img.pixels.data(), img.pixels.size(), f.width * img.info.channels),
          "WebP decoding failed");
}
void write_webp(const xcmp_image &i, const Bytes &p, Bytes &out) {
    WebPConfig cfg;
    WebPPicture pic;
    check(WebPConfigInit(&cfg) && WebPPictureInit(&pic), "WebP initialization failed");
    cfg.lossless = 1;
    cfg.exact = 1;
    pic.use_argb = 1;
    pic.width = i.width;
    pic.height = i.height;
    WebPMemoryWriter writer;
    WebPMemoryWriterInit(&writer);
    std::unique_ptr<WebPPicture, decltype(&WebPPictureFree)> frame(&pic, WebPPictureFree);
    std::unique_ptr<WebPMemoryWriter, decltype(&WebPMemoryWriterClear)> buf(&writer,
                                                                            WebPMemoryWriterClear);
    pic.writer = WebPMemoryWrite;
    pic.custom_ptr = &writer;
    check((i.channels == 4 ? WebPPictureImportRGBA : WebPPictureImportRGB)(&pic, p.data(),
                                                                           i.width * i.channels) &&
              WebPEncode(&cfg, &pic),
          "WebP encoding failed");
    out.assign(writer.mem, writer.mem + writer.size);
}
#endif
#ifdef HAVE_TIFF
struct TiffBuffer {
    const Bytes &bytes;
    Bytes *output;
    size_t pos = 0;
    static tmsize_t read(thandle_t h, void *dst, tmsize_t n) {
        auto &s = *static_cast<TiffBuffer *>(h);
        if (n <= 0 || s.pos >= s.bytes.size())
            return 0;
        size_t len = std::min(size_t(n), s.bytes.size() - s.pos);
        memcpy(dst, s.bytes.data() + s.pos, len);
        s.pos += len;
        return len;
    }
    static tmsize_t write(thandle_t h, void *src, tmsize_t n) try {
        auto &s = *static_cast<TiffBuffer *>(h);
        if (!s.output || n < 0 || size_t(n) > (600u << 20) - s.pos)
            return -1;
        if (s.pos + n > s.bytes.size())
            s.output->resize(s.pos + n);
        memcpy(s.output->data() + s.pos, src, n);
        s.pos += n;
        return n;
    } catch (...) {
        return -1;
    }
    static toff_t seek(thandle_t h, toff_t offset, int origin) {
        auto &s = *static_cast<TiffBuffer *>(h);
        if (origin == SEEK_CUR)
            offset += s.pos;
        if (origin == SEEK_END)
            offset += s.bytes.size();
        if (offset > (600u << 20))
            return toff_t(-1);
        return s.pos = offset;
    }
    std::unique_ptr<TIFF, decltype(&TIFFClose)> open() {
        auto t = TIFFClientOpen(
            "image", output ? "wb" : "r", this, read, write, seek, [](thandle_t) { return 0; },
            [](thandle_t h) -> toff_t { return static_cast<TiffBuffer *>(h)->bytes.size(); }, nullptr,
            nullptr);
        check(t, "Cannot open TIFF");
        return {t, TIFFClose};
    }
};
void swap_samples(uint8_t *row, size_t n) {
    uint16_t test = 1;
    if (*reinterpret_cast<uint8_t *>(&test))
        for (size_t k = 0; k < n; k += 2)
            std::swap(row[k], row[k + 1]);
}
void read_tiff(const Bytes &b, Image &img) {
    TiffBuffer buffer{b, nullptr};
    auto file = buffer.open();
    auto t = file.get();
    uint32_t w, h;
    uint16_t bits, c, photo, planar, sample, orientation;
    check(!TIFFIsTiled(t) && TIFFLastDirectory(t) && TIFFGetField(t, TIFFTAG_IMAGEWIDTH, &w) &&
              TIFFGetField(t, TIFFTAG_IMAGELENGTH, &h) &&
              TIFFGetFieldDefaulted(t, TIFFTAG_BITSPERSAMPLE, &bits) && (bits == 8 || bits == 16) &&
              TIFFGetFieldDefaulted(t, TIFFTAG_SAMPLESPERPIXEL, &c) &&
              TIFFGetFieldDefaulted(t, TIFFTAG_SAMPLEFORMAT, &sample) && sample == SAMPLEFORMAT_UINT &&
              TIFFGetFieldDefaulted(t, TIFFTAG_PLANARCONFIG, &planar) && planar == PLANARCONFIG_CONTIG &&
              TIFFGetFieldDefaulted(t, TIFFTAG_ORIENTATION, &orientation) &&
              orientation == ORIENTATION_TOPLEFT && TIFFGetField(t, TIFFTAG_PHOTOMETRIC, &photo) &&
              ((photo == PHOTOMETRIC_RGB && (c == 3 || c == 4)) ||
               (photo == PHOTOMETRIC_MINISBLACK && c == 1)),
          "Unsupported TIFF layout");
    if (c == 4) {
        uint16_t count, *types;
        check(TIFFGetField(t, TIFFTAG_EXTRASAMPLES, &count, &types) && count == 1 &&
                  *types == EXTRASAMPLE_UNASSALPHA,
              "Expected straight alpha");
    }
    allocate(img, w, h, c, bits == 16);
    size_t stride = img.pixels.size() / h;
    check(TIFFScanlineSize64(t) == stride, "Invalid TIFF stride");
    for (unsigned y = 0; y < h; y++) {
        auto row = img.pixels.data() + stride * y;
        check(TIFFReadScanline(t, row, y) == 1, "Cannot read TIFF row");
        if (bits == 16)
            swap_samples(row, stride);
    }
}
void write_tiff(const xcmp_image &i, const Bytes &p, bool wide, Bytes &out) {
    TiffBuffer buffer{out, &out};
    auto file = buffer.open();
    auto t = file.get();
    uint16_t alpha = EXTRASAMPLE_UNASSALPHA;
    check(TIFFSetField(t, TIFFTAG_IMAGEWIDTH, i.width) &&
              TIFFSetField(t, TIFFTAG_IMAGELENGTH, i.height) &&
              TIFFSetField(t, TIFFTAG_SAMPLESPERPIXEL, i.channels) &&
              TIFFSetField(t, TIFFTAG_BITSPERSAMPLE, wide ? 16 : 8) &&
              TIFFSetField(t, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG) &&
              TIFFSetField(t, TIFFTAG_PHOTOMETRIC,
                           i.channels == 1 ? PHOTOMETRIC_MINISBLACK : PHOTOMETRIC_RGB) &&
              (i.channels != 4 || TIFFSetField(t, TIFFTAG_EXTRASAMPLES, 1, &alpha)) &&
              TIFFSetField(t, TIFFTAG_ROWSPERSTRIP, TIFFDefaultStripSize(t, 0)),
          "Cannot create TIFF");
    Bytes row(p.size() / i.height);
    for (unsigned y = 0; y < i.height; y++) {
        memcpy(row.data(), p.data() + row.size() * y, row.size());
        if (wide)
            swap_samples(row.data(), row.size());
        check(TIFFWriteScanline(t, row.data(), y) == 1, "Cannot write TIFF row");
    }
    check(TIFFFlush(t), "Cannot finalize TIFF");
}
#endif
#ifdef HAVE_JXL
JxlPixelFormat layout(const Image &img) {
    return {img.info.channels, img.wide ? JXL_TYPE_UINT16 : JXL_TYPE_UINT8, JXL_BIG_ENDIAN, 0};
}
void read_jxl(const Bytes &b, Image &img) {
    auto d = JxlDecoderMake(nullptr);
    check(d &&
              JxlDecoderSubscribeEvents(d.get(), JXL_DEC_BASIC_INFO | JXL_DEC_FULL_IMAGE) ==
                  JXL_DEC_SUCCESS &&
              JxlDecoderSetInput(d.get(), b.data(), b.size()) == JXL_DEC_SUCCESS,
          "Cannot initialize JXL");
    JxlDecoderCloseInput(d.get());
    bool done = false;
    for (;;) {
        auto status = JxlDecoderProcessInput(d.get());
        if (status == JXL_DEC_BASIC_INFO) {
            JxlBasicInfo info{};
            check(JxlDecoderGetBasicInfo(d.get(), &info) == JXL_DEC_SUCCESS && !info.have_animation &&
                      !info.exponent_bits_per_sample && !info.alpha_exponent_bits &&
                      !info.alpha_premultiplied && info.bits_per_sample <= 16 && info.alpha_bits <= 16 &&
                      info.num_extra_channels == unsigned(info.alpha_bits != 0),
                  "Unsupported JXL layout");
            allocate(img, info.xsize, info.ysize, info.alpha_bits ? 4 : info.num_color_channels,
                     info.bits_per_sample > 8 || info.alpha_bits > 8);
        } else if (status == JXL_DEC_NEED_IMAGE_OUT_BUFFER) {
            auto fmt = layout(img);
            check(JxlDecoderSetImageOutBuffer(d.get(), &fmt, img.pixels.data(), img.pixels.size()) ==
                      JXL_DEC_SUCCESS,
                  "Invalid JXL output size");
        } else if (status == JXL_DEC_FULL_IMAGE)
            done = true;
        else if (status == JXL_DEC_SUCCESS && done)
            return;
        else
            throw std::runtime_error("Invalid JXL");
    }
}
void write_jxl(const xcmp_image &i, const Bytes &p, bool wide, Bytes &out) {
    auto e = JxlEncoderMake(nullptr);
    check(bool(e), "Cannot initialize JXL");
    JxlBasicInfo info;
    JxlEncoderInitBasicInfo(&info);
    info.xsize = i.width;
    info.ysize = i.height;
    info.bits_per_sample = wide ? 16 : 8;
    info.uses_original_profile = JXL_TRUE;
    info.num_color_channels = i.channels == 1 ? 1 : 3;
    if (i.channels == 4) {
        info.num_extra_channels = 1;
        info.alpha_bits = info.bits_per_sample;
    }
    JxlColorEncoding color;
    JxlColorEncodingSetToSRGB(&color, i.channels == 1);
    auto frame = JxlEncoderFrameSettingsCreate(e.get(), nullptr);
    JxlPixelFormat fmt{i.channels, wide ? JXL_TYPE_UINT16 : JXL_TYPE_UINT8, JXL_BIG_ENDIAN, 0};
    check(frame && JxlEncoderSetBasicInfo(e.get(), &info) == JXL_ENC_SUCCESS &&
              JxlEncoderSetColorEncoding(e.get(), &color) == JXL_ENC_SUCCESS &&
              JxlEncoderSetFrameLossless(frame, JXL_TRUE) == JXL_ENC_SUCCESS &&
              JxlEncoderFrameSettingsSetOption(frame, JXL_ENC_FRAME_SETTING_KEEP_INVISIBLE, 1) ==
                  JXL_ENC_SUCCESS &&
              JxlEncoderAddImageFrame(frame, &fmt, p.data(), p.size()) == JXL_ENC_SUCCESS,
          "Cannot encode JXL");
    JxlEncoderCloseInput(e.get());
    for (;;) {
        size_t used = out.size(), space = 65536;
        out.resize(used + space);
        auto ptr = out.data() + used;
        auto status = JxlEncoderProcessOutput(e.get(), &ptr, &space);
        out.resize(out.size() - space);
        if (status == JXL_ENC_SUCCESS)
            return;
        check(status == JXL_ENC_NEED_MORE_OUTPUT && !space, "Cannot finalize JXL");
    }
}
#endif
} // namespace

void read_other(const Bytes &b, Image &img) {
    check(b.size() >= 4, "Truncated image");
    if (!memcmp(b.data(), "qoif", 4))
        return read_qoi(b, img);
    if (!memcmp(b.data(), "BM", 2))
        return read_bmp(b, img);
#ifdef HAVE_JPEG
    if (b[0] == 255 && b[1] == 216)
        return read_jpeg(b, img);
#endif
#ifdef HAVE_WEBP
    if (b.size() >= 12 && !memcmp(b.data(), "RIFF", 4) && !memcmp(b.data() + 8, "WEBP", 4))
        return read_webp(b, img);
#endif
#ifdef HAVE_TIFF
    if (!memcmp(b.data(), "II", 2) || !memcmp(b.data(), "MM", 2))
        return read_tiff(b, img);
#endif
#ifdef HAVE_JXL
    auto sig = JxlSignatureCheck(b.data(), b.size());
    if (sig == JXL_SIG_CODESTREAM || sig == JXL_SIG_CONTAINER)
        return read_jxl(b, img);
#endif
    throw std::runtime_error("Unsupported image. See xcmp --help for enabled formats");
}

void export_other(std::string f, xcmp_image i, const Bytes &pixels, bool wide, Bytes &out) {
    if (f == "jpg")
        f = "jpeg";
    if (f == "tif")
        f = "tiff";
    check(!wide || f == "tiff" || f == "jxl", "16-bit output requires PNG, TIFF or JXL");
    check(!i.exif_size && !i.icc_size, "Use PNG or specify --strip to discard metadata");
    Bytes rgb;
    if (i.channels == 1 && (f == "bmp" || f == "qoi" || f == "webp")) {
        i.channels = 3;
        check(xcmp_xpxl_bound(&i), "RGB expansion exceeds the pixel limit");
        rgb.reserve(pixels.size() * 3);
        for (auto v : pixels)
            rgb.insert(rgb.end(), 3, v);
    }
    const Bytes &p = rgb.empty() ? pixels : rgb;
    if (f == "bmp")
        write_bmp(i, p, out);
    else if (f == "qoi") {
        qoi_desc desc{i.width, i.height, static_cast<unsigned char>(i.channels), QOI_SRGB};
        int n = 0;
        std::unique_ptr<void, decltype(&free)> bytes(qoi_encode(p.data(), &desc, &n), free);
        check(bytes != nullptr, "QOI encoding failed");
        auto start = static_cast<uint8_t *>(bytes.get());
        out.assign(start, start + n);
    }
#ifdef HAVE_JPEG
    else if (f == "jpeg") {
        if (i.channels == 4)
            for (size_t k = 3; k < p.size(); k += 4)
                check(p[k] == 255, "JPEG cannot store transparency");
        std::cerr << "Warning: JPEG output is lossy\n";
        write_jpeg(i, p, out);
    }
#endif
#ifdef HAVE_WEBP
    else if (f == "webp")
        write_webp(i, p, out);
#endif
#ifdef HAVE_TIFF
    else if (f == "tiff")
        write_tiff(i, p, wide, out);
#endif
#ifdef HAVE_JXL
    else if (f == "jxl")
        write_jxl(i, p, wide, out);
#endif
    else
        throw std::runtime_error("Unsupported output format. See xcmp --help");
    Image back;
    read_other(out, back);
    check(back.info.width == i.width && back.info.height == i.height && back.wide == wide,
          "Image size verification failed");
    if (f == "jpeg")
        return;
    if (i.channels == 4 && back.info.channels == 3 && !wide) {
        for (size_t k = 0; k < p.size() / 4; k++)
            check(p[4 * k + 3] == 255 && !memcmp(p.data() + 4 * k, back.pixels.data() + 3 * k, 3),
                  "RGB verification failed");
    } else
        check(i.channels == back.info.channels && p == back.pixels, "Pixel verification failed");
}
} // namespace cli
