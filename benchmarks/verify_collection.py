# SPDX-License-Identifier: MIT
"""Check the public corpus and the recorded rows offline with Pillow."""
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageOps
import sys

root = Path(__file__).resolve().parent
manifest = json.loads((root / "cma100/manifest.json").read_text())


def verify(name, folder, suffix, prefix):
    results = json.loads((root / f"reports/{name}.json").read_text())["codecs"]
    seen = set()
    for i, record in enumerate(manifest):
        path = folder / f"{record['id']}.{suffix}"
        checksum = hashlib.sha256(path.read_bytes()).hexdigest()
        if record["license"] != "CC0" or checksum != record[prefix + "sha256"]:
            raise ValueError(path)
        with Image.open(path) as image:
            if prefix:
                image = ImageOps.exif_transpose(image).convert("RGB")
            if image.mode != "RGB" or image.size != (record[prefix+"width"], record[prefix+"height"]):
                raise ValueError(path)
            digest = hashlib.sha256(image.tobytes()).hexdigest()
        seen.add(digest)
        for codec in results.values():
            row = codec["rows"][i]
            if row["id"] != record["id"] or row["pixels_sha256"] != digest:
                raise ValueError(path)
    if len(manifest) != 100 or len(seen) != 100:
        raise ValueError("Expected 100 distinct images")
    print(f"Verified 100 {suffix} files and decoded pixel hashes")


verify("collection", root / "cma100", "png", "")
if "--originals" in sys.argv:
    verify("originals", root.parent / "results/cma100", "jpg", "source_")
