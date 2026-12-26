# SPDX-License-Identifier: MIT
"""Run each codec in its own Linux process on the same 100 RGB inputs."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parent / "cma100"
CODECS = ("r16", "a16", "png", "webp", "qoi", "jxl")


def adapter(key):
    from PIL import Image, features

    if key in ("r16", "a16"):
        import xcmplib as xc

        def encode(raw, w, h):
            return xc.encode(xc.Image(raw, w, h, 3), key)

        def decode(packet):
            im = xc.decode(packet)
            return im.pixels, im.width, im.height, im.channels

        return encode, decode, "XPXL"
    if key in ("png", "webp"):
        options = (dict(compress_level=6) if key == "png"
                   else dict(lossless=True, exact=True, method=4))

        def encode(raw, w, h):
            out = io.BytesIO()
            Image.frombytes("RGB", (w, h), raw).save(out, format=key.upper(), **options)
            return out.getvalue()

        def decode(packet):
            with Image.open(io.BytesIO(packet)) as im:
                if im.mode != "RGB":
                    raise ValueError(im.mode)
                return im.tobytes(), im.width, im.height, 3

        return encode, decode, features.version("zlib" if key == "png" else "webp")

    import imagecodecs as ic
    import numpy as np

    def encode(raw, w, h):
        a = np.frombuffer(raw, dtype=np.uint8).reshape(h, w, 3)
        if key == "qoi":
            return ic.qoi_encode(a)
        return ic.jpegxl_encode(a, lossless=True, effort=5, numthreads=1)

    def decode(packet):
        a = ic.qoi_decode(packet) if key == "qoi" else ic.jpegxl_decode(packet, numthreads=1)
        return a.tobytes(), a.shape[1], a.shape[0], a.shape[2]

    return encode, decode, ic.qoi_version() if key == "qoi" else ic.jpegxl_version()


def memory(field):
    # Linux resets VmHWM across exec, independent of the parent's high-water mark.
    lines = Path("/proc/self/status").read_text().splitlines()
    return next(int(s.split()[1]) for s in lines if s.startswith(field + ":"))


def measure(key, originals):
    from PIL import Image, ImageOps
    encode, decode, version = adapter(key)
    manifest = json.loads((ROOT / "manifest.json").read_text())
    if len(manifest) != 100 or len({r["id"] for r in manifest}) != 100:
        raise ValueError("Expected 100 different accession records")
    rows = []
    seen = set()
    idle = memory("VmRSS")
    prefix = "source_" if originals else ""
    for record in manifest:
        path = (originals / f"{record['id']}.jpg" if originals
                else ROOT / f"{record['id']}.png")
        source = path.read_bytes()
        if hashlib.sha256(source).hexdigest() != record[prefix+"sha256"] or record["license"] != "CC0":
            raise ValueError(record["id"])
        with Image.open(io.BytesIO(source)) as im:
            if originals:
                im = ImageOps.exif_transpose(im).convert("RGB")
            raw = im.tobytes()
            w, h = im.size
            if im.mode != "RGB" or (w, h) != (record[prefix+"width"], record[prefix+"height"]):
                raise ValueError("Unexpected input shape")
        digest = hashlib.sha256(raw).hexdigest()
        if digest in seen:
            raise ValueError("Duplicate pixels")
        seen.add(digest)
        samples = []
        for i in range(6):
            t0 = time.perf_counter_ns()
            packet = encode(raw, w, h)
            t1 = time.perf_counter_ns()
            restored = decode(packet)
            t2 = time.perf_counter_ns()
            if restored != (raw, w, h, 3):
                raise ValueError((key, record["id"], i))
            if i == 0:
                size = len(packet)
            elif len(packet) != size:
                raise ValueError("Unstable size")
            else:
                samples.append((t1-t0, t2-t1))
            del packet, restored
        row = dict(id=record["id"], pixels_sha256=digest, raw=len(raw), bytes=size)
        for op, times in zip(("encode", "decode"), zip(*samples)):
            median = statistics.median(times)
            row[op+"_ns"] = median
            row[op+"_mad_ns"] = statistics.median(abs(x-median) for x in times)
        rows.append(row)
    return dict(version=version, idle_kib=idle, peak_kib=memory("VmHWM"), rows=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--worker", choices=CODECS)
    parser.add_argument("--output", type=Path, default=Path("results/collection.json"))
    parser.add_argument("--originals", type=Path, help="Directory of unscaled museum web JPEGs")
    args = parser.parse_args()
    if args.worker:
        print(json.dumps(measure(args.worker, args.originals)))
        return
    env = dict(os.environ, XCMP_THREADS="1", OPENBLAS_NUM_THREADS="1", OMP_NUM_THREADS="1")
    results = {}
    for key in CODECS:
        print(f"Checking {key}", file=sys.stderr, flush=True)
        results[key] = json.loads(subprocess.check_output(
            [sys.executable, __file__, "--worker", key] +
            (["--originals", str(args.originals)] if args.originals else []), env=env))
    from PIL import __version__ as pillow
    import numpy
    import imagecodecs
    cpu = next((s.split(":", 1)[1].strip() for s in Path("/proc/cpuinfo").read_text().splitlines()
               if s.startswith("model name")), platform.machine())
    info = dict(cpu=cpu, system=platform.freedesktop_os_release()["PRETTY_NAME"],
                kernel=platform.release(), arch=platform.machine(), python=platform.python_version(),
                pillow=pillow, imagecodecs=imagecodecs.__version__, numpy=numpy.__version__,
                xcmp_threads=1, warmups=1, repeats=5)
    if args.originals:
        info["inputs"] = "web"
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(dict(environment=info, codecs=results), indent=2)+"\n")


if __name__ == "__main__":
    main()
