// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * mini.c
 *   Compare reversible byte and word transforms for CMT2 blocks.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "manual.h"
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;

enum { ALG_SAYISI = 8 };

static const char *const ALG_AD[ALG_SAYISI] = {
    "ham",
    "ters_bit",
    "kullanici_takas",
    "serit4",
    "fark_zigzag",
    "xor16",
    "mtf",
    "serit4_fark"
};

static const int MINI_BOYLAR[3] = { 16, 32, 64 };

static void yaz_u32_be(u8 *p, u32 v) {
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}

static u32 oku_u32_be(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

static void yaz_u64_be(u8 *p, u64 v) {
    for (int i = 7; i >= 0; --i) {
        p[7 - i] = (u8)(v >> (i * 8));
    }
}

static u64 oku_u64_be(const u8 *p) {
    u64 v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | (u64)p[i];
    return v;
}

/* ==================== 8 Tersinir Dönüşüm (T = 0..7) ==================== */

static void serit4_ileri(const u8 *in, u8 *out, size_t n) {
    size_t q = n / 4u, m = q * 4u;
    for (size_t k = 0; k < q; ++k) {
        out[0u * q + k] = in[4u * k + 0u];
        out[1u * q + k] = in[4u * k + 1u];
        out[2u * q + k] = in[4u * k + 2u];
        out[3u * q + k] = in[4u * k + 3u];
    }
    if (n > m) memcpy(out + m, in + m, n - m);
}

static void serit4_geri(const u8 *in, u8 *out, size_t n) {
    size_t q = n / 4u, m = q * 4u;
    for (size_t k = 0; k < q; ++k) {
        out[4u * k + 0u] = in[0u * q + k];
        out[4u * k + 1u] = in[1u * q + k];
        out[4u * k + 2u] = in[2u * q + k];
        out[4u * k + 3u] = in[3u * q + k];
    }
    if (n > m) memcpy(out + m, in + m, n - m);
}

static void fark_zigzag_ileri(const u8 *in, u8 *out, size_t n) {
    if (manual_avx2()) { delta_mini(in,out,n); return; }
    unsigned prev = 0;
    for (size_t i = 0; i < n; ++i) {
        unsigned cur = in[i];
        unsigned u = (cur - prev) & 0xFFu;
        out[i] = (u < 128u) ? (u8)(u * 2u) : (u8)((256u - u) * 2u - 1u);
        prev = cur;
    }
}

static void fark_zigzag_geri(const u8 *in, u8 *out, size_t n) {
    unsigned prev = 0;
    for (size_t i = 0; i < n; ++i) {
        unsigned z = in[i];
        unsigned u = (z & 1u) ? (256u - ((z + 1u) >> 1)) : (z >> 1);
        prev = (prev + u) & 0xFFu;
        out[i] = (u8)prev;
    }
}

static int donusum_ileri(int alg, const u8 *in, u8 *out, size_t n) {
    if (alg == 0) {
        if (n) memcpy(out, in, n);
        return 1;
    }
    if (alg == 1) {
        for (size_t i = 0; i < n; ++i) out[i] = (u8)(~in[i]);
        return 1;
    }
    if (alg == 2) {
        /* Kullanıcının 16-bit nibble takası: baştan ve sondan karşılıklı kelimelerde
           üst 4 bit (15..12) ile 7..4 bitlerini (0xF0F0 maskesi) değiştirir. */
        if (n) memcpy(out, in, n);
        size_t K = n / 2u;
        for (size_t i = 0; i < K / 2u; ++i) {
            size_t j = K - 1u - i;
            u8 a0 = out[2u * i],     b0 = out[2u * j];
            u8 a1 = out[2u * i + 1u], b1 = out[2u * j + 1u];
            out[2u * i]      = (u8)((b0 & 0xF0u) | (a0 & 0x0Fu));
            out[2u * j]      = (u8)((a0 & 0xF0u) | (b0 & 0x0Fu));
            out[2u * i + 1u] = (u8)((b1 & 0xF0u) | (a1 & 0x0Fu));
            out[2u * j + 1u] = (u8)((a1 & 0xF0u) | (b1 & 0x0Fu));
        }
        return 1;
    }
    if (alg == 3) {
        serit4_ileri(in, out, n);
        return 1;
    }
    if (alg == 4) {
        fark_zigzag_ileri(in, out, n);
        return 1;
    }
    if (alg == 5) {
        if (manual_avx2()) { xor_mini(in,out,n); return 1; }
        u8 p0 = 0, p1 = 0;
        size_t i = 0;
        for (; i + 1u < n; i += 2u) {
            u8 c0 = in[i], c1 = in[i + 1u];
            out[i] = (u8)(c0 ^ p0);
            out[i + 1u] = (u8)(c1 ^ p1);
            p0 = c0;
            p1 = c1;
        }
        if (i < n) out[i] = in[i];
        return 1;
    }
    if (alg == 6) {
        if (manual_avx2()) { mtf_forward(in,out,n); return 1; }
        u8 liste[256];
        for (int i = 0; i < 256; ++i) liste[i] = (u8)i;
        for (size_t i = 0; i < n; ++i) {
            u8 b = in[i];
            int idx = 0;
            while (liste[idx] != b) ++idx;
            out[i] = (u8)idx;
            if (idx > 0) {
                memmove(liste + 1, liste, (size_t)idx);
                liste[0] = b;
            }
        }
        return 1;
    }
    if (alg == 7) {
        u8 *tmp = malloc(n ? n : 1u);
        if (!tmp) return 0;
        serit4_ileri(in, tmp, n);
        fark_zigzag_ileri(tmp, out, n);
        free(tmp);
        return 1;
    }
    return 0;
}

static int donusum_geri(int alg, const u8 *in, u8 *out, size_t n) {
    if (alg == 0 || alg == 1 || alg == 2) {
        return donusum_ileri(alg, in, out, n);
    }
    if (alg == 3) {
        serit4_geri(in, out, n);
        return 1;
    }
    if (alg == 4) {
        fark_zigzag_geri(in, out, n);
        return 1;
    }
    if (alg == 5) {
        u8 p0 = 0, p1 = 0;
        size_t i = 0;
        for (; i + 1u < n; i += 2u) {
            p0 ^= in[i];
            p1 ^= in[i + 1u];
            out[i] = p0;
            out[i + 1u] = p1;
        }
        if (i < n) out[i] = in[i];
        return 1;
    }
    if (alg == 6) {
        u8 liste[256];
        for (int i = 0; i < 256; ++i) liste[i] = (u8)i;
        for (size_t i = 0; i < n; ++i) {
            int idx = in[i];
            u8 b = liste[idx];
            out[i] = b;
            if (idx > 0) {
                memmove(liste + 1, liste, (size_t)idx);
                liste[0] = b;
            }
        }
        return 1;
    }
    if (alg == 7) {
        u8 *tmp = malloc(n ? n : 1u);
        if (!tmp) return 0;
        fark_zigzag_geri(in, tmp, n);
        serit4_geri(tmp, out, n);
        free(tmp);
        return 1;
    }
    return 0;
}

/* ==================== Bit Akışı Yardımcıları ==================== */

typedef struct {
    u8 *buf;
    size_t pos;
    size_t kap_bit;
} BitYaz;

static void bit_yaz(BitYaz *w, unsigned val, int n) {
    for (int i = n - 1; i >= 0; --i) {
        if ((val >> i) & 1u) {
            w->buf[w->pos >> 3] |= (u8)(1u << (7u - (w->pos & 7u)));
        }
        ++w->pos;
    }
}

typedef struct {
    const u8 *buf;
    size_t pos;
    size_t toplam_bit;
} BitOku;

static int bit_oku(BitOku *r, int n, unsigned *out) {
    if (r->pos + (size_t)n > r->toplam_bit) return 0;
    unsigned v = 0;
    for (int i = 0; i < n; ++i) {
        v = (v << 1) | (((unsigned)r->buf[r->pos >> 3] >> (7u - (r->pos & 7u))) & 1u);
        ++r->pos;
    }
    *out = v;
    return 1;
}

static unsigned bit_gereksinimi(unsigned span) {
    unsigned b = 0;
    while ((1u << b) <= span) ++b;
    return b;
}

/* ==================== Tek Tur Mini-Blok Kodlama & Açma ==================== */

static u8 *tur_sikistir(const u8 *in, size_t n, int alg, int mini_boy,
                        size_t *out_len, size_t *sikisan_blok, size_t *toplam_blok) {
    if (n > (size_t)UINT32_MAX) return NULL;
    u8 *tr = malloc(n ? n : 1u);
    if (!tr) return NULL;
    if (!donusum_ileri(alg, in, tr, n)) {
        free(tr);
        return NULL;
    }

    size_t mb = (size_t)mini_boy;
    size_t blok_sayisi = n / mb;
    size_t harita_boy = (blok_sayisi + 7u) / 8u;
    size_t artik = n % mb;
    size_t max_bit_bayt = n + blok_sayisi * 3u + 8u;
    size_t toplam_kap = 6u + harita_boy + max_bit_bayt + artik;

    u8 *out = calloc(1, toplam_kap);
    if (!out) {
        free(tr);
        return NULL;
    }

    out[0] = (u8)alg;
    out[1] = (u8)mini_boy;
    yaz_u32_be(out + 2, (u32)n);

    u8 *harita = out + 6;
    BitYaz bw = { out + 6 + harita_boy, 0, max_bit_bayt * 8u };
    size_t sikisan = 0;
    const int use_avx=manual_avx2();
    size_t W = mb / 2u;

    for (size_t k = 0; k < blok_sayisi; ++k) {
        const u8 *blk = tr + k * mb;
        int cost_ham = mini_boy * 8;

        unsigned lo=255,hi=0,q_lo=4095,q_hi=0;
        if (use_avx){
            mini_range(blk,mini_boy,&lo,&hi,&q_lo,&q_hi);
        }else{
            for (size_t j=0;j<mb;++j){
                if (blk[j]<lo) lo=blk[j];
                if (blk[j]>hi) hi=blk[j];
            }
            for (size_t j=0;j<W;++j){
                unsigned q=16u*blk[2*j]+(blk[2*j+1]>>4);
                if (q<q_lo) q_lo=q;
                if (q>q_hi) q_hi=q;
            }
        }
        unsigned b=bit_gereksinimi(hi-lo);
        int cost_byte=(b<=7u)?(12+mini_boy*(int)b):(cost_ham+1);
        unsigned b_q = bit_gereksinimi(q_hi - q_lo);
        int cost_q12 = (b_q <= 8u) ? (16 + (int)W * (4 + (int)b_q)) : (cost_ham + 1);

        if (cost_byte < cost_ham && cost_byte <= cost_q12) {
            harita[k >> 3] |= (u8)(1u << (7u - (k & 7u)));
            ++sikisan;
            bit_yaz(&bw, 0u, 1); /* tip = 0: bayt aralığı */
            bit_yaz(&bw, b, 3);
            bit_yaz(&bw, lo, 8);
            if (b > 0u) {
                for (size_t j = 0; j < mb; ++j) bit_yaz(&bw, (unsigned)blk[j] - lo, (int)b);
            }
        } else if (cost_q12 < cost_ham) {
            harita[k >> 3] |= (u8)(1u << (7u - (k & 7u)));
            ++sikisan;
            bit_yaz(&bw, 1u, 1); /* tip = 1: 16-bit 0..4095 bölüm aralığı */
            bit_yaz(&bw, b_q, 4);
            bit_yaz(&bw, q_lo, 12);
            for (size_t j = 0; j < W; ++j) {
                unsigned word = ((unsigned)blk[2u * j] << 8) | (unsigned)blk[2u * j + 1u];
                unsigned r = word & 15u;
                unsigned q = word >> 4;
                bit_yaz(&bw, r, 4);
                if (b_q > 0u) bit_yaz(&bw, q - q_lo, (int)b_q);
            }
        } else {
            /* Harita biti 0 kalır: ham mini-blok */
            if (!(bw.pos&3u)) {
                u8 *to=bw.buf+bw.pos/8;
                if (use_avx) copy_bits(to,blk,mini_boy,(int)(bw.pos&7));
                else if (!(bw.pos&7)) memcpy(to,blk,mb);
                else {
                    to[0]|=blk[0]>>4;
                    for(size_t i=1;i<mb;++i)to[i]=(u8)((blk[i-1]<<4)|(blk[i]>>4));
                    to[mb]=(u8)(blk[mb-1]<<4);
                }
                bw.pos+=mb*8;
            } else {
                for (size_t j=0;j<mb;++j) bit_yaz(&bw,blk[j],8);
            }
        }
    }

    size_t bit_bayt = (bw.pos + 7u) / 8u;
    if (artik) memcpy(out + 6u + harita_boy + bit_bayt, tr + blok_sayisi * mb, artik);
    free(tr);

    *out_len = 6u + harita_boy + bit_bayt + artik;
    if (sikisan_blok) *sikisan_blok = sikisan;
    if (toplam_blok) *toplam_blok = blok_sayisi;
    return out;
}

static u8 *tur_ac(const u8 *in, size_t n, size_t *out_len) {
    if (n < 6u) return NULL;
    int alg = in[0];
    int mini_boy = in[1];
    size_t onceki_boy = (size_t)oku_u32_be(in + 2);

    if (alg < 0 || alg >= ALG_SAYISI) return NULL;
    if (mini_boy != 16 && mini_boy != 32 && mini_boy != 64) return NULL;

    size_t mb = (size_t)mini_boy;
    size_t blok_sayisi = onceki_boy / mb;
    size_t harita_boy = (blok_sayisi + 7u) / 8u;
    size_t artik = onceki_boy % mb;
    if (6u + harita_boy + artik > n) return NULL;

    size_t bit_bayt = n - 6u - harita_boy - artik;
    const u8 *harita = in + 6;
    BitOku br = { in + 6 + harita_boy, 0, bit_bayt * 8u };

    if(onceki_boy>65536)return NULL;
    u8 *tr = malloc(onceki_boy ? onceki_boy : 1u);
    if (!tr) return NULL;

    size_t W = mb / 2u;
    for (size_t k = 0; k < blok_sayisi; ++k) {
        u8 *blk = tr + k * mb;
        unsigned sikisik = ((unsigned)harita[k >> 3] >> (7u - (k & 7u))) & 1u;
        if (!sikisik) {
            for (size_t j = 0; j < mb; ++j) {
                unsigned v;
                if (!bit_oku(&br, 8, &v)) { free(tr); return NULL; }
                blk[j] = (u8)v;
            }
        } else {
            unsigned tip;
            if (!bit_oku(&br, 1, &tip)) { free(tr); return NULL; }
            if (tip == 0u) {
                unsigned b, lo;
                if (!bit_oku(&br, 3, &b) || !bit_oku(&br, 8, &lo)) { free(tr); return NULL; }
                for (size_t j = 0; j < mb; ++j) {
                    unsigned d = 0;
                    if (b > 0u && !bit_oku(&br, (int)b, &d)) { free(tr); return NULL; }
                    if (lo + d > 255u) { free(tr); return NULL; }
                    blk[j] = (u8)(lo + d);
                }
            } else {
                unsigned b_q, q_lo;
                if (!bit_oku(&br, 4, &b_q) || !bit_oku(&br, 12, &q_lo) || b_q > 8u) {
                    free(tr);
                    return NULL;
                }
                for (size_t j = 0; j < W; ++j) {
                    unsigned r, dq = 0;
                    if (!bit_oku(&br, 4, &r)) { free(tr); return NULL; }
                    if (b_q > 0u && !bit_oku(&br, (int)b_q, &dq)) { free(tr); return NULL; }
                    if (q_lo + dq > 4095u) { free(tr); return NULL; }
                    unsigned word = ((q_lo + dq) << 4) | r;
                    blk[2u * j] = (u8)(word >> 8);
                    blk[2u * j + 1u] = (u8)(word & 0xFFu);
                }
            }
        }
    }

    /* Artık dolgu bitlerinin 0 ve tüm baytların eksiksiz tüketildiğini doğrula */
    if ((br.pos + 7u) / 8u != bit_bayt) { free(tr); return NULL; }
    unsigned dolgu = (unsigned)((8u - (br.pos & 7u)) & 7u);
    if (dolgu > 0u) {
        unsigned z;
        if (!bit_oku(&br, (int)dolgu, &z) || z != 0u) { free(tr); return NULL; }
    }

    if (artik) memcpy(tr + blok_sayisi * mb, in + 6u + harita_boy + bit_bayt, artik);

    u8 *out = malloc(onceki_boy ? onceki_boy : 1u);
    if (!out) { free(tr); return NULL; }
    if (!donusum_geri(alg, tr, out, onceki_boy)) {
        free(tr);
        free(out);
        return NULL;
    }
    free(tr);
    *out_len = onceki_boy;
    return out;
}

/* ==================== Dosya G/Ç ve Çok Turlu Motor ==================== */

static u8 *coklu_tur_sikistir(const u8 *orig, size_t orig_boy, int max_tur,
                              size_t hedef_bayt, int ayrinti_yaz,
                              size_t *paket_boy, int *uygulanan_tur) {
    u8 *cur = malloc(orig_boy ? orig_boy : 1u);
    if (!cur) return NULL;
    if (orig_boy) memcpy(cur, orig, orig_boy);
    size_t cur_boy = orig_boy;
    int turlar = 0;

    for (int tur = 1; tur <= max_tur; ++tur) {
        if (hedef_bayt > 0u && cur_boy <= hedef_bayt) {
            fprintf(stderr, "  Durdu: hedef boyuta ulaşıldı (%zu <= %zu B)\n", cur_boy, hedef_bayt);
            break;
        }
        if (cur_boy < 16u) {
            if (tur == 1) fprintf(stderr, "  Durdu: dosya 16 bayttan küçük, ham saklandı.\n");
            break;
        }

        u8 *best_buf = NULL;
        size_t best_boy = cur_boy;
        int best_alg = -1, best_mb = 0;
        size_t best_sik = 0, best_top = 0;

        if (ayrinti_yaz && tur == 1) {
            fprintf(stderr, "  [Tur 1 — Tüm 8 dönüşümün en iyi mini-blok sonuçları]\n");
        }

        for (int alg = 0; alg < ALG_SAYISI; ++alg) {
            size_t alg_best_boy = (size_t)-1;
            int alg_best_mb = 0;
            size_t alg_best_sik = 0, alg_best_top = 0;

            for (int mi = 0; mi < 3; ++mi) {
                int mb = MINI_BOYLAR[mi];
                size_t aday_boy = 0, sik = 0, top = 0;
                u8 *aday = tur_sikistir(cur, cur_boy, alg, mb, &aday_boy, &sik, &top);
                if (!aday) {
                    free(best_buf);
                    free(cur);
                    return NULL;
                }
                if (aday_boy < alg_best_boy) {
                    alg_best_boy = aday_boy;
                    alg_best_mb = mb;
                    alg_best_sik = sik;
                    alg_best_top = top;
                }
                if (aday_boy < best_boy) {
                    free(best_buf);
                    best_buf = aday;
                    best_boy = aday_boy;
                    best_alg = alg;
                    best_mb = mb;
                    best_sik = sik;
                    best_top = top;
                } else {
                    free(aday);
                }
            }

            if (ayrinti_yaz && tur == 1) {
                fprintf(stderr, "    T=%d %-16s | mini=%2d B | %5zu/%5zu blok sıkıştı | %zu B (%+lld B)\n",
                        alg, ALG_AD[alg], alg_best_mb, alg_best_sik, alg_best_top,
                        alg_best_boy, (long long)alg_best_boy - (long long)cur_boy);
            }
        }

        if (!best_buf || best_boy >= cur_boy) {
            if(ayrinti_yaz) fprintf(stderr, "  Tur %d: hiçbir dönüşüm daha fazla küçültemedi (duruldu: %zu B)\n",
                    tur, cur_boy);
            free(best_buf);
            break;
        }

        /* Anında kayıpsız geri açma doğrulaması */
        size_t dog_boy = 0;
        u8 *dog = tur_ac(best_buf, best_boy, &dog_boy);
        if (!dog || dog_boy != cur_boy || (cur_boy && memcmp(dog, cur, cur_boy) != 0)) {
            fprintf(stderr, "KRİTİK HATA: Tur %d (%s, mini=%d) geri açma doğrulaması başarısız!\n",
                    tur, ALG_AD[best_alg], best_mb);
            free(dog);
            free(best_buf);
            free(cur);
            return NULL;
        }
        free(dog);

        if(ayrinti_yaz) fprintf(stderr, "  Tur %2d: %-15s (mini=%2d B) | %zu -> %zu B (%zu/%zu blok sıkıştı)\n",
                tur, ALG_AD[best_alg], best_mb, cur_boy, best_boy, best_sik, best_top);

        free(cur);
        cur = best_buf;
        cur_boy = best_boy;
        turlar = tur;
    }

    u8 *paket = malloc(13u + cur_boy);
    if (!paket) { free(cur); return NULL; }
    memcpy(paket, "CMN1", 4);
    yaz_u64_be(paket + 4, (u64)orig_boy);
    paket[12] = (u8)turlar;
    if (cur_boy) memcpy(paket + 13, cur, cur_boy);
    free(cur);

    *paket_boy = 13u + cur_boy;
    if (uygulanan_tur) *uygulanan_tur = turlar;
    return paket;
}

static u8 *cmn1_ac(const u8 *paket, size_t paket_boy, size_t *out_boy) {
    if (paket_boy < 13u || memcmp(paket, "CMN1", 4) != 0) {
        fputs("Geçersiz CMN1 dosyası (sihir başlığı yok).\n", stderr);
        return NULL;
    }
    u64 orig_boy = oku_u64_be(paket + 4);
    int turlar = paket[12];
    size_t cur_boy = paket_boy - 13u;

    u8 *cur = malloc(cur_boy ? cur_boy : 1u);
    if (!cur) return NULL;
    if (cur_boy) memcpy(cur, paket + 13, cur_boy);

    for (int t = turlar; t >= 1; --t) {
        size_t yeni_boy = 0;
        u8 *yeni = tur_ac(cur, cur_boy, &yeni_boy);
        if (!yeni) {
            fprintf(stderr, "Geri açma hatası (tur %d).\n", t);
            free(cur);
            return NULL;
        }
        free(cur);
        cur = yeni;
        cur_boy = yeni_boy;
    }

    if ((u64)cur_boy != orig_boy) {
        fputs("Geri açma boyut uyuşmazlığı!\n", stderr);
        free(cur);
        return NULL;
    }
    *out_boy = cur_boy;
    return cur;
}


int mini_write(const u8 *src,int size,u8 *dst){
    if(size<16)return 0;
    int rounds=0;size_t n;
    u8 *p=coklu_tur_sikistir(src,size,50,0,0,&n,&rounds);
    if(!p)return 0;
    int len=(int)n-12;
    if(!rounds || len>=size)len=0;
    else memcpy(dst,p+12,len);
    free(p);return len;
}
int mini_read(const u8 *src,int n,u8 *dst,int size){
    if(n<1||n>65536||src[0]>50)return 0;
    u8 p[65548]="CMN1";yaz_u64_be(p+4,size);
    memcpy(p+12,src,n);size_t got=0;
    u8 *d=cmn1_ac(p,n+12,&got);
    if(!d)return 0;
    if(got==(size_t)size)memcpy(dst,d,size);
    free(d);return got==(size_t)size;
}
