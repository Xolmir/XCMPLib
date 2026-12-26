# SPDX-License-Identifier: MIT
"""Exercise the installed CLI codecs through pipes, including sanitizer builds."""
import io
import os
import subprocess
import tempfile
from pathlib import Path
from PIL import Image

exe = os.environ.get('XCMP_CLI') or Path(__file__).resolve().parents[1] / 'xcmp'


def run(data, *args, fail=False):
    p = subprocess.run([exe, *args], input=data, capture_output=True, timeout=30)
    assert p.returncode in ((1, 2) if fail else (0,)), (args, p.returncode, p.stderr)
    assert b'runtime error:' not in p.stderr and b'Sanitizer' not in p.stderr, p.stderr
    if fail:
        assert not p.stdout
    return p.stdout


def image_bytes(im, fmt):
    buf = io.BytesIO()
    im.save(buf, fmt)
    return buf.getvalue()


help_text = run(b'', '--help').decode()
formats = set(help_text.split('Image formats: ')[1].splitlines()[0].split())
assert {'png', 'bmp', 'qoi'} <= formats
if os.environ.get('REQUIRE_FORMATS'):
    assert {'jpeg', 'webp', 'tiff', 'jxl'} <= formats, formats

for mode in ('RGB', 'RGBA', 'L', 'I;16'):
    n = {'RGB': 3, 'RGBA': 4, 'L': 1, 'I;16': 2}[mode]
    raw = bytes((i * 83 + 7) % 256 for i in range(17 * 13 * n))
    im = Image.frombytes(mode, (17, 13), raw)
    png = image_bytes(im, 'PNG')
    for engine in ('r16', 'a16'):
        packet = run(png, '-e', '-m', engine, '-', '-')
        for fmt in sorted(formats):
            reject = (mode == 'I;16' and fmt not in ('png', 'jxl', 'tiff')) or (
                fmt == 'jpeg' and mode == 'RGBA')
            blob = run(packet, '-d', '--format', fmt, '-', '-', fail=reject)
            if reject:
                continue
            restored = run(blob, '-e', '-m', engine, '-', '-')
            out = Image.open(io.BytesIO(run(restored, '-d', '-', '-')))
            assert out.size == im.size
            if fmt == 'jpeg':
                assert blob.startswith(b'\xff\xd8')
            elif mode == 'I;16':
                assert out.convert('I;16').tobytes() == raw
            else:
                assert out.convert('RGBA').tobytes() == im.convert('RGBA').tobytes(), (mode, fmt)
            if fmt in ('bmp', 'qoi', 'tiff', 'jxl', 'webp'):
                run(blob[:14], '-e', '-', '-', fail=True)
        run(packet, '-d', '-f', 'unknown', '-', '-', fail=True)
        run(packet[:-1], '-d', '-', '-', fail=True)

with tempfile.TemporaryDirectory() as folder:
    dest = Path(folder) / 'result.BmP'
    packet = run(image_bytes(Image.new('RGB', (3, 7)), 'BMP'), '-e', '-', '-')
    run(packet, '-d', '-', dest)
    assert dest.read_bytes().startswith(b'BM')
    run(packet, '-d', '-', dest, fail=True)
    run(packet, '-e', '-f', 'png', '-', '-', fail=True)
print('CLI image formats passed:', *sorted(formats))
