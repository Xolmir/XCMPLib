# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# tara.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Benchmark local media files using CMT2 and reference encoders."""
import argparse, csv, hashlib, json, os, random, shutil, subprocess, sys, tempfile, time
from collections import defaultdict
from pathlib import Path
import media

EXT = {k:v for v,group in (
    ('resim','png jpeg jpg bmp webp tif tiff ppm pgm avif jpe jxl heic heif gif'),
    ('video','mp4 mov mkv ts m4v avi mpeg mpg webm flv 3gp mts m2ts wmv ogv'),
    ('ses','wav aiff aif alac aac ogg oga opus mp3 m4a flac wma')) for k in group.split()}
FIELDS = 'id uzanti tur kaynak_B baslangic_s bicim ham_B compact_B filtreli_B referans ref_B ikinci ref2_B min_yaprak sure_s durum'.split()

def command(args):
    return subprocess.run(args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=180, check=True).stdout

def probe(p):
    raw = command(['ffprobe','-v','error','-protocol_whitelist','file','-show_entries',
                   'stream=codec_type,width,height,duration:format=duration','-of','json',p])
    return json.loads(raw)

def ff(*opts):
    command(['ffmpeg','-nostdin','-v','error','-n','-filter_threads','1',
             '-threads','2','-protocol_whitelist','file',*opts])

def seconds(v):
    try:
        n=float(v)
        if 0<n<1e9:return n
    except (TypeError, ValueError): pass
    return 0.0

def samples(path,kind,info,opt):
    streams=info.get('streams',[])
    overall=seconds(info.get('format',{}).get('duration'))
    if kind in ('video','resim'):
        v=next((s for s in streams if s.get('codec_type')=='video'),None)
        if not v:raise ValueError('goruntu_yok')
        w,h=v['width'],v['height']
        movie=kind=='video'
        factor=min(1,(opt.video if movie else opt.resim)/max(w,h))
        div=2 if movie else 1
        w,h=(max(div,int(x*factor+.5)//div*div) for x in (w,h))
        start=max(0, (seconds(v.get('duration')) or overall)-opt.kare/12)*opt.konum if movie else 0
        yield kind,w,h,start
    a=next((s for s in streams if s.get('codec_type')=='audio'),None)
    if kind=='ses' and not a:raise ValueError('ses_yok')
    if a and kind in ('ses','video'):
        start=max(0, (seconds(a.get('duration')) or overall)-opt.saniye)*opt.konum
        yield ('video_sesi' if kind=='video' else 'ses'),0,0,start

def prepare(path,kind,w,h,start,opt,d):
    raw=d/'raw.bin'
    inp=(['-ss',f'{start:.6f}'] if start else [])+['-noautorotate','-i',path]
    if kind=='resim':
        ff(*inp,'-map','0:v:0','-vf',f'scale={w}:{h}','-frames:v','1','-pix_fmt','rgb24','-f','rawvideo',raw)
        if raw.stat().st_size!=3*w*h:raise ValueError('eksik_kare')
        desc=f'{w}x{h}_rgb24'
        spec=['-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}']
        refs=[('png',['-frames:v','1','-pred','mixed','-compression_level','9']),
              ('png0',['-frames:v','1','-compression_level','9'])]
        mode=2
    elif kind=='video':
        ff(*inp,'-map','0:v:0','-vf',f'fps=12,scale={w}:{h}','-frames:v',str(opt.kare),
           '-pix_fmt','yuv420p','-f','rawvideo',raw)
        desc=f'{w}x{h}_yuv420p_12fps_{raw.stat().st_size//(w*h*3//2)}k'
        spec=['-f','rawvideo','-pix_fmt','yuv420p','-s',f'{w}x{h}','-framerate','12']
        refs=[('h264',['-c:v','libx264','-threads','2','-preset','medium','-qp','0']),
              ('ffv1',['-c:v','ffv1','-threads','2','-level','3'])]
        mode=3
    else:
        ff(*inp,'-map','0:a:0','-t',str(opt.saniye),'-ar','44100','-ac','1','-f','s16le',raw)
        desc='pcm_s16le_mono_44100'
        spec=['-f','s16le','-ar','44100','-ac','1']
        refs=[('flac',['-c:a','flac','-compression_level','12','-metadata_header_padding','0'])]
        mode=1
    data=raw.read_bytes()
    if not data:raise ValueError('bos_ornek')
    return data,desc,mode,spec,refs

def reference(data,mode,spec,name,opts,d):
    ext={'png':'png','png0':'png','ffv1':'mkv','h264':'mp4','flac':'flac'}[name]
    dest=d/(name+'.'+ext)
    back=d/(name+'.bin')
    ff(*spec,'-i',d/'raw.bin',*opts,dest)
    fmt=['-f','s16le'] if mode==1 else ['-pix_fmt','rgb24' if mode==2 else 'yuv420p','-f','rawvideo']
    ff('-i',dest,*fmt,back)
    if back.read_bytes()!=data:raise ValueError('referans_uyusmadi')
    return dest.stat().st_size

def measure(row,path,kind,w,h,start,opt):
    with tempfile.TemporaryDirectory(prefix='compact-') as work:
        d=Path(work)
        if kind=='orijinal':
            if path.stat().st_size>opt.max_mib*1048576:
                return 'boyut_siniri'
            data=path.read_bytes()
            row['bicim']='dosya'
        else:
            data,desc,mode,spec,refs=prepare(path,kind,w,h,start,opt,d)
            row['bicim']=desc
        row['ham_B']=len(data)
        packet=media.compact('c',data,opt.minimum)
        if media.compact('d',packet)!=data:raise ValueError('compact_uyusmadi')
        row['compact_B']=len(packet)
        if kind=='orijinal':return 'OK'
        filtered=media.encode(data,mode,w,h,opt.minimum)
        row['filtreli_B']=len(filtered)
        skipped=False
        for (name,opts),(label,field) in zip(refs,[('referans','ref_B'),('ikinci','ref2_B')]):
            row[label]=name
            try:row[field]=reference(data,mode,spec,name,opts,d)
            except subprocess.CalledProcessError:
                skipped=True
        return 'eksik_referans' if skipped else 'OK'

def discover(paths,limit,seed):
    groups=defaultdict(list)
    seen=set()
    def add(p):
        kind=EXT.get(p.suffix.lower()[1:])
        if kind and not p.is_symlink() and p.is_file() and p not in seen:
            seen.add(p)
            groups[kind].append(p)
    for base in paths:
        if base.is_symlink():continue
        base=base.expanduser().resolve()
        if base.is_file():add(base)
        elif base.is_dir():
            for root,dirs,files in os.walk(base,followlinks=False):
                dirs[:]=[x for x in dirs if not x.startswith('.')]
                for name in files:
                    if not name.startswith('.'):add(Path(root)/name)
        else:print('Bir girdi yolu bulunamadı.',file=sys.stderr)
    result=[]
    for kind,items in sorted(groups.items()):
        items.sort()
        random.Random(str(seed)+kind).shuffle(items)
        chosen=items[:limit or None]
        print(f'{kind} için {len(items)} dosyadan {len(chosen)} tanesi seçildi.')
        result.extend((p,kind) for p in chosen)
    return result

def summary(rows):
    for kind in sorted({r['tur'] for r in rows}):
        group=[r for r in rows if r['tur']==kind and r['durum']=='OK']
        if not group:continue
        total=lambda col:sum(int(r.get(col) or 0) for r in group)
        print(f"{kind} ({len(group)})  {total('ham_B'):,} B → XCMPLib {total('compact_B'):,} B",end='')
        if kind!='orijinal':
            ref=sum(min(int(r[c]) for c in ('ref_B','ref2_B') if r.get(c)) for r in group)
            print(f"  filtreli {total('filtreli_B'):,} B  en küçük referansların toplamı {ref:,} B",end='')
        print()

def main():
    ap=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.ArgumentDefaultsHelpFormatter)
    ap.add_argument('yollar',type=Path,nargs='+',help='Klasör veya dosya')
    ap.add_argument('--limit',type=int,default=3,help='Her kaynak türü için sınır, 0 hepsi')
    ap.add_argument('--seed',type=int,default=31,help='Tekrarlanabilir örnek seçimi')
    ap.add_argument('--csv',type=Path,default=Path('sonuc.csv'),help='Kaldığı yerden devam eden rapor')
    ap.add_argument('--liste',action='store_true',help='Sadece seçilen yolları yerel terminalde göster')
    ap.add_argument('--orijinal',action='store_true',help='Ham medya yerine dosyanın kendisini sına')
    ap.add_argument('--max-mib',type=int,default=2,help='Orijinal dosya denemesinde üst sınır (MiB)')
    ap.add_argument('--konum',type=float,default=.5,help='Kesit konumu, 0 baş, 1 son')
    ap.add_argument('--resim',type=int,default=320,help='Resmin uzun kenarı için piksel üst sınırı')
    ap.add_argument('--video',type=int,default=160,help='Videonun uzun kenarı için piksel üst sınırı')
    ap.add_argument('--kare',type=int,default=12,help='12 fps video için en fazla kaç kare')
    ap.add_argument('--saniye',type=float,default=2,help='Ses kesitinin azami süresi')
    ap.add_argument('--min',dest='minimum',type=int,default=4096,help='En küçük bölünebilir alt parça, bayt')
    opt=ap.parse_args()
    if not (0<=opt.konum<=1 and 0<opt.saniye<=600 and 256<=opt.minimum<=65536 and
            0<opt.kare and 2<=opt.video<=65535 and 1<=opt.resim<=65535 and opt.limit>=0 and opt.max_mib>0):
        ap.error('Parametre aralıklarını kontrol et.')
    if not opt.orijinal and max(opt.resim**2*3,opt.video**2*opt.kare*1.5)>64*1024**2:
        ap.error('Örnek 64 MiB sınırını aşabilir. Daha az kare veya küçük boyut seç.')
    selected=discover(opt.yollar,opt.limit,opt.seed)
    if not selected:ap.error('Desteklenen dosya bulunamadı.')
    if opt.liste:
        for p,k in selected:print(k,p)
        return 0
    if not media.EXE.is_file():ap.error('Önce make çalıştır.')
    if not opt.orijinal and not all(shutil.which(x) for x in ('ffmpeg','ffprobe')):
        ap.error('FFmpeg ve ffprobe gerekli.')
    if opt.csv.suffix.lower()!='.csv' or opt.csv.is_symlink():
        ap.error('Normal bir .csv dosyası seç.')
    old={}
    exists=opt.csv.exists()
    if exists:
        with opt.csv.open(encoding='utf8',newline='') as f:
            reader=csv.DictReader(f)
            if reader.fieldnames!=FIELDS:ap.error('Farklı içerikte CSV, yeni bir ad seç.')
            for r in reader:
                if r['durum']=='OK':old[(r['id'],r['tur'])]=r
    simd=subprocess.check_output([media.EXE,'--simd'],text=True).strip()
    print('XCMPLib işlem yolu',simd,flush=True)
    profile=('avx2-v1',simd,opt.minimum,opt.orijinal,opt.max_mib,opt.resim,opt.video,opt.kare,opt.saniye,opt.konum)
    rows=[]
    with opt.csv.open('a' if exists else 'x',encoding='utf8',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=FIELDS)
        if not exists:writer.writeheader();f.flush()
        for i,(p,kind) in enumerate(selected,1):
            try:st=p.stat()
            except OSError:
                print(f'[{i}] dosya artık okunamıyor.',file=sys.stderr)
                continue
            uid=hashlib.sha256(os.fsencode(p)+repr((st.st_size,st.st_mtime_ns,profile)).encode()).hexdigest()[:16]
            base=dict(id=uid,uzanti=p.suffix.lower()[1:],kaynak_B=st.st_size,min_yaprak=opt.minimum)
            def save(r):
                writer.writerow(r);f.flush();rows.append(r)
            try:
                jobs=[('orijinal',0,0,0)] if opt.orijinal else list(samples(p,kind,probe(p),opt))
            except (ValueError,KeyError,OSError,subprocess.SubprocessError,ZeroDivisionError):
                save(dict(base,tur=kind,durum='okunamadi'))
                print(f'[{i}] {uid} okunamadı.')
                continue
            for tag,w,h,start in jobs:
                if (uid,tag) in old:
                    rows.append(old[uid,tag])
                    print(f'[{i}/{len(selected)}] {tag} daha önce doğrulandı.')
                    continue
                print(f'[{i}/{len(selected)}] {uid} {tag}',end=' ',flush=True)
                row=dict(base,tur=tag,baslangic_s=round(start,6))
                t=time.monotonic()
                try:row['durum']=measure(row,p,tag,w,h,start,opt)
                except subprocess.TimeoutExpired:row['durum']='zaman_asimi'
                except subprocess.CalledProcessError:row['durum']='kodlayici_hatasi'
                except (OSError,ValueError,OverflowError):row['durum']='okuma_veya_dogrulama_hatasi'
                row['sure_s']=round(time.monotonic()-t,3)
                save(row)
                print(row['durum'],row['sure_s'],'sn')
    summary(rows)
    bad=sum(r['durum']!='OK' for r in rows)
    print(f'{len(rows)-bad}/{len(rows)} ölçüm doğrulandı. Rapor {opt.csv}')
    return int(bool(bad))
if __name__=='__main__':
    try:sys.exit(main())
    except KeyboardInterrupt:
        print('\nDurduruldu. Aynı komut tamamlananları atlar.')
        sys.exit(130)
