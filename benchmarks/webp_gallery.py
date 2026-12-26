# SPDX-License-Identifier: MIT
"""Compare complete packet sizes on Google's five lossless WebP gallery files."""
import hashlib
import json
import io
from pathlib import Path
import subprocess

from PIL import Image, features
import xcmplib as xc

CACHE = Path(__file__).resolve().parents[1] / "results/webp"
SOURCES = json.loads(Path(__file__).with_name("webp_sources.json").read_text())


def source(name):
    url = SOURCES[name]["url"]
    if not url.startswith("https://www.gstatic.com/webp/"):
        raise ValueError(url)
    CACHE.mkdir(parents=True, exist_ok=True)
    path = CACHE / name
    data = path.read_bytes() if path.exists() else subprocess.check_output(
        ["curl", "-fsS", "--retry", "2", "--max-time", "60", "--max-filesize", "8388608", url])
    if hashlib.sha256(data).hexdigest() != SOURCES[name]["sha256"]:
        raise ValueError(f"Unexpected source for {url}")
    if not path.exists():
        path.write_bytes(data)
    return url, data


def measure(data):
    with Image.open(io.BytesIO(data)) as im:
        if im.mode != "RGBA":
            raise ValueError(im.mode)
        image = xc.Image(im.tobytes(), *im.size, 4)
        out = io.BytesIO()
        im.save(out, "WEBP", lossless=True, exact=True, method=4)
    with Image.open(io.BytesIO(out.getvalue())) as restored:
        if xc.Image(restored.tobytes(), *restored.size, len(restored.getbands())) != image:
            raise ValueError("WebP round trip failed")
    sizes = [len(data), len(out.getvalue())]
    for engine in ("r16", "a16"):
        packet = xc.encode(image, engine)
        if xc.decode(packet) != image:
            raise ValueError(engine)
        sizes.append(len(packet))
    return f"{image.width}×{image.height}", sizes


def main():
    CACHE.mkdir(parents=True, exist_ok=True)
    print("# Lossless WebP gallery · RGBA\n")
    print("All five lossless files from [Google's gallery](https://developers.google.com/speed/webp/gallery2). "
          "The source column shows the downloaded file size. The other columns are complete new packets "
          "from the same unscaled RGBA pixels. All three encoders passed byte-for-byte decode checks, "
          "including RGB under transparent pixels.\n")
    print(f"Pillow {Image.__version__}, libwebp {features.version('webp')}, lossless, exact, method 4. "
          "Run `make benchmark-webp` with Pillow, WebP support and curl. "
          "The [runner](../webp_gallery.py) pins file hashes and caches inputs outside Git.\n")
    print("| File | Pixels | Source bytes | WebP bytes | R16 bytes | A16 bytes |")
    print("|---|---|---:|---:|---:|---:|")
    totals = [0] * 4
    for i in range(1, 6):
        url, data = source(f"{i}.webp")
        shape, sizes = measure(data)
        totals = [a+b for a, b in zip(totals, sizes)]
        print(f"| [{i}]({url}) | {shape} | " + " | ".join(f"{n:,}" for n in sizes) + " |")
    print("| Total | | " + " | ".join(f"{n:,}" for n in totals) + " |")


if __name__ == "__main__":
    main()
