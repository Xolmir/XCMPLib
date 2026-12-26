# SPDX-License-Identifier: MIT
"""Run in a fresh Linux process per measurement, once per library revision."""
import hashlib
import random
import resource
import time

import xcmplib as xc

image = xc.Image(random.Random(10).randbytes(4096 * 3072 * 3), 4096, 3072, 3)
start = time.perf_counter()
packet = xc.encode(image)
elapsed = time.perf_counter() - start
peak = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
if xc.decode(packet) != image:
    raise ValueError("Pixel mismatch")
print(len(packet), peak, round(elapsed, 5), hashlib.sha256(packet).hexdigest())
