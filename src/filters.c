// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * filters.c
 *   Reversible prediction and channel transforms for image, audio and video data.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "manual.h"
#if COMPACT_X86
#include <immintrin.h>
#endif
#include <stdlib.h>
#include <string.h>
#define AVX __attribute__((target("avx2")))
typedef uint8_t B;
static inline B zig(int x){
    unsigned a=(B)x;
    return (B)((2*a) ^ (0u-(a>>7)));
}
static inline int undo(B x){return (x>>1)^-(int)(x&1);}
#if COMPACT_X86
AVX static inline __m256i rd(const B *p){return _mm256_loadu_si256((const __m256i_u*)p);}
AVX static inline void wr(B *p,__m256i v){_mm256_storeu_si256((__m256i_u*)p,v);}
AVX static inline __m256i zig8(__m256i x){
    return _mm256_xor_si256(_mm256_add_epi8(x,x),_mm256_cmpgt_epi8(_mm256_setzero_si256(),x));
}
AVX static inline __m256i undo8(__m256i v){
    __m256i s=_mm256_sub_epi8(_mm256_setzero_si256(),_mm256_and_si256(v,_mm256_set1_epi8(1)));
    return _mm256_xor_si256(s,_mm256_and_si256(_mm256_srli_epi16(v,1),_mm256_set1_epi8(127)));
}
AVX static size_t frames(const B *p,B *o,size_t n,size_t step,int inverse){
    size_t i=step;
    // Ters yönde bir vektörün bağımlı olduğu tüm baytlar önceki turda çözülmüş olmalı.
    if(inverse && step<32)return i;
    for(;i+32<=n;i+=32){
        __m256i a=rd(p+i),b=rd((inverse?o:p)+i-step);
        wr(o+i,inverse?_mm256_add_epi8(undo8(a),b):zig8(_mm256_sub_epi8(a,b)));
    }
    return i;
}
AVX static size_t pcm16(const B *p,B *o,size_t n,size_t i){
    const __m256i mask=_mm256_set1_epi16(255);
    // 16 örnekte x[i] - 2*x[i-1] + x[i-2]. Tüm işlemler mod 65536.
    for(;i+16<=n;i+=16){
        __m256i x=rd(p+2*i),a=rd(p+2*i-2),b=rd(p+2*i-4);
        __m256i e=_mm256_sub_epi16(_mm256_add_epi16(x,b),_mm256_add_epi16(a,a));
        __m256i z=_mm256_xor_si256(_mm256_add_epi16(e,e),_mm256_srai_epi16(e,15));
        __m256i planes=_mm256_packus_epi16(_mm256_and_si256(z,mask),_mm256_srli_epi16(z,8));
        planes=_mm256_permute4x64_epi64(planes,0xd8);
        _mm_storeu_si128((__m128i_u*)(o+i),_mm256_castsi256_si128(planes));
        _mm_storeu_si128((__m128i_u*)(o+n+i),_mm256_extracti128_si256(planes,1));
    }
    return i;
}
#else
#define pcm16(p,o,n,i) (i)
#define frames(p,o,n,k,inv) (k)
#endif
static unsigned get16(const B *p){return p[0]+256u*p[1];}
static void audio(const B *p,B *o,size_t n,int inverse,int simd){
    unsigned a=0,b=0;
    for(size_t i=0;i<n;){
        if(i==2 && !inverse && simd){
            i=pcm16(p,o,n,i);
            if(i==n)break;
            a=get16(p+2*i-2);b=get16(p+2*i-4);
        }
        unsigned x;
        if(inverse){
            unsigned z=p[i]+256u*p[n+i];
            x=(2*a-b+((z>>1)^(0u-(z&1u))))&65535u;
            o[2*i]=(B)x;o[2*i+1]=(B)(x>>8);
        }else{
            x=get16(p+2*i);
            unsigned e=(x-2*a+b)&65535u;
            unsigned z=(e*2)^(0u-(e>>15));
            o[i]=(B)z;o[n+i]=(B)(z>>8);
        }
        b=a;a=x;++i;
    }
}
// MED = sol + üst - clamp(çapraz,min(sol,üst),max(sol,üst)).
// Bu eşitlikle ara toplamın taşması 8 bitlik sonuca etki etmez.
#if COMPACT_X86
static size_t med128(const B *row, B *out, size_t w, size_t y, size_t x) {
    for (; x + 16 <= w; x += 16) {
        __m128i left = _mm_loadu_si128((const __m128i_u *)(row+x-1)), pred = left;
        if (y) {
            __m128i up = _mm_loadu_si128((const __m128i_u *)(row-w+x));
            __m128i diag = _mm_loadu_si128((const __m128i_u *)(row-w+x-1));
            __m128i clamp = _mm_max_epu8(_mm_min_epu8(up,left),
                                         _mm_min_epu8(diag,_mm_max_epu8(up,left)));
            pred = _mm_sub_epi8(_mm_add_epi8(up,left),clamp);
        }
        __m128i e = _mm_sub_epi8(_mm_loadu_si128((const __m128i_u *)(row+x)),pred);
        __m128i sign = _mm_cmpgt_epi8(_mm_setzero_si128(),e);
        _mm_storeu_si128((__m128i_u *)(out+x),_mm_xor_si128(_mm_add_epi8(e,e),sign));
    }
    return x;
}

__attribute__((target("avx512f,avx512bw")))
static size_t med512(const B *row, B *out, size_t w, size_t y, size_t x) {
    for (; x + 64 <= w; x += 64) {
        __m512i left = _mm512_loadu_si512(row+x-1), pred = left;
        if (y) {
            __m512i up = _mm512_loadu_si512(row-w+x);
            __m512i diag = _mm512_loadu_si512(row-w+x-1);
            __m512i clamp = _mm512_max_epu8(_mm512_min_epu8(up,left),
                                            _mm512_min_epu8(diag,_mm512_max_epu8(up,left)));
            pred = _mm512_sub_epi8(_mm512_add_epi8(up,left),clamp);
        }
        __m512i e = _mm512_sub_epi8(_mm512_loadu_si512(row+x),pred);
        __m512i sign = _mm512_movm_epi8(_mm512_movepi8_mask(e));
        _mm512_storeu_si512(out+x,_mm512_xor_si512(_mm512_add_epi8(e,e),sign));
    }
    return x;
}

AVX static size_t med256(const B *row,B *out,size_t w,size_t y,size_t x){
    for(;x+32<=w;x+=32){
        __m256i left=rd(row+x-1),pred=left;
        if(y){
            __m256i up=rd(row-w+x),diag=rd(row-w+x-1);
            __m256i clamped=_mm256_max_epu8(_mm256_min_epu8(up,left),
                                _mm256_min_epu8(diag,_mm256_max_epu8(up,left)));
            pred=_mm256_sub_epi8(_mm256_add_epi8(up,left),clamped);
        }
        wr(out+x,zig8(_mm256_sub_epi8(rd(row+x),pred)));
    }
    return x;
}

static size_t med_row(const B *row, B *out, size_t w, size_t y, int level) {
    size_t x = 1;
    if (level == SIMD_AVX512BW && w >= 65) x = med512(row,out,w,y,x);
    if (level >= SIMD_AVX2 && x+32 <= w) x = med256(row,out,w,y,x);
    return med128(row,out,w,y,x);
}
#elif COMPACT_NEON
#include <arm_neon.h>
static size_t med_row(const B *row, B *out, size_t w, size_t y, int level) {
    (void)level;
    size_t x = 1;
    for (; x + 16 <= w; x += 16) {
        uint8x16_t left = vld1q_u8(row+x-1), pred = left;
        if (y) {
            uint8x16_t up = vld1q_u8(row-w+x);
            uint8x16_t diag = vld1q_u8(row-w+x-1);
            uint8x16_t clamped = vmaxq_u8(vminq_u8(up, left),
                                         vminq_u8(diag, vmaxq_u8(up, left)));
            pred = vsubq_u8(vaddq_u8(up, left), clamped);
        }
        uint8x16_t e = vsubq_u8(vld1q_u8(row+x), pred);
        uint8x16_t sign = vshrq_n_u8(e, 7);
        vst1q_u8(out+x, veorq_u8(vshlq_n_u8(e, 1), vsubq_u8(vdupq_n_u8(0), sign)));
    }
    return x;
}
#else
#define med_row(row,out,w,y,level) 1u
#endif
static void pixel(const B *p,B *out,B *buf,size_t i,size_t x,size_t y,size_t w,int inv){
    int l=x?buf[i-1]:0, u=y?buf[i-w]:0, d=x&&y?buf[i-w-1]:0;
    int lo=l<u?l:u,hi=l>u?l:u;
    int pred=l+u-(d<lo?lo:d>hi?hi:d);
    if(inv)buf[i]=(B)(pred+undo(p[i]));
    else out[i]=zig(buf[i]-pred);
}
static int rgb(const B *p,B *out,size_t w,size_t h,int inv,int simd){
    size_t n=w*h;
    B *buf=malloc(n*3);
    if(!buf)return 0;
    if(!inv)for(size_t i=0;i<n;i++){
        B g=p[3*i+1];
        buf[i]=g;buf[n+i]=(B)(p[3*i]-g);buf[2*n+i]=(B)(p[3*i+2]-g);
    }
    for(size_t k=0;k<3;k++)for(size_t y=0;y<h;y++){
        size_t idx=k*n+y*w;
        pixel(p,out,buf,idx,0,y,w,inv);
        size_t x=simd&&!inv?med_row(buf+idx,out+idx,w,y,simd):1;
        for(;x<w;++x)pixel(p,out,buf,idx+x,x,y,w,inv);
    }
    if(inv)for(size_t i=0;i<n;i++){
        B g=buf[i];
        out[3*i]=(B)(g+buf[n+i]);out[3*i+1]=g;out[3*i+2]=(B)(g+buf[2*n+i]);
    }
    free(buf);
    return 1;
}
int media_filter(const B *p,B *out,size_t len,unsigned mode,unsigned w,unsigned h,int inv){
    int simd=manual_simd();
    if(mode==1 && !(len&1)){audio(p,out,len/2,inv,simd>=SIMD_AVX2);return 1;}
    if(!w||!h||w>65535||h>65535)return 0;
    size_t plane=(size_t)w*h;
    if(mode==2 && len==3*plane)return rgb(p,out,w,h,inv,simd);
    if(mode!=3 || (w&1) || (h&1))return 0;
    size_t k=plane*3/2;
    if(!len||len%k)return 0;
    memcpy(out,p,k);
    size_t i=simd>=SIMD_AVX2?frames(p,out,len,k,inv):k;
    for(;i<len;i++)out[i]=inv?(B)(out[i-k]+undo(p[i])):zig(p[i]-p[i-k]);
    return 1;
}

// Tek kanallı 8 bit gri veya alfa. Aynı MED tahmincisi, tek düzlem.
int px_gray(const B *p,B *out,unsigned w,unsigned h,int inv){
    if(!w||!h||w>65535||h>65535)return 0;
    const int simd=manual_simd();
    for(size_t y=0;y<h;y++){
        size_t idx=y*w;
        if(inv){
            for(size_t x=0;x<w;x++)pixel(p,out,out,idx+x,x,y,w,1);
        }else{
            // İleri yönde pixel yalnızca okur.
            pixel(p,out,(B*)p,idx,0,y,w,0);
            size_t x=simd?med_row(p+idx,out+idx,w,y,simd):1;
            for(;x<w;x++)pixel(p,out,(B*)p,idx+x,x,y,w,0);
        }
    }
    return 1;
}
