// SPDX-License-Identifier: MIT
#include "xcmp_Codec.h"
#include "xcmplib.h"
#include <vector>

namespace {
using Bytes = std::vector<uint8_t>;
Bytes read(JNIEnv *env, jbyteArray src) {
    Bytes out(env->GetArrayLength(src));
    if (!out.empty())
        env->GetByteArrayRegion(src, 0, out.size(), reinterpret_cast<jbyte *>(out.data()));
    return out;
}
jbyteArray copy(JNIEnv *env, const uint8_t *src, size_t n) {
    auto dst = env->NewByteArray(n);
    if (dst && n)
        env->SetByteArrayRegion(dst, 0, n, reinterpret_cast<const jbyte *>(src));
    return dst;
}
void fail(JNIEnv *env) {
    if (env->ExceptionCheck()) return;
    auto type = env->FindClass("java/lang/IllegalArgumentException");
    if (type) env->ThrowNew(type, "Invalid XPXL data or allocation failure");
}
}

JNIEXPORT jbyteArray JNICALL Java_xcmp_Codec_pack(JNIEnv *env, jclass, jint w, jint h, jint c,
        jbyteArray data, jbyteArray exif, jbyteArray icc, jint engine) try {
    auto pixels = read(env, data);
    auto ex = read(env, exif);
    auto ic = read(env, icc);
    xcmp_image im{unsigned(w), unsigned(h), unsigned(c), ex.data(), ex.size(), ic.data(), ic.size()};
    Bytes out(xcmp_xpxl_bound(&im));
    auto n = xcmp_xpxl_encode(&im, pixels.data(), pixels.size(), engine, out.data(), out.size());
    if (n) return copy(env, out.data(), n);
    fail(env);
    return nullptr;
} catch (...) {
    fail(env);
    return nullptr;
}

JNIEXPORT jobject JNICALL Java_xcmp_Codec_unpack(JNIEnv *env, jclass, jbyteArray data,
                                                 jint limit) try {
    auto packet = read(env, data);
    xcmp_image im{};
    size_t n = xcmp_xpxl_info(packet.data(), packet.size(), &im);
    if (!n || n > size_t(limit)) { fail(env); return nullptr; }
    Bytes pixels(n);
    if (!xcmp_xpxl_decode(packet.data(), packet.size(), pixels.data(), n)) {
        fail(env);
        return nullptr;
    }
    auto type = env->FindClass("xcmp/Codec$Image");
    if (!type) return nullptr;
    auto init = env->GetMethodID(type, "<init>", "(III[B[B[B)V");
    if (!init) return nullptr;
    auto raw = copy(env, pixels.data(), n);
    if (!raw) return nullptr;
    auto exif = copy(env, im.exif, im.exif_size);
    if (!exif) return nullptr;
    auto icc = copy(env, im.icc, im.icc_size);
    if (!icc) return nullptr;
    return env->NewObject(type, init, jint(im.width), jint(im.height), jint(im.channels), raw, exif, icc);
} catch (...) {
    fail(env);
    return nullptr;
}
