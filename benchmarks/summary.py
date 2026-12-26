# SPDX-License-Identifier: MIT
"""Render the verified 100-image run into Markdown and an input index."""
from collections import defaultdict
import json
import os
from pathlib import Path
import sys

root = Path(__file__).resolve().parent
source = Path(sys.argv[1]).resolve()
inputs = Path(os.path.relpath(root / "cma100", source.parent)).as_posix()
report = json.loads(source.read_text())
manifest = json.loads((root / "cma100/manifest.json").read_text())
originals = report["environment"].get("inputs") == "web"
prefix = "source_" if originals else ""
label = "unscaled web JPEGs" if originals else "thumbnails"
data = report["codecs"]
names = {"r16": "R16", "a16": "A16", "png": "PNG", "webp": "WebP",
         "qoi": "QOI", "jxl": "JPEG XL"}
if set(data) != set(names) or len(manifest) != 100:
    raise ValueError("Expected six codecs and 100 images")
groups = defaultdict(list)
for i, image in enumerate(manifest):
    groups[image["category"]].append(i)
    for result in data.values():
        row = result["rows"][i]
        if (len(result["rows"]) != 100 or row["id"] != image["id"] or
                row["pixels_sha256"] != data["r16"]["rows"][i]["pixels_sha256"] or
                row["raw"] != 3 * image[prefix+"width"] * image[prefix+"height"]):
            raise ValueError(image["id"])


def total(key, ids, column="bytes"):
    return sum(data[key]["rows"][i][column] for i in ids)


def sizes(ids):
    return " | ".join(f"{total(k, ids):,}" for k in names)


all_ids = range(100)
raw = total("r16", all_ids, "raw")
env = report["environment"]
print("# CMA100 · verified RGB round trips\n")
print(f'{env["cpu"]} · {env["arch"]} · {env["system"]} {env["kernel"]}\n')
print(f'Python {env["python"]} · Pillow {env["pillow"]} · NumPy {env["numpy"]} · imagecodecs {env["imagecodecs"]}\n')
print(f'{raw:,} pixel bytes across 100 {label}. [Method and licenses]({inputs}/README.md) · [Raw rows]({source.name})\n')
print("## Encoded size\n")
print("| Codec | Bytes | Raw ÷ encoded | Bits/pixel | Smaller than R16 |")
print("|---|---:|---:|---:|---:|")
for k, label in names.items():
    n = total(k, all_ids)
    wins = sum(total(k, [i]) < total("r16", [i]) for i in all_ids)
    print(f"| {label} | {n:,} | {raw/n:.3f} | {24*n/raw:.3f} | {wins if k!='r16' else '—'} |")
print("\n## Time and memory\n")
print("Times sum per-image medians. Throughput uses decimal MB of raw pixels per second. "
      "RSS includes the interpreter, adapters, image loader and native workspaces.\n")
print("| Codec | Encode ms | Decode ms | Encode MB/s | Decode MB/s |")
print("|---|---:|---:|---:|---:|")
for k, label in names.items():
    e, d = (total(k, all_ids, x+"_ns")/1e6 for x in ("encode", "decode"))
    print(f"| {label} | {e:.2f} | {d:.2f} | {raw/e/1000:.2f} | {raw/d/1000:.2f} |")
print("\n| Codec | Before inputs (MiB) | Peak RSS (MiB) |")
print("|---|---:|---:|")
for k, label in names.items():
    print(f'| {label} | {data[k]["idle_kib"]/1024:.2f} | {data[k]["peak_kib"]/1024:.2f} |')
print("\n## Bytes by object type\n")
print("| Category | Count | R16 | A16 | PNG | WebP | QOI | JPEG XL |")
print("|---|---:|---:|---:|---:|---:|---:|---:|")
for group, ids in groups.items():
    print(f"| {group} | {len(ids)} | {sizes(ids)} |")
print("\n## Inputs and packet bytes\n")
fmt = "JPEG" if originals else "PNG"
print(f"Each object ID links to its museum record. Dimensions link to the exact {fmt} tested.")
for group, ids in groups.items():
    print(f"\n### {group}\n")
    print("| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |")
    print("|---|---|---:|---:|---:|---:|---:|---:|")
    for i in ids:
        r = manifest[i]
        path = r["source"] if originals else f'{inputs}/{r["id"]}.png'
        print(f'| [{r["id"]}]({r["record"]}) | [{r[prefix+"width"]}×{r[prefix+"height"]}]({path}) | {sizes([i])} |')
