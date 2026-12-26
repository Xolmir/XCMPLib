// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * manual.c
 *   Detect x86 SIMD support and implement hand-written SIMD kernels.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "manual.h"
#if COMPACT_X86
#include <immintrin.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

// GCC/Clang x86-64. Normal kodda AVX2 komutu yok, yalnızca işaretlenen işlevlerde.
#define AVX __attribute__((target("avx2")))
static enum simd_level detect_simd(void) {
    const char *choice = getenv("COMPACT_SIMD");
    int avx2 = __builtin_cpu_supports("avx2");
    int ssse3 = __builtin_cpu_supports("ssse3");
    if (!choice)
        return avx2 ? SIMD_AVX2 : ssse3 ? SIMD_SSSE3 : SIMD_SSE2;
    if (!strcmp(choice, "avx512bw") && avx2 &&
        __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512bw"))
        return SIMD_AVX512BW;
    if (!strcmp(choice, "avx2") && avx2) return SIMD_AVX2;
    if (!strcmp(choice, "ssse3") && ssse3) return SIMD_SSSE3;
    if (!strcmp(choice, "sse2")) return SIMD_SSE2;
    return SIMD_SCALAR;
}

enum simd_level manual_simd(void) {
    static atomic_int cached = -1;
    int level = atomic_load_explicit(&cached, memory_order_relaxed);
    if (level < 0) {
        level = detect_simd();
        atomic_store_explicit(&cached, level, memory_order_relaxed);
    }
    return (enum simd_level)level;
}

AVX static inline __m256i load(const void *p){
    return _mm256_loadu_si256((const __m256i_u*)p);
}
AVX static inline void store(void *p,__m256i x){
    _mm256_storeu_si256((__m256i_u*)p,x);
}
// Sekiz dört-baytlık gruptan 1. ve 3. ofsetlerdeki kalanları birleştir.
AVX static int pack8(const uint8_t *p,uint8_t *dst,int count){
    const __m256i take=_mm256_setr_epi8(1,3,5,7,9,11,13,15,-1,-1,-1,-1,-1,-1,-1,-1,
                                        1,3,5,7,9,11,13,15,-1,-1,-1,-1,-1,-1,-1,-1);
    int i=0;
    for(;i+8<=count;i+=8){
        __m256i x=_mm256_shuffle_epi8(load(p+4*i),take);
        x=_mm256_and_si256(x,_mm256_set1_epi8(15));
        x=_mm256_maddubs_epi16(x,_mm256_set1_epi16(0x0110));
        x=_mm256_permute4x64_epi64(x,0xd8);
        __m128i y=_mm_packus_epi16(_mm256_castsi256_si128(x),_mm_setzero_si128());
        _mm_storel_epi64((__m128i_u*)(dst+i),y);
    }
    return i;
}
__attribute__((target("ssse3")))
static int pack4(const uint8_t *p, uint8_t *dst, int count) {
    const __m128i take = _mm_setr_epi8(1,3,5,7,9,11,13,15,-1,-1,-1,-1,-1,-1,-1,-1);
    int i = 0;
    for (; i + 4 <= count; i += 4) {
        __m128i v = _mm_loadu_si128((const __m128i_u *)(p + 4*i));
        v = _mm_and_si128(_mm_shuffle_epi8(v, take), _mm_set1_epi8(15));
        v = _mm_maddubs_epi16(v, _mm_set1_epi16(0x0110));
        _mm_storeu_si32(dst + i, _mm_packus_epi16(v, _mm_setzero_si128()));
    }
    return i;
}

// Each 32-bit lane holds two error pairs. Collect their two low
// nibbles, then narrow sixteen lanes to one packed vector.
__attribute__((target("avx512f,avx512bw")))
static int pack16(const uint8_t *p, uint8_t *dst, int count) {
    int i = 0;
    for (; i + 16 <= count; i += 16) {
        __m512i words = _mm512_loadu_si512(p + 4*i);
        __m512i hi = _mm512_and_si512(_mm512_srli_epi32(words, 4), _mm512_set1_epi32(240));
        __m512i lo = _mm512_and_si512(_mm512_srli_epi32(words, 24), _mm512_set1_epi32(15));
        _mm_storeu_si128((__m128i_u *)(dst+i), _mm512_cvtepi32_epi8(_mm512_or_si512(hi, lo)));
    }
    return i;
}

void pack_remainders(const uint8_t *p,uint8_t *dst,int count){
    enum simd_level level = manual_simd();
    int i = level == SIMD_AVX512BW ? pack16(p, dst, count) : 0;
    if (level >= SIMD_AVX2 && i + 8 <= count)
        i += pack8(p + 4*i, dst + i, count - i);
    if (level >= SIMD_SSSE3 && i + 4 <= count)
        i += pack4(p + 4*i, dst + i, count - i);
    for(;i<count;++i)dst[i]=(uint8_t)(((p[4*i+1]&15)<<4)|(p[4*i+3]&15));
}
AVX void mtf_forward(const uint8_t *src,uint8_t *dst,size_t n){
    uint8_t order[256];
    for(int i=0;i<256;i++)order[i]=(uint8_t)i;
    for(size_t i=0;i<n;++i){
        unsigned idx=0;
        uint8_t x=src[i];
        if(order[0]!=x){
            __m256i needle=_mm256_set1_epi8((char)x);
            // Liste her zaman 0..255'in bir permütasyonudur.
            for(;idx<256;idx+=32){
                uint32_t mask=(uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(load(order+idx),needle));
                if(mask){idx+=(unsigned)__builtin_ctz(mask);break;}
            }
            memmove(order+1,order,idx);
            order[0]=x;
        }
        dst[i]=(uint8_t)idx;
    }
}
// Aynı yüklemeden hem bayt hem büyük uçlu 12 bit bölüm aralığı elde edilir.
AVX void mini_range(const uint8_t *p,int n,unsigned *lo,unsigned *hi,unsigned *ql,unsigned *qh){
    __m256i a=n==16?_mm256_broadcastsi128_si256(_mm_loadu_si128((const __m128i_u*)p)):load(p);
    __m256i b=n==64?load(p+32):a;
    __m256i mn=_mm256_min_epu8(a,b),mx=_mm256_max_epu8(a,b);
    __m128i l=_mm_min_epu8(_mm256_castsi256_si128(mn),_mm256_extracti128_si256(mn,1));
    __m128i h=_mm_max_epu8(_mm256_castsi256_si128(mx),_mm256_extracti128_si256(mx,1));
    __m128i mask=_mm_set1_epi16(255);
    l=_mm_min_epu16(_mm_and_si128(l,mask),_mm_srli_epi16(l,8));
    h=_mm_max_epu16(_mm_and_si128(h,mask),_mm_srli_epi16(h,8));
    *lo=(unsigned)_mm_extract_epi16(_mm_minpos_epu16(l),0);
    *hi=255u-(unsigned)_mm_extract_epi16(_mm_minpos_epu16(_mm_xor_si128(h,mask)),0);
    const __m256i swap=_mm256_setr_epi8(1,0,3,2,5,4,7,6,9,8,11,10,13,12,15,14,
                                        1,0,3,2,5,4,7,6,9,8,11,10,13,12,15,14);
    a=_mm256_srli_epi16(_mm256_shuffle_epi8(a,swap),4);
    b=_mm256_srli_epi16(_mm256_shuffle_epi8(b,swap),4);
    mn=_mm256_min_epu16(a,b);mx=_mm256_max_epu16(a,b);
    l=_mm_min_epu16(_mm256_castsi256_si128(mn),_mm256_extracti128_si256(mn,1));
    h=_mm_max_epu16(_mm256_castsi256_si128(mx),_mm256_extracti128_si256(mx,1));
    *ql=(unsigned)_mm_extract_epi16(_mm_minpos_epu16(l),0);
    *qh=4095u-(unsigned)_mm_extract_epi16(_mm_minpos_epu16(_mm_xor_si128(h,_mm_set1_epi16(4095))),0);
}
// Ham alt blok ya bayta hizalıdır ya da yarım bayt kaymıştır.
// Çıkış başta sıfırdır. Önceden yazılmış üst dört biti koru.
AVX void copy_bits(uint8_t *out,const uint8_t *in,int n,int shift){
    if(!shift){
        if(n==16)_mm_storeu_si128((__m128i_u*)out,_mm_loadu_si128((const __m128i_u*)in));
        else for(int i=0;i<n;i+=32)store(out+i,load(in+i));
        return;
    }
    uint8_t carry=out[0];
    if(n==16){
        __m128i x=_mm_loadu_si128((const __m128i_u*)in);
        __m128i mask=_mm_set1_epi8(15);
        __m128i lo=_mm_and_si128(_mm_srli_epi16(x,4),mask);
        __m128i hi=_mm_andnot_si128(mask,_mm_slli_epi16(_mm_slli_si128(x,1),4));
        _mm_storeu_si128((__m128i_u*)out,_mm_or_si128(lo,hi));
    }else{
        __m256i prev=_mm256_setzero_si256(),mask=_mm256_set1_epi8(15);
        for(int i=0;i<n;i+=32){
            __m256i x=load(in+i);
            // PALIGNR her 128 bitlik yarıda bağımsız çalışır.
            __m256i near=_mm256_permute2x128_si256(prev,x,0x21);
            __m256i last=_mm256_alignr_epi8(x,near,15);
            __m256i hi=_mm256_andnot_si256(mask,_mm256_slli_epi16(last,4));
            __m256i lo=_mm256_and_si256(mask,_mm256_srli_epi16(x,4));
            store(out+i,_mm256_or_si256(hi,lo));
            prev=x;
        }
    }
    out[0]|=carry;
    out[n]=(uint8_t)(in[n-1]<<4);
}
AVX static inline int reduce(__m256i v){
    __m128i x=_mm_add_epi32(_mm256_castsi256_si128(v),_mm256_extracti128_si256(v,1));
    x=_mm_add_epi32(x,_mm_srli_si128(x,8));
    return _mm_cvtsi128_si32(_mm_add_epi32(x,_mm_srli_si128(x,4)));
}
// Koşullu olasılığın alt sınırı ve toplamı aynı turda. Kodlayıcı sembolü bilir.
AVX void context_bounds(const int *hist,const uint8_t *skip,int symbol,int *total,int *low){
    __m256i sum=_mm256_setzero_si256(),below=sum;
    __m256i idx=_mm256_setr_epi32(0,1,2,3,4,5,6,7);
    for(int x=0;x<256;x+=8){
        __m256i s=_mm256_cvtepu8_epi32(_mm_loadl_epi64((const __m128i_u*)(skip+x)));
        __m256i f=_mm256_add_epi32(_mm256_slli_epi32(load(hist+x),1),_mm256_set1_epi32(1));
        f=_mm256_and_si256(f,_mm256_cmpeq_epi32(s,_mm256_setzero_si256()));
        sum=_mm256_add_epi32(sum,f);
        below=_mm256_add_epi32(below,_mm256_and_si256(f,_mm256_cmpgt_epi32(_mm256_set1_epi32(symbol),idx)));
        idx=_mm256_add_epi32(idx,_mm256_set1_epi32(8));
    }
    *low=reduce(below);*total=reduce(sum);
}
// Mini T4 ve T7. İki yükleme ardışık 32 fark verir.
AVX void delta_mini(const uint8_t *p,uint8_t *out,size_t n){
    if(!n)return;
    size_t i=1;
    out[0]=(uint8_t)((2u*p[0])^(0u-(p[0]>>7)));
    for(;i+32<=n;i+=32){
        __m256i v=_mm256_sub_epi8(load(p+i),load(p+i-1));
        store(out+i,_mm256_xor_si256(_mm256_add_epi8(v,v),_mm256_cmpgt_epi8(_mm256_setzero_si256(),v)));
    }
    for(;i<n;i++){
        unsigned x=(uint8_t)(p[i]-p[i-1]);
        out[i]=(uint8_t)((2*x)^(0u-(x>>7)));
    }
}
// T5. Son tek bayt orijinal biçimde olduğu gibi kalır.
AVX void xor_mini(const uint8_t *p,uint8_t *out,size_t n){
    if(n<2){if(n)out[0]=p[0];return;}
    out[0]=p[0];out[1]=p[1];
    size_t i=2;
    for(;i+32<=n;i+=32)store(out+i,_mm256_xor_si256(load(p+i),load(p+i-2)));
    for(;i<(n&~(size_t)1);i++)out[i]=p[i]^p[i-2];
    if(i<n)out[i]=p[i];
}

#else
#include <stdlib.h>
#if COMPACT_NEON
#include <arm_neon.h>
#include <string.h>
enum simd_level manual_simd(void) {
    const char *choice = getenv("COMPACT_SIMD");
    return !choice || !strcmp(choice, "neon") ? SIMD_NEON : SIMD_SCALAR;
}
#else
enum simd_level manual_simd(void) { return SIMD_SCALAR; }
#endif
void pack_remainders(const uint8_t *p,uint8_t *dst,int count){
    int i = 0;
#if COMPACT_NEON
    if (manual_simd() == SIMD_NEON) {
        for (; i + 16 <= count; i += 16) {
            uint8x16x4_t lanes = vld4q_u8(p + 4*i);
            uint8x16_t low = vandq_u8(lanes.val[3], vdupq_n_u8(15));
            vst1q_u8(dst + i, vorrq_u8(vshlq_n_u8(lanes.val[1], 4), low));
        }
    }
#endif
    for(;i<count;++i)dst[i]=(uint8_t)(((p[4*i+1]&15)<<4)|(p[4*i+3]&15));
}
// Çağıran kod skaler karşılıkları içerir. Bu girişlere asla gidilmemeli.
#pragma GCC diagnostic ignored "-Wunused-parameter"
void mtf_forward(const uint8_t *p,uint8_t *q,size_t n){abort();}
void mini_range(const uint8_t *p,int n,unsigned *a,unsigned *b,unsigned *c,unsigned *d){abort();}
void delta_mini(const uint8_t *p,uint8_t *q,size_t n){abort();}
void xor_mini(const uint8_t *p,uint8_t *q,size_t n){abort();}
void copy_bits(uint8_t *q,const uint8_t *p,int n,int shift){abort();}
void context_bounds(const int *h,const uint8_t *s,int i,int *t,int *l){abort();}
#endif

int manual_avx2(void) { return manual_simd() >= SIMD_AVX2; }

const char *manual_simd_name(void) {
    static const char *const names[] = {"scalar", "neon", "sse2", "ssse3", "avx2", "avx512bw"};
    return names[manual_simd()];
}
