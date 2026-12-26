// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * pixels.cpp
 *   Context-based rANS coding for R16 and legacy R8 residuals.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "../include/xcmplib.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>
#include <memory>
#include <cstring>
using B=uint8_t;
using U=uint32_t;
namespace {
constexpr U SCALE=12, M=1u<<SCALE, L=1u<<23, K=20;
struct Table {
    U f[256]{},base[256]{};
    B symbol[M]{};
};
using Tables=std::array<Table,K>;
inline U ctx(const B *p,size_t x,size_t y,size_t w,size_t plane,unsigned channel){
    unsigned a=x?p[-1]:0,b=y?*(p-w):0,c=(x&&y)?*(p-w-1):0;
    unsigned sum=a+b+(c>>1);
    if(channel==1 || channel==2)sum+=*(p-channel*plane)>>1;
    return (channel==1||channel==2?10:0)+(sum?std::min(9u,32u-__builtin_clz(sum)):0);
}
void var(std::vector<B>&out,U v){
    while(v>=128){out.push_back(B(v|128)); v>>=7;}
    out.push_back(B(v));
}
bool take(const B*&p,const B*end,U&v){
    v=0;
    for(int i=0;i<=14 && p<end;i+=7){
        U x=*p++; v|=(x&127)<<i;
        if(x<128)return true;
    }
    return false;
}
// Boş sınıflar bir bayt. Kullanılmayan ardışık sembolleri tek sayıyla geç.
void write_table(Table &t,std::vector<B> &out){
    U total=0,used=0;
    for(U n:t.f){total+=n;used+=(n!=0);}
    var(out,used);
    if(!used)return;
    U sum=0,pos=0,last=0;
    for(U i=0;i<256;++i)if(t.f[i]){
        sum+=t.f[i];
        U stop=(uint64_t(sum)*(M-used))/total;
        U start=(uint64_t(sum-t.f[i])*(M-used))/total;
        t.base[i]=pos;
        t.f[i]=1+stop-start;
        pos+=t.f[i];
        var(out,i-last);last=i+1;
        if(pos<M)var(out,t.f[i]-1);
    }
}
bool read_table(Table &t,const B*&p,const B*end){
    U used=0,idx=0,pos=0;
    if(!take(p,end,used)||used>256)return false;
    if(!used)return true;
    while(used--){
        U gap,n;
        if(!take(p,end,gap)||gap>=256-idx)return false;
        idx+=gap;
        if(used){
            if(!take(p,end,n)||n>=M-pos-1)return false;
            ++n;
        }else n=M-pos;
        t.f[idx]=n;t.base[idx]=pos;
        std::memset(t.symbol+pos,idx,n);
        pos+=n;++idx;
    }
    return pos==M;
}
}
extern "C" size_t r8_encode(const B*src,size_t w,size_t h,unsigned channels,B*out,size_t cap) try{
    if(!w||!h||w>65535||h>65535||!channels||channels>4||uint64_t(w)*h*channels>XCMP_MAX_PIXELS_BYTES)return 0;
    size_t plane=w*h,n=plane*channels;
    std::unique_ptr<Tables> storage(new(std::nothrow) Tables{});
    if(!storage)return 0;
    auto &tables=*storage;
    std::vector<B> context(n);
    size_t i=0;
    for(unsigned c=0;c<channels;++c)
        for(size_t y=0;y<h;++y)
            for(size_t x=0;x<w;++x,++i){
                unsigned k=ctx(src+i,x,y,w,plane,c);
                context[i]=B(k);++tables[k].f[src[i]];
            }
    std::vector<B> buf;buf.reserve(n+512);
    for(auto &t:tables)write_table(t,buf);
    const size_t offset=buf.size();
    U state=L;
    while(i){
        --i;
        auto &t=tables[context[i]];
        U s=src[i],freq=t.f[s];
        while(state>=((L>>SCALE)<<8)*freq){
            buf.push_back(B(state));state>>=8;
        }
        state=((state/freq)<<SCALE)+(state%freq)+t.base[s];
    }
    for(int b=0;b<4;b++){buf.push_back(B(state));state>>=8;}
    if(buf.size()>cap)return 0;
    std::reverse(buf.begin()+offset,buf.end());
    std::memcpy(out,buf.data(),buf.size());
    return buf.size();
}catch(...){return 0;}

extern "C" int r8_decode(const B*src,size_t len,size_t w,size_t h,unsigned channels,B*out){
    if(!w||!h||w>65535||h>65535||!channels||channels>4||uint64_t(w)*h*channels>XCMP_MAX_PIXELS_BYTES)return 0;
    std::unique_ptr<Tables> storage(new(std::nothrow) Tables{});
    if(!storage)return 0;
    auto &tables=*storage;
    const B *p=src,*end=src+len;
    for(auto &t:tables)if(!read_table(t,p,end))return 0;
    if(end-p<4)return 0;
    U state=0;
    for(int j=0;j<4;++j)state=(state<<8)|*p++;
    if(state<L||state>=L*256u)return 0;
    size_t plane=w*h,i=0;
    for(unsigned c=0;c<channels;++c)
        for(size_t y=0;y<h;++y)
            for(size_t x=0;x<w;++x,++i){
                auto &t=tables[ctx(out+i,x,y,w,plane,c)];
                U z=state&(M-1),sym=t.symbol[z],f=t.f[sym];
                if(!f)return 0;
                out[i]=B(sym);
                state=f*(state>>SCALE)+z-t.base[sym];
                while(state<L){
                    if(p==end)return 0;
                    state=(state<<8)|*p++;
                }
            }
    return state==L && p==end;
}

// R16. Satırdaki ardışık iki hata baytı bir big-endian sözcüktür.
// 12 bitlik bölümün üst baytı, 4 bit kalan ve kalana bağlı alt bölüm.
// Tek kalan son bayt yalnızca ilk tablodan geçer.
namespace {
struct Event { B group, value; };
constexpr size_t span = 8;
constexpr U flag_base = 4*K;
constexpr U flag_groups = 3*3*3;
static_assert(2*(flag_base+flag_groups) <= 256);
template<bool blocks>
using PairTables = std::array<Table, flag_base + (blocks ? flag_groups : 0)>;

inline bool zero_block(const B *p) {
    static constexpr B zero[span]{};
    return std::memcmp(p, zero, span) == 0;
}

// The near edge of each neighbor helps distinguish a flat area from a boundary.
// The green plane is already available when coding either color difference.
inline U flag_group(const B *p, size_t x, size_t y, size_t w, size_t plane, unsigned c) {
    U left = x ? (zero_block(p-span) ? 2 : !p[-1]) : 0;
    U up = y ? (zero_block(p-w) ? 2 : !*(p-w)) : 0;
    U green = (c == 1 || c == 2) ? (zero_block(p-c*plane) ? 2 : 1) : 0;
    return flag_base + left + 3*up + 9*green;
}

inline U low_group(U k, U remainder){return 2*K+k+(remainder>=4?K:0);}
bool valid_shape(size_t w,size_t h,unsigned c){
    return w&&h&&w<=65535&&h<=65535&&c&&c<=4&&uint64_t(w)*h*c<=XCMP_MAX_PIXELS_BYTES;
}
}
#include "r16_tables.hpp"

// Normalized state < f*2^19, f <= 4096, so state < 2^31. Rounding
// 2^43/f upwards adds < 2^-12 to state/f, strictly less than 1/f.
// The integer quotient is exact and the product stays below 2^63.
static constexpr auto reciprocals(){
    std::array<uint64_t,M+1> inv{};
    for(U f=1;f<=M;++f)inv[f]=((uint64_t(1)<<43)+f-1)/f;
    return inv;
}
static constexpr auto inverse_freq=reciprocals();

#include "r16_bands.hpp"

template<bool lean=false, bool blocks=false>
static size_t encode_pairs(const B*src,size_t w,size_t h,unsigned channels,B*out,size_t cap,int *packed) try{
    if(!valid_shape(w,h,channels))return 0;
    size_t plane=w*h,n=plane*channels;
    std::unique_ptr<PairTables<blocks>> storage(new(std::nothrow) PairTables<blocks>{});
    if(!storage)return 0;
    auto &tables=*storage;
    static_assert(!blocks || lean);
    std::vector<B> flags;
    if constexpr(blocks)flags.reserve((w/span)*h*channels);
    std::vector<Event> events;
    std::vector<B> context;
    if constexpr(lean)context.reserve(n);
    else events.reserve(n+(w/2)*h*channels);
    auto add=[&](U k,B v){
        if constexpr(!lean)events.push_back({B(k),v});
        ++tables[k].f[v];
    };
    for(unsigned c=0;c<channels;++c)
        for(size_t y=0;y<h;++y)
            for(size_t x=0;x<w;x+=2){
                const B* p=src+c*plane+y*w+x;
                if constexpr(blocks) {
                    if (x%span == 0 && x+span <= w) {
                        U group = flag_group(p,x,y,w,plane,c);
                        bool zero = zero_block(p);
                        add(group,zero);
                        // Keep the binary value and table index in one byte for reverse coding.
                        flags.push_back(B(2*group + zero));
                        if (zero) {
                            x += span-2;
                            continue;
                        }
                    }
                }
                U first=ctx(p,x,y,w,plane,c);
                if constexpr(lean)context.push_back(B(first));
                if(x+1==w){add(first,p[0]);break;}
                U word=(U(p[0])<<8)|p[1], q=word>>4, r=word&15;
                add(first,q>>4);
                U k=ctx(p+1,x+1,y,w,plane,c);
                if constexpr(lean)context.push_back(B(k));
                add(K+k,r);
                add(low_group(k,r),q&15);
            }
    std::vector<B> buf;buf.reserve(n+512);
    for(auto &t:tables)write_table(t,buf);
    if constexpr(blocks) {
        auto compact=pack_tables(tables);
        buf.assign(compact.begin(),compact.end());
    } else if(packed){
        auto compact=pack_tables(tables);
        *packed=compact.size()<buf.size();
        if(*packed)buf.assign(compact.begin(),compact.end());
    }
    const size_t offset=buf.size();
    U state=L;
    auto emit=[&](U group,U symbol){
        const auto &t=tables[group];
        const U f=t.f[symbol];
        while(state>=((L>>SCALE)<<8)*f){buf.push_back(B(state));state>>=8;}
        U quotient;
        if constexpr(lean){
            quotient=U((uint64_t(state)*inverse_freq[f])>>43);
        }else quotient=state/f;
        state=(quotient<<SCALE)+(state-quotient*f)+t.base[symbol];
    };
    if constexpr(lean){
        // Skipped blocks consume a flag but no literal contexts.
        size_t cursor = context.size();
        for(size_t end=n;end;end-=w){
            size_t i=end;
            if(w&1){--i;emit(context[--cursor],src[i]);}
            auto pair = [&] {
                i-=2;
                U k=context[--cursor], r=src[i+1]&15;
                emit(low_group(k,r),src[i+1]>>4);
                emit(K+k,r);
                emit(context[--cursor],src[i]);
            };
            if constexpr(blocks) {
                const size_t start = end-w;
                while (i > end - (w % span)) pair();
                while (i > start) {
                    B flag = flags.back();
                    flags.pop_back();
                    if (flag & 1) i -= span;
                    else for (size_t j=0; j<span/2; ++j) pair();
                    emit(flag >> 1, flag & 1);
                }
            } else {
                while (i > end-w) pair();
            }
        }
    }else{
        for(auto it=events.rbegin();it!=events.rend();++it)emit(it->group,it->value);
    }
    for(int b=0;b<4;b++){buf.push_back(B(state));state>>=8;}
    if(buf.size()>cap)return 0;
    std::reverse(buf.begin()+offset,buf.end());
    std::memcpy(out,buf.data(),buf.size());
    return buf.size();
}catch(...){return 0;}

template<bool blocks=false>
static int decode_pairs(const B*src,size_t len,size_t w,size_t h,unsigned channels,B*out,bool packed){
    if(!valid_shape(w,h,channels))return 0;
    std::unique_ptr<PairTables<blocks>> storage(new(std::nothrow) PairTables<blocks>{});
    if(!storage)return 0;
    auto &tables=*storage;
    const B *p=src,*end=src+len;
    if(packed){
        if(!unpack_tables(tables,p,end))return 0;
    }else{
        for(auto &t:tables)if(!read_table(t,p,end))return 0;
    }
    if(end-p<4)return 0;
    U state=0;
    for(int j=0;j<4;++j)state=(state<<8)|*p++;
    if(state<L||state>=L*256u)return 0;
    auto next=[&](U k,B &v){
        auto &t=tables[k];
        U z=state&(M-1),s=t.symbol[z],f=t.f[s];
        if(!f||(k>=K&&s>=16))return false;
        v=B(s);
        state=f*(state>>SCALE)+z-t.base[s];
        while(state<L){
            if(p==end)return false;
            state=(state<<8)|*p++;
        }
        return true;
    };
    size_t plane=w*h;
    for(unsigned c=0;c<channels;++c)
        for(size_t y=0;y<h;++y)
            for(size_t x=0;x<w;x+=2){
                B *a=out+c*plane+y*w+x;
                if constexpr(blocks) {
                    if (x%span == 0 && x+span <= w) {
                        B zero;
                        if (!next(flag_group(a,x,y,w,plane,c),zero) || zero>1) return 0;
                        if (zero) {
                            std::memset(a,0,span);
                            x += span-2;
                            continue;
                        }
                    }
                }
                if(!next(ctx(a,x,y,w,plane,c),a[0]))return 0;
                if(x+1==w)break;
                U k=ctx(a+1,x+1,y,w,plane,c);
                B r,lo;
                if(!next(K+k,r)||!next(low_group(k,r),lo))return 0;
                a[1]=B((lo<<4)|r);
            }
    return state==L&&p==end;
}

namespace xcmp {
// Avoid paying for a flag model when zero blocks are scarce or nearly universal.
bool use_zero_blocks(const B *data, size_t size, size_t width) {
    if (!width) return false;
    const size_t blocks = (size/width)*(width/span);
    if (blocks < 128) return false;
    const size_t threshold = std::max<size_t>(64, blocks/256);
    size_t hits = 0, misses = 0;
    for (size_t row = 0; row < size; row += width) {
        for (size_t x = 0; x+span <= width; x += span) {
            if (zero_block(data+row+x)) ++hits;
            else ++misses;
            if (hits >= threshold && misses >= threshold) return true;
        }
    }
    return false;
}

size_t encode_zero_blocks(const B *src, size_t w, size_t h, unsigned c, B *out, size_t cap) {
    return encode_pairs<true,true>(src,w,h,c,out,cap,nullptr);
}

int decode_zero_blocks(const B *src, size_t len, size_t w, size_t h, unsigned c, B *out) {
    return decode_pairs<true>(src,len,w,h,c,out,true);
}
}

extern "C" size_t r16_encode(const B*src,size_t w,size_t h,unsigned c,B*out,size_t cap){
    return encode_pairs(src,w,h,c,out,cap,nullptr);
}
extern "C" size_t r16_table_encode(const B*src,size_t w,size_t h,unsigned c,B*out,size_t cap,int *packed){
    return encode_pairs(src,w,h,c,out,cap,packed);
}
extern "C" size_t r16_lean_encode(const B*src,size_t w,size_t h,unsigned c,B*out,size_t cap,int *packed){
    return encode_pairs<true>(src,w,h,c,out,cap,packed);
}
extern "C" int r16_decode(const B*src,size_t len,size_t w,size_t h,unsigned c,B*out){
    return decode_pairs(src,len,w,h,c,out,false);
}
extern "C" int r16_table_decode(const B*src,size_t len,size_t w,size_t h,unsigned c,B*out){
    return decode_pairs(src,len,w,h,c,out,true);
}

// Önceki libfilters.so kullanıcıları için aynı C giriş noktaları.
extern "C" size_t px_encode(const B* src,size_t w,size_t h,unsigned c,B* out,size_t cap){
    return r8_encode(src,w,h,c,out,cap);
}
extern "C" int px_decode(const B* src,size_t len,size_t w,size_t h,unsigned c,B* out){
    return r8_decode(src,len,w,h,c,out);
}
extern "C" size_t b16_encode(const B* src,size_t w,size_t h,unsigned c,B* out,size_t cap){
    return r16_encode(src,w,h,c,out,cap);
}
extern "C" int b16_decode(const B* src,size_t len,size_t w,size_t h,unsigned c,B* out){
    return r16_decode(src,len,w,h,c,out);
}

size_t xcmp_r16_bound(size_t w,size_t h,unsigned c){
    if(!valid_shape(w,h,c) || c==2)return 0;
    // At most two bytes per event, plus sparse tables and final state.
    return 3*w*h*c+65536;
}
size_t xcmp_r16_encode(const B* src,size_t w,size_t h,unsigned c,B* dst,size_t cap){
    if(!src || !dst || !xcmp_r16_bound(w,h,c))return 0;
    return r16_encode(src,w,h,c,dst,cap);
}
int xcmp_r16_decode(const B* src,size_t len,size_t w,size_t h,unsigned c,B* dst,size_t cap){
    if(!src || !dst || !xcmp_r16_bound(w,h,c) || cap<w*h*c || len>xcmp_r16_bound(w,h,c))return 0;
    return r16_decode(src,len,w,h,c,dst);
}
