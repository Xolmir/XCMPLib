// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * cift.c
 *   Encode paired quotients using differences and adaptive bit models.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "manual.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

enum { N=65536, CIFT=N/4, ADET=N/2, BAS=1+CIFT, MAX=N*2,
       GENEL=16, KALAN, IKILI, ONCEKI, BIRLIKTE, TEST=7 };
typedef uint8_t u8;
typedef uint32_t u32;
static u8 giris[N], paket[MAX], geri[N];

#include <setjmp.h>
static jmp_buf failure;
static void hata(void) {
    longjmp(failure, 1);
}

// Bellek en büyük yaprak için bir kez ayrılır. Döngü sınırları çalışma anında değişir.
static int active;
#define N active
#define BAS (1+active/4)
#define CIFT (active/4)
#define ADET (active/2)
static unsigned kelime(const u8 *d,int i) {
    return 256u*d[2*i]+d[2*i+1];
}
static int kalan(int i) {
    int r=paket[1+i/2];
    return i%2 ? r&15 : r>>4;
}
static void koy(int i,unsigned q) {
    geri[2*i]=(u8)(q>>4);
    geri[2*i+1]=(u8)((q<<4)|(unsigned)kalan(i));
}
static void baslat(int mod) {
    paket[0]=(u8)mod;
    pack_remainders(giris,paket+1,CIFT);
}

// Fark karşılaştırması. A tam 12 bit. B, küçükse fark, büyükse tam değer.
// Farkların sırası 0, -1, +1, -2, +2, ... şeklindedir.
static unsigned fark(unsigned a,unsigned b) {
    unsigned d=(b-a)&4095u;
    return d<2048u ? 2*d : 2*(4096u-d)-1;
}
static int bit;
static void yaz(unsigned v,int k) {
    if (bit+k>MAX*8) hata();
    while (k-- > 0) {
        paket[bit/8]|=(u8)(((v>>k)&1u)<<(7-bit%8));
        ++bit;
    }
}
static unsigned oku(int k,int boy) {
    if (bit+k>boy*8) hata();
    unsigned v=0;
    while (k-- > 0) {
        v=v*2u+((paket[bit/8]>>(7-bit%8))&1u);
        ++bit;
    }
    return v;
}
static int fark_yaz(void) {
    int maliyet[12]={0};
    for (int i=0;i<ADET;i+=2) {
        unsigned d=fark(kelime(giris,i)>>4,kelime(giris,i+1)>>4);
        for (int j=0;j<12;++j) maliyet[j]+=13+(d<(1u<<j) ? j : 12);
    }
    int k=0;
    for (int j=1;j<12;++j) if (maliyet[j]<maliyet[k]) k=j;
    baslat(k+1);
    memset(paket+BAS,0,MAX-BAS);
    bit=BAS*8;
    for (int i=0;i<ADET;i+=2) {
        unsigned a=kelime(giris,i)>>4, b=kelime(giris,i+1)>>4, d=fark(a,b);
        yaz(a,12);
        if (d<(1u<<k)) { yaz(0,1); yaz(d,k); }
        else { yaz(1,1); yaz(b,12); }
    }
    if (bit!=BAS*8+maliyet[k]) hata();
    return (bit+7)/8;
}
static void fark_ac(int boy) {
    int k=paket[0]-1;
    bit=BAS*8;
    for (int i=0;i<ADET;i+=2) {
        unsigned a=oku(12,boy), b;
        if (oku(1,boy)) b=oku(12,boy);
        else {
            unsigned d=oku(k,boy);
            b=(a+((d>>1)^(0u-(d&1u))))&4095u;
        }
        koy(i,a); koy(i+1,b);
    }
    if ((bit+7)/8!=boy) hata();
}

// Her önek için iki sayaç. 12 bitlik bölümün tüm olası önekleri 1..4095.
// Bir bağlam ilk kez görülünce genel tahmini kullanır. Yeni örnek geldikçe
// kendi sıfır/bir oranının ağırlığı artar.
typedef struct { uint16_t say[2]; } Sayac;
typedef struct { Sayac s; u32 dal[2]; } Dugum;
static Sayac genel[4096], rtablo[16][4096];
static Dugum agac[1+2*12*32768];
static u32 kok[65536], ayrinti[65536*16], adet;
// Yalnızca dokunulan kökleri temizle. Diziler her yaprakta yeniden başlar.
static u32 *used[65536];
static unsigned used_n;
static void reset_roots(void){
    while(used_n)*used[--used_n]=0;
}
static void touch(u32 *a,u32 *b){
    if(a)used[used_n++]=a;
    if(b)used[used_n++]=b;
}
static Dugum *dugum(u32 *id) {
    if (!*id) {
        if (++adet>=sizeof agac/sizeof *agac) hata();
        *id=adet;
        agac[adet]=(Dugum){0};
    }
    return &agac[*id];
}
static u32 tahmin(const Sayac *s,u32 p,u32 agirlik) {
    // p, sıfır olasılığının 65536 ile çarpılmış tam sayı karşılığıdır.
    return ((u32)s->say[0]*65536u+agirlik*p) /
           ((u32)s->say[0]+s->say[1]+agirlik);
}

// Tek bir aritmetik akış. Açıcı girdiye bakmadan aynı sayaçları kurar.
static int aritmetik(int ac,int boy) {
    int mod=paket[0], konum=BAS;
    if (mod<GENEL || mod>BIRLIKTE || (ac && boy<BAS+4)) hata();
    memset(genel,0,sizeof genel);
    if (mod==KALAN || mod==BIRLIKTE) memset(rtablo,0,sizeof rtablo);
    reset_roots();

    adet=0;
    u32 alt=0, ust=UINT32_MAX, kod=0, once=0;
    if (ac) for (int j=0;j<4;++j) kod=(kod<<8)|paket[konum++];
    for (int i=0;i<ADET;++i) {
        unsigned q=ac ? 0 : kelime(giris,i)>>4, r=(unsigned)kalan(i), onek=1;
        // İkili modunda yalnız B, A'nın bölümünü bilir. Önceki modunda
        // hem A hem B, bir önceki tam kelimeyi kullanır.
        u32 *p1=NULL, *p2=NULL;
        if (mod==IKILI && i%2) p1=&kok[once>>4];
        if (i && mod>=ONCEKI) p1=&kok[once];
        if (i && mod==BIRLIKTE) p2=&ayrinti[16*once+r];
        touch(p1,p2);
        for (int j=11;j>=0;--j) {
            Sayac *g=&genel[onek];
            Sayac *s=(mod==KALAN || mod==BIRLIKTE) ? &rtablo[r][onek] : NULL;
            Dugum *a=p1 ? dugum(p1) : NULL, *b=p2 ? dugum(p2) : NULL;
            u32 p=tahmin(g,32768,1);
            if (s) p=tahmin(s,p,8);
            if (a) p=tahmin(&a->s,p,4);
            if (b) p=tahmin(&b->s,p,4);
            if (!p) p=1;
            if (p>=65536u) p=65535;
            u32 ort=alt+(u32)(((uint64_t)(ust-alt)*p)>>16);
            unsigned v=ac ? (unsigned)(kod>ort) : ((q>>j)&1u);
            if (v) alt=ort+1; else ust=ort;
            while ((alt>>24)==(ust>>24)) {
                if (konum>=(ac?boy:MAX)) hata();
                if (ac) kod=(kod<<8)|paket[konum++];
                else paket[konum++]=(u8)(alt>>24);
                alt<<=8; ust=(ust<<8)|255u;
            }
            ++g->say[v];
            if (s) ++s->say[v];
            if (a) { ++a->s.say[v]; p1=&a->dal[v]; }
            if (b) { ++b->s.say[v]; p2=&b->dal[v]; }
            onek=2*onek+v;
        }
        q=onek&4095u;
        once=16*q+r;
        if (ac) koy(i,q);
    }
    if (ac) {
        if (konum!=boy || kod!=alt) hata();
    } else {
        if (konum>MAX-4) hata();
        for (int j=24;j>=0;j-=8) paket[konum++]=(u8)(alt>>j);
    }
    return konum;
}

static void ac_paket(int n) {
    // Deneme sırasında ham bloktan büyük adayları da geri açıp kontrol et.
    // Dışarıdan okunan paketler için N+1 sınırı main içinde uygulanır.
    if (n<1 || n>MAX || (paket[0] && n<BAS)) hata();
    memset(geri,0,sizeof geri);
    if (!paket[0]) {
        if (n!=N+1) hata();
        memcpy(geri,paket+1,N);
    } else if (paket[0]<=12) fark_ac(n);
    else aritmetik(1,n);
}

int pair_write(const u8 *src,int size,u8 *dst){
    if (setjmp(failure)) return 0;
    active=(size+3)&~3;
    memcpy(giris,src,size);memset(giris+size,0,active-size);
    int best=size;
    for(int mod=GENEL-1;mod<=BIRLIKTE;mod++){
        int n;
        if(mod==GENEL-1)n=fark_yaz();
        else {baslat(mod);n=aritmetik(0,0);}
        if(n<best){best=n;memcpy(dst,paket,n);}
    }
    return best<size ? best:0;
}
int pair_read(const u8 *src,int n,u8 *dst,int size){
    if (setjmp(failure)) return 0;
    active=(size+3)&~3;
    if(n<1||n>size||!src[0]||src[0]>20||(src[0]>12 && src[0]<16))return 0;
    memcpy(paket,src,n);ac_paket(n);
    for(int i=size;i<active;i++)if(geri[i])return 0;
    memcpy(dst,geri,size);return 1;
}
