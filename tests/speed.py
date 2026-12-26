# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# speed.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Compare scalar and AVX2 encoding times without file I/O or PNG encoding."""
import csv, os, sys, subprocess, statistics, json, time, hashlib
from pathlib import Path
import resim as r

def run(path,mode):
    src,meta=r.read(Path(path),metadata=True)
    packet=r.pack(src,meta,mode)[0]
    assert r.unpack(packet)==(src,meta)
    times=[]
    for i in range(3):
        start=time.perf_counter_ns()
        out=r.pack(src,meta,mode)[0]
        times.append((time.perf_counter_ns()-start)/1e6)
        assert packet==out
    return (len(packet),statistics.median(times),hashlib.sha256(packet).hexdigest())

if __name__=='__main__':
    if sys.argv[1:2]==['--worker']:
        print(json.dumps(run(*sys.argv[2:])))
    else:
        if not r.lib.manual_avx2():sys.exit('AVX2 etkin değil')
        if len(sys.argv)<2:sys.exit('python3 tests/speed.py foto.png ...')
        out=csv.writer(sys.stdout)
        out.writerow(['image','mode','bytes','scalar_ms','avx2_ms','speedup'])
        for i,p in enumerate(sys.argv[1:],1):
            for mode in ('r16','r16-plus','r16-lean'):
                times={'scalar':[],'avx2':[]}
                signature=None
                for simd in ('scalar','avx2','avx2','scalar'):
                    n,t,h=json.loads(subprocess.check_output([sys.executable,__file__,'--worker',p,mode],
                                                           env=dict(os.environ,COMPACT_SIMD=simd)))
                    if signature is None:signature=h
                    assert h==signature
                    times[simd].append(t)
                a,b=(statistics.mean(v) for v in times.values())
                out.writerow([i,mode,n,round(a,3),round(b,3),round(a/b,3)])
                sys.stdout.flush()
