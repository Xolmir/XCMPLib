# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# compare_r16.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Compare complete XPXL packets without metadata against a reference CSV."""
import argparse
import csv
import hashlib
import io
import os
import statistics
import sys
import time
from pathlib import Path
import resim as r

def measure(src, mode):
    tags = (b'', b'')
    start = time.perf_counter_ns()
    pkt, used, _ = r.pack(src, tags, mode)
    middle = time.perf_counter_ns()
    restored = r.unpack(pkt)
    end = time.perf_counter_ns()
    if restored != (src, tags):
        raise ValueError('Piksel farkı')
    return pkt, used, (middle-start)/1e6, (end-middle)/1e6

def webp_size(src):
    data,w,h,c = src
    buf = io.BytesIO()
    r.Image.frombytes(r.MODES[c],(w,h),data).save(
        buf,'WEBP',lossless=True,quality=100,method=4,exact=True)
    with r.Image.open(io.BytesIO(buf.getvalue())) as img:
        if img.size!=(w,h) or img.convert(r.MODES[c]).tobytes()!=data:
            raise ValueError('WebP piksel farkı')
    return len(buf.getvalue())

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('reference', type=Path)
    ap.add_argument('output', type=Path)
    ap.add_argument('paths', type=Path, nargs='+')
    group = ap.add_mutually_exclusive_group()
    group.add_argument('--auto', action='store_true', help='En küçük paketi tüm aktif seçeneklerle doğrula')
    group.add_argument('--lean', action='store_true',help='R16-plus ve düşük bellekli yolun paketlerini karşılaştır')
    ap.add_argument('--webp', action='store_true',help='WebP boyutlarını yeniden ölç')
    ap.add_argument('--extra', type=int, default=0)
    ap.add_argument('--repeat', type=int, default=1)
    args = ap.parse_args()
    if args.repeat < 1 or args.extra < 0:
        ap.error('Tekrar veya ek örnek sayısı geçersiz')
    with args.reference.open(encoding='utf-8-sig') as f:
        rows = [row for row in csv.DictReader(f) if row['status']=='OK']
    paths = {}
    for p in r.files(args.paths):
        key = hashlib.sha256(os.fsencode(p.resolve())).hexdigest()[:12]
        if paths.setdefault(key,p.resolve()) != p.resolve():
            raise ValueError('Kimlik çakışması')
    ids = {row['id'] for row in rows}
    if not rows or len(ids)!=len(rows) or ids-paths.keys():
        raise ValueError('Referans kümesi eşleşmedi')
    modes = ['r16','r16-alpha','r16-table','r16-plus']
    if args.auto:
        modes = list(r.OPTIONS)
    if args.lean:
        modes = ['r16-plus','r16-lean']
    fields = ['set','id','format','w','h','webp_B','repeat','simd']
    fields += [m+s for m in modes for s in ('_B','_used','_ms','_decode_ms')]
    with args.output.open('x',newline='') as f:
        writer = csv.DictWriter(f,fieldnames=fields)
        writer.writeheader()
        extra = 0
        seen = set()
        jobs = rows + ([{'id':k} for k in sorted(paths.keys()-ids)] if args.extra else [])
        for index,row in enumerate(jobs):
            ref=index<len(rows)
            if not ref and extra>=args.extra:
                break
            try:
                src = r.read(paths[row['id']])
            except (ValueError, OSError, r.Image.DecompressionBombError):
                if ref:
                    raise
                continue
            data,w,h,c = src
            digest = hashlib.sha256(data).digest()
            if not ref:
                if digest in seen:
                    continue
                extra += 1
            seen.add(digest)
            result = dict(id=row['id'],set='ref' if ref else 'extra',format=r.MODES[c],
                          w=w,h=h,webp_B=row.get('webp_B',''),repeat=args.repeat,simd=r.simd())
            if ref and (w,h,r.MODES[c],len(data)) != (int(row['w']),int(row['h']),row['format'],int(row['raw_B'])):
                raise ValueError('Referans değişti')
            times = {m:[] for m in modes}
            reference_packet = None
            for rep in range(-1 if args.repeat>1 else 0,args.repeat):
                for mode in (modes if (index+rep)%2==0 else reversed(modes)):
                    packet,used,enc,dec = measure(src,mode)
                    if args.lean:
                        if reference_packet is None:
                            reference_packet = packet
                        elif reference_packet!=packet:
                            raise ValueError('R16-lean akışı farklı')
                    size = len(packet)
                    if rep<0:
                        continue
                    if result.setdefault(mode+'_B',size)!=size:
                        raise ValueError('Boyut değişti')
                    result[mode+'_used']=used
                    times[mode].append((enc,dec))
            for mode in modes:
                for j,suffix in enumerate(('_ms','_decode_ms')):
                    result[mode+suffix]=round(statistics.median(t[j] for t in times[mode]),3)
            if ref and not args.lean and result['r16_B']!=int(row['b16_B']):
                raise ValueError('R16 referans boyutu farklı')
            if args.auto and result['smallest_B'] != min(result[m+'_B'] for m in modes if m!='smallest'):
                raise ValueError('Otomatik seçim en küçük paketi vermedi')
            if args.webp:
                result['webp_B'] = webp_size(src)
                if ref and result['webp_B']!=int(row['webp_B']):
                    raise ValueError('WebP boyutu farklı')
            writer.writerow(result)
            f.flush()
        print(len(rows),'referans,',extra,'ek örnek doğrulandı.')
        if extra!=args.extra:
            raise ValueError('Yeterli farklı örnek bulunamadı')

if __name__=='__main__':
    main()
