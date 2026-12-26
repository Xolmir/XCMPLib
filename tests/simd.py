# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# simd.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Bit düzeni ve kuyruk testleri. AVX2 ve skaler kipler ayrı süreçlerde açılır."""
import os, sys, subprocess as sp, ctypes as ct, random, tempfile
from pathlib import Path
import media
rng=random.Random(917)
exe=media.EXE

def eq(a,b):
    if a!=b:raise AssertionError('Farklı sonuç')

def kernels():
    lib=media._lib
    if not lib:raise RuntimeError('make all gerekli')
    eq(lib.manual_avx2(),int(os.environ['COMPACT_SIMD'] in ('avx2','avx512bw')))
    for i in range(1,144):
        for mode,w,h,size in [(1,0,0,i*2),(2,i,3,i*9),(3,2*i,2,i*24)]:
            d=rng.randbytes(size)
            y=media.transform(d,mode,w,h,False)
            eq(y,media.python_transform(d,mode,w,h,False))
            eq(media.transform(y,mode,w,h,True),d)
        src=rng.randbytes(i)
        out=ct.create_string_buffer(i+4)
        lib.pack_remainders(src,out,i//4)
        eq(out.raw[:i//4],bytes((src[j+1]&15)*16+(src[j+3]&15) for j in range(0,i//4*4,4)))
        if not lib.manual_avx2():continue
        for fn in ('xor_mini','delta_mini','mtf_forward'):
            f=getattr(lib,fn)
            f.argtypes=[ct.c_char_p,ct.c_void_p,ct.c_size_t];f.restype=None
            f(src,out,i)
            l=list(range(256))
            y=bytearray()
            for j,x in enumerate(src):
                if fn=='xor_mini': v=x if j<2 or j==i-1 and i%2 else x^src[j-2]
                elif fn=='delta_mini':v=media.zig(x-(src[j-1] if j else 0),8)
                else:
                    v=l.index(x);l.insert(0,l.pop(v))
                y.append(v)
            eq(out.raw[:i],y)
        for n in (16,32,64):
            d=rng.randbytes(n)
            m=(ct.c_uint*4)()
            lib.mini_range(d,n,*(ct.byref(m,4*j) for j in range(4)))
            q=[d[j]*16+(d[j+1]>>4) for j in range(0,n,2)]
            eq(list(m),[min(d),max(d),min(q),max(q)])
            for shift in (0,4):
                b=ct.create_string_buffer(n+2)
                if shift:b[0]=b'\xa0'
                lib.copy_bits(b,d,n,shift)
                expected=((10<<(n*8)|int.from_bytes(d,'big'))<<4).to_bytes(n+1,'big') if shift else d
                eq(b.raw,expected.ljust(n+2,b'\0'))
    print(os.environ['COMPACT_SIMD'],'429 medya dönüşümü OK')

def main():
    env = {}
    for name in ('scalar','neon','sse2','ssse3','avx2','avx512bw','invalid'):
        choice = dict(os.environ, COMPACT_SIMD=name)
        actual = sp.check_output([exe,'--simd'],env=choice,text=True).strip()
        if actual != name:
            eq(actual, 'scalar')
            continue
        env[name] = choice
        sp.run([sys.executable,__file__,'kernels'],env=choice,check=True)
    if 'avx2' not in env:
        return
    with tempfile.TemporaryDirectory() as t:
        src,pkt,back=(Path(t)/k for k in 'abc')
        for size in [1,15,16,31,32,33,65,511,4099,65537]:
            data=(rng.randbytes(75)+b'abc'*60)*(size//255+1)
            from PIL import Image
            shape=(257,257) if size==65537 else (size,1)
            pixels=(data*2)[:shape[0]*shape[1]]
            Image.frombytes('L',shape,pixels).save(src,'PNG')
            packets=[]
            for k,other in [('avx2','scalar'),('scalar','avx2')]:
                sp.run([exe,'-e','-m','a16',src,pkt],env=env[k],check=True,stdout=sp.DEVNULL)
                packets.append(pkt.read_bytes())
                sp.run([exe,'-d',pkt,back],env=env[other],check=True,stdout=sp.DEVNULL)
                with Image.open(back) as image:
                    eq(image.tobytes(),pixels)
                pkt.unlink()
                back.unlink()
            eq(*packets)
    print('10 çapraz paket testi OK')

if __name__=='__main__':
    if len(sys.argv)>1:kernels()
    else:main()
