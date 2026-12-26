// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * tablo_turlar.c
 *   Apply and reverse successive rounds of table mask coding.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

enum { BLOK = 65536, MAX_TUR = 100, SINIR = 80000 };
typedef uint8_t u8;
static u8 veri[SINIR], paket[SINIR], geri[SINIR];
static const unsigned maske[16] = {
    0, 48, 24, 12, 6, 3, 56, 28, 14, 7, 60, 30, 15, 62, 31, 63
};
static unsigned konum;

static void yaz(unsigned bit) {
    paket[konum/8] |= (u8)((bit & 1u) << (7-konum%8));
    ++konum;
}

static unsigned oku(void) {
    unsigned bit = (paket[konum/8] >> (7-konum%8)) & 1u;
    ++konum;
    return bit;
}

static unsigned kelime(unsigned i) {
    return ((unsigned)veri[2*i] << 8) | veri[2*i+1];
}

// 0 = ham. Her aday için k tablo bitinin kaç kez tekrarlanacağını say.
static unsigned sec(unsigned adet, unsigned kaydir) {
    unsigned en = 0, en_az = 6 * adet;
    for (unsigned m = 1; m < 16; ++m) {
        unsigned k = 0, ayni = 0;
        for (unsigned x = maske[m]; x; x >>= 1) k += x & 1u;
        for (unsigned i = 1; i < adet; ++i) {
            unsigned fark = (kelime(i) ^ kelime(i-1)) >> kaydir;
            if ((fark & maske[m]) == 0) ++ayni;
        }
        unsigned bit = 6 + 7*(adet-1) - k*ayni;
        if (bit < en_az) { en = m; en_az = bit; }
    }
    return en;
}

static unsigned kodla(unsigned n, unsigned tur) {
    unsigned h = tur == 1 ? 1u : 4u;
    if (n < 2 || h + (18*(n/2)+7)/8 + n%2 > SINIR) return 0;
    unsigned a = sec(n/2, 10), b = sec(n/2, 4);
    unsigned tablo[2] = {maske[a] << 10, maske[b] << 4};
    memset(paket, 0, sizeof paket);
    paket[0] = (u8)((a << 4) | b);
    if (h == 4) {
        paket[1] = (u8)n;
        paket[2] = (u8)(n >> 8);
        paket[3] = (u8)(n >> 16);
    }
    konum = 8*h;
    unsigned onceki = 0;
    for (unsigned i = 0; i < n/2; ++i) {
        unsigned x = kelime(i), atla = 0;
        for (int j = 0; j < 2; ++j) {
            if (i == 0 || !tablo[j]) continue;
            unsigned degisti = ((x ^ onceki) & tablo[j]) != 0;
            yaz(degisti);
            if (!degisti) atla |= tablo[j];
        }
        for (int bit = 15; bit >= 0; --bit)
            if (!(atla & (1u << bit))) yaz(x >> bit);
        onceki = x;
    }
    unsigned boy = (konum+7)/8;
    if (n%2) paket[boy++] = veri[n-1];
    return boy;
}

static unsigned original_size;
static unsigned ac(unsigned boy, unsigned tur) {
    unsigned h = tur == 1 ? 1u : 4u;
    if (boy <= h || boy > SINIR) return 0;
    unsigned n = h == 1 ? original_size :
        (unsigned)paket[1] | ((unsigned)paket[2] << 8) | ((unsigned)paket[3] << 16);
    if (n < 2 || n > SINIR) return 0;
    unsigned son = 8*(boy-n%2);
    unsigned tablo[2] = {maske[paket[0] >> 4] << 10, maske[paket[0] & 15] << 4};
    konum = 8*h;
    unsigned onceki = 0;
    for (unsigned i = 0; i < n/2; ++i) {
        unsigned kopyala = 0;
        for (int j = 0; j < 2; ++j) {
            if (!i || !tablo[j]) continue;
            if (konum >= son) return 0;
            if (!oku()) kopyala |= tablo[j];
        }
        unsigned x = onceki & kopyala;
        for (int bit = 15; bit >= 0; --bit) {
            if (kopyala & (1u << bit)) continue;
            if (konum >= son) return 0;
            x |= oku() << bit;
        }
        geri[2*i] = (u8)(x >> 8);
        geri[2*i+1] = (u8)x;
        onceki = x;
    }
    if (son-konum >= 8) return 0;
    while (konum < son) if (oku()) return 0;
    if (n%2) geri[n-1] = paket[boy-1];
    return n;
}

// Son paketten geriye giderken dışarıdan ara boyut veya maske almaz.

int mask_write(const u8 *src,int size,u8 *dst){
    if(size<2)return 0;
    memcpy(veri,src,size);
    unsigned cur=size,best=size;
    for(unsigned t=1;t<=MAX_TUR;t++){
        unsigned len=kodla(cur,t);
        if(!len||len>=cur)break;
        if(len+1<best){best=len+1;dst[0]=t;memcpy(dst+1,paket,len);}
        memcpy(veri,paket,len);cur=len;
    }
    return best<(unsigned)size?(int)best:0;
}
int mask_read(const u8 *src,int n,u8 *dst,int size){
    if(n<2 || n>size || !src[0] || src[0]>MAX_TUR)return 0;
    unsigned t=src[0]; original_size=size;
    unsigned len=n-1;memcpy(paket,src+1,len);
    while(t){
        len=ac(len,t--);
        if(!len||len>(unsigned)size)return 0;
        memcpy(paket,geri,len);
    }
    if(len!=(unsigned)size)return 0;
    memcpy(dst,geri,size);return 1;
}
