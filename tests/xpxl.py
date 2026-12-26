#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# xpxl.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Encode, decode and benchmark XPXL images through the native C API."""
import argparse, csv, ctypes as ct, hashlib, io, os, random, statistics, struct, sys, time, zlib
from pathlib import Path
import media, subprocess
try:
    from PIL import Image
except ImportError:
    sys.exit('Install Pillow (python-pillow on Arch Linux).')
lib = media._lib
if not lib or not hasattr(lib, 'xcmp_xpxl_encode'):
    sys.exit('Build libxcmplib.so with make first.')

ENGINES = ('r16', 'a16')
MODES = {1: 'L', 3: 'RGB', 4: 'RGBA'}
MAX = 1 << 29


class _Image(ct.Structure):
    _fields_ = [
        ('width', ct.c_uint), ('height', ct.c_uint), ('channels', ct.c_uint),
        ('exif', ct.c_void_p), ('exif_size', ct.c_size_t),
        ('icc', ct.c_void_p), ('icc_size', ct.c_size_t),
    ]


_image_ptr = ct.POINTER(_Image)
lib.xcmp_xpxl_bound.argtypes = [_image_ptr]
lib.xcmp_xpxl_bound.restype = ct.c_size_t
lib.xcmp_xpxl_encode.argtypes = [
    _image_ptr, ct.c_char_p, ct.c_size_t, ct.c_uint, ct.c_void_p, ct.c_size_t,
]
lib.xcmp_xpxl_encode.restype = ct.c_size_t
lib.xcmp_xpxl_info.argtypes = [ct.c_char_p, ct.c_size_t, _image_ptr]
lib.xcmp_xpxl_info.restype = ct.c_size_t
lib.xcmp_xpxl_decode.argtypes = [ct.c_char_p, ct.c_size_t, ct.c_void_p, ct.c_size_t]
lib.xcmp_xpxl_decode.restype = ct.c_int


def check(ok):
    if not ok:
        raise ValueError('Invalid dimensions, corrupt packet or pixel mismatch')


def pack(source, meta=(b'', b''), engine='r16'):
    """Encode interleaved pixels with the native XPXL library."""
    if engine not in ENGINES:
        raise ValueError('Expected r16 or a16')
    pixels, w, h, channels = source
    check(0 < w <= 65535 and 0 < h <= 65535 and channels in MODES
          and w * h * channels == len(pixels) <= MAX)
    exif, icc = meta
    info = _Image(w, h, channels, ct.cast(exif, ct.c_void_p), len(exif),
                  ct.cast(icc, ct.c_void_p), len(icc))
    capacity = lib.xcmp_xpxl_bound(ct.byref(info))
    check(capacity)
    buf = ct.create_string_buffer(capacity)
    size = lib.xcmp_xpxl_encode(ct.byref(info), pixels, len(pixels),
                                1 if engine == 'r16' else 2, buf, capacity)
    check(size)
    packet = buf[:size]
    return packet, engine if packet[5] else 'raw', ''


def unpack(pkt):
    """Copy the decoded pixels and borrowed metadata into Python bytes."""
    info = _Image()
    size = lib.xcmp_xpxl_info(pkt, len(pkt), ct.byref(info))
    check(size)
    buf = ct.create_string_buffer(size)
    check(lib.xcmp_xpxl_decode(pkt, len(pkt), buf, size))
    source = buf.raw, info.width, info.height, info.channels
    return source, (ct.string_at(info.exif, info.exif_size),
                    ct.string_at(info.icc, info.icc_size))


def read(path,edge=0,metadata=False):
    with Image.open(path) as im:
        if getattr(im,'n_frames',1)!=1:raise ValueError('Animation skipped')
        sixteen=False
        if im.format=='PNG':
            with path.open('rb') as f:sixteen=f.read(25)[24:25]==b'\x10'
        if im.mode not in ('1','P','L','RGB','LA','RGBA') or sixteen:
            raise ValueError('Unsupported pixel format')
        mode='RGBA' if 'A' in im.mode or 'transparency' in im.info else ('L' if im.mode in ('1','L') else 'RGB')
        if max(im.size)>65535 or im.width*im.height*len(mode)>MAX:raise ValueError('Image too large')
        img=im.convert(mode)
        if edge:img.thumbnail((edge,edge),Image.Resampling.LANCZOS)
        source=img.tobytes(),img.width,img.height,len(mode)
        if not metadata:return source
        if edge and img.size!=im.size:return source, (b'',b'')
        return source, tags(im)

def tags(im):
    im.load()
    return tuple(bytes(im.info.get(key) or b'') for key in ('exif','icc_profile'))

def png(img,opt,meta):
    stream=io.BytesIO()
    args={key:v for key,v in zip(('exif','icc_profile'),meta) if v}
    img.save(stream,format='PNG',compress_level=9 if opt else 6,optimize=opt,**args)
    return stream.getvalue()

def verify_png(blob,source,meta):
    with Image.open(io.BytesIO(blob)) as back:
        data,w,h,c=source
        check(back.size==(w,h) and back.mode==MODES[c] and back.tobytes()==data and tags(back)==meta)

def measure(fn,reps):
    times=[]
    for _ in range(reps):
        t=time.perf_counter_ns()
        packet=fn()
        times.append((time.perf_counter_ns()-t)/1e6)
    return packet,round(statistics.median(times),3)

def bench(p,a,index):
    start=time.perf_counter()
    source,meta=read(p,a.edge,True)
    raw,w,h,c=source
    img=Image.frombytes(MODES[c],(w,h),raw)
    row={'id':index,'w':w,'h':h,
         'format':MODES[c],'raw_B':len(raw),'exif_B':len(meta[0]),'icc_B':len(meta[1]),
         'engine':a.engine,'simd':simd(),'repeat':a.repeat,'png_repeat':a.png_repeat}
    result,row['cpi_ms']=measure(lambda:pack(source,meta,a.engine),a.repeat)
    packet,row['used'],row['a16_trials']=result
    row['cpi_B']=len(packet)
    un,row['decode_ms']=measure(lambda:unpack(packet),a.repeat)
    check(un==(source,meta))
    print(f"{w}×{h} {row['used']} {len(packet)} B, encode {row['cpi_ms']} ms, decode {row['decode_ms']} ms",flush=True)
    for key,opt in [('png6',False),('png_opt',True)]:
        if a.png not in ('both','9' if opt else '6'):continue
        print('  '+key+' running…',end=' ',flush=True)
        blob,row[key+'_ms']=measure(lambda:png(img,opt,meta),a.png_repeat)
        row[key+'_B']=len(blob)
        verify_png(blob,source,meta)
        print(len(blob),'B,',row[key+'_ms'],'ms',flush=True)
    if a.compare and c==3:
        for key,quick in [('only_a16',True),('full',False)]:
            def run():
                f=media.transform(raw,2,w,h,False)
                return media.HEADER.pack(b'CMR1',2,w,h,len(raw),zlib.crc32(raw))+media.compact('c',f,65536,quick)
            blob,row[key+'_ms']=measure(run,1)
            row[key+'_B']=len(blob)
            check(media.decode(blob)==raw)
    row['status']='OK'
    row['wall_ms']=round((time.perf_counter()-start)*1000,2)
    return row

def simd():
    lib.manual_simd_name.restype = ct.c_char_p
    return lib.manual_simd_name().decode('ascii')

def files(paths):
    for item in paths:
        if item.is_file():yield item
        elif item.is_dir():
            for root,ds,fs in os.walk(item,followlinks=False):
                ds[:]=[x for x in ds if not x.startswith('.')]
                for x in fs:
                    f=Path(root)/x
                    if not x.startswith('.') and not f.is_symlink() and f.suffix.lower() in ('.png','.jpeg','.jpg','.webp','.bmp','.tif','.tiff','.gif','.avif'):yield f
        else:print('Input path not found.',file=sys.stderr)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    subs=ap.add_subparsers(dest='op',required=True)
    descriptions = {
        'c': 'Encode an image as XPXL.',
        'd': 'Decode XPXL or legacy CPI to PNG.',
        'test': 'Benchmark the selected XPXL engine.',
    }
    for k, description in descriptions.items():
        cmd=subs.add_parser(k,description=description,help=description)
        if k!='test':
            cmd.add_argument('src',type=Path)
            cmd.add_argument('dst',type=Path)
        if k!='d':
            cmd.add_argument('--engine', choices=ENGINES, default='r16',
                             help='R16 (default) or A16 (optional, slower).')
            cmd.add_argument('--motor', dest='engine', choices=ENGINES,
                             default=argparse.SUPPRESS, help=argparse.SUPPRESS)
    b=cmd
    b.add_argument('paths',nargs='+',type=Path)
    b.add_argument('--path-ids', action='store_true',
                   help='Use stable path hashes for local compare_r16.py reports. Keep these private.')
    b.add_argument('--limit',type=int,default=10)
    b.add_argument('--seed',type=int,default=31)
    b.add_argument('--edge',type=int,default=0,help='Limit the longest edge. Resizing discards metadata.')
    b.add_argument('--repeat',type=int,default=1)
    b.add_argument('--png-repeat',type=int,default=1)
    b.add_argument('--png',choices=['6','9','both','none'],default='6')
    b.add_argument('--compare',action='store_true',help='Also test CMR1 A16 and the general encoder on RGB (slow).')
    b.add_argument('--csv',type=Path,default=Path('images.csv'))
    a=ap.parse_args()
    if a.op=='c':
        source,meta=read(a.src,0,True)
        pkt,chosen,_=pack(source,meta,a.engine)
        check(unpack(pkt)==(source,meta))
        with a.dst.open('xb') as out:out.write(pkt)
        print(f'{chosen} ({simd()}): {len(source[0])} -> {len(pkt)} bytes')
        return
    if a.op=='d':
        if a.dst.suffix.lower()!='.png':ap.error('Use .png for the output file')
        source,meta=unpack(a.src.read_bytes())
        raw,w,h,c=source
        blob=png(Image.frombytes(MODES[c],(w,h),raw),False,meta)
        verify_png(blob,source,meta)
        with a.dst.open('xb') as out:out.write(blob)
        return
    if min(a.edge,a.limit)<0 or min(a.repeat,a.png_repeat)<1:ap.error('Invalid parameter range')
    candidates=sorted({p.resolve() for p in files(a.paths)})
    random.Random(a.seed).shuffle(candidates)
    if not candidates:ap.error('No images found')
    chosen=candidates[:a.limit or None]
    fields='id w h format raw_B exif_B icc_B engine used simd a16_trials repeat png_repeat cpi_B cpi_ms decode_ms png6_B png6_ms png_opt_B png_opt_ms only_a16_B only_a16_ms full_B full_ms wall_ms status'.split()
    rows=[]
    Image.init()
    print(f'{len(chosen)} images, {a.engine} ×{a.repeat}, {simd()}, PNG {a.png} ×{a.png_repeat}',flush=True)
    with a.csv.open('x',newline='',encoding='utf8') as f:
        writer=csv.DictWriter(f,fields)
        writer.writeheader()
        for i,p in enumerate(chosen,1):
            print(f'[{i}/{len(chosen)}]',end=' ',flush=True)
            index = hashlib.sha256(os.fsencode(p)).hexdigest()[:12] if a.path_ids else i
            try:
                r=bench(p,a,index)
                rows.append(r)
                print('  Total',r['wall_ms'],'ms',flush=True)
            except (OSError,ValueError,Image.DecompressionBombError,IndexError,subprocess.CalledProcessError) as err:
                reason=type(err).__name__
                r={'id':index,'status':reason}
                print('Skipped or failed.',reason,flush=True)
            writer.writerow(r);f.flush()
    if rows:
        saved=sum(x['cpi_B'] for x in rows)
        print(f'{len(rows)}/{len(chosen)} verified. XCMPLib {saved:,} B.')
        if a.png!='none':
            ref=[min(x[k] for k in ('png6_B','png_opt_B') if k in x) for x in rows]
            wins=sum(r['cpi_B']<p for r,p in zip(rows,ref))
            print(f"{wins}/{len(rows)} images smaller than PNG. PNG {sum(ref):,} B. Difference %{100*(saved/sum(ref)-1):+.2f}.")
    return int(len(rows)!=len(chosen))
if __name__=='__main__':sys.exit(main())
