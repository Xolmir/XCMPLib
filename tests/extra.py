# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# extra.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Exercise CMT2 block codecs on 40 reproducible synthetic inputs."""
from pathlib import Path
import subprocess as sp, random, tempfile
rng=random.Random(204)
exe=Path(__file__).resolve().parents[1]/'xcmp'
with tempfile.TemporaryDirectory() as td:
    a=Path(td)/'a'
    for i in range(40):
        n=rng.randint(4,2999)
        if i%3==0:d=rng.randbytes(n)
        elif i%3==1:d=bytes(rng.choices([0,255,1,8,99],k=n))
        else:d=(rng.randbytes(43)*100)[:n]
        a.write_bytes(d)
        sp.run([exe,'--verify','test',a],check=True,stdout=sp.DEVNULL)
    print('40/40')
