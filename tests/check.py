# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# check.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Test CMT2 round trips and invalid packets using separate decoder processes."""
from pathlib import Path
from random import Random
import subprocess as sp, tempfile

exe=Path(__file__).resolve().parents[1]/'xcmp'
rng=Random(8173)
def run(*args,fail=False):
    p=sp.run([exe,*args],stdout=sp.PIPE,stderr=sp.PIPE)
    if (p.returncode==0)==fail:
        raise RuntimeError((args,p.returncode,p.stdout,p.stderr))
    return p.stdout.decode()

def cases():
    for n in (0,1,2,3,4,5,7,8,11,12,15,16,17,31,32,63,255,256,257,511,512,513,999,4095):
        yield str(n),rng.randbytes(n)
    yield 'escape',b'CMT2'+rng.randbytes(511)
    yield 'magic-compressed',b'CMT2'+bytes(4096)
    yield 'odd',b'abacaba'*277
    yield 'flat',b'\xff'*65537
    yield 'two',rng.randbytes(32768)+bytes(32768)
    yield 'repeat',b'0123'*16384 + rng.randbytes(321)
    yield 'ordered',bytes(range(256))*19
    yield 'pairs',b''.join(((j>>12)<<20 | (j&4095)<<4).to_bytes(4,'big') for j in range(16384))
    yield 'many',bytes(65536)+b'x'*65536+b'ab'*1024+bytes(1)

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as directory:
        base=Path(directory)
        a,b,c=(base/x for x in 'abc')
        seen=set()
        for i,(name,d) in enumerate(cases(),1):
            a.write_bytes(d)
            log=run('--verify','--min','4096','c',a,b)
            seen.update(int(m.split('/')[0]) for m in log.split('verified=')[1].strip().split(',') if m)
            run('d',b,c)
            if d!=c.read_bytes():raise ValueError(name)
            if name=='two':
                if '0/1/32768' not in log or '19/1/32768' not in log:raise ValueError(log)
            if name=='escape' and b.stat().st_size!=len(d)+1:raise ValueError(name)
            if name=='flat':
                run('d',b,c,fail=True)
                if c.read_bytes()!=d:raise ValueError('overwrite')
                old=bytearray(b.read_bytes())
                old[13]^=1
                b.write_bytes(old)
                run('d',b,base/'bad',fail=True)
                b.write_bytes(old[:9])
                run('d',b,base/'bad',fail=True)
            b.unlink()
            c.unlink()
        print(i,'test OK. Kontrol edilen dış kipler',sorted(seen))
        if seen!=set(range(32)):raise RuntimeError('Eksik kip')
