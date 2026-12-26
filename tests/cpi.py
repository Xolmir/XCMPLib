# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# cpi.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Check XPXL and legacy CPI compatibility, metadata and corruption handling."""
import sys, tempfile, random, io
from pathlib import Path
import resim as r
from PIL import Image, ImageCms

rng=random.Random(865)
icc=ImageCms.ImageCmsProfile(ImageCms.createProfile('sRGB')).tobytes()
exif=Image.Exif()
exif[274]=6
exif[271]='Compact'
tags=exif.tobytes(),icc
with tempfile.TemporaryDirectory() as d:
    for fmt in ['JPEG','PNG']:
        p=Path(d)/('test.'+fmt)
        img=Image.frombytes('RGB',(173,79),rng.randbytes(173*79*3))
        img.save(p,exif=tags[0],icc_profile=icc)
        source,m=r.read(p,metadata=True)
        assert m==tags
        for engine in r.OPTIONS:
            pkt,used,stats=r.pack(source,m,engine)
            s,meta=r.unpack(pkt)
            assert s==source and meta==tags
            raw,w,h,c=s
            r.verify_png(r.png(Image.frombytes(r.MODES[c],(w,h),raw),False,meta),s,tags)
        assert r.unpack(r.encode_cpi1(*source))==(source,(b'',b''))
    file=Path(d)/'ani.gif'
    Image.new('RGB',(11,5)).save(file,save_all=True,append_images=[Image.new('RGB',(11,5),'red')])
    try:r.read(file)
    except ValueError as exc:assert 'Animation' in str(exc)
    else:raise AssertionError('Animasyon kabul edildi')

n=0
for c in [1,3,4]:
    for w,h in [(1,1),(1,513),(2,1),(31,98),(32,101),(33,99),(257,257)]:
        size=w*h*c
        for data in (rng.randbytes(size),bytes(size),bytes(i%19 for i in range(size))):
            source=data,w,h,c
            pkt,used,stats=r.pack(source,tags,'r16')
            if w==257 and not any(data):assert used=='r16'
            assert r.unpack(pkt)==(source,tags)
            for pos in (0,r.H2.size,r.H2.size+len(tags[0]),-5,-1):
                changed=bytearray(pkt)
                changed[pos]^=1
                try:r.unpack(bytes(changed))
                except ValueError:pass
                else:raise AssertionError('Bozuk paket kabul edildi')
            n+=1
        src=bytes(i%19 for i in range(size)),w,h,c
        trial=[r.pack(src,tags,m) for m in r.OPTIONS]
        assert len(trial[-1][0])==min(len(p[0]) for p in trial)
        if w==257:assert '31/' in trial[1][2] and trial[1][1]=='a16'
        for packet,_,_ in trial:assert r.unpack(packet)==(src,tags)
print(n,'R16 örneği, motor seçimi, EXIF, ICC, animasyon, geriye uyumluluk ve CRC OK')

# Motor adı değişse de paket kodları, ham kaçış ve seçim sırası sabit.
assert r.ENGINES == ('r16', 'a16') and 'r8' not in r.OPTIONS
source = (bytes(i % 19 for i in range(257*257)), 257, 257, 1)
for code, name, old in [(1,'r16','b16'), (2,'a16','mod31'), (3,'r8','cpi1')]:
    pkt, used, _ = r.pack(source,tags,name)
    assert used == name and pkt[:4] == b'CPI2' and pkt[5] == code
    assert r.pack(source,tags,old)[0] == pkt
    assert r.unpack(pkt) == (source,tags)
tiny = (b'x',1,1,1)
pkt, used, _ = r.pack(tiny,tags,'smallest')
assert used == 'ham' and pkt[5] == 0 and r.unpack(pkt) == (tiny,tags)
print('CPI saklama kodları, eski motor adları ve ham seçim OK')

# Tam opaklık şartı son piksel dahil tüm düzlem için geçerlidir.
rgba = bytes([37,18,99,255]) * (129*83)
for alpha in (255, 254, 0):
    src = (rgba[:-1]+bytes([alpha]),129,83,4)
    pkt,used,_ = r.pack(src,tags,'r16-alpha')
    assert used == ('r16-alpha' if alpha==255 else 'r16')
    assert r.unpack(pkt) == (src,tags)

# Deneysel tablolar, tek genişlikler, saydam RGB ve bozuk iç akış.
for w,h in ((1,129),(17,53),(65,99),(254,111)):
    for c in (1,3,4):
        size=w*h*c
        for raw in (bytes(size),rng.randbytes(size),bytes(i%23 for i in range(size))):
            src=(raw,w,h,c)
            for mode in ('r16-alpha','r16-table','r16-plus'):
                pkt,_,_=r.pack(src,tags,mode)
                assert r.unpack(pkt)==(src,tags)
                if mode=='r16-plus':
                    lean=r.pack(src,tags,'r16-lean')[0]
                    assert lean==pkt and r.unpack(lean)==(src,tags)
for alpha in (0,1,254,255):
    src=(rgba[:-1]+bytes([alpha]),129,83,4)
    pkt,used,_=r.pack(src,tags,'r16-plus')
    assert used==('r16-plus' if alpha==255 else 'r16-table')
    assert r.unpack(pkt)==(src,tags)
    # Dış CRC tekrar hesaplanınca da geçersiz iç tablo reddedilmeli.
    start=r.H2.size+sum(map(len,tags))
    for bad in (pkt[:start]+b'\xff\xff'+pkt[start+2:-4],pkt[:start+2],pkt[:-5]):
        damaged=bad+r.struct.pack('>I',r.zlib.crc32(bad))
        try:r.unpack(damaged)
        except ValueError:pass
        else:raise AssertionError('Geçersiz R16 tablosu veya eksik akış kabul edildi')
print('R16 alfa ve tablo deneyleri OK')

# Otomatik yol her aktif ayarla aynı veya daha küçük tam paket vermeli.
for alpha in (255, 254):
    src = (rgba[:-1]+bytes([alpha]),129,83,4)
    sizes = {}
    pkt, used, _ = r.pack(src,tags,'smallest',sizes=sizes)
    assert r.unpack(pkt)==(src,tags)
    assert len(pkt)==sizes[used]==min(sizes.values())
    assert 'r8' not in sizes and 'a16' in sizes
    assert ('r16-plus' in sizes)==(alpha==255)
    assert sizes['ham']==len(src[0])+sum(map(len,tags))+26
    for name in r.OPTIONS:
        if name=='smallest':continue
        other,_,_=r.pack(src,tags,name)
        assert r.unpack(other)==(src,tags) and len(pkt)<=len(other)
print('Otomatik XPXL seçimi ve paket boyları OK')

# The public R16 path should never start the optional A16 process.
import xpxl
from unittest.mock import patch
assert xpxl.ENGINES==('r16','a16')
with patch('subprocess.check_output', side_effect=AssertionError('Unexpected subprocess')):
    for engine in xpxl.ENGINES:
        packet, used, _ = xpxl.pack(source, tags, engine)
        assert used == engine
        if engine == 'r16':
            legacy = r.pack(source, tags, 'r16-plus')[0]
            assert r._unpack_reference(legacy) == (source, tags)
            assert xpxl.unpack(legacy) == (source, tags)
            assert packet[5] == 7 and len(packet) < len(legacy)
            # Exercise the inner decoder even when the outer checksum is valid.
            for body in (packet[:-5], packet[:-4] + b'\0', packet[:5] + b'\x08' + packet[6:-4]):
                invalid = body + r.struct.pack('>I', r.zlib.crc32(body))
                try:
                    xpxl.unpack(invalid)
                except ValueError:
                    pass
                else:
                    raise AssertionError('Invalid zero-block packet accepted')
        assert xpxl.unpack(packet) == (source, tags)
with patch.object(r, 'a16', side_effect=AssertionError('Unexpected A16 call')):
    for src in (tiny,source,(rgba,129,83,4),(rgba[:-1]+bytes([0]),129,83,4)):
        pkt,used,_=xpxl.pack(src,tags)
        assert used in ('raw','r16')
        if src == source:
            assert pkt[5] == 7
        else:
            assert pkt == r.pack(src,tags,'r16-plus')[0]
        assert xpxl.unpack(pkt)==(src,tags)
    for removed in ('r8','smallest','r16-plus','r16-lean','en-kucuk'):
        try:xpxl.pack(tiny,tags,removed)
        except ValueError:pass
        else:raise AssertionError(removed)
