// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * iki_alan.c
 *   Two-field block coding with fixed widths, runs and ternary packing.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;

enum {
    MOD_HAM = 0,
    MOD_3BIT = 1,
    MOD_4BIT = 2,
    MOD_KOSU = 3,
    MOD_KOSU_BOLGE = 4,
    MOD_TERNARY_48 = 5,
    MOD_TERNARY_24 = 6,
    MOD_SAYISI = 7
};



static void yaz_u64_be(u8 *p, u64 v) {
    for (int i = 7; i >= 0; --i) p[7 - i] = (u8)(v >> (i * 8));
}

static u64 oku_u64_be(const u8 *p) {
    u64 v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | (u64)p[i];
    return v;
}

/* ==================== Boşluksuz Bit Akışı ==================== */

typedef struct {
    u8 *buf;
    size_t pos;
    size_t kap_bayt;
} BitYaz;

static int bw_init(BitYaz *w, size_t ilk_bayt) {
    w->kap_bayt = ilk_bayt > 64u ? ilk_bayt : 64u;
    w->buf = calloc(1, w->kap_bayt);
    w->pos = 0;
    return w->buf != NULL;
}

static int bw_buyut(BitYaz *w, size_t gerek_bayt) {
    if (gerek_bayt <= w->kap_bayt) return 1;
    size_t yeni = w->kap_bayt;
    while (yeni < gerek_bayt) yeni *= 2u;
    u8 *p = realloc(w->buf, yeni);
    if (!p) return 0;
    memset(p + w->kap_bayt, 0, yeni - w->kap_bayt);
    w->buf = p;
    w->kap_bayt = yeni;
    return 1;
}

static int bit_yaz(BitYaz *w, u32 val, int n) {
    size_t son_bayt = (w->pos + (size_t)n + 7u) / 8u;
    if (!bw_buyut(w, son_bayt)) return 0;
    for (int i = n - 1; i >= 0; --i) {
        if ((val >> i) & 1u)
            w->buf[w->pos >> 3] |= (u8)(1u << (7u - (w->pos & 7u)));
        ++w->pos;
    }
    return 1;
}

static int gamma_yaz(BitYaz *w, u32 v) {
    /* v >= 1 için Elias-Gamma kodu: k adet '0' + (k+1) bitlik v */
    if (v == 0u) return 0;
    int k = 0;
    for (u32 t = v; t > 1u; t >>= 1) ++k;
    if (k > 0 && !bit_yaz(w, 0u, k)) return 0;
    return bit_yaz(w, v, k + 1);
}

typedef struct {
    const u8 *buf;
    size_t pos;
    size_t toplam_bit;
} BitOku;

static int bit_oku(BitOku *r, int n, u32 *out) {
    if (r->pos + (size_t)n > r->toplam_bit) return 0;
    u32 v = 0;
    for (int i = 0; i < n; ++i) {
        v = (v << 1) | (((u32)r->buf[r->pos >> 3] >> (7u - (r->pos & 7u))) & 1u);
        ++r->pos;
    }
    *out = v;
    return 1;
}

static int gamma_oku(BitOku *r, u32 *out) {
    int k = 0;
    for (;;) {
        u32 b;
        if (!bit_oku(r, 1, &b)) return 0;
        if (b) break;
        if (++k > 30) return 0;
    }
    u32 rest = 0;
    if (k > 0 && !bit_oku(r, k, &rest)) return 0;
    *out = (1u << k) | rest;
    return 1;
}

static int bit_son_kontrol(BitOku *r, size_t beklenen_bayt) {
    if ((r->pos + 7u) / 8u != beklenen_bayt) return 0;
    int dolgu = (int)((8u - (r->pos & 7u)) & 7u);
    if (dolgu > 0) {
        u32 z = 0;
        if (!bit_oku(r, dolgu, &z) || z != 0u) return 0;
    }
    return 1;
}

/* ==================== 32-Bit <-> 26-Bit Blok Kodlayıcı ==================== */

static void blok_ayir(const u8 *p, u32 *mod16, u32 *rem6, u32 *regA, u32 *offA, u32 *regB, u32 *offB) {
    u32 wA = ((u32)p[0] << 8) | p[1];
    u32 wB = ((u32)p[2] << 8) | p[3];
    *mod16 = ((wA & 15u) << 4) | (wB & 15u);
    u32 qA = wA >> 4;
    u32 qB = wB >> 4;
    *rem6 = ((qA & 7u) << 3) | (qB & 7u);
    u32 vA = qA >> 3;
    u32 vB = qB >> 3;
    *regA = vA >> 6;
    *offA = vA & 63u;
    *regB = vB >> 6;
    *offB = vB & 63u;
}

static int veri_yaz_26(BitYaz *v, u32 mod16, u32 rem6, u32 offA, u32 offB) {
    /* 8 bit mod16 + 6 bit sol 333 + 6 bit orta 333 + 6 bit sağ 333 = 26 bit */
    return bit_yaz(v, mod16, 8) && bit_yaz(v, rem6, 6)
        && bit_yaz(v, offA, 6) && bit_yaz(v, offB, 6);
}

static int veri_yaz_32(BitYaz *v, const u8 *p) {
    u32 w = ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
    return bit_yaz(v, w, 32);
}

static int veri_oku_26(BitOku *v, u32 regA, u32 regB, u8 *out) {
    u32 mod16, rem6, offA, offB;
    if (!bit_oku(v, 8, &mod16) || !bit_oku(v, 6, &rem6)
        || !bit_oku(v, 6, &offA) || !bit_oku(v, 6, &offB))
        return 0;
    u32 vA = (regA << 6) | offA;
    u32 vB = (regB << 6) | offB;
    u32 qA = (vA << 3) | (rem6 >> 3);
    u32 qB = (vB << 3) | (rem6 & 7u);
    u32 wA = (qA << 4) | (mod16 >> 4);
    u32 wB = (qB << 4) | (mod16 & 15u);
    out[0] = (u8)(wA >> 8);
    out[1] = (u8)(wA & 255u);
    out[2] = (u8)(wB >> 8);
    out[3] = (u8)(wB & 255u);
    return 1;
}

static int veri_oku_32(BitOku *v, u8 *out) {
    u32 w;
    if (!bit_oku(v, 32, &w)) return 0;
    out[0] = (u8)(w >> 24);
    out[1] = (u8)(w >> 16);
    out[2] = (u8)(w >> 8);
    out[3] = (u8)(w & 255u);
    return 1;
}

/* ==================== Paketleme (Mod 0..6) ==================== */

static int hedef_kur(const u8 maske[8], int hedef_adet, u8 hedef[8][6], int ters_idx[8][8]) {
    for (int k = 0; k < 8; ++k) {
        int cnt = 0;
        for (int j = 0; j < 8; ++j) {
            ters_idx[k][j] = -1;
            if ((maske[k] >> j) & 1u) {
                if (cnt >= hedef_adet) return 0;
                hedef[k][cnt] = (u8)j;
                ters_idx[k][j] = cnt;
                ++cnt;
            }
        }
        if (cnt != hedef_adet) return 0;
    }
    return 1;
}

static int bit_kopyala(BitYaz *dst, const BitYaz *src) {
    for (size_t i = 0; i < src->pos; ++i) {
        u32 b = ((u32)src->buf[i >> 3] >> (7u - (i & 7u))) & 1u;
        if (!bit_yaz(dst, b, 1)) return 0;
    }
    return 1;
}

typedef struct {
    u8 *paket;
    size_t toplam_boy;
    size_t veri_bayt;
    size_t tablo_bayt;
    size_t sikisan_blok;
    size_t toplam_blok;
} Sonuc;

static int paket_olustur(const u8 *in, size_t n, int mod, Sonuc *s) {
    memset(s, 0, sizeof *s);
    size_t blok_sayisi = n / 4u;
    size_t artik = n % 4u;
    s->toplam_blok = blok_sayisi;

    if (mod == MOD_HAM || blok_sayisi == 0u) {
        size_t top = 21u + n;
        u8 *p = malloc(top);
        if (!p) return 0;
        memcpy(p, "IA01", 4);
        p[4] = (u8)MOD_HAM;
        yaz_u64_be(p + 5, (u64)n);
        yaz_u64_be(p + 13, (u64)top);
        if (n) memcpy(p + 21, in, n);
        s->paket = p;
        s->toplam_boy = top;
        s->veri_bayt = n;
        s->tablo_bayt = 0;
        return 1;
    }

    /* Mod 2 için her bölge k'nın en sık 2. komşusunu (es[k] != k) bul */
    u8 es[8] = {7, 6, 5, 4, 3, 2, 1, 0};
    /* Mod 5 & 6 için her bölge k'da en sık hedef_adet (6 veya 3) hedefi tutan maske */
    int ternary_mi = (mod == MOD_TERNARY_48 || mod == MOD_TERNARY_24);
    int hedef_adet = (mod == MOD_TERNARY_24) ? 3 : 6;
    int ikili_bit = (mod == MOD_TERNARY_24) ? 3 : 4;
    u32 ikili_mask = (1u << ikili_bit) - 1u;
    u8 maske48[8] = {0};
    u8 hedef48[8][6];
    int ters48[8][8];
    if (mod == MOD_4BIT || ternary_mi) {
        size_t say[8][8] = {{0}};
        for (size_t i = 0; i < blok_sayisi; ++i) {
            u32 m16, r6, rA, oA, rB, oB;
            blok_ayir(in + 4u * i, &m16, &r6, &rA, &oA, &rB, &oB);
            ++say[rA][rB];
        }
        if (mod == MOD_4BIT) {
            for (u32 k = 0; k < 8u; ++k) {
                size_t en = 0;
                u32 sec = 7u - k;
                for (u32 j = 0; j < 8u; ++j) {
                    if (j == k) continue;
                    if (say[k][j] > en) {
                        en = say[k][j];
                        sec = j;
                    }
                }
                es[k] = (u8)sec;
            }
        } else {
            for (u32 k = 0; k < 8u; ++k) {
                u8 secildi = 0;
                for (int s_i = 0; s_i < hedef_adet; ++s_i) {
                    int en_j = -1;
                    for (int j = 0; j < 8; ++j) {
                        if ((secildi >> j) & 1u) continue;
                        if (en_j < 0 || say[k][j] > say[k][en_j]) en_j = j;
                    }
                    secildi |= (u8)(1u << en_j);
                }
                maske48[k] = secildi;
            }
            if (!hedef_kur(maske48, hedef_adet, hedef48, ters48)) return 0;
        }
    }

    BitYaz veri, tablo;
    if (!bw_init(&veri, n + 16u)) return 0;
    if (!bw_init(&tablo, blok_sayisi + 16u)) { free(veri.buf); return 0; }

    /* Mod 3 & 4 için geçici durum dizisi (0 = ham, 1..8 = bölge 0..7) */
    u8 *durum = NULL;
    /* Mod 5 & 6 için geçici diziler */
    u8 *uydu = NULL, *dort_dizi = NULL, *trit_dizi = NULL;
    size_t m_sik = 0;
    if (mod == MOD_KOSU || mod == MOD_KOSU_BOLGE) {
        durum = malloc(blok_sayisi);
        if (!durum) { free(veri.buf); free(tablo.buf); return 0; }
    } else if (ternary_mi) {
        uydu = malloc(blok_sayisi);
        dort_dizi = malloc(blok_sayisi);
        trit_dizi = malloc(blok_sayisi);
        if (!uydu || !dort_dizi || !trit_dizi) {
            free(uydu); free(dort_dizi); free(trit_dizi);
            free(veri.buf); free(tablo.buf);
            return 0;
        }
    }

    if (mod == MOD_4BIT) {
        for (int k = 0; k < 8; ++k) {
            if (!bit_yaz(&tablo, es[k], 3)) goto hata_cikis;
        }
    } else if (ternary_mi) {
        for (int k = 0; k < 8; ++k) {
            if (!bit_yaz(&tablo, maske48[k], 8)) goto hata_cikis;
        }
    }

    for (size_t i = 0; i < blok_sayisi; ++i) {
        u32 mod16, rem6, regA, offA, regB, offB;
        blok_ayir(in + 4u * i, &mod16, &rem6, &regA, &offA, &regB, &offB);

        if (mod == MOD_3BIT) {
            if (regA == regB) {
                ++s->sikisan_blok;
                if (!veri_yaz_26(&veri, mod16, rem6, offA, offB)) goto hata_cikis;
                if (!bit_yaz(&tablo, 1u, 1) || !bit_yaz(&tablo, regA, 3)) goto hata_cikis;
            } else {
                if (!veri_yaz_32(&veri, in + 4u * i)) goto hata_cikis;
                if (!bit_yaz(&tablo, 0u, 1)) goto hata_cikis;
            }
        } else if (mod == MOD_4BIT) {
            if (regA == regB || regB == es[regA]) {
                ++s->sikisan_blok;
                u32 sub = (regB == regA) ? 0u : 1u;
                if (!veri_yaz_26(&veri, mod16, rem6, offA, offB)) goto hata_cikis;
                if (!bit_yaz(&tablo, 1u, 1) || !bit_yaz(&tablo, regA, 3) || !bit_yaz(&tablo, sub, 1))
                    goto hata_cikis;
            } else {
                if (!veri_yaz_32(&veri, in + 4u * i)) goto hata_cikis;
                if (!bit_yaz(&tablo, 0u, 1)) goto hata_cikis;
            }
        } else if (ternary_mi) {
            int idx = ters48[regA][regB];
            if (idx >= 0) {
                uydu[i] = 1u;
                u32 kod = regA * (u32)hedef_adet + (u32)idx;
                dort_dizi[m_sik] = (u8)(kod & ikili_mask);
                trit_dizi[m_sik] = (u8)(kod >> ikili_bit);
                ++m_sik;
                ++s->sikisan_blok;
                if (!veri_yaz_26(&veri, mod16, rem6, offA, offB)) goto hata_cikis;
            } else {
                uydu[i] = 0u;
                if (!veri_yaz_32(&veri, in + 4u * i)) goto hata_cikis;
            }
        } else {
            /* MOD_KOSU ve MOD_KOSU_BOLGE: regA == regB ise sıkıştır */
            if (regA == regB) {
                ++s->sikisan_blok;
                durum[i] = (u8)(1u + regA);
                if (!veri_yaz_26(&veri, mod16, rem6, offA, offB)) goto hata_cikis;
            } else {
                durum[i] = 0u;
                if (!veri_yaz_32(&veri, in + 4u * i)) goto hata_cikis;
            }
        }
    }

    if (mod == MOD_KOSU) {
        /* Başlangıç durumu (0=ham, 1=sıkışmış), sonra değişen koşu uzunlukları + sıkışanlarda 3b bölge */
        u32 ilk = (durum[0] != 0u) ? 1u : 0u;
        if (!bit_yaz(&tablo, ilk, 1)) goto hata_cikis;
        size_t i = 0;
        while (i < blok_sayisi) {
            u32 tip = (durum[i] != 0u) ? 1u : 0u;
            size_t j = i + 1u;
            while (j < blok_sayisi && ((durum[j] != 0u) ? 1u : 0u) == tip) ++j;
            u32 adet = (u32)(j - i);
            if (!gamma_yaz(&tablo, adet)) goto hata_cikis;
            if (tip) {
                for (size_t k = i; k < j; ++k) {
                    if (!bit_yaz(&tablo, (u32)(durum[k] - 1u), 3)) goto hata_cikis;
                }
            }
            i = j;
        }
    } else if (mod == MOD_KOSU_BOLGE) {
        /* Her koşu: (0=ham veya 1+3b bölge) + Elias-Gamma uzunluk */
        size_t i = 0;
        while (i < blok_sayisi) {
            u8 d = durum[i];
            size_t j = i + 1u;
            while (j < blok_sayisi && durum[j] == d) ++j;
            u32 adet = (u32)(j - i);
            if (d == 0u) {
                if (!bit_yaz(&tablo, 0u, 1) || !gamma_yaz(&tablo, adet)) goto hata_cikis;
            } else {
                if (!bit_yaz(&tablo, 1u, 1) || !bit_yaz(&tablo, (u32)(d - 1u), 3)
                    || !gamma_yaz(&tablo, adet))
                    goto hata_cikis;
            }
            i = j;
        }
    } else if (ternary_mi) {
        /* En küçük bayrak haritası yöntemini seç (0=tümü sıkışık, 1=düz 1b, 2=koşu gamma, 3=grup 32) */
        BitYaz h_aday[4] = {{0}};
        int gecerli[4] = {0};
        for (int t = 1; t < 4; ++t) {
            if (!bw_init(&h_aday[t], (blok_sayisi + 7u) / 8u + 16u)) {
                for (int u = 1; u < t; ++u) free(h_aday[u].buf);
                goto hata_cikis;
            }
        }
        int ok = 1;
        if (m_sik == blok_sayisi) {
            gecerli[0] = 1;
        }
        /* Tip 1: düz 1 bit */
        gecerli[1] = 1;
        for (size_t i = 0; i < blok_sayisi && ok; ++i) ok = bit_yaz(&h_aday[1], uydu[i], 1);
        /* Tip 2: koşu gamma */
        gecerli[2] = 1;
        if (ok) ok = bit_yaz(&h_aday[2], uydu[0], 1);
        for (size_t i = 0; i < blok_sayisi && ok; ) {
            u8 tip = uydu[i];
            size_t j = i + 1u;
            while (j < blok_sayisi && uydu[j] == tip) ++j;
            ok = gamma_yaz(&h_aday[2], (u32)(j - i));
            i = j;
        }
        /* Tip 3: 32'li grup */
        gecerli[3] = 1;
        for (size_t i = 0; i < blok_sayisi && ok; i += 32u) {
            size_t g_len = (blok_sayisi - i < 32u) ? (blok_sayisi - i) : 32u;
            int hepsi_bir = 1;
            for (size_t k = 0; k < g_len; ++k) {
                if (!uydu[i + k]) { hepsi_bir = 0; break; }
            }
            if (hepsi_bir) {
                ok = bit_yaz(&h_aday[3], 1u, 1);
            } else {
                ok = bit_yaz(&h_aday[3], 0u, 1);
                for (size_t k = 0; k < g_len && ok; ++k) ok = bit_yaz(&h_aday[3], uydu[i + k], 1);
            }
        }
        int en_iyi_tip = -1;
        size_t en_iyi_bit = (size_t)-1;
        if (ok) {
            for (int t = 0; t < 4; ++t) {
                if (!gecerli[t]) continue;
                size_t bit_say = (t == 0) ? 0u : h_aday[t].pos;
                if (bit_say < en_iyi_bit) {
                    en_iyi_bit = bit_say;
                    en_iyi_tip = t;
                }
            }
            if (en_iyi_tip >= 0) {
                ok = bit_yaz(&tablo, (u32)en_iyi_tip, 2);
                if (ok && en_iyi_tip > 0) ok = bit_kopyala(&tablo, &h_aday[en_iyi_tip]);
            } else {
                ok = 0;
            }
        }
        for (int t = 1; t < 4; ++t) free(h_aday[t].buf);
        if (!ok) goto hata_cikis;

        /* ikili_bit (Mod 5: 4 bit, Mod 6: 3 bit) akışı */
        for (size_t j = 0; j < m_sik; ++j) {
            if (!bit_yaz(&tablo, dort_dizi[j], ikili_bit)) goto hata_cikis;
        }
        /* 5'li ternary (3^5 = 243 <= 256 -> 8 bit) */
        size_t j = 0;
        for (; j + 5u <= m_sik; j += 5u) {
            u32 p5 = (u32)trit_dizi[j]
                   + 3u * (u32)trit_dizi[j + 1u]
                   + 9u * (u32)trit_dizi[j + 2u]
                   + 27u * (u32)trit_dizi[j + 3u]
                   + 81u * (u32)trit_dizi[j + 4u];
            if (!bit_yaz(&tablo, p5, 8)) goto hata_cikis;
        }
        size_t rem = m_sik - j;
        if (rem > 0u) {
            static const int rem_bit[5] = { 0, 2, 4, 5, 7 };
            u32 pr = 0u, mul = 1u;
            for (size_t r = 0; r < rem; ++r) {
                pr += mul * (u32)trit_dizi[j + r];
                mul *= 3u;
            }
            if (!bit_yaz(&tablo, pr, rem_bit[rem])) goto hata_cikis;
        }
    }

    free(durum); durum = NULL;
    free(uydu); uydu = NULL;
    free(dort_dizi); dort_dizi = NULL;
    free(trit_dizi); trit_dizi = NULL;

    size_t veri_bit_bayt = (veri.pos + 7u) / 8u;
    size_t tablo_bayt = (tablo.pos + 7u) / 8u;
    size_t tablo_konum = 21u + veri_bit_bayt + artik;
    size_t toplam = tablo_konum + tablo_bayt;

    u8 *p = malloc(toplam);
    if (!p) goto hata_cikis;
    memcpy(p, "IA01", 4);
    p[4] = (u8)mod;
    yaz_u64_be(p + 5, (u64)n);
    yaz_u64_be(p + 13, (u64)tablo_konum);
    if (veri_bit_bayt) memcpy(p + 21, veri.buf, veri_bit_bayt);
    if (artik) memcpy(p + 21u + veri_bit_bayt, in + blok_sayisi * 4u, artik);
    if (tablo_bayt) memcpy(p + tablo_konum, tablo.buf, tablo_bayt);

    free(veri.buf);
    free(tablo.buf);

    s->paket = p;
    s->toplam_boy = toplam;
    s->veri_bayt = veri_bit_bayt + artik;
    s->tablo_bayt = tablo_bayt;
    return 1;

hata_cikis:
    free(durum);
    free(uydu);
    free(dort_dizi);
    free(trit_dizi);
    free(veri.buf);
    free(tablo.buf);
    return 0;
}

static u8 *paket_ac(const u8 *p, size_t p_boy, size_t *out_boy) {
    if (p_boy < 21u || memcmp(p, "IA01", 4) != 0) {
        fputs("Geçersiz IA01 dosyası (sihir başlığı yok).\n", stderr);
        return NULL;
    }
    int mod = p[4];
    u64 orig_boy_u64 = oku_u64_be(p + 5);
    u64 tablo_konum_u64 = oku_u64_be(p + 13);

    if (mod < 0 || mod >= MOD_SAYISI) { fputs("Geçersiz mod.\n", stderr); return NULL; }
    if (tablo_konum_u64 < 21u || tablo_konum_u64 > p_boy) {
        fputs("Geçersiz tablo konumu.\n", stderr);
        return NULL;
    }

    size_t n = (size_t)orig_boy_u64;
    size_t tablo_konum = (size_t)tablo_konum_u64;

    if (mod == MOD_HAM) {
        if (p_boy != 21u + n || tablo_konum != p_boy) {
            fputs("Ham paket boyutu uyuşmuyor.\n", stderr);
            return NULL;
        }
        u8 *out = malloc(n ? n : 1u);
        if (!out) return NULL;
        if (n) memcpy(out, p + 21, n);
        *out_boy = n;
        return out;
    }

    size_t blok_sayisi = n / 4u;
    size_t artik = n % 4u;
    if (21u + artik > tablo_konum) { fputs("Bozuk veri alanı.\n", stderr); return NULL; }
    size_t veri_bit_bayt = tablo_konum - 21u - artik;
    size_t tablo_bayt = p_boy - tablo_konum;

    BitOku vr = { p + 21, 0, veri_bit_bayt * 8u };
    BitOku tr = { p + tablo_konum, 0, tablo_bayt * 8u };

    u8 *out = malloc(n ? n : 1u);
    if (!out) return NULL;

    u8 es[8] = {0};
    if (mod == MOD_4BIT) {
        for (int k = 0; k < 8; ++k) {
            u32 v;
            if (!bit_oku(&tr, 3, &v)) { free(out); return NULL; }
            es[k] = (u8)v;
        }
    }

    if (mod == MOD_3BIT || mod == MOD_4BIT) {
        for (size_t i = 0; i < blok_sayisi; ++i) {
            u32 bayrak;
            if (!bit_oku(&tr, 1, &bayrak)) { free(out); return NULL; }
            if (!bayrak) {
                if (!veri_oku_32(&vr, out + 4u * i)) { free(out); return NULL; }
            } else {
                u32 regA, sub = 0;
                if (!bit_oku(&tr, 3, &regA)) { free(out); return NULL; }
                if (mod == MOD_4BIT && !bit_oku(&tr, 1, &sub)) { free(out); return NULL; }
                u32 regB = (mod == MOD_4BIT && sub) ? (u32)es[regA] : regA;
                if (!veri_oku_26(&vr, regA, regB, out + 4u * i)) { free(out); return NULL; }
            }
        }
    } else if (mod == MOD_KOSU) {
        u32 tip;
        if (!bit_oku(&tr, 1, &tip)) { free(out); return NULL; }
        size_t i = 0;
        while (i < blok_sayisi) {
            u32 adet;
            if (!gamma_oku(&tr, &adet) || adet == 0u || i + (size_t)adet > blok_sayisi) {
                free(out); return NULL;
            }
            for (u32 k = 0; k < adet; ++k) {
                if (!tip) {
                    if (!veri_oku_32(&vr, out + 4u * (i + k))) { free(out); return NULL; }
                } else {
                    u32 reg;
                    if (!bit_oku(&tr, 3, &reg)) { free(out); return NULL; }
                    if (!veri_oku_26(&vr, reg, reg, out + 4u * (i + k))) { free(out); return NULL; }
                }
            }
            i += (size_t)adet;
            tip ^= 1u;
        }
    } else if (mod == MOD_KOSU_BOLGE) {
        size_t i = 0;
        while (i < blok_sayisi) {
            u32 bayrak, reg = 0, adet;
            if (!bit_oku(&tr, 1, &bayrak)) { free(out); return NULL; }
            if (bayrak && !bit_oku(&tr, 3, &reg)) { free(out); return NULL; }
            if (!gamma_oku(&tr, &adet) || adet == 0u || i + (size_t)adet > blok_sayisi) {
                free(out); return NULL;
            }
            for (u32 k = 0; k < adet; ++k) {
                if (!bayrak) {
                    if (!veri_oku_32(&vr, out + 4u * (i + k))) { free(out); return NULL; }
                } else {
                    if (!veri_oku_26(&vr, reg, reg, out + 4u * (i + k))) { free(out); return NULL; }
                }
            }
            i += (size_t)adet;
        }
    } else if (mod == MOD_TERNARY_48 || mod == MOD_TERNARY_24) {
        int hedef_adet = (mod == MOD_TERNARY_24) ? 3 : 6;
        int ikili_bit = (mod == MOD_TERNARY_24) ? 3 : 4;
        u32 max_kod = (u32)(8 * hedef_adet);
        u8 maske48[8];
        u8 hedef48[8][6];
        int ters48[8][8];
        for (int k = 0; k < 8; ++k) {
            u32 v;
            if (!bit_oku(&tr, 8, &v)) { free(out); return NULL; }
            maske48[k] = (u8)v;
        }
        if (!hedef_kur(maske48, hedef_adet, hedef48, ters48)) { free(out); return NULL; }

        u32 harita_tip;
        if (!bit_oku(&tr, 2, &harita_tip)) { free(out); return NULL; }

        u8 *uydu = malloc(blok_sayisi);
        u8 *dort_dizi = malloc(blok_sayisi);
        u8 *trit_dizi = malloc(blok_sayisi);
        if (!uydu || !dort_dizi || !trit_dizi) {
            free(uydu); free(dort_dizi); free(trit_dizi); free(out);
            return NULL;
        }

        size_t m_sik = 0;
        if (harita_tip == 0u) {
            memset(uydu, 1, blok_sayisi);
            m_sik = blok_sayisi;
        } else if (harita_tip == 1u) {
            for (size_t i = 0; i < blok_sayisi; ++i) {
                u32 b;
                if (!bit_oku(&tr, 1, &b)) {
                    free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                }
                uydu[i] = (u8)b;
                m_sik += (size_t)b;
            }
        } else if (harita_tip == 2u) {
            u32 tip;
            if (!bit_oku(&tr, 1, &tip)) {
                free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
            }
            size_t i = 0;
            while (i < blok_sayisi) {
                u32 adet;
                if (!gamma_oku(&tr, &adet) || adet == 0u || i + (size_t)adet > blok_sayisi) {
                    free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                }
                memset(uydu + i, (int)tip, (size_t)adet);
                if (tip) m_sik += (size_t)adet;
                i += (size_t)adet;
                tip ^= 1u;
            }
        } else {
            for (size_t i = 0; i < blok_sayisi; i += 32u) {
                size_t g_len = (blok_sayisi - i < 32u) ? (blok_sayisi - i) : 32u;
                u32 hepsi_bir;
                if (!bit_oku(&tr, 1, &hepsi_bir)) {
                    free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                }
                if (hepsi_bir) {
                    memset(uydu + i, 1, g_len);
                    m_sik += g_len;
                } else {
                    for (size_t k = 0; k < g_len; ++k) {
                        u32 b;
                        if (!bit_oku(&tr, 1, &b)) {
                            free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                        }
                        uydu[i + k] = (u8)b;
                        m_sik += (size_t)b;
                    }
                }
            }
        }

        for (size_t j = 0; j < m_sik; ++j) {
            u32 v;
            if (!bit_oku(&tr, ikili_bit, &v)) {
                free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
            }
            dort_dizi[j] = (u8)v;
        }
        size_t j = 0;
        for (; j + 5u <= m_sik; j += 5u) {
            u32 p5;
            if (!bit_oku(&tr, 8, &p5) || p5 >= 243u) {
                free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
            }
            for (int r = 0; r < 5; ++r) {
                trit_dizi[j + (size_t)r] = (u8)(p5 % 3u);
                p5 /= 3u;
            }
        }
        size_t rem = m_sik - j;
        if (rem > 0u) {
            static const int rem_bit[5] = { 0, 2, 4, 5, 7 };
            static const u32 max_rem[5] = { 1u, 3u, 9u, 27u, 81u };
            u32 pr;
            if (!bit_oku(&tr, rem_bit[rem], &pr) || pr >= max_rem[rem]) {
                free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
            }
            for (size_t r = 0; r < rem; ++r) {
                trit_dizi[j + r] = (u8)(pr % 3u);
                pr /= 3u;
            }
        }

        size_t sik_i = 0;
        for (size_t i = 0; i < blok_sayisi; ++i) {
            if (!uydu[i]) {
                if (!veri_oku_32(&vr, out + 4u * i)) {
                    free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                }
            } else {
                u32 kod = ((u32)trit_dizi[sik_i] << ikili_bit) | (u32)dort_dizi[sik_i];
                ++sik_i;
                if (kod >= max_kod) {
                    free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                }
                u32 regA = kod / (u32)hedef_adet;
                u32 idx = kod % (u32)hedef_adet;
                u32 regB = (u32)hedef48[regA][idx];
                if (!veri_oku_26(&vr, regA, regB, out + 4u * i)) {
                    free(uydu); free(dort_dizi); free(trit_dizi); free(out); return NULL;
                }
            }
        }

        free(uydu);
        free(dort_dizi);
        free(trit_dizi);
    }

    if (!bit_son_kontrol(&vr, veri_bit_bayt) || !bit_son_kontrol(&tr, tablo_bayt)) {
        fputs("Bit akışı sonu doğrulanamadı.\n", stderr);
        free(out);
        return NULL;
    }

    if (artik) memcpy(out + blok_sayisi * 4u, p + 21u + veri_bit_bayt, artik);
    *out_boy = n;
    return out;
}

/* ==================== Dosya Yardımcıları & CLI ==================== */


int ia_write(const u8 *src,int size,u8 *dst){
    if(size<4)return 0;
    int best=size;
    for(int m=1;m<MOD_SAYISI;m++){
        Sonuc s;
        if(!paket_olustur(src,size,m,&s))continue;
        int len=(int)s.toplam_boy-18;
        if(len<best){
            unsigned off=(unsigned)oku_u64_be(s.paket+13)-21;
            dst[0]=s.paket[4];dst[1]=(u8)(off>>8);dst[2]=(u8)off;
            memcpy(dst+3,s.paket+21,len-3);best=len;
        }
        free(s.paket);
    }
    return best<size?best:0;
}
int ia_read(const u8 *src,int n,u8 *dst,int size){
    if(n<3 || n>65536)return 0;
    u8 p[65554]="IA01";
    p[4]=src[0];yaz_u64_be(p+5,size);yaz_u64_be(p+13,21+256*src[1]+src[2]);
    memcpy(p+21,src+3,n-3);size_t got=0;
    u8 *d=paket_ac(p,n+18,&got);
    if(!d)return 0;
    if(got==(size_t)size)memcpy(dst,d,size);
    free(d);return got==(size_t)size;
}
