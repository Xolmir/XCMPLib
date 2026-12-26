// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * r16_tables.hpp
 *   Pack and restore normalized R16 frequency tables.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

// R16 compact table stream. MSB first, zero-padded once after all tables.
// The final nonzero frequency follows from the fixed sum of 4096.
#pragma once
namespace {
struct BitWriter {
    std::vector<B> bytes;
    unsigned bit = 0;
    void put(U x, unsigned width){
        while(width){
            if(!bit)bytes.push_back(0);
            bytes.back() |= ((x >> --width) & 1) << (7-bit);
            bit = (bit+1)&7;
        }
    }
    void gamma(U x){
        unsigned order = 31-__builtin_clz(x);
        put(x,2*order+1);
    }
};
struct BitReader {
    const B *p, *end;
    unsigned bit = 0;
    bool get(unsigned width,U &x){
        x=0;
        while(width--){
            if(p==end)return false;
            x=2*x+((*p>>(7-bit))&1);
            if(++bit==8){++p;bit=0;}
        }
        return true;
    }
    bool gamma(U &x){
        U b,tail;
        for(unsigned order=0;order<=13;++order){
            if(!get(1,b))return false;
            if(b){
                if(!get(order,tail))return false;
                x=(1u<<order)+tail;
                return true;
            }
        }
        return false;
    }
};
U diff_code(int d){return d<0 ? -2*d : 2*d+1;}

// An alphabet of 2^b symbols needs b+1 bits for the used-symbol count.
constexpr unsigned symbol_bits(U group, U contexts) {
    return group < contexts ? 8 : group < 4*contexts ? 4 : 1;
}

template<U contexts=K, class Model>
std::vector<B> pack_tables(const Model &tables){
    BitWriter bits;
    for(U k=0;k<tables.size();++k){
        const auto &t=tables[k];
        const U limit = 1u << symbol_bits(k, contexts);
        U used=0,direct=0,delta=0;
        int prev=1;
        for(U i=0;i<limit;++i)if(t.f[i]){
            ++used;
            if(t.base[i]+t.f[i]<M){
                direct+=31-__builtin_clz(t.f[i]);
                delta+=31-__builtin_clz(diff_code(int(t.f[i])-prev));
                prev=t.f[i];
            }
        }
        bits.put(used,symbol_bits(k, contexts)+1);
        if(used>1)bits.put(delta<direct,1);
        U next=0;
        prev=1;
        for(U i=0;i<limit;++i)if(t.f[i]){
            bits.gamma(i-next+1);
            next=i+1;
            if(--used){
                bits.gamma(delta<direct ? diff_code(int(t.f[i])-prev) : t.f[i]);
                prev=t.f[i];
            }
        }
    }
    return std::move(bits.bytes);
}

template<U contexts=K, class Model>
bool unpack_tables(Model &tables,const B *&p,const B *end){
    BitReader bits{p,end};
    for(U k=0;k<tables.size();++k){
        auto &t=tables[k];
        const U limit = 1u << symbol_bits(k, contexts);
        U used,delta=0,next=0,pos=0;
        int prev=1;
        if(!bits.get(symbol_bits(k, contexts)+1,used) || used>limit)return false;
        if(used>1 && !bits.get(1,delta))return false;
        while(used){
            --used;
            U gap;
            if(!bits.gamma(gap) || gap>limit-next)return false;
            next+=gap;
            U sym=next-1;
            int freq=M-pos;
            if(used){
                U x;
                if(!bits.gamma(x))return false;
                freq=delta ? prev+((x&1) ? int(x/2) : -int(x/2)) : int(x);
                if(freq<=0 || U(freq)>M-pos-used)return false;
            }
            t.f[sym]=freq;
            t.base[sym]=pos;
            std::memset(t.symbol+pos,sym,freq);
            pos+=freq;
            prev=freq;
        }
    }
    U padding;
    if(bits.bit && (!bits.get(8-bits.bit,padding) || padding))return false;
    p=bits.p;
    return true;
}
}
