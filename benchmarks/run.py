# SPDX-License-Identifier: MIT
"""Offline comparisons. CSV goes to stdout, progress to stderr."""
import argparse
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import platform
import resource
import statistics
import subprocess
import sys
import time
import zlib
import zipfile

import xcmplib as xc
from samples import gradient, photos, scaling, synthetic


def adapters(extra):
    yield "r16", xc.encode, xc.decode
    yield "a16", lambda im: xc.encode(im, "a16"), xc.decode
    if not extra:
        return
    from PIL import Image, features

    def pillow_encode(im, fmt, options):
        img = Image.frombytes({1:"L", 3:"RGB", 4:"RGBA"}[im.channels],
                              (im.width, im.height), im.pixels)
        out = io.BytesIO()
        img.save(out, format=fmt, **options)
        return out.getvalue()

    def pillow_decode(packet):
        with Image.open(io.BytesIO(packet)) as img:
            return xc.Image(img.tobytes(), *img.size, len(img.getbands()))

    yield "png", lambda im: pillow_encode(im, "PNG", {"compress_level":6}), pillow_decode
    if features.check("webp"):
        yield "webp", lambda im: pillow_encode(im, "WEBP", dict(lossless=True, exact=True, method=4)), pillow_decode
    Image.init()
    if "QOI" in Image.OPEN and "QOI" in Image.SAVE:
        yield "qoi", lambda im: pillow_encode(im, "QOI", {}), pillow_decode
    try:
        import imagecodecs as ic
        import numpy as np
    except ImportError:
        return

    def jxl_encode(im):
        shape = (im.height, im.width) + ((im.channels,) if im.channels > 1 else ())
        return ic.jpegxl_encode(np.frombuffer(im.pixels, dtype=np.uint8).reshape(shape),
                                lossless=True, effort=5, numthreads=1)

    def jxl_decode(packet):
        a = ic.jpegxl_decode(packet, numthreads=1)
        return xc.Image(a.tobytes(), a.shape[1], a.shape[0], 1 if a.ndim == 2 else a.shape[2])

    yield "jxl", jxl_encode, jxl_decode


def environment(args):
    cpu = subprocess.check_output(["lscpu"], env=dict(os.environ, LC_ALL="C"), text=True)
    model = next((s.split(":",1)[1].strip() for s in cpu.splitlines()
                  if s.startswith("Model name:")), "unknown")
    env = dict(device=args.device, cpu=model, arch=platform.machine(), kernel=platform.release(),
               cpus=len(os.sched_getaffinity(0)), python=platform.python_version(),
               zlib=zlib.ZLIB_RUNTIME_VERSION, build=args.build, repeats=args.repeat)
    if not args.native:
        from PIL import Image, features
        env.update(pillow=Image.__version__, webp=features.version("webp"),
                   png_zlib=features.version("zlib"))
        try:
            import imagecodecs as ic
            env["jpegxl"] = ic.jpegxl_version()
            env["imagecodecs"] = ic.__version__
        except ImportError:
            pass
    return env


def photo_inputs(path):
    if not path:
        yield from photos()
        return
    with zipfile.ZipFile(path) as archive:
        for item in json.loads(archive.read("manifest.json")):
            name, width, height, channels, digest = item
            raw = archive.read(name + ".raw")
            if hashlib.sha256(raw).hexdigest() != digest:
                raise ValueError("Invalid raw sample")
            yield name, xc.Image(raw, width, height, channels)


def export_photos(path):
    manifest = []
    with zipfile.ZipFile(path, "x", compression=zipfile.ZIP_DEFLATED) as archive:
        for name, im in photos():
            archive.writestr(name + ".raw", im.pixels)
            manifest.append([name, im.width, im.height, im.channels,
                             hashlib.sha256(im.pixels).hexdigest()])
        archive.writestr("manifest.json", json.dumps(manifest))


def cases(args):
    if args.suite in ("real", "full", "quick"):
        for name, im in photo_inputs(args.raw):
            if args.suite != "quick" or name in ("camera.png", "coffee.png"):
                yield "real", name, im
    if args.suite == "quick":
        yield "synthetic", "gradient", gradient()
    if args.suite in ("synthetic", "full"):
        for name, im in synthetic():
            yield "synthetic", name, im
    if args.suite in ("threads", "full"):
        for name, im in scaling():
            yield "threads", name, im
    if args.suite in ("metadata", "full"):
        yield "metadata", "markers", gradient()._replace(exif=b"x\0y", icc=b"icc")


def measure(case, name, im, codecs, cap, repeat):
    os.environ["XCMP_THREADS"] = str(cap)
    times = {key: [] for key, _, _ in codecs}
    sizes = {}
    for i in range(repeat+1):
        offset = i % len(codecs)
        for key, encode, decode in codecs[offset:] + codecs[:offset]:
            start = time.perf_counter_ns()
            packet = encode(im)
            middle = time.perf_counter_ns()
            restored = decode(packet)
            end = time.perf_counter_ns()
            if restored != im or sizes.setdefault(key, len(packet)) != len(packet):
                raise ValueError(f"{name} failed verification with {key}")
            if i:
                times[key].append(((middle-start)/1e6, (end-middle)/1e6))
    for key, runs in times.items():
        pixels = im.width * im.height
        raw = len(im.pixels)
        size = sizes[key]
        row = dict(suite=case, sample=name, width=im.width, height=im.height,
                   channels=im.channels, sha256=hashlib.sha256(im.pixels).hexdigest(),
                   codec=key, workers=cap if key in ("r16","a16") else None,
                   raw=raw, bytes=size, ratio=round(raw/size,4), bpp=round(size*8/pixels,4))
        for op, values in zip(("encode","decode"), zip(*runs)):
            ms = statistics.median(values)
            row[op+"_ms"] = round(ms,5)
            row[op+"_mad_ms"] = round(statistics.median(abs(t-ms) for t in values),5)
            row[op+"_MB_s"] = round(raw/ms/1000,3)
            row[op+"_MP_s"] = round(pixels/ms/1000,3)
        yield row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("suite", nargs="?", default="quick",
                        choices=["quick","real","synthetic","threads","metadata","full"])
    parser.add_argument("--native", action="store_true", help="only R16 and A16")
    parser.add_argument("--device", default="local")
    parser.add_argument("--build", default="unspecified")
    parser.add_argument("--repeat", type=int, default=5)
    parser.add_argument("--report", type=Path)
    parser.add_argument("--export-photos", type=Path)
    parser.add_argument("--raw", type=Path)
    args = parser.parse_args()
    if args.export_photos:
        export_photos(args.export_photos)
        return
    cap = int(os.getenv("XCMP_THREADS", "1"))
    if args.repeat < 1 or cap not in range(1,13):
        parser.error("positive repeat count and worker cap 1..12 required")
    env = environment(args)
    print(json.dumps(env), file=sys.stderr)
    codecs = list(adapters(not args.native))
    rows = []
    for case, name, im in cases(args):
        selected = [c for c in codecs if not (
            (c[0] in ("webp","qoi") and im.channels == 1) or
            (c[0]=="webp" and im.channels==4 and im.pixels[3::4].count(255)==im.width*im.height) or
            (case=="metadata" and c[0] not in ("r16","a16")) or
            (case=="threads" and c[0]!="r16"))]
        caps = sorted({1,2,4,6,12,min(12,env["cpus"])}) if case=="threads" else [cap]
        if case=="threads":
            caps = [v for v in caps if v<=env["cpus"]]
        for limit in caps:
            new = list(measure(case,name,im,selected,limit,args.repeat))
            if case=="threads":
                if limit == 1:
                    base = new[0]
                for op in ("encode","decode"):
                    new[0][op+"_speedup"] = round(base[op+"_ms"]/new[0][op+"_ms"],3)
            rows.extend(new)
    env["run_peak_rss_KiB"] = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    if args.report:
        args.report.write_text(json.dumps(dict(environment=env, rows=rows), indent=2)+"\n")
    writer = csv.DictWriter(sys.stdout, fieldnames=list(dict.fromkeys(k for r in rows for k in r)))
    writer.writeheader()
    writer.writerows(rows)


if __name__ == "__main__":
    main()
