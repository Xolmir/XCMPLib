# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# bench.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Benchmark CMT2 against gzip and xz and verify each output in a separate process."""
import csv, os, pathlib, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
P = pathlib.Path
exe = P(__file__).resolve().parents[1] / 'xcmp'

def run(*args):
    return subprocess.check_output(args)

def test(path):
    data = path.read_bytes()
    with tempfile.TemporaryDirectory() as folder:
        sizes = []
        for minimum in (65536, 256):
            pkt, out = (P(folder)/f"{minimum}.{s}" for s in ('pkt','bin'))
            log = run(exe,'--min',str(minimum),'c',path,pkt).decode().strip()
            run(exe,'d',pkt,out)
            if data != out.read_bytes():
                raise RuntimeError(f"{path} geri açma hatası")
            sizes.append(pkt.stat().st_size)
        if sizes[1] > sizes[0]:
            raise RuntimeError("Ağaç tek kökten pahalı")
        return [len(data),*sizes,len(run('gzip','-n','-9','-c','--',path)),
                len(run('xz','-T1','-9','-c','--',path)),log.split('modes=')[-1].strip(','),
                'OK']

if __name__=='__main__':
    writer=csv.writer(sys.stdout)
    writer.writerow(['id','bayt','bolmeden','agac','gzip9','xz9','mod/yaprak/girdi_bayt','kontrol'])
    with ThreadPoolExecutor(max_workers=int(os.getenv('JOBS','1'))) as pool:
        for index, row in enumerate(pool.map(test,map(P,sys.argv[1:])), 1):
            writer.writerow([index, *row])
            sys.stdout.flush()
