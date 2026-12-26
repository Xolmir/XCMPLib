# SPDX-License-Identifier: MIT
"""Generate narrow Markdown tables and an SVG from a run.py JSON file."""
import json
from pathlib import Path
import sys
from html import escape

path = Path(sys.argv[1])
data = json.loads(path.read_text())
env = data["environment"]
rows = data["rows"]
print(f'# {env["device"]} · {env["cpu"]}')
print(f'\n{env["arch"]}, {env["cpus"]} logical CPUs available, Linux {env["kernel"]}.')
print(f'Build: {env["build"]}. Python {env["python"]}.')
print(f'Peak RSS across this entire run: {env["run_peak_rss_KiB"] / 1024:.1f} MiB.')
print(f'\n[Raw data and dependency versions]({path.name}) · [Method](../README.md)')
print('\nTimings are medians in milliseconds. Device, software and input all affect them.')
for group in ("real", "synthetic", "metadata"):
    cases = [r for r in rows if r["suite"] == group]
    if not cases:
        continue
    print(f'\n## {group.title()} inputs\n')
    print('| Input | Channels | Codec | Bytes | Encode | Decode |')
    print('|---|---:|---|---:|---:|---:|')
    for r in cases:
        print('| {sample} | {channels} | {codec} | {bytes:,} | {encode_ms:.3f} | {decode_ms:.3f} |'.format(**r))
threads = [r for r in rows if r["suite"] == "threads"]
if threads:
    print('\n## R16 worker caps on a 6 MiB synthetic image\n')
    print('| Cap | Encode ms | Decode ms | Encode × | Decode × |')
    print('|---:|---:|---:|---:|---:|')
    for r in threads:
        print('| {workers} | {encode_ms:.3f} | {decode_ms:.3f} | {encode_speedup:.2f} | {decode_speedup:.2f} |'.format(**r))
    print(f'\n![Median times by worker cap]({path.stem}.svg)')
    peak = max(max(r["encode_ms"], r["decode_ms"]) for r in threads)
    with path.with_suffix(".svg").open("w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 {74+64*len(threads)}">\n')
        f.write('<rect width="100%" height="100%" fill="#101c2c"/>\n')
        f.write('<g fill="white" font-family="sans-serif" font-size="15">\n')
        f.write(f'<text x="16" y="28">{escape(env["cpu"])} · R16 · median time (ms)</text>\n')
        for i,r in enumerate(threads):
            y = 64+i*64
            f.write(f'<text x="16" y="{y+10}">Cap {r["workers"]}</text>\n')
            for label,color in [("encode","#66d9ce"),("decode","#e9ad66")]:
                value = r[label+"_ms"]
                width = round(380*value/peak,2)
                f.write(f'<text x="82" y="{y}">{label}</text><rect x="155" y="{y-12}" width="{width}" height="13" fill="{color}"/><text x="{164+width}" y="{y}">{value:.2f}</text>\n')
                y += 22
        f.write('</g></svg>\n')
