# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# media.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Apply reversible media filters and test CMT2 compression."""
import os, ctypes, argparse, struct, subprocess, tempfile, zlib
from pathlib import Path

HEADER = struct.Struct('>4sBHHQI')
KINDS = ['pcm', 'rgb', 'yuv']
EXE = Path(__file__).resolve().parents[1] / 'xcmp'

def check(ok):
    if not ok:
        raise ValueError('Invalid packet, format or size')

def zig(x, bits):
    x &= (1 << bits)-1
    if x >= (1 << (bits-1)):
        x -= 1 << bits
    return 2*x if x >= 0 else -2*x-1

def undo(x):
    return (x >> 1) ^ -(x & 1)

def audio(data, inverse):
    # 16 bit mono PCM. İkinci fark, ZigZag ve düşük/yüksek baytları ayırma.
    n = len(data)//2
    check(n*2 == len(data))
    a = b = 0
    result = bytearray(2*n)
    for i in range(n):
        pred = 2*a-b
        if inverse:
            x = (pred+undo(data[i] + 256*data[n+i])) & 65535
            result[2*i], result[2*i+1] = x & 255, x >> 8
        else:
            x = data[2*i]+256*data[2*i+1]
            e = zig(x-pred,16)
            result[i], result[n+i] = e & 255, e >> 8
        a,b = x,a
    return bytes(result)

def image(data,w,h,inverse):
    # G, R-G, B-G düzlemlerinde soldan ve üstten kestirim.
    n = w*h
    check(n>0 and len(data)==3*n)
    planes = bytearray(3*n)
    if not inverse:
        for i in range(n):
            r,g,b = data[3*i:3*i+3]
            planes[i],planes[n+i],planes[2*n+i] = g,(r-g)&255,(b-g)&255
    out = bytearray(3*n)
    for i in range(3*n):
        left = planes[i-1] if i%w else 0
        above = planes[i-w] if i%n >= w else 0
        diag = planes[i-w-1] if i%w and i%n >= w else 0
        pred = max(min(left,above),min(max(left,above),left+above-diag))
        if inverse:
            planes[i] = (pred+undo(data[i])) & 255
        else:
            out[i] = zig(planes[i]-pred,8)
    if inverse:
        for i in range(n):
            g = planes[i]
            out[3*i],out[3*i+1],out[3*i+2] = (planes[n+i]+g)&255,g,(planes[2*n+i]+g)&255
    return bytes(out)

def video(data,w,h,inverse):
    # YUV420p. İlk kare aynen, sonraki her bayt aynı konumun önceki kareden farkı.
    k = w*h*3//2
    check(k>0 and not (w%2 or h%2 or len(data)%k))
    out = bytearray(data)
    for i in range(k,len(data)):
        if inverse:
            out[i] = (out[i-k]+undo(data[i])) & 255
        else:
            out[i] = zig(data[i]-data[i-k],8)
    return bytes(out)

def python_transform(data,mode,w,h,inverse):
    if mode==1:
        return audio(data,inverse)
    if mode==2:
        return image(data,w,h,inverse)
    check(mode==3)
    return video(data,w,h,inverse)

_lib_path=EXE.with_name('libxcmplib.so')
_lib=None
if _lib_path.exists():
    _lib=ctypes.CDLL(str(_lib_path))
    _lib.media_filter.argtypes=[ctypes.c_char_p,ctypes.c_void_p,ctypes.c_size_t,
                                ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int]
    _lib.media_filter.restype=ctypes.c_int

def transform(data,mode,w,h,inverse):
    if _lib is None:
        if os.getenv('COMPACT_SIMD')=='avx2':
            raise RuntimeError('Run make to build libxcmplib.so.')
        return python_transform(data,mode,w,h,inverse)
    check(0<=w<=65535 and 0<=h<=65535 and mode in (1,2,3))
    buf=ctypes.create_string_buffer(len(data))
    check(_lib.media_filter(bytes(data),buf,len(data),mode,w,h,int(inverse))==1)
    return buf.raw

def compact(op,data,minimum=256,image31=False):
    with tempfile.TemporaryDirectory() as td:
        a,b = Path(td)/'input',Path(td)/'output'
        a.write_bytes(data)
        subprocess.run([EXE,*(['--a16'] if image31 else []),'--min',str(minimum),op,a,b],check=True,stdout=subprocess.DEVNULL)
        return b.read_bytes()

def decode(pkt):
    check(len(pkt)>=HEADER.size)
    magic,mode,w,h,n,crc = HEADER.unpack_from(pkt)
    check(magic==b'CMR1' and 1<=mode<=3)
    data = compact('d',pkt[HEADER.size:])
    check(len(data)==n)
    raw = transform(data,mode,w,h,True)
    check(zlib.crc32(raw)==crc)
    return raw

def encode(data,mode,w,h,minimum=256,image31=False):
    check(0<=w<=65535 and 0<=h<=65535)
    payload = compact('c',transform(data,mode,w,h,False),minimum,image31)
    pkt = HEADER.pack(b'CMR1',mode,w,h,len(data),zlib.crc32(data))+payload
    check(decode(pkt)==data)
    return pkt

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind',choices=KINDS+['d'])
    parser.add_argument('src',type=Path)
    parser.add_argument('dst',type=Path)
    parser.add_argument('--width',type=int,default=0)
    parser.add_argument('--height',type=int,default=0)
    a=parser.parse_args()
    if a.dst.exists():
        parser.error('Output already exists')
    data=a.src.read_bytes()
    out=decode(data) if a.kind=='d' else encode(data,KINDS.index(a.kind)+1,a.width,a.height)
    with a.dst.open('xb') as f:
        f.write(out)
    print(a.src.name,len(data),len(out))
