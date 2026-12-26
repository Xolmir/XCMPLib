# SPDX-License-Identifier: MIT
"""Cache the exact CMA100 web JPEGs outside version control."""
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
CACHE = ROOT.parent / "results/cma100"


def fetch(record, directory):
    url = record["source"]
    if (record["license"] != "CC0" or not isinstance(record["id"], int)
            or not url.startswith("https://openaccess-cdn.clevelandart.org/")):
        raise ValueError("Unexpected museum record")
    target = directory / f"{record['id']}.jpg"
    expected = record["source_sha256"]
    if target.exists():
        if hashlib.sha256(target.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Checksum mismatch in {target}. Move it aside to fetch again.")
        return False
    with tempfile.TemporaryDirectory(dir=directory) as tmp:
        path = Path(tmp) / "image.jpg"
        subprocess.run(["curl", "--fail", "--silent", "--show-error", "--retry", "2",
                        "--max-time", "60", "--max-filesize", "8388608",
                        "--output", str(path), url], check=True)
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Source changed at {url}")
        path.replace(target)
    return True


if __name__ == "__main__":
    records = json.loads((ROOT / "cma100/manifest.json").read_text())
    CACHE.mkdir(parents=True, exist_ok=True)
    downloaded = sum(fetch(record, CACHE) for record in records)
    print(f"Verified {len(records)} web JPEGs in {CACHE} ({downloaded} downloaded)")
