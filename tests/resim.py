#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# resim.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Compatibility module for pre-XPXL Python scripts and archived benchmarks."""
from xpxl import *
import tempfile

S,U,P,D=ct.c_size_t,ct.c_uint,ct.c_char_p,ct.c_void_p
lib.r8_encode.argtypes=[P,S,S,U,D,S]
lib.r8_encode.restype=S
lib.r8_decode.argtypes=[P,S,S,S,U,D]
lib.r8_decode.restype=ct.c_int
lib.px_gray.argtypes=[P,D,U,U,ct.c_int]
lib.px_gray.restype=ct.c_int
HEAD=struct.Struct('>4sBBHHI')
def gray(data,w,h,inv):
    o=ct.create_string_buffer(w*h)
    check(lib.px_gray(data,o,w,h,inv)==1)
    return o.raw
def transform(data,w,h,c,inv):
    if c==1:return gray(data,w,h,inv)
    if c==3:return media.transform(data,2,w,h,inv)
    n=w*h
    if inv:
        rgb=media.transform(data[:3*n],2,w,h,True)
        alpha=gray(data[3*n:],w,h,True)
        out=bytearray(4*n)
        for j in range(3):out[j::4]=rgb[j::3]
        out[3::4]=alpha
        return bytes(out)
    rgb=bytearray(3*n)
    for j in range(3):rgb[j::3]=data[j::4]
    return media.transform(bytes(rgb),2,w,h,False)+gray(data[3::4],w,h,False)
def encode_cpi1(data,w,h,c):
    n=w*h*c
    check(c in MODES and 0<w<=65535 and 0<h<=65535 and n==len(data)<=MAX)
    tr=transform(data,w,h,c,False)
    # Upper bound for the tables and all rANS bytes.
    buf=ct.create_string_buffer(2*n+32768)
    size=lib.r8_encode(tr,w,h,c,buf,len(buf))
    check(size>0)
    compressed=size<n
    return HEAD.pack(b'CPI1',c,int(compressed),w,h,zlib.crc32(data))+(buf[:size] if compressed else data)
def decode_cpi1(pkt):
    check(len(pkt)>=HEAD.size)
    magic,c,flag,w,h,crc=HEAD.unpack_from(pkt)
    n=w*h*c
    check(magic==b'CPI1' and c in MODES and flag<=1 and 0<n<=MAX)
    data=pkt[HEAD.size:]
    if flag:
        check(0<len(data)<n)
        buf=ct.create_string_buffer(n)
        check(lib.r8_decode(data,len(data),w,h,c,buf)==1)
        data=transform(buf.raw,w,h,c,True)
    check(len(data)==n and zlib.crc32(data)==crc)
    return data,w,h,c
# Legacy CPI1 Python entry points.
encode = encode_cpi1
decode = decode_cpi1

# Preserve the file signature and numeric storage codes.
CPI_MAGIC = b'CPI2'
H2=struct.Struct('>4sBBHHIII')
STORAGE_CODES = {'ham': 0, 'r16': 1, 'a16': 2, 'r8': 3, 'r16-alpha': 4,
                 'r16-table': 5, 'r16-plus': 6}
STORAGE_NAMES = {code: name for name, code in STORAGE_CODES.items()}
ENGINES = ('r16', 'a16')
LEGACY_ENGINES = ('r8',)
VARIANTS = ENGINES + ('r16-alpha', 'r16-table', 'r16-plus', 'r16-lean', 'smallest')
LEGACY_NAMES = {'b16': 'r16', 'mod31': 'a16', 'cpi1': 'r8'}

def engine_name(name):
    return LEGACY_NAMES.get(name, name)

lib.r16_encode.argtypes=lib.r8_encode.argtypes
lib.r16_encode.restype=S
lib.r16_decode.argtypes=lib.r8_decode.argtypes
lib.r16_decode.restype=ct.c_int
lib.r16_table_encode.argtypes = lib.r16_encode.argtypes + [ct.POINTER(ct.c_int)]
lib.r16_table_encode.restype = S
lib.r16_lean_encode.argtypes = lib.r16_table_encode.argtypes
lib.r16_lean_encode.restype = S
lib.r16_table_decode.argtypes = lib.r16_decode.argtypes
lib.r16_table_decode.restype = ct.c_int

def a16(data):
    with tempfile.TemporaryDirectory() as td:
        a,b=Path(td)/'in',Path(td)/'out'
        a.write_bytes(data)
        status=subprocess.check_output([media.EXE,'--a16','c',a,b],text=True)
        return b.read_bytes(),status.split('modes=')[-1].strip().rstrip(',')

mod31 = a16

def _encode_pixels(tr,w,h,planes,mode,opaque):
    tables = mode in ('r16-table','r16-plus','r16-lean')
    buf = ct.create_string_buffer((2 if mode=='r8' else 3)*len(tr)+65536)
    args = (tr,w,h,planes,buf,len(buf))
    packed = ct.c_int()
    if tables:
        coder = lib.r16_lean_encode if mode=='r16-lean' else lib.r16_table_encode
        size = coder(*args,ct.byref(packed))
    else:
        coder = lib.r8_encode if mode=='r8' else lib.r16_encode
        size = coder(*args)
    check(size>0)
    if opaque:
        storage = 'r16-plus' if packed.value else 'r16-alpha'
    elif packed.value:
        storage = 'r16-table'
    else:
        storage = 'r8' if mode=='r8' else 'r16'
    return buf[:size],storage

def _pack_variant(source,meta,engine,*,sizes=None):
    engine=engine_name(engine)
    raw,w,h,c=source
    n=len(raw)
    check(engine in VARIANTS+LEGACY_ENGINES and c in MODES and
          0<w<=65535 and 0<h<=65535 and w*h*c==n<=MAX)
    exif,icc=meta
    overhead=H2.size+len(exif)+len(icc)+4
    best,chosen,modes=raw,'ham',''
    if sizes is not None:
        sizes.clear()
        sizes['ham']=overhead+n

    auto=engine=='smallest'
    opaque=(auto or engine in ('r16-alpha','r16-plus','r16-lean')) and (
        c==4 and raw[3::4].count(255)==w*h)
    # Benchmark only. The table encoder chooses the shorter representation.
    # Keep the four-plane candidate for opaque images. Lean matches Plus.
    if auto:
        candidates=['r16-table','a16']
        if opaque:
            candidates.append('r16-plus')
    else:
        candidates=[engine]
    tr=None
    for mode in candidates:
        omit_alpha=opaque and mode in ('r16-alpha','r16-plus','r16-lean')
        if not omit_alpha and tr is None:
            tr=transform(raw,w,h,c,False)
        if mode=='a16':
            blob,modes=a16(tr)
            storage=mode
        elif omit_alpha:
            rgb=Image.frombytes('RGBA',(w,h),raw).convert('RGB').tobytes()
            blob,storage=_encode_pixels(transform(rgb,w,h,3,False),w,h,3,mode,True)
        else:
            blob,storage=_encode_pixels(tr,w,h,c,mode,False)
        if sizes is not None:
            sizes[storage]=overhead+len(blob)
        if len(blob)<len(best):
            best,chosen=blob,storage
        del blob
    header=H2.pack(CPI_MAGIC,c,STORAGE_CODES[chosen],w,h,len(exif),len(icc),zlib.crc32(raw))
    body=b''.join((header,exif,icc,best))
    return body+struct.pack('>I',zlib.crc32(body)),chosen,modes

def _unpack_reference(pkt):
    if pkt.startswith(b'CPI1'):return decode_cpi1(pkt),(b'',b'')
    check(len(pkt)>=H2.size+5)
    magic,c,code,w,h,e,i,crc=H2.unpack_from(pkt)
    n=w*h*c
    check(magic==CPI_MAGIC and c in MODES and 0<n<=MAX and code in STORAGE_NAMES)
    check(zlib.crc32(memoryview(pkt)[:-4])==struct.unpack_from('>I',pkt,len(pkt)-4)[0])
    a=H2.size+e
    b=a+i
    check(0<len(pkt)-4-b<=n)
    data=pkt[b:-4]
    if code:
        mode = STORAGE_NAMES[code]
        opaque = mode in ('r16-alpha','r16-plus')
        check(not opaque or c == 4)
        planes = 3 if opaque else c
        if mode=='a16':
            check(data[:5]==b'CMT2\x01' and int.from_bytes(data[5:13],'big')==n)
            tr=media.compact('d',data)
            check(len(tr)==n)
        else:
            fn=lib.r16_decode if mode!='r8' else lib.r8_decode
            if mode in ('r16-table','r16-plus'):
                fn=lib.r16_table_decode
            buf=ct.create_string_buffer(w*h*planes)
            check(fn(data,len(data),w,h,planes,buf)==1)
            tr=buf.raw
        data=transform(tr,w,h,planes,True)
        if opaque:
            data=Image.frombytes('RGB',(w,h),data).convert('RGBA').tobytes()
    check(len(data)==n and zlib.crc32(data)==crc)
    return (data,w,h,c),(pkt[H2.size:a],pkt[a:b])

OPTIONS = VARIANTS

def pack(source, meta, engine, **kwargs):
    # Preserve original R16 packet sizes for historical CSV comparisons.
    if engine == 'en-kucuk':
        engine = 'smallest'
    return _pack_variant(source, meta, engine, **kwargs)

if __name__ == '__main__':
    sys.exit(main())
