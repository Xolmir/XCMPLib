// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * dort2.c
 *   CMT2 quotient and remainder models, including A16 mode 31.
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

enum { N=65536, CIFT=N/4, ADET=N/2, BAS=1+CIFT, MAX=BAS+4+4*12*ADET,
       ESKI=20, SABIT, DEG, TABLO, TEKIL, HATA_A, KARMA, CIFT_R, BIRLESIK,
       TAM_PENCERE, SINIR, TAM_AKIS, SON=TAM_AKIS };
typedef uint8_t u8;
typedef uint32_t u32;
static u8 giris[N], paket[MAX], geri[N], r_buf[CIFT];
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
        v=v*2u+(((unsigned)paket[bit/8]>>(7-bit%8))&1u);
        ++bit;
    }
    return v;
}
/* 21: 16 değerlik sabit genişlik. 22: blok için en ucuz genişlik.
   23: alt bit çiftine göre son farkın -8..+7 çevresi.
   Bütün farklar ve pencere başlangıçları 4096 modunda hesaplanır. */
static unsigned pencere_sec(int mod, int *genislik_biti)
{
    int say[4096] = {0};
    int en_iyi = -1;
    unsigned secim = 0;
    for (int i = 0; i < CIFT; ++i) {
        unsigned a = kelime(giris, 2*i) >> 4;
        unsigned b = kelime(giris, 2*i+1) >> 4;
        ++say[(b-a) & 4095u];
    }
    /* k=12'de isabet de kaçış da 12 bit tutar. k=0 daima daha iyi. */
    for (int k = (mod == 21 ? 4 : 0); k <= (mod == 21 ? 4 : 11); ++k) {
        int uzunluk = 1 << k;
        int adet = 0;
        for (int j = 0; j < uzunluk; ++j) adet += say[j];
        for (int c = 0; c < 4096; ++c) {
            /* A, işaret ve başlık maliyetleri her aday için aynı. */
            int kazanc = (12-k)*adet;
            if (kazanc > en_iyi) {
                en_iyi = kazanc;
                secim = (unsigned)c;
                *genislik_biti = k;
            }
            adet += say[(c+uzunluk) & 4095] - say[c];
        }
    }
    return secim;
}

static int pencere_yaz(int mod, int *isabet)
{
    unsigned son[256] = {0};
    unsigned c = 0;
    int k = 4;
    *isabet = 0;
    memset(paket+BAS,0,(25*CIFT+23)/8);
    bit = BAS*8;
    if (mod == 21 || mod == 22) {
        c = pencere_sec(mod, &k);
        if (mod == 22) yaz((unsigned)k, 4);
        yaz(c, 12);
    } else if (mod != 23) {
        hata();
        return 0;
    }
    for (int i = 0; i < CIFT; ++i) {
        unsigned a = kelime(giris, 2*i) >> 4;
        unsigned b = kelime(giris, 2*i+1) >> 4;
        unsigned fark = (b-a) & 4095u;
        if (mod == 23) {
            unsigned anahtar = paket[1+i];
            c = (son[anahtar]-8u) & 4095u;
            son[anahtar] = fark;
        }
        unsigned ofset = (fark-c) & 4095u;
        yaz(a, 12);
        if (ofset < (1u << k)) {
            yaz(1u, 1);
            if (k != 0) yaz(ofset, k);
            ++*isabet;
        } else {
            yaz(0u, 1);
            yaz(b, 12);
        }
    }
    return (bit+7)/8;
}

static void pencere_ac(int mod, int boy)
{
    unsigned son[256] = {0};
    unsigned c = 0;
    int k = 4;
    if (boy <= BAS || boy > MAX || mod < 21 || mod > 23) {
        hata();
        return;
    }
    bit = BAS*8;
    if (mod == 22) {
        k = (int)oku(4, boy);
        if (k > 11) {
            hata();
            return;
        }
    }
    if (mod != 23) c = oku(12, boy);
    for (int i = 0; i < CIFT; ++i) {
        unsigned a = oku(12, boy);
        unsigned anahtar = paket[1+i];
        if (mod == 23) c = (son[anahtar]-8u) & 4095u;
        unsigned b;
        if (oku(1, boy)) {
            unsigned ofset = (k == 0 ? 0u : oku(k, boy));
            b = (a+c+ofset) & 4095u;
        } else {
            b = oku(12, boy);
        }
        if (mod == 23) son[anahtar] = (b-a) & 4095u;
        koy(2*i, a);
        koy(2*i+1, b);
    }
    /* Son baytta en fazla yedi sıfır dolgu biti bulunabilir. */
    if ((bit+7)/8 != boy || ((bit & 7) && (paket[boy-1] & ((1u << (8-(bit & 7)))-1u))))
        hata();
}

/* Tekrarsız sıralı çiftler. U!/(U-CIFT)! olasılık için 393205 bit.
   Basamak i, o anda kalan U-i değer arasındaki sıfır tabanlı sıradır.
   Sayının 32 bitlik parçaları bellekte küçükten büyüğe, dosyada ise
   baytlar büyükten küçüğe dizilir. En üstteki üç bit sıfırdır. */
enum { rank_evren = 1 << 24, rank_bayt = 49151,
       rank_parca = (rank_bayt + 3) / 4 };

struct rank_alan {
    u32 sirali[16384];
    u32 basamak[16384];
    u32 sayi[rank_parca];
};

/* Kullanılan değerler sıralı tutulur. Çözmede s[j]-j, j.
   kullanılmış değerden önce kalan boş yerlerin sayısıdır. Bu dizi
   azalmadığından iki yönde de ikili arama kullanılabilir. */
static int rank_ekle(u32 *s, unsigned n, u32 *deger, int coz)
{
    unsigned sol = 0, sag = n;
    while (sol < sag) {
        unsigned j = (sol + sag) / 2u;
        if (coz ? s[j] - j <= *deger : s[j] < *deger)
            sol = j + 1u;
        else
            sag = j;
    }
    if (!coz && sol < n && s[sol] == *deger) return 0;
    if (sol < n)
        memmove(s + sol + 1u, s + sol, (n - sol) * sizeof *s);
    if (coz) *deger += sol;
    s[sol] = *deger;
    if (!coz) *deger -= sol;
    return 1;
}

static int rank_yaz(void)
{
    struct rank_alan *r = calloc(1, sizeof *r);
    if (r == NULL) { hata(); return 0; }
    /* Tekrar halinde büyük tamsayı hesabına ve paket yazımına geçme. */
    for (int i = 0; i < CIFT; ++i) {
        u32 x = ((kelime(giris, 2*i) >> 4) << 12)
              | (kelime(giris, 2*i + 1) >> 4);
        if (!rank_ekle(r->sirali, (unsigned)i, &x, 0)) {
            free(r);
            return 0;
        }
        r->basamak[i] = x;
    }
    unsigned n = 0;
    for (unsigned i = 0; i < (unsigned)CIFT; ++i) {
        /* Yeni sayı = önceki sayı * (U-i) + basamak[i]. */
        uint64_t elde = r->basamak[i];
        const u32 taban = rank_evren - i;
        for (unsigned j = 0; j < n; ++j) {
            elde += (uint64_t)r->sayi[j] * taban;
            r->sayi[j] = (u32)elde;
            elde >>= 32;
        }
        if (elde) r->sayi[n++] = (u32)elde;
    }
    for (unsigned i = 0; i < rank_bayt; ++i)
        paket[BAS + rank_bayt - 1u - i] =
            (u8)(r->sayi[i / 4u] >> (8u * (i % 4u)));
    free(r);
    return BAS + rank_bayt;
}

static void rank_ac(int boy)
{
    if (boy != BAS + rank_bayt || paket[BAS] >= 32u) { hata(); return; }
    struct rank_alan *r = calloc(1, sizeof *r);
    if (r == NULL) { hata(); return; }
    for (unsigned i = 0; i < rank_bayt; ++i)
        r->sayi[i / 4u] |=
            (u32)paket[BAS + rank_bayt - 1u - i] << (8u * (i % 4u));
    unsigned n = rank_parca;
    /* Sondan başa, her adımda ilgili tabana bölerek basamakları geri al. */
    for (int i = CIFT - 1; i >= 0; --i) {
        const u32 taban = rank_evren - (unsigned)i;
        uint64_t kalan = 0;
        while (n && !r->sayi[n - 1u]) --n;
        for (unsigned j = n; j > 0; --j) {
            const uint64_t t = (kalan << 32) | r->sayi[j - 1u];
            r->sayi[j - 1u] = (u32)(t / taban);
            kalan = t % taban;
        }
        r->basamak[i] = (u32)kalan;
    }
    /* Bölüm sıfır değilse kod izin verilen aralığı aşmıştır. */
    while (n && !r->sayi[n - 1u]) --n;
    if (n) { free(r); hata(); return; }
    for (int i = 0; i < CIFT; ++i) {
        u32 x = r->basamak[i];
        (void)rank_ekle(r->sirali, (unsigned)i, &x, 1);
        koy(2*i, x >> 12);
        koy(2*i + 1, x & 4095u);
    }
    free(r);
}

// Her önek için iki sayaç. 12 bitlik bölümün tüm olası önekleri 1..4095.
// Bir bağlam ilk kez görülünce genel tahmini kullanır. Yeni örnek geldikçe
// kendi sıfır/bir oranının ağırlığı artar.
typedef struct { uint16_t say[2]; } Sayac;
typedef struct { Sayac s; u32 dal[2]; } Dugum;
static Sayac genel[2][4096], rtablo[2][16][4096];
static Dugum agac[1+2*12*32768];
static u32 kok[2][65536], ayrinti[2][65536*16], adet;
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


// Aralık kodlayıcı. Beklenen sıfır olasılığı p/65536'dır.
// Kodlayıcı gerçek biti bilir. Açıcı aralıktaki konumdan aynı biti çıkarır.
typedef struct {
    u32 alt, ust, kod;
    int ac, boy, konum;
} Aralik;
static unsigned aktar(Aralik *t, u32 p, unsigned v) {
    if (!p) p=1;
    if (p>=65536u) p=65535;
    u32 ort=t->alt+(u32)(((uint64_t)(t->ust-t->alt)*p)>>16);
    if (t->ac) v=(unsigned)(t->kod>ort);
    if (v) t->alt=ort+1; else t->ust=ort;
    while ((t->alt>>24)==(t->ust>>24)) {
        if (t->konum>=(t->ac?t->boy:MAX)) hata();
        if (t->ac) t->kod=(t->kod<<8)|paket[t->konum++];
        else paket[t->konum++]=(u8)(t->alt>>24);
        t->alt<<=8; t->ust=(t->ust<<8)|255u;
    }
    return v;
}
// 27 ve 28 aynı hesaplamayı paylaşır. 28 ayrıca B tahmininin ne kadar
// güvenilir olduğunu aynı blokta bit bit ölçer. 27 bu katkıyı ayırır.
static Sayac iki_kalan[2][256][4096], uyum[2][4][12][32];

static Sayac *marked[12*32768];
static unsigned marked_n;
static void reset_counters(void){
    while(marked_n)*marked[--marked_n]=(Sayac){0};
}
static void remember(Sayac *p){
    if(!(p->say[0]|p->say[1]))marked[marked_n++]=p;
}
static double yaklasik_log2(double x) {
    union { double d; uint64_t u; } v = { x };
    int e = (int)((v.u >> 52) & 0x7FFu) - 1023;
    v.u = (v.u & ((1ULL << 52) - 1ULL)) | (1023ULL << 52);
    double m = v.d - 1.0;
    return (double)e + m * (1.44269504 - m * (0.72134752 - m * 0.48089835));
}

static void kodla_mod_m(Aralik *t, unsigned val, unsigned m) {
    unsigned lo = 0;
    while (m > 1u) {
        unsigned sol = m >> 1;
        u32 p0 = (u32)(((uint64_t)sol << 16) / m);
        unsigned b = (val >= lo + sol);
        aktar(t, p0, b);
        if (b) { lo += sol; m -= sol; }
        else { m = sol; }
    }
}

static unsigned coz_mod_m(Aralik *t, unsigned m) {
    unsigned lo = 0;
    while (m > 1u) {
        unsigned sol = m >> 1;
        u32 p0 = (u32)(((uint64_t)sol << 16) / m);
        if (aktar(t, p0, 0)) { lo += sol; m -= sol; }
        else { m = sol; }
    }
    return lo;
}

static inline void sayac_artir(Sayac *s, unsigned v) {
    if (++s->say[v] >= 1024u) {
        s->say[0] = (uint16_t)((s->say[0] + 1u) >> 1);
        s->say[1] = (uint16_t)((s->say[1] + 1u) >> 1);
    }
}

// 29: Kombinatoryal isabet bayrağı + (4096 - W) daraltılmış kaçışlı pencere.
static int tam_pencere_isle(int ac, int boy, int *isabet_cikis) {
    if (ac && boy < BAS + 4) hata();
    Aralik t = {0, UINT32_MAX, 0, ac, boy, BAS};
    if (ac) for (int j = 0; j < 4; ++j) t.kod = (t.kod << 8) | paket[t.konum++];
    int k = 0, t_kalan = 0;
    unsigned c = 0;
    if (ac) {
        k = (int)coz_mod_m(&t, 12u);
        c = coz_mod_m(&t, 4096u);
        t_kalan = (int)coz_mod_m(&t, (unsigned)(CIFT + 1));
    } else {
        int say[4096] = {0};
        for (int i = 0; i < CIFT; ++i) {
            unsigned a = kelime(giris, 2 * i) >> 4;
            unsigned b = kelime(giris, 2 * i + 1) >> 4;
            ++say[(b - a) & 4095u];
        }
        double en_iyi_mal = 1e30;
        for (int kk = 0; kk <= 11; ++kk) {
            int uzunluk = 1 << kk;
            int adet_w = 0;
            for (int j = 0; j < uzunluk; ++j) adet_w += say[j];
            int en_t = -1;
            unsigned en_c = 0;
            for (int cc = 0; cc < 4096; ++cc) {
                if (adet_w > en_t) {
                    en_t = adet_w;
                    en_c = (unsigned)cc;
                }
                adet_w += say[(cc + uzunluk) & 4095] - say[cc];
            }
            double h_bayrak = 0.0;
            if (en_t > 0 && en_t < CIFT) {
                h_bayrak = -(double)en_t * yaklasik_log2((double)en_t / (double)CIFT)
                           - (double)(CIFT - en_t) * yaklasik_log2((double)(CIFT - en_t) / (double)CIFT);
            }
            double maliyet = h_bayrak + (double)en_t * (double)kk
                           + (double)(CIFT - en_t) * yaklasik_log2(4096.0 - (double)uzunluk);
            if (maliyet < en_iyi_mal) {
                en_iyi_mal = maliyet;
                k = kk;
                c = en_c;
                t_kalan = en_t;
            }
        }
        if (isabet_cikis) *isabet_cikis = t_kalan;
        kodla_mod_m(&t, (unsigned)k, 12u);
        kodla_mod_m(&t, c, 4096u);
        kodla_mod_m(&t, (unsigned)t_kalan, (unsigned)(CIFT + 1));
    }
    unsigned w = 1u << k;
    unsigned dis = 4096u - w;
    for (int i = 0; i < CIFT; ++i) {
        int kalan_n = CIFT - i;
        unsigned a = ac ? 0u : (kelime(giris, 2 * i) >> 4);
        unsigned b = ac ? 0u : (kelime(giris, 2 * i + 1) >> 4);
        for (int j = 11; j >= 0; --j) {
            unsigned v = ac ? 0u : ((a >> j) & 1u);
            v = aktar(&t, 32768u, v);
            if (ac) a = (a << 1) | v;
        }
        unsigned ofset = ac ? 0u : ((b - a - c) & 4095u);
        unsigned hit = ac ? 0u : (unsigned)(ofset < w);
        if (t_kalan == 0) {
            hit = 0u;
        } else if (t_kalan == kalan_n) {
            hit = 1u;
        } else {
            u32 p0 = (u32)(((uint64_t)(kalan_n - t_kalan) << 16) / (unsigned)kalan_n);
            hit = aktar(&t, p0, hit);
        }
        if (hit) {
            --t_kalan;
            unsigned okunan_ofset = 0;
            for (int j = k - 1; j >= 0; --j) {
                unsigned v = ac ? 0u : ((ofset >> j) & 1u);
                v = aktar(&t, 32768u, v);
                if (ac) okunan_ofset = (okunan_ofset << 1) | v;
            }
            if (ac) b = (a + c + okunan_ofset) & 4095u;
        } else {
            if (ac) {
                unsigned esc = coz_mod_m(&t, dis);
                b = (a + c + w + esc) & 4095u;
            } else {
                kodla_mod_m(&t, ofset - w, dis);
            }
        }
        if (ac) {
            koy(2 * i, a);
            koy(2 * i + 1, b);
        }
    }
    if (ac) {
        if (t_kalan != 0 || t.konum != boy || t.kod != t.alt) hata();
    } else {
        if (t.konum > MAX - 4) hata();
        for (int j = 24; j >= 0; j -= 8) paket[t.konum++] = (u8)(t.alt >> j);
    }
    return t.konum;
}

// 30 ve 31 ortak çekirdeği: 64-bit faz, hem A hem B için adım tahmini,
// 4 durumlu sınır yakınlığı (carry-cliff) ve sıfır-ofset R[c..c+3] sözlüğü.
static Sayac genel4[4][4096], uyum4[2][4][4][12][32], uyum_soz[2][4][2][12][32];
static uint16_t imza_yer[16384], cozulmus_q[32768];

static void kodla_bolumler_gelismis(Aralik *t, const u8 *r_dizi, int ac) {
    memset(genel4, 0, sizeof genel4);
    memset(rtablo, 0, sizeof rtablo);
    reset_roots();

    reset_counters();
    memset(uyum4, 0, sizeof uyum4);
    memset(uyum_soz, 0, sizeof uyum_soz);
    memset(imza_yer, 0, sizeof imza_yer);
    memset(cozulmus_q, 0, sizeof cozulmus_q);
    adet = 0;

    unsigned once = 0, once_qA = 0, once_rA = 0;
    unsigned son_A[256] = {0}, son_B[256] = {0};
    unsigned seri_A[256] = {0}, seri_B[256] = {0};
    u8 goruldu_B[256] = {0};
    unsigned son_tam16 = 0;
    unsigned aktif_fark = 0, soz_seri = 0;

    for (int i = 0; i < ADET; ++i) {
        int c = i >> 1;
        int b_mi = i & 1;
        unsigned anahtar = r_dizi[c];
        unsigned r = b_mi ? (anahtar & 15u) : (anahtar >> 4);

        if (!b_mi && c + 3 < CIFT) {
            u32 sig = ((u32)r_dizi[c] << 24) | ((u32)r_dizi[c + 1] << 16)
                    | ((u32)r_dizi[c + 2] << 8) | (u32)r_dizi[c + 3];
            unsigned h = (unsigned)((sig * 2654435761u) >> 18);
            if (aktif_fark == 0 || soz_seri == 0) {
                unsigned aday = imza_yer[h];
                if (aday > 0) {
                    unsigned jc = aday - 1u;
                    if (jc + 3u < (unsigned)c && memcmp(r_dizi + jc, r_dizi + c, 4) == 0)
                        aktif_fark = (unsigned)c - jc;
                }
            }
            imza_yer[h] = (uint16_t)(c + 1);
        }

        unsigned soz_var = 0, soz_bek = 0;
        if (aktif_fark > 0 && aktif_fark <= (unsigned)c && r_dizi[(unsigned)c - aktif_fark] == anahtar) {
            soz_var = 1;
            soz_bek = cozulmus_q[(unsigned)i - 2u * aktif_fark];
        }

        unsigned beklenen, s_idx;
        if (!b_mi) {
            unsigned anahtar_A = (once_rA << 4) | r;
            beklenen = (once_qA + son_A[anahtar_A]) & 4095u;
            s_idx = seri_A[anahtar_A];
        } else {
            unsigned qA = once >> 4, rA = once & 15u;
            beklenen = goruldu_B[anahtar]
                ? ((qA + son_B[anahtar]) & 4095u)
                : ((((qA << 4) + rA + son_tam16 - r) >> 4) & 4095u);
            s_idx = seri_B[anahtar];
        }

        unsigned q = ac ? 0u : (kelime(giris, i) >> 4), onek = 1u;
        u32 *p1 = i ? &kok[b_mi][once] : NULL;
        u32 *p2 = i ? &ayrinti[b_mi][16 * once + r] : NULL;
        touch(p1,p2);

        for (int j = 11; j >= 0; --j) {
            unsigned v = (q >> j) & 1u;
            Sayac *g = &genel4[i & 3][onek];
            Sayac *s = &rtablo[b_mi][r][onek];
            Sayac *ik = &iki_kalan[b_mi][anahtar][onek];
            Dugum *a = p1 ? dugum(p1) : NULL;
            Dugum *b = p2 ? dugum(p2) : NULL;

            u32 p = tahmin(g, 32768u, 1u);
            p = tahmin(s, p, 8u);
            p = tahmin(ik, p, 24u);
            if (a) p = tahmin(&a->s, p, 8u);
            if (b) p = tahmin(&b->s, p, 12u);

            int nbits = 11 - j;
            unsigned mask = (1u << nbits) - 1u;
            unsigned q_ust = onek & mask;
            unsigned b_ust = beklenen >> (j + 1);
            unsigned yak, yon;
            if (nbits == 0 || q_ust == b_ust) {
                yak = 0u; yon = (beklenen >> j) & 1u;
            } else if (nbits == 1) {
                if ((beklenen >> 10) & 1u) { yak = 1u; yon = 0u; }
                else { yak = 2u; yon = 1u; }
            } else if (((b_ust + 1u) & mask) == q_ust) {
                yak = 1u; yon = 0u;
            } else if (((q_ust + 1u) & mask) == b_ust) {
                yak = 2u; yon = 1u;
            } else {
                yak = 3u; yon = (beklenen >> j) & 1u;
            }
            u32 es = yon ? 65536u - p : p;
            if (es >= 65536u) es = 65535u;
            Sayac *u = &uyum4[b_mi][yak][s_idx][j][es >> 11];
            es = tahmin(u, es, 64u);
            p = yon ? 65536u - es : es;

            Sayac *us = NULL;
            unsigned soz_yon = 0;
            if (soz_var) {
                unsigned soz_ayni = (onek == ((4096u + soz_bek) >> (j + 1)));
                soz_yon = (soz_bek >> j) & 1u;
                u32 es2 = soz_yon ? 65536u - p : p;
                if (es2 >= 65536u) es2 = 65535u;
                us = &uyum_soz[b_mi][soz_seri][soz_ayni][j][es2 >> 11];
                es2 = tahmin(us, es2, 48u);
                p = soz_yon ? 65536u - es2 : es2;
            }

            v = aktar(t, p, v);
            if (us) sayac_artir(us, v ^ soz_yon);
            sayac_artir(u, v ^ yon);
            remember(ik); sayac_artir(ik, v);
            sayac_artir(g, v);
            sayac_artir(s, v);
            if (a) { sayac_artir(&a->s, v); p1 = &a->dal[v]; }
            if (b) { sayac_artir(&b->s, v); p2 = &b->dal[v]; }
            onek = 2u * onek + v;
        }

        q = onek & 4095u;
        cozulmus_q[i] = (uint16_t)q;
        if (!b_mi) {
            unsigned anahtar_A = (once_rA << 4) | r;
            if (q != beklenen) seri_A[anahtar_A] = 0u;
            else if (seri_A[anahtar_A] < 3u) ++seri_A[anahtar_A];
            son_A[anahtar_A] = (q - once_qA) & 4095u;
            once_qA = q;
            once_rA = r;
        } else {
            unsigned qA = once >> 4, rA = once & 15u;
            if (q != beklenen) seri_B[anahtar] = 0u;
            else if (seri_B[anahtar] < 3u) ++seri_B[anahtar];
            son_B[anahtar] = (q - qA) & 4095u;
            goruldu_B[anahtar] = 1u;
            son_tam16 = (((q << 4) | r) - ((qA << 4) | rA)) & 65535u;
        }

        if (soz_var && q == soz_bek) {
            if (soz_seri < 3u) ++soz_seri;
        } else {
            soz_seri = 0u;
            if (b_mi) aktif_fark = 0u;
        }

        once = 16u * q + r;
        if (ac) {
            geri[2 * i] = (u8)(q >> 4);
            geri[2 * i + 1] = (u8)((q << 4) | r);
        }
    }
}

static int sinir_isle(int ac, int boy) {
    if (ac && boy < BAS + 4) hata();
    Aralik t = {0, UINT32_MAX, 0, ac, boy, BAS};
    if (ac) for (int j = 0; j < 4; ++j) t.kod = (t.kod << 8) | paket[t.konum++];
    kodla_bolumler_gelismis(&t, paket + 1, ac);
    if (ac) {
        if (t.konum != boy || t.kod != t.alt) hata();
    } else {
        if (t.konum > MAX - 4) hata();
        for (int j = 24; j >= 0; j -= 8) paket[t.konum++] = (u8)(t.alt >> j);
    }
    return t.konum;
}

static Sayac rg[4][256], r1[256][256], r2[2048][256], ru[8][8][32];

static void kodla_kalan_dizisi(Aralik *t, u8 *rb, int ac) {
    memset(rg, 0, sizeof rg);
    memset(r1, 0, sizeof r1);
    memset(r2, 0, sizeof r2);
    memset(ru, 0, sizeof ru);
    unsigned prev1 = 0, prev2 = 0, r_seri = 0, r_run = 0;
    for (int c = 0; c < CIFT; ++c) {
        unsigned val = ac ? 0u : (unsigned)rb[c], onek = 1u;
        unsigned r_bek = (c >= 1 && r_run >= 1u) ? prev1 : prev2;
        unsigned h2 = ((prev2 * 37u) ^ prev1) & 2047u;
        for (int j = 7; j >= 0; --j) {
            unsigned v = (val >> j) & 1u;
            Sayac *g = &rg[c & 3][onek];
            Sayac *s1 = &r1[prev1][onek];
            Sayac *s2 = &r2[h2][onek];
            u32 p = tahmin(g, 32768u, 1u);
            p = tahmin(s1, p, 8u);
            p = tahmin(s2, p, 16u);
            Sayac *u = NULL;
            unsigned r_yon = 0u;
            if (c >= 1 && onek == ((256u + r_bek) >> (j + 1))) {
                r_yon = (r_bek >> j) & 1u;
                u32 es = r_yon ? 65536u - p : p;
                if (es >= 65536u) es = 65535u;
                u = &ru[r_seri][j][es >> 11];
                es = tahmin(u, es, 48u);
                p = r_yon ? 65536u - es : es;
            }
            v = aktar(t, p, v);
            if (u) sayac_artir(u, v ^ r_yon);
            sayac_artir(g, v);
            sayac_artir(s1, v);
            sayac_artir(s2, v);
            onek = 2u * onek + v;
        }
        val = onek & 255u;
        if (ac) rb[c] = (u8)val;
        if (c >= 1 && val == r_bek) {
            if (r_seri < 7u) ++r_seri;
        } else {
            r_seri = 0u;
        }
        r_run = (c >= 1 && val == prev1) ? (r_run + 1u) : 0u;
        prev2 = prev1;
        prev1 = val;
    }
}

static int tam_akis_isle(int ac, int boy) {
    if (!ac) {
        paket[0] = (u8)TAM_AKIS;
        pack_remainders(giris,r_buf,CIFT);
        Aralik t = {0, UINT32_MAX, 0, 0, 0, 1};
        aktar(&t, 32768u, 1u);
        kodla_kalan_dizisi(&t, r_buf, 0);
        if (t.konum > 1 + CIFT) {
            t = (Aralik){0, UINT32_MAX, 0, 0, 0, 1};
            aktar(&t, 32768u, 0u);
            for (int c = 0; c < CIFT; ++c)
                for (int j = 7; j >= 0; --j)
                    aktar(&t, 32768u, ((unsigned)r_buf[c] >> j) & 1u);
        }
        kodla_bolumler_gelismis(&t, r_buf, 0);
        if (t.konum > MAX - 4) hata();
        for (int j = 24; j >= 0; j -= 8) paket[t.konum++] = (u8)(t.alt >> j);
        return t.konum;
    }
    if (boy < 5) hata();
    Aralik t = {0, UINT32_MAX, 0, 1, boy, 1};
    for (int j = 0; j < 4; ++j) t.kod = (t.kod << 8) | paket[t.konum++];
    unsigned sikisik = aktar(&t, 32768u, 0u);
    if (sikisik) {
        kodla_kalan_dizisi(&t, r_buf, 1);
    } else {
        for (int c = 0; c < CIFT; ++c) {
            unsigned v = 0;
            for (int j = 7; j >= 0; --j) v = (v << 1) | aktar(&t, 32768u, 0u);
            r_buf[c] = (u8)v;
        }
    }
    kodla_bolumler_gelismis(&t, r_buf, 1);
    if (t.konum != boy || t.kod != t.alt) hata();
    return t.konum;
}
static int aritmetik(int ac,int boy) {
    int mod=paket[0];
    if ((mod!=ESKI && mod!=HATA_A && mod!=KARMA && mod!=CIFT_R && mod!=BIRLESIK) || (ac && boy<BAS+4)) hata();
    memset(genel,0,sizeof genel);
    memset(rtablo,0,sizeof rtablo);
    reset_roots();

    if (mod>=CIFT_R) reset_counters();
    if (mod==BIRLESIK) memset(uyum,0,sizeof uyum);
    unsigned seri[256]={0};
    adet=0;
    Aralik t={0,UINT32_MAX,0,ac,boy,BAS};
    if (ac) for (int j=0;j<4;++j) t.kod=(t.kod<<8)|paket[t.konum++];
    unsigned once=0, son[256]={0};
    for (int i=0;i<ADET;++i) {
        unsigned q=ac ? 0 : kelime(giris,i)>>4, r=(unsigned)kalan(i), onek=1;
        unsigned anahtar=paket[1+i/2];
        // B yerine, son farkla yapılan tahminin hatasını kodla.
        // İşaretli hata 0, -1, +1, -2, +2 ... sırasıyla 0..4095'e gider.
        int hata_mi=((mod==HATA_A || mod==KARMA) && (i&1));
        unsigned beklenen=((once>>4)+son[anahtar])&4095u;
        if (!ac && hata_mi) q=fark(beklenen,q);
        int duz=(mod==HATA_A && !hata_mi);
        u32 *p1=i ? &kok[hata_mi][once] : NULL;
        u32 *p2=i ? &ayrinti[hata_mi][16*once+r] : NULL;
        touch(p1,p2);
        for (int j=11;j>=0;--j) {
            unsigned v=(q>>j)&1u;
            if (duz) { // A için sabit 1/2 olasılık.
                v=aktar(&t,32768,v);
            } else {
                Sayac *g=&genel[hata_mi][onek], *s=&rtablo[hata_mi][r][onek];
                Dugum *a=p1 ? dugum(p1) : NULL, *b=p2 ? dugum(p2) : NULL;
                u32 p=tahmin(g,32768,1);
                p=tahmin(s,p,8);
                Sayac *ik=NULL;
                if (mod>=CIFT_R) {
                    ik=&iki_kalan[i&1][anahtar][onek];
                    p=tahmin(ik,p,32);
                }
                if (a) p=tahmin(&a->s,p,4);
                if (b) p=tahmin(&b->s,p,4);
                Sayac *u=NULL;
                unsigned yon=(beklenen>>j)&1u;
                if (mod==BIRLESIK && (i&1)) {
                    // Tahminle aynı önek mi? Bu anahtarda son kaç fark tuttu?
                    unsigned ayni=(onek==((4096u+beklenen)>>(j+1)));
                    u32 es=yon ? 65536u-p : p;
                    if (es>=65536u) es=65535u;
                    u=&uyum[ayni][seri[anahtar]][j][es>>11];
                    es=tahmin(u,es,64);
                    p=yon ? 65536u-es : es;
                }
                v=aktar(&t,p,v);
                if (u) ++u->say[v^yon];
                if (ik) {remember(ik); ++ik->say[v];}
                ++g->say[v]; ++s->say[v];
                if (a) { ++a->s.say[v]; p1=&a->dal[v]; }
                if (b) { ++b->s.say[v]; p2=&b->dal[v]; }
            }
            onek=2*onek+v;
        }
        q=onek&4095u;
        if (hata_mi) {
            q=(beklenen+((q>>1)^(0u-(q&1u))))&4095u;
            son[anahtar]=(q-(once>>4))&4095u;
        }
        if (mod==BIRLESIK && (i&1)) {
            if (q!=beklenen) seri[anahtar]=0;
            else if (seri[anahtar]<3) ++seri[anahtar];
            son[anahtar]=(q-(once>>4))&4095u;
        }
        once=16*q+r;
        if (ac) koy(i,q);
    }
    if (ac) {
        if (t.konum!=boy || t.kod!=t.alt) hata();
    } else {
        if (t.konum>MAX-4) hata();
        for (int j=24;j>=0;j-=8) paket[t.konum++]=(u8)(t.alt>>j);
    }
    return t.konum;
}

static void ac_paket(int n) {
    if (n<1 || n>MAX || (paket[0] && paket[0]!=TAM_AKIS && n<BAS) || (paket[0]==TAM_AKIS && n<5)) hata();
    memset(geri,0,sizeof geri);
    int mod=paket[0];
    if (!mod) {
        if (n!=N+1) hata();
        memcpy(geri,paket+1,N);
    } else if (mod>=SABIT && mod<=TABLO) pencere_ac(mod,n);
    else if (mod==TEKIL) rank_ac(n);
    else if (mod==TAM_PENCERE) tam_pencere_isle(1,n,NULL);
    else if (mod==SINIR) sinir_isle(1,n);
    else if (mod==TAM_AKIS) tam_akis_isle(1,n);
    else aritmetik(1,n);
}


// Sekiz bitlik iç kip etiketini dışarıda taşıyoruz. 24 yalnız tam bloklar içindir.
int d_write(const u8 *src,int size,int m,u8 *dst){
    if (setjmp(failure)) return 0;
    active=(size+3)&~3;
    if(m==TEKIL && size!=65536)return 0;
    memcpy(giris,src,size);memset(giris+size,0,active-size);
    int n=0,h=0;
    if(m==TAM_AKIS)n=tam_akis_isle(0,0);
    else{
        baslat(m);
        if(m>=SABIT && m<=TABLO)n=pencere_yaz(m,&h);
        else if(m==TEKIL)n=rank_yaz();
        else if(m==TAM_PENCERE)n=tam_pencere_isle(0,0,NULL);
        else if(m==SINIR)n=sinir_isle(0,0);
        else n=aritmetik(0,0);
    }
    if(n<=1 || n-1>65536)return 0;
    memcpy(dst,paket+1,n-1);return n-1;
}
int d_read(const u8 *src,int n,int m,u8 *dst,int size){
    if (setjmp(failure)) return 0;
    active=(size+3)&~3;
    if(m<20 || m>31 || (m==24 && size!=65536) || n<1 || n>65536)return 0;
    paket[0]=(u8)m;memcpy(paket+1,src,n);
    ac_paket(n+1);
    for(int i=size;i<active;i++)if(geri[i])return 0;
    memcpy(dst,geri,size);return 1;
}
