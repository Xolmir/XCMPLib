// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * manual.h
 *   CPU feature checks and declarations for SIMD kernels.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#ifndef COMPACT_MANUAL_H
#define COMPACT_MANUAL_H
#if defined(__x86_64__) && !defined(COMPACT_PORTABLE) && (defined(__GNUC__) || defined(__clang__))
#define COMPACT_X86 1
#else
#define COMPACT_X86 0
#endif
#if defined(__aarch64__) && defined(__ARM_NEON) && !defined(COMPACT_PORTABLE)
#define COMPACT_NEON 1
#else
#define COMPACT_NEON 0
#endif
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum simd_level { SIMD_SCALAR, SIMD_NEON, SIMD_SSE2, SIMD_SSSE3, SIMD_AVX2, SIMD_AVX512BW };
enum simd_level manual_simd(void);
const char *manual_simd_name(void);
int manual_avx2(void);
void pack_remainders(const uint8_t *,uint8_t *,int);
void mtf_forward(const uint8_t *,uint8_t *,size_t);
void mini_range(const uint8_t *,int,unsigned *,unsigned *,unsigned *,unsigned *);
void delta_mini(const uint8_t *,uint8_t *,size_t);
void xor_mini(const uint8_t *,uint8_t *,size_t);
void copy_bits(uint8_t *,const uint8_t *,int,int);
void context_bounds(const int *,const uint8_t *,int,int *,int *);
#ifdef __cplusplus
}
#endif
#endif
