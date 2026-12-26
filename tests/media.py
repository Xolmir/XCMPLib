# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# media.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Apply reversible media filters for kernel tests."""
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
