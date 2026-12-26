# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# image.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Check CPI1 pixel recovery and image CLI behavior across formats."""
import random, os, subprocess, sys, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
import resim as r

def check(ok):
    if not ok:raise AssertionError('CPI1')
def exercise():
    rng=random.Random(421)
    count=0
    for c in (1,3,4):
        for w,h in ((1,1),(1,133),(16,8),(31,5),(32,16),(33,3),(63,10),(64,9),(65,9),(127,125),(257,141)):
            n=w*h*c
            for data in (rng.randbytes(n),bytes([255])*n,(bytes(range(251))*(1+n//251))[:n],bytes(rng.randrange(6) for _ in range(n))):
                pkt=r.encode(data,w,h,c)
                check(r.decode(pkt)==(data,w,h,c))
                for broken in (pkt[:-1],pkt+b'!',pkt[:10]+bytes([pkt[10]^1])+pkt[11:]):
                    try:r.decode(broken)
                    except ValueError:pass
                    else:raise AssertionError('Bozuk paket kabul edildi')
                count+=1
    print(count,'CPI1 paket testi OK')
def cmd(*args):
    subprocess.run([sys.executable,Path(__file__).with_name('xpxl.py'),*args],check=True,stdout=subprocess.DEVNULL)
def files():
    with tempfile.TemporaryDirectory() as d:
        path=Path(d)
        for c,mode in r.MODES.items():
            src=path/(mode+'.png')
            dst=path/(mode+'-geri.png')
            pkt=path/(mode+'.xpxl')
            im=r.Image.frombytes(mode,(128,64),bytes(range(256))*32*c)
            im.save(src)
            cmd('c',src,pkt)
            cmd('d',pkt,dst)
            check(r.read(src)==r.read(dst))
            for ext in ('.cmpi','.cpi'):
                legacy = pkt.with_suffix(ext)
                pkt.rename(legacy)
                old_dst = path/(mode+ext+'.png')
                cmd('d',legacy,old_dst)
                check(r.read(src)==r.read(old_dst))
                legacy.rename(pkt)
        check(r.read(path/'RGBA.png')[3]==4)
        print('PNG giriş çıkış OK')
if __name__=='__main__':
    exercise();files()
