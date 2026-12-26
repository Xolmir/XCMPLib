// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * ortusen.c
 *   Encode pairs using overlapping lookup tables.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { N = 65536, K = N/2, HAM = 4, SINIR = 49 + 18*K/8 };
typedef uint8_t u8;
typedef struct { u8 t[4][16]; } Tablolar;
static u8 girdi[N], paket[SINIR], geri[N], x[K], y[K], z[K];
static int frekans[64][64], uye[64], indeks[4][64];
static int bit, maliyet[K+1][4];
static u8 yol[K][4];

static void yaz(unsigned v, int n) {
    while (n-- > 0) {
        paket[bit/8] |= (u8)(((v >> n) & 1u) << (7-bit%8));
        ++bit;
    }
}
static int oku(int n) {
    int v = 0;
    while (n-- > 0) {
        v = 2*v + ((paket[bit/8] >> (7-bit%8)) & 1);
        ++bit;
    }
    return v;
}

static int active;
#define N active
#define K (active/2)
static void hazirla(void) {
    memset(frekans, 0, sizeof frekans);
    for (int i=0; i<K; ++i) {
        int v = 256*girdi[2*i] + girdi[2*i+1];
        int a = v >> 10, b = (v >> 4) & 63;
        x[i] = (u8)a; y[i] = (u8)b; z[i] = (u8)(v & 15);
        ++frekans[a][b];
        if (a != b) ++frekans[b][a];
    }
}
static Tablolar sabit(int kaydir) {
    Tablolar s;
    int adet[4] = {0};
    for (int v=0; v<64; ++v) {
        int t = (v >> kaydir) & 3;
        s.t[t][adet[t]++] = (u8)v;
    }
    return s;
}
static void esle(const Tablolar *s) {
    memset(uye, 0, sizeof uye);
    for (int t=0; t<4; ++t)
        for (int j=0; j<16; ++j) {
            int v = s->t[t][j];
            uye[v] |= 1<<t;
            indeks[t][v] = j;
        }
}

// Önce 64 değerin her birini bir kez kullan. İki tablo arasında en çok
// ek çifti kapsayan takası yap. Beş farklı başlangıç düzeni denenir.
static int ayri(Tablolar *s) {
    for (;;) {
        int bag[4][64] = {{0}}, en=0, p=0, q=0;
        for (int t=0; t<4; ++t)
            for (int v=0; v<64; ++v)
                for (int i=0; i<16; ++i)
                    if (v != s->t[t][i]) bag[t][v] += frekans[v][s->t[t][i]];
        for (int i=0; i<64; ++i) for (int j=(i/16+1)*16; j<64; ++j) {
            int a=i/16, b=j/16, u=s->t[a][i%16], v=s->t[b][j%16];
            int fark=bag[a][v]+bag[b][u]-2*frekans[u][v]-bag[a][u]-bag[b][v];
            if (fark > en) { en=fark; p=i; q=j; }
        }
        if (!en) break;
        u8 tmp=s->t[p/16][p%16];
        s->t[p/16][p%16]=s->t[q/16][q%16];
        s->t[q/16][q%16]=tmp;
    }
    esle(s);
    int n=0;
    for (int i=0; i<K; ++i) n += (uye[x[i]] & uye[y[i]]) != 0;
    return n;
}

// Sadece bu adımda aynı değerin birden çok tabloda bulunmasına izin ver.
// Başka bir tablonun zaten kapsadığı çifti iki kez sayma.
static void ortustur(Tablolar *s) {
    for (;;) {
        esle(s);
        int en=0, tablo=0, yer=0, yeni=0;
        for (int t=0; t<4; ++t) {
            int diger=15^(1<<t), bag[64]={0};
            for (int v=0; v<64; ++v) {
                if (!(uye[v] & diger)) bag[v]=frekans[v][v];
                for (int j=0; j<16; ++j) {
                    int u=s->t[t][j];
                    if (u!=v && !(uye[u] & uye[v] & diger)) bag[v]+=frekans[u][v];
                }
            }
            for (int j=0; j<16; ++j) {
                int u=s->t[t][j];
                for (int v=0; v<64; ++v) if (!(uye[v] & (1<<t))) {
                    int fark=bag[v]-bag[u];
                    if (!(uye[u] & uye[v] & diger)) fark-=frekans[u][v];
                    if (fark>en) { en=fark; tablo=t; yer=j; yeni=v; }
                }
            }
        }
        if (!en) break;
        s->t[tablo][yer]=(u8)yeni;
    }
}

// 0. yol: 0=ham, 1tt=tablo.
// 1. yol: 0=son tablo, 10=ham, 11tt=tablo değiştir.
// 2. yol: 0=ham, 10=son tablo, 11tt=tablo değiştir.
// tt iki bitlik tablo kimliği. Her blok A ile başlar. Ham geçiş tabloyu korur.
// Dinamik programlama ile birden fazla ortak tablo varsa devamı en ucuz yolu seç.
static int planla(int tip) {
    int ham = tip==1 ? 18 : 17, ayni = tip==1 ? 13 : 14;
    for (int i=K-1; i>=0; --i) {
        int ortak=uye[x[i]] & uye[y[i]];
        for (int son=0; son<4; ++son) {
            int en=ham+maliyet[i+1][son], secim=HAM;
            for (int t=0; t<4; ++t) if (ortak & (1<<t)) {
                int m=(tip==0 ? 15 : t==son ? ayni : 16)+maliyet[i+1][t];
                if (m<en) { en=m; secim=t; }
            }
            maliyet[i][son]=en;
            yol[i][son]=(u8)secim;
        }
    }
    return maliyet[0][0];
}

// Aynı tablo düzeni ve aynı öneklerle iki basit seçimi de ölç.
// Bu hesap yalnızca karşılaştırma içindir, dekoderde kullanılmaz.
static int yerel(int tip, int koru) {
    int toplam=0, son=0;
    for (int i=0; i<K; ++i) {
        int ortak=uye[x[i]] & uye[y[i]];
        if (!ortak) { toplam += tip==1 ? 18 : 17; continue; }
        int t=0;
        while (!(ortak & (1<<t))) ++t;
        if (koru && (ortak & (1<<son))) t=son;
        toplam += tip==0 ? 15 : t==son ? (tip==1 ? 13 : 14) : 16;
        son=t;
    }
    return 49+(toplam+7)/8;
}

static int kodla(const Tablolar *s, int ogren, int *kapsam, int *coklu) {
    esle(s);
    *kapsam=0; *coklu=0;
    for (int i=0;i<K;++i) {
        int u=uye[x[i]] & uye[y[i]];
        *kapsam += u!=0;
        *coklu += (u & (u-1))!=0;
    }
    int tip=0, en=planla(0);
    for (int k=1; k<=2; ++k) {
        int m=planla(k);
        if (m<en) { tip=k; en=m; }
    }
    planla(tip);
    memset(paket,0,sizeof paket);
    bit=0;
    yaz((unsigned)(1+3*ogren+tip),8);
    if (ogren)
        for (int t=0;t<4;++t) for (int j=0;j<16;++j) yaz(s->t[t][j],6);
    int son=0;
    for (int i=0; i<K; ++i) {
        int t=yol[i][son];
        if (!tip) yaz(t==HAM ? 0u : 1u,1);
        else if ((tip==1 && t==son) || (tip==2 && t==HAM)) yaz(0,1);
        else if (t==HAM || t==son) yaz(2,2);
        else yaz(3,2);
        if (t==HAM) { yaz(x[i],6); yaz(y[i],6); }
        else {
            if (!tip || t!=son) yaz((unsigned)t,2);
            yaz((unsigned)indeks[t][x[i]],4);
            yaz((unsigned)indeks[t][y[i]],4);
            son=t;
        }
        yaz(z[i],4);
    }
    if (bit != 8+384*ogren+en) return 0;
    return (bit+7)/8;
}

// Deney yalnızca kendi paketini açar. Eğitim tablosuna veya yol dizisine bakmaz.
static int ac(int boy) {
    bit=0;
    int mod=oku(8);
    if (!mod) {
        if (boy!=N+1) return 0;
        memcpy(geri,paket+1,N);
        return 1;
    }
    if (mod>6) return 0;
    int tip=(mod-1)%3, son=0;
    Tablolar s=sabit(4);
    if (mod>3)
        for (int t=0;t<4;++t) for (int j=0;j<16;++j) s.t[t][j]=(u8)oku(6);
    for (int i=0; i<K; ++i) {
        int t, a, b;
        if (tip==0) t=oku(1) ? oku(2) : HAM;
        else if (!oku(1)) t=tip==1 ? son : HAM;
        else if (!oku(1)) t=tip==1 ? HAM : son;
        else t=oku(2);
        if (t==HAM) { a=oku(6); b=oku(6); }
        else {
            a=s.t[t][oku(4)]; b=s.t[t][oku(4)];
            son=t;
        }
        int v=(a<<10)|(b<<4)|oku(4);
        geri[2*i]=(u8)(v>>8);
        geri[2*i+1]=(u8)v;
    }
    return (bit+7)/8==boy;
}

static void goster(const Tablolar *s) {
    for (int t=0;t<4;++t) {
        printf("%c ", 'A'+t);
        for (int j=0;j<16;++j) printf(" %2u",(unsigned)s->t[t][j]);
        puts("");
    }
}

static int dene(int ayrinti, int boy[4]) {
    hazirla();
    Tablolar s[3];
    s[0]=sabit(4);
    int en=-1;
    for (int i=4;i>=0;--i) {
        Tablolar aday=sabit(i);
        int k=ayri(&aday);
        if (k>en) { en=k; s[1]=aday; }
    }
    s[2]=s[1];
    ortustur(&s[2]);
    const char *ad[3]={"Sabit","Ayrık","Örtüşen"};
    int secim=-1;
    boy[3]=N+1;
    for (int i=0; i<3; ++i) {
        int k,c;
        boy[i]=kodla(&s[i],i!=0,&k,&c);
        if (!boy[i] || !ac(boy[i]) || memcmp(geri,girdi,N)) return 0;
        if (i==2) {
            int tip=(paket[0]-1)%3;
            if (boy[i]>yerel(tip,0) || boy[i]>yerel(tip,1)) return 0;
        }
        if (boy[i]<boy[3]) { boy[3]=boy[i]; secim=i; }
        if (ayrinti) {
            printf("%s | %d bayt | ortak %d/%d | çoklu %d | yol %d\n",
                   ad[i],boy[i],k,K,c,(paket[0]-1)%3);
            goster(&s[i]);
            if (i==2) {
                int tip=(paket[0]-1)%3;
                printf("Aynı tablolarla ilk uygun %d, mümkünse aynı tabloda kal %d, en kısa yol %d bayt.\n",
                       yerel(tip,0),yerel(tip,1),boy[i]);
                int a=0,b=0,en_cok=0;
                for (int u=0;u<64;++u) for (int v=u+1;v<64;++v) {
                    int ortak=uye[u] & uye[v];
                    if ((ortak & (ortak-1)) && frekans[u][v]>en_cok) {
                        a=u; b=v; en_cok=frekans[u][v];
                    }
                }
                if (en_cok) {
                    printf("Örnek (%d,%d), sıfır tabanlı indeksler",a,b);
                    for (int t=0;t<4;++t)
                        if ((uye[a]&uye[b]) & (1<<t))
                            printf("  %c[%d,%d]",'A'+t,indeks[t][a],indeks[t][b]);
                    puts("");
                }
            }
        }
    }
    if (secim<0) { paket[0]=0; memcpy(paket+1,girdi,N); }
    else {
        int k,c;
        if (kodla(&s[secim],secim!=0,&k,&c)!=boy[3]) return 0;
    }
    return ac(boy[3]) && !memcmp(geri,girdi,N);
}


int over_write(const u8 *src,int size,u8 *dst){
    int boy[4];
    active=(size+1)&~1;
    memcpy(girdi,src,size);memset(girdi+size,0,active-size);
    if(!dene(0,boy)||boy[3]>=size)return 0;
    memcpy(dst,paket,boy[3]);return boy[3];
}
int over_read(const u8 *src,int n,u8 *dst,int size){
    if(n<1||n>size)return 0;
    active=(size+1)&~1;
    memset(paket,0,sizeof paket);memcpy(paket,src,n);
    if(!ac(n))return 0;
    memcpy(dst,geri,size);return 1;
}
