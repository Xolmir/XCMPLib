// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * compact.cpp
 *   Select CMT2 block codecs, decode block trees and dispatch CLI commands.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#include "manual.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
using namespace std;
using Byte=uint8_t;
using Data=vector<Byte>;
using U=uint64_t;
constexpr size_t BLOCK=65536;
constexpr size_t MAX_FILE_BYTES = 512u << 20;
void require(bool x){if(!x)throw runtime_error("Geçersiz paket, dosya veya geri açma hatası");}
int width(U x){int n=0;while(x){++n;x>>=1;}return n;}
U power(int a,int n){U x=1;while(n--)x*=a;return x;}
struct Writer{
    Data d;size_t pos=0;
    void put(U v,int n){
        while(n){
            int room=8-int(pos%8),use=min(room,n);
            if(room==8)d.push_back(0);
            n-=use;
            d.back()|=Byte(((v>>n)&((1u<<use)-1))<<(room-use));
            pos+=use;
        }
    }
};
struct Reader{
    const Data &d;size_t pos=0;
    U get(int n){
        U v=0;
        while(n){
            require(pos/8<d.size());
            int room=8-int(pos%8),use=min(room,n);
            v=(v<<use)|((d[pos/8]>>(room-use))&((1u<<use)-1));
            pos+=use;n-=use;
        }
        return v;
    }
    void align(){if(pos%8)require(get(8-int(pos%8))==0);}
};
// 32 bitlik aritmetik kod. Son durumun tamamını yazarak akışı
// kendiliğinden sonlandırır. Okuyucu sonraki alanın sınırında durur.
struct Range{
    static constexpr U half=U(1)<<31,q=half/2;
    U lo=0,hi=2*half-1,code=0;
    int pending=0;
    Writer *w=nullptr;Reader *r=nullptr;
    explicit Range(Writer &out):w(&out){}
    explicit Range(Reader &in):code(in.get(32)),r(&in){}
    void emit(int bit){
        w->put(bit,1);
        while(pending){w->put(bit^1,1);--pending;}
    }
    U value(U total)const{
        require(code>=lo&&code<=hi);
        return ((code-lo+1)*total-1)/(hi-lo+1);
    }
    void step(U a,U b,U total){
        require(a<b&&b<=total);
        U span=hi-lo+1;
        hi=lo+span*b/total-1;lo+=span*a/total;
        for(;;){
            U sub;
            if(hi<half){sub=0;if(w)emit(0);}
            else if(lo>=half){sub=half;if(w)emit(1);}
            else if(lo>=q&&hi<3*q){sub=q;if(w)++pending;}
            else break;
            lo=2*(lo-sub);hi=2*(hi-sub)+1;
            if(r)code=2*(code-sub)+r->get(1);
        }
    }
    bool flag(bool hit,U h,U total){
        if(r)hit=value(total)<h;
        if(hit)step(0,h,total);else step(h,total,total);
        return hit;
    }
    int uniform(int x,int n){
        if(r)x=int(value(n));
        step(x,x+1,n);return x;
    }
    void finish(){
        if(w){emit(int(lo>>31));w->put(lo,31);}
        else require(code==lo);
    }
};
using Row=array<int,8>;
struct Model{
    Row f[8]{},order[8]{};
    Model(){for(auto &row:order)for(int i=0;i<8;i++)row[i]=i;}
    // Eşit frekansta küçük B önde. Yalnızca çözülen çiftlerden güncelle.
    void learn(int a,int b){
        ++f[a][b];auto &row=order[a];int i=0;
        while(row[i]!=b)++i;
        while(i && (f[a][row[i-1]]<f[a][b]||
              (f[a][row[i-1]]==f[a][b]&&row[i-1]>b))){
            swap(row[i-1],row[i]);--i;
        }
    }
    int rank(int a,int b)const{
        int i=0;while(order[a][i]!=b)++i;return i;
    }
    // Bir satırın dışında kalan 2 ya da 1 bölgeyi bit maskesiyle tanımla.
    // Kapsanan ve dışarıda kalan grupların kendi iç sırası sayısaldır.
    void setrow(int a,int mask){
        int i=0;
        for(int j=0;j<2;j++)for(int b=0;b<8;b++)
            if(((mask>>b)&1)==j)order[a][i++]=b;
    }
};
vector<int> masks(int k){
    vector<int> v;
    for(int x=0;x<256;x++){
        int n=0;for(int y=x;y;y>>=1)n+=y&1;
        if(n==8-k)v.push_back(x);
    }
    return v;
}
// 1/2 = 5 trit veya 16 yedili basamak. 3/4 = aritmetik.
// 5/6 = geçmişten öğrenilen, tablosu pakette taşınmayan model.
// Tek sayılı modlar k=6, çift sayılı olanlar k=7.
Data encode(const Data &d,int mode,int &hits,size_t &nbits){
    Writer w;w.put(mode,8);int n=int(d.size()/4),k=mode%2?6:7;
    Model m;hits=0;
    for(int i=0;i<n;i++){
        int a=d[4*i]>>5,b=d[4*i+2]>>5;
        w.put(d[4*i],8);w.put(d[4*i+1],8);
        w.put(d[4*i+2]&31,5);w.put(d[4*i+3],8);
        if(mode<=4)m.learn(a,b);
    }
    if(mode<=4){
        auto v=masks(k);U id=0;
        for(int a=0;a<8;a++){
            int mask=0;
            for(int j=k;j<8;j++)mask|=1<<m.order[a][j];
            id=id*v.size()+size_t(find(v.begin(),v.end(),mask)-v.begin());
            m.setrow(a,mask);
        }
        w.put(id,k==6?39:24);
        for(int i=0;i<n;i++)hits+=m.rank(d[4*i]>>5,d[4*i+2]>>5)<k;
        w.put(n-hits,width(U(n)*(8-k)/8));
    }
    Range ac(w);int left=hits;
    vector<int> digits;
    for(int i=0;i<n;i++){
        int a=d[4*i]>>5,b=d[4*i+2]>>5,x=m.rank(a,b);
        bool hit=x<k;
        if(mode<=4){ac.flag(hit,left,n-i);left-=hit;}
        else{ac.flag(hit,2*hits+1,2*i+2);hits+=hit;m.learn(a,b);}
        if(mode>=3)ac.uniform(hit?x:x-k,hit?k:8-k);
        else digits.push_back(x);
    }
    ac.finish();
    if(mode<=2){
        int radix=k==6?3:7,chunk=k==6?5:16;
        U num=0;int cnt=0;
        for(int x:digits){
            if(x<k){
                if(k==6){w.put(x&1,1);x>>=1;}
                num=num*radix+x;
                if(++cnt==chunk){w.put(num,width(power(radix,cnt)-1));num=0;cnt=0;}
            }else if(k==6)w.put(x-k,1);
        }
        w.put(num,width(power(radix,cnt)-1));
    }
    for(size_t j=size_t(n)*4;j<d.size();j++)w.put(d[j],8);
    nbits=w.pos;return std::move(w.d);
}
Data decode(Reader &in,size_t len,int mode){
    Data d(len);
    if(mode==0){for(auto &x:d)x=Byte(in.get(8));return d;}
    require(mode<=6);int k=mode%2?6:7,n=int(len/4);
    Model m;
    for(int i=0;i<n;i++){
        d[4*i]=Byte(in.get(8));d[4*i+1]=Byte(in.get(8));
        d[4*i+2]=Byte(in.get(5));d[4*i+3]=Byte(in.get(8));
    }
    int left=0,seen=0;
    if(mode<=4){
        auto v=masks(k);U id=in.get(k==6?39:24);
        for(int a=7;a>=0;a--){m.setrow(a,v[id%v.size()]);id/=v.size();}
        require(id==0);
        int miss=int(in.get(width(U(n)*(8-k)/8)));
        require(miss<=n*(8-k)/8);left=n-miss;
    }
    Range ac(in);vector<int> dest;
    for(int i=0;i<n;i++){
        int a=d[4*i]>>5;bool hit;
        if(mode<=4){hit=ac.flag(false,left,n-i);left-=hit;}
        else{hit=ac.flag(false,2*seen+1,2*i+2);seen+=hit;}
        if(mode<=2){dest.push_back(hit?0:k);continue;}
        int x=ac.uniform(0,hit?k:8-k)+(hit?0:k);
        int b=m.order[a][x];d[4*i+2]|=Byte(b<<5);
        if(mode>4)m.learn(a,b);
    }
    ac.finish();
    if(mode<=2){
        int radix=k==6?3:7,chunk=k==6?5:16;
        vector<int> group;
        auto drain=[&](){
            int cnt=int(group.size());U top=power(radix,cnt),num=in.get(width(top-1));
            require(num<top);
            while(!group.empty()){
                dest[group.back()]+=int(num%radix)*(k==6?2:1);
                group.pop_back();num/=radix;
            }
        };
        for(int i=0;i<n;i++){
            bool hit=dest[i]<k;
            if(k==6)dest[i]+=int(in.get(1));
            if(hit){group.push_back(i);if(int(group.size())==chunk)drain();}
        }
        drain();
        for(int i=0;i<n;i++)d[4*i+2]|=Byte(m.order[d[4*i]>>5][dest[i]]<<5);
    }
    for(size_t j=size_t(n)*4;j<d.size();j++)d[j]=Byte(in.get(8));
    return d;
}
// Üç ek yaprak. XOR üst ve alt nibble arasındaki ilişkiyi kullanır.
// Delta önceki bayta göre mod 256 farktır. RLE sayacı 1..256 aralığındadır.
Writer extra(const Data &d,int mode){
    Writer w;
    if(mode==7){
        int c[16]={};
        for(int x:d)++c[(x>>4)^(x&15)];
        int k=int(max_element(c,c+16)-c);
        bool mix=size_t(c[k])!=d.size();
        w.put(mix,1);w.put(k,4);
        for(int x:d){
            bool miss=((x>>4)^(x&15))!=k;
            if(mix)w.put(miss,1);
            if(miss)w.put(x,8);else w.put(x>>4,4);
        }
    }else if(mode==8){
        for(size_t i=0,j=0;i<d.size();i=j){
            j=i+1;
            while(j<d.size()&&j-i<256&&d[j]==d[i])++j;
            w.put(j-i-1,8);w.put(d[i],8);
        }
    }else{
        w.put(d.front(),8);
        for(size_t i=1;i<d.size();++i){
            int v=Byte(d[i]-d[i-1]);
            bool wide=(v>=8&&v<248);
            w.put(wide,1);w.put(v,wide?8:4);
        }
    }
    return w;
}
Data decodeExtra(Reader &in,size_t len,int mode){
    Data d(len);
    if(mode==7){
        bool mix=in.get(1);int k=int(in.get(4));
        for(Byte &v:d){
            if(mix && in.get(1))v=Byte(in.get(8));
            else {int a=int(in.get(4));v=Byte((a<<4)|(a^k));}
        }
    }else if(mode==8){
        for(size_t i=0;i<len;){
            size_t run=1+in.get(8);Byte v=Byte(in.get(8));require(i+run<=len);
            fill_n(d.begin()+i,run,v);i+=run;
        }
    }else{
        require(mode==9);d[0]=Byte(in.get(8));
        for(size_t i=1;i<len;i++){
            int delta=in.get(1)?int(in.get(8)):(int(in.get(4))^8)-8;
            d[i]=Byte(int(d[i-1])+delta);
        }
    }
    return d;
}
// Üst üçer bitin oluşturduğu 64 sembolü tek listede sırala.
// İlk 48 ve son 16 için hiçbir kimlik listesi dosyaya konmaz.
// Her yaprak kendi sayacıyla başlar. Öğrenme sembolden SONRA yapılır.
struct Global48{
    int order[64],rank[64],weight[64]{};
    int count=0,hits=0,topSum=48;
    Global48(){for(int i=0;i<64;i++){order[i]=rank[i]=i;weight[i]=1;}}
    void learn(int x){
        int i=rank[x];
        ++count;
        if(i<48){hits++;topSum+=2;}
        weight[x]+=2;
        for(;i>0;i--){
            int prev=order[i-1];
            if(weight[prev]>weight[x] || (weight[prev]==weight[x]&&prev<x))break;
            if(i==48)topSum+=weight[x]-weight[prev];
            order[i]=prev;rank[prev]=i;
        }
        order[i]=x;rank[x]=i;
    }
    int symbol(Range &ac,int x,bool weighted){
        int idx=rank[x];
        bool hit=ac.flag(idx<48,2*hits+1,2*count+2);
        int a=hit?0:48,b=hit?48:64;
        if(!weighted){
            int slot=ac.uniform(idx-a,b-a);
            x=order[a+slot];
        }else{
            int sum=hit?topSum:64+2*count-topSum;
            int low=0,i=a;
            if(ac.r){
                int val=int(ac.value(sum));
                while(i<b && low+weight[order[i]]<=val)low+=weight[order[i++]];
                require(i<b);x=order[i];
            }else{
                for(;i<idx;i++)low+=weight[order[i]];
            }
            ac.step(low,low+weight[x],sum);
        }
        learn(x);return x;
    }
};
Writer globalCode(const Data &d,int mode,int &hits){
    Writer w;size_t n=d.size()/4;Global48 m;
    for(size_t i=0;i<n*4;i+=4){
        w.put((d[i]&31)*256+d[i+1],13);w.put((d[i+2]&31)*256+d[i+3],13);
    }
    Range ac(w);
    for(size_t i=0;i<n*4;i+=4)m.symbol(ac,(d[i]>>5)*8+(d[i+2]>>5),mode==11);
    ac.finish();
    for(size_t j=n*4;j<d.size();j++)w.put(d[j],8);
    hits=m.hits;return w;
}
Data readGlobal(Reader &in,size_t len,int mode){
    Data d(len);Global48 m;size_t n=len/4;
    for(size_t i=0;i<n*4;i+=2){d[i]=Byte(in.get(5));d[i+1]=Byte(in.get(8));}
    Range ac(in);
    for(size_t i=0;i<n*4;i+=4){
        int x=m.symbol(ac,0,mode==11);
        d[i]|=Byte((x>>3)<<5);d[i+2]|=Byte((x&7)<<5);
    }
    ac.finish();
    for(size_t i=n*4;i<len;i++)d[i]=Byte(in.get(8));
    return d;
}

void append(Writer &to,const Data &from,size_t start,size_t count){
    Reader src{from,start};
    while(count){int k=int(min<size_t>(32,count));to.put(src.get(k),k);count-=k;}
}

extern "C" {
#define CODEC(id) int id##_write(const Byte*,int,Byte*); int id##_read(const Byte*,int,Byte*,int)
CODEC(mini); CODEC(ia); CODEC(mask); CODEC(over); CODEC(pair);
#undef CODEC
int d_write(const Byte*,int,int,Byte*);
int d_read(const Byte*,int,int,Byte*,int);
}
using Encoder=int(*)(const Byte*,int,Byte*);
using Decoder=int(*)(const Byte*,int,Byte*,int);
const Encoder enc[]={mini_write,ia_write,mask_write,over_write,pair_write};
const Decoder decoders[]={mini_read,ia_read,mask_read,over_read,pair_read};

// Miras48 uyarlaması. Her 256 B dilim için 48 kimlik korunur.
// Önceki dilimin son kullanım sırası iki tarafta da aynı şekilde kurulur.
// Değişiklik haritası yerine isabetler ve kaçışlar aritmetik olarak kodlanır.
void inherited(Range &ac,Data &d){
    array<int,64> table{},rank{};
    for(int i=0;i<64;++i)table[i]=rank[i]=i;
    unsigned hits=0,total=0;
    for(size_t p=0;p+4<=d.size();p+=256){
        array<int,64> next=table;
        for(size_t i=p;i+4<=min(d.size(),p+256);i+=4){
            int x=(d[i]>>5)*8+(d[i+2]>>5);
            bool ok=ac.flag(rank[x]<48,2*hits+1,2*total+2);
            int start=ok?0:48;
            x=table[start+ac.uniform(rank[x]-start,ok?48:16)];
            if(ac.r){d[i]|=Byte((x>>3)<<5);d[i+2]|=Byte((x&7)<<5);}
            auto it=find(next.begin(),next.end(),x);
            rotate(next.begin(),it,it+1);
            hits+=ok;++total;
        }
        table=next;
        for(int j=0;j<64;++j)rank[table[j]]=j;
    }
    ac.finish();
}
// Üst iki bit grubu ile kalan iki bitin uyarlamalı geçiş matrisi.
// Bağlam yalnızca daha önce çözülmüş nibble'lardan hesaplanır.
void transitions(Range &ac,Data &d){
    unsigned counts[17][16]{};
    int last=16;
    for(auto &x:d){
        int out=0;
        for(int shift:{4,0}){
            auto row=counts[last];
            unsigned sum=16,low=0;
            for(int j=0;j<16;++j)sum+=2*row[j];
            int sym=(x>>shift)&15;
            if(ac.r){
                U y=ac.value(sum);
                sym=0;
                while(low+2*row[sym]+1<=y)low+=2*row[sym++]+1;
            }else for(int j=0;j<sym;++j)low+=2*row[j]+1;
            ac.step(low,low+2*row[sym]+1,sum);
            ++row[sym];last=sym;out=16*out+sym;
        }
        x=Byte(out);
    }
    ac.finish();
}

// Bir önceki baytın aynı olduğu son 32 konumu zincirle.
// Altı bayta kadar eşleşen son ekler birer geçiş satırı oluşturur.
// Açıcı yalnızca geri kurduğu öneki kullanarak aynı satırları bulur.
void byteContext(Range &ac,Data &d){
    const bool fast=!ac.r && manual_avx2();
    array<int,256> head{},global{};
    vector<int> prev(d.size());
    int freq[7][256]{},keys[7][32]{};
    for(int pos=0;pos<int(d.size());++pos){
        int used[7]{};
        uint8_t excluded[256]{};
        if(pos){
            int j=head[d[pos-1]];
            for(int count=0;j&&count<32;j=prev[j],++count){
                for(int k=1;k<=6&&k<=j&&d[pos-k]==d[j-k];++k){
                    int x=d[j];
                    if(!freq[k][x]++)keys[k][used[k]++]=x;
                }
            }
        }
        int symbol=d[pos],left=256;
        bool found=false;
        for(int k=6;k>=1;--k){
            int ways=0,weight=0;
            for(int i=0;i<used[k];++i){
                int x=keys[k][i];
                if(!excluded[x]){++ways;weight+=2*freq[k][x]-1;}
            }
            if(!weight)continue;
            int total=weight+(ways==left?0:ways);
            int target=ac.r?int(ac.value(total)):0,low=0;
            for(int i=0;i<used[k];++i){
                int x=keys[k][i];
                if(excluded[x])continue;
                int end=low+2*freq[k][x]-1;
                if(ac.r?target<end:symbol==x){
                    ac.step(low,end,total);symbol=x;found=true;break;
                }
                excluded[x]=true;--left;low=end;
            }
            if(found)break;
            ac.step(weight,total,total);
        }
        if(!found && fast){
            int total,low;
            context_bounds(global.data(),excluded,symbol,&total,&low);
            ac.step(low,low+2*global[symbol]+1,total);
            found=true;
        }
        if(!found){
            int total=0;
            for(int x=0;x<256;++x)if(!excluded[x])total+=2*global[x]+1;
            int target=ac.r?int(ac.value(total)):0,low=0;
            for(int x=0;x<256;++x)if(!excluded[x]){
                int end=low+2*global[x]+1;
                if(ac.r?target<end:symbol==x){
                    ac.step(low,end,total);symbol=x;found=true;break;
                }
                low=end;
            }
            require(found);
        }
        for(int k=1;k<=6;++k)
            for(int i=0;i<used[k];++i)freq[k][keys[k][i]]=0;
        if(pos){
            int &h=head[d[pos-1]];
            prev[pos]=h;h=pos;
        }
        d[pos]=Byte(symbol);++global[symbol];
    }
    ac.finish();
}

bool native(int m){return (m>=12&&m<=16)||m>=20;}
int writeNative(int m,const Data &d,Data &buf){
    if(m>=20)return d_write(d.data(),int(d.size()),m,buf.data());
    return enc[m-12](d.data(),int(d.size()),buf.data());
}
Data readLeaf(Reader &in,size_t n,int m){
    if(m<=6)return decode(in,n,m);
    if(m<=9)return decodeExtra(in,n,m);
    if(m<=11)return readGlobal(in,n,m);
    Data d(n);
    if(m==17){
        size_t k=n/4*4;
        for(size_t i=0;i<k;i+=2){d[i]=Byte(in.get(5));d[i+1]=Byte(in.get(8));}
        Range ac(in);inherited(ac,d);
        for(size_t i=k;i<n;i++)d[i]=Byte(in.get(8));
    }else if(m==18){
        bool bytes=in.get(1);Range ac(in);
        if(bytes)byteContext(ac,d);else transitions(ac,d);
    }else if(m==19){
        fill(d.begin(),d.end(),Byte(in.get(8)));
    }else{
        if(m==24)require(n==BLOCK);
        size_t size=m==24?65535:1+in.get(width(n-1));
        require(size<=n && n>=4);
        Data buf(size);
        for(auto &x:buf)x=Byte(in.get(8));
        int ok=m>=20?d_read(buf.data(),size,m,d.data(),n):decoders[m-12](buf.data(),size,d.data(),n);
        require(ok==1);
    }
    return d;
}

struct Settings{
    size_t limit=256;
    bool verify=false,trace=false,a16=false;
    array<U,32> checked{};
};
struct Plan{Writer stream;};
// Bölen bir düğüm 1 bit, yaprak 1 + 5 bit. Bayta hizalama yalnız kökte.
// Karşılaştırılan uzunluklar tahmin değil, çıktıdaki gerçek bit sayılarıdır.
Plan solve(const Data &d,Settings &cfg){
    const size_t n=d.size();
    int winner=0;
    Writer best;
    auto offer=[&](int m,const Data &buf,size_t skip,size_t count){
        const int lenbits=(native(m)&&m!=24)?width(n-1):0;
        if(!cfg.verify && m && 6+lenbits+count>=best.pos)return;
        Writer w;
        w.put(1,1);w.put(m,5);
        if(lenbits)w.put(count/8-1,lenbits);
        append(w,buf,skip,count);
        if(cfg.verify){
            Reader r{w.d,6};
            try{
                Data got=readLeaf(r,n,m);
                require(got==d && r.pos==w.pos);
            }catch(...){cerr<<"Doğrulama hatası m="<<m<<" n="<<n<<"\n";throw;}
            cfg.checked[m]++;
        }
        if(!m || w.pos<best.pos){winner=m;best=std::move(w);}
    };
    offer(0,d,0,n*8);
    bool constant=all_of(d.begin(),d.end(),[&](Byte x){return x==d[0];});
    if(constant)offer(19,d,0,8);
    if(cfg.a16){
        // Yalnızca filtrelenmiş görüntüye uygun 0, 19 ve 31. Mevcut açıcıyla uyumlu.
        if(!constant && n>=4){
            static Data result(BLOCK);
            int used=writeNative(31,d,result);
            if(used>0 && used<=int(n))offer(31,result,0,8*used);
        }
        return Plan{std::move(best)};
    }
    if(n>=4 && (!constant||cfg.verify)){
        for(int m=1;m<=11;m++){
            int h=0;
            if(m<=6){
                size_t bits=0;Data z=encode(d,m,h,bits);
                offer(m,z,8,bits-8);
            }else{
                Writer z=m<=9?extra(d,m):globalCode(d,m,h);
                offer(m,z.d,0,z.pos);
            }
        }
        for(int m:{17,18}){
            Writer w;Data tmp=d;
            if(m==17){
                size_t k=n/4*4;
                for(size_t i=0;i<k;i+=2)w.put(256*(d[i]&31)+d[i+1],13);
                Range ac(w);inherited(ac,tmp);
                for(size_t i=k;i<n;i++)w.put(d[i],8);
            }else{
                w.put(0,1);Range ac(w);transitions(ac,tmp);
                offer(m,w.d,0,w.pos);
                w=Writer();w.put(1,1);Range ctx(w);byteContext(ctx,tmp);
            }
            offer(m,w.d,0,w.pos);
        }
        static Data tmp(BLOCK);
        for(int m=12;m<=31;m++){
            if(!native(m))continue;
            if(m==24 && (n!=BLOCK || (!cfg.verify && best.pos<=6+65535*8)))continue;
            int size=writeNative(m,d,tmp);
            if(size>0 && size<=int(n))offer(m,tmp,0,8*size);
        }
    }
    Plan plan{std::move(best)};
    if(n>=2*cfg.limit && winner!=19){
        auto mid=d.begin()+n/2;
        auto l=solve(Data(d.begin(),mid),cfg);
        auto r=solve(Data(mid,d.end()),cfg);
        if(1+l.stream.pos+r.stream.pos<plan.stream.pos){
            plan.stream=Writer();
            plan.stream.put(0,1);
            for(auto *child:{&l,&r})append(plan.stream,child->stream.d,0,child->stream.pos);
        }
    }
    return plan;
}

struct Stats{array<U,32> leaves{},bytes{};bool trace=false, image=false;};
Data readTree(Reader &in,size_t n,size_t offset,Stats &stats){
    size_t start=in.pos;
    if(in.get(1)){
        int m=int(in.get(5));
        // XPXL A16 writers only emit raw, constant and adaptive leaves.
        if (stats.image) require(m == 0 || m == 19 || m == 31);
        bool byteModel=m==18 && Reader{in}.get(1);
        Data d=readLeaf(in,n,m);
        require(d.size()==n);
        ++stats.leaves[m];stats.bytes[m]+=n;
        if(stats.trace)cerr<<"offset="<<offset<<" n="<<n<<" mod="<<m<<(m==18?(byteModel?".byte":".nibble"):"")<<" bit="<<in.pos-start<<"\n";
        return d;
    }
    require(!stats.image && n>=512);
    Data a=readTree(in,n/2,offset,stats);
    Data b=readTree(in,n-n/2,offset+n/2,stats);
    a.insert(a.end(),b.begin(),b.end());return a;
}

const Data magic={'C','M','T','2'};
bool marked(const Data &d){return d.size()>=4 && equal(magic.begin(),magic.end(),d.begin());}
uint32_t crc(const Data &d){
    uint32_t c=~0u;
    for(Byte b:d){
        c^=b;
        for(int j=0;j<8;j++)c=(c>>1)^(0xedb88320u*(c&1));
    }
    return ~c;
}
Data pack(const Data &d,Settings &cfg){
    Writer frame;frame.d=magic;frame.pos=32;
    frame.put(1,8);frame.put(d.size(),64);frame.put(crc(d),32);
    Data &out=frame.d;
    for(size_t i=0;i<d.size();i+=BLOCK){
        size_t end=min(i+BLOCK,d.size());
        auto z=solve(Data(d.begin()+i,d.begin()+end),cfg);
        out.insert(out.end(),z.stream.d.begin(),z.stream.d.end());
    }
    if(out.size()<d.size()+marked(d))return std::move(out);
    if(!marked(d))return d;
    Data raw=d;raw.insert(raw.begin()+4,0);return raw;
}
Data unpack(const Data &p,Stats &stats,size_t limit=MAX_FILE_BYTES){
    if(!marked(p)){stats.bytes[0]=p.size();stats.leaves[0]=!!p.size();return p;}
    require(p.size()>=5);
    if(p[4]==0){
        Data d=p;d.erase(d.begin()+4);stats.leaves[0]=1;stats.bytes[0]=d.size();return d;
    }
    require(p[4]==1);
    Reader r{p,40};
    U size=r.get(64),checksum=r.get(32);
    require(size && size <= limit && (size-1)/BLOCK+1<=(p.size()-17)/2);
    Data d;
    while(d.size()<size){
        auto block=readTree(r,min<U>(BLOCK,size-d.size()),d.size(),stats);
        d.insert(d.end(),block.begin(),block.end());r.align();
    }
    require(r.pos/8==p.size() && checksum==crc(d));
    return d;
}
#include "a16.hpp"
#include <mutex>

namespace xcmp {
// CMT2 leaf codecs share scratch buffers.
static std::mutex scratch;

Bytes a16_encode(const Bytes &pixels) {
    std::lock_guard<std::mutex> lock(scratch);
    Settings cfg;
    cfg.a16 = true;
    return pack(pixels, cfg);
}

Bytes a16_decode(const Bytes &payload) {
    std::lock_guard<std::mutex> lock(scratch);
    Stats stats;
    stats.image = true;
    return unpack(payload, stats);
}
}
#ifdef __EMSCRIPTEN__
// A positive result is one plus the length so empty files remain valid.
extern "C" size_t xcmp_file(const Byte *src, size_t n, Byte *dst, size_t cap, int decode) try {
    constexpr size_t limit = 16u << 20;
    if (!src || !dst || n > limit + (decode != 0)) return 0;
    std::lock_guard<std::mutex> lock(xcmp::scratch);
    Data input(src, src + n);
    Stats stats;
    Settings cfg;
    Data output = decode ? unpack(input, stats, min(limit, cap)) : pack(input, cfg);
    if (output.size() > cap || (decode && output.size() > limit)) return 0;
    if (!decode && unpack(output, stats, limit) != input) return 0;
    copy(output.begin(), output.end(), dst);
    return output.size()+1;
} catch (...) { return 0; }
#endif
#ifndef XCMP_LIBRARY
#include <getopt.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "cli_io.hpp"
#include "../include/xcmplib.h"

int stream_main(int, char **);
int image_main(bool encode, bool strip, unsigned engine, const char *input, const char *output);

static int usage(ostream &out, int status) {
    out << "Usage: xcmp -e [-m r16|a16] [-s] [--] input.png output.xpxl\n"
        << "       xcmp stream-encode WIDTH HEIGHT CHANNELS [r16|a16] < raw > stream\n"
        << "       xcmp stream-decode < stream > raw\n"
        << "       xcmp -d [-s] [--] input.xpxl output.png\n"
        << "       xcmp [--min 256..65536] [--tree] [--a16] [--verify] c input packet | d packet output | test input\n"
        << "  -e, --encode         Encode a PNG image\n"
        << "  -d, --decode         Decode an XPXL image\n"
        << "  -m, --engine NAME    Select r16 (default) or a16 for encoding\n"
        << "  Use - for standard input or standard output.\n"
        << "  -s, --strip          Omit EXIF and ICC from the image output\n"
        << "  -h, --help           Show this help\n";
    return status;
}
int main(int argc,char **argv){
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    if (argc > 1 && (!std::strcmp(argv[1], "stream-encode") || !std::strcmp(argv[1], "stream-decode")))
        return stream_main(argc, argv);
    try{
        const option options[] = {
            {"encode", no_argument, nullptr, 'e'}, {"decode", no_argument, nullptr, 'd'},
            {"engine", required_argument, nullptr, 'm'}, {"help", no_argument, nullptr, 'h'},
            {"strip", no_argument, nullptr, 's'}, {"simd", no_argument, nullptr, 'S'}, {"tree", no_argument, nullptr, 't'},
            {"verify", no_argument, nullptr, 'v'}, {"min", required_argument, nullptr, 'b'},
            {"a16", no_argument, nullptr, 'a'}, {"image31", no_argument, nullptr, 'a'},
            {nullptr, 0, nullptr, 0}
        };
        Settings cfg;
        int action = 0;
        unsigned engine = 0;
        bool general = false, strip = false;
        int flag;
        while ((flag = getopt_long(argc, argv, "+edsm:h", options, nullptr)) != -1) {
            switch (flag) {
            case 'h': return usage(cout, 0);
            case 's': strip = true; break;
            case 'S':
                if (argc != 2) return usage(cerr, 1);
                cout << manual_simd_name() << "\n";
                return 0;
            case 'e': case 'd':
                if (action) return usage(cerr, 1);
                action = flag;
                break;
            case 'm':
                if (engine) return usage(cerr, 1);
                if (string(optarg) == "a16") engine = XCMP_A16;
                else if (string(optarg) == "r16") engine = XCMP_R16;
                else return usage(cerr, 1);
                break;
            case 'a': general = cfg.a16 = true; break;
            case 'v': general = cfg.verify = true; break;
            case 't': general = cfg.trace = true; break;
            case 'b': {
                general = true;
                size_t consumed;
                auto limit = stoul(optarg, &consumed);
                if (optarg[consumed] || limit < 256 || limit > BLOCK) return usage(cerr, 1);
                cfg.limit = limit;
                break;
            }
            default: return usage(cerr, 1);
            }
        }
        int i = optind;
        if ((strip && !action) || (engine && action != 'e')) return usage(cerr, 1);
        if (action) {
            if (general || argc - i != 2) return usage(cerr, 1);
            return image_main(action == 'e', strip, engine ? engine : unsigned(XCMP_R16), argv[i], argv[i+1]);
        }
        string op = i < argc ? argv[i++] : "";
        if (!((op == "test" && argc-i == 1) || ((op == "c" || op == "d") && argc-i == 2)))
            return usage(cerr, 1);
        Data input = cli::read_all(argv[i], MAX_FILE_BYTES + (op == "d"));
        if (input.size() > MAX_FILE_BYTES && !(marked(input) && input[4] == 0))
            throw runtime_error("CMT2 input exceeds 512 MiB");
        Stats stats;stats.trace=cfg.trace;
        Data out;
        if(op=="d")out=unpack(input,stats);
        else{
            out=pack(input,cfg);
            require(unpack(out,stats)==input);
        }
        if (op != "test") cli::write_all(argv[i+1], out);
        auto &report = op != "test" && cli::standard(argv[i+1]) ? cerr : cout;
        report<<"in="<<input.size()<<" out="<<out.size()<<" modes=";
        for(int m=0;m<32;m++)if(stats.leaves[m])report<<m<<"/"<<stats.leaves[m]<<"/"<<stats.bytes[m]<<",";
        report<<"\n";
        if(cfg.verify){
            report<<"verified=";
            for(int m=0;m<32;m++)if(cfg.checked[m])report<<m<<"/"<<cfg.checked[m]<<",";
            report<<"\n";
        }
        return 0;
    }catch(const exception &e){cerr<<e.what()<<"\n";return 2;}
}
#endif
