# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# native.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Compare the standalone CLI with the archived XPXL encoder."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zlib

from PIL import Image, ImageCms

root = Path(__file__).resolve().parents[1]
import resim


def run(*args, success=True):
    result = subprocess.run([root / 'xcmp', *args], capture_output=True,
                            env=dict(os.environ, PATH=''))
    assert (result.returncode == 0) == success, result.stderr
    assert result.returncode >= 0


def check(folder, image, **tags):
    src, packet, dst = (folder / name for name in ('a.png', 'b.xpxl', 'c.png'))
    image.save(src, **tags)
    source, meta = resim.read(src, metadata=True)
    for engine in ('r16', 'a16'):
        args = [] if engine == 'r16' else ['--engine', engine]
        run('-e', *args, src, packet)
        expected = resim.pack(source, meta, 'r16-plus' if engine == 'r16' else engine)[0]
        assert packet.read_bytes() == expected
        encoded = subprocess.check_output([root / 'xcmp', '-e', *args, '-', '-'],
                                          input=src.read_bytes())
        assert encoded == expected
        decoded = subprocess.check_output([root / 'xcmp', '-d', '-', '-'], input=encoded)
        run('--encode', src, packet, success=False)
        run('-d', packet, dst)
        assert decoded == dst.read_bytes()
        assert resim.read(dst, metadata=True) == (source, meta)
        dst.unlink()
        if tags:
            run('-d', '--strip', packet, dst)
            assert resim.read(dst, metadata=True) == (source, (b'', b''))
            dst.unlink()
            stripped = subprocess.check_output([root / 'xcmp', '-es', *args, src, '-'])
            assert resim.unpack(stripped) == (source, (b'', b''))
        packet.write_bytes(expected[:-1])
        run('-d', packet, dst, success=False)
        assert not dst.exists()
        packet.unlink()
    packet.write_bytes(resim.encode_cpi1(*source))
    run('-d', packet, dst)
    assert resim.read(dst) == source
    dst.unlink()
    packet.unlink()


with tempfile.TemporaryDirectory() as d:
    folder = Path(d)
    exif = Image.Exif()
    exif[274] = 6
    profile = ImageCms.ImageCmsProfile(ImageCms.createProfile('sRGB')).tobytes()
    check(folder, Image.new('RGB', (1, 1)), exif=exif, icc_profile=profile)
    check(folder, Image.new('L', (127, 91), 41))
    check(folder, Image.new('LA', (7, 3), (17, 0)))
    check(folder, Image.new('P', (19, 3)), transparency=0)
    rgba = Image.new('RGBA', (129, 65), (3, 5, 7, 255))
    check(folder, rgba)
    rgba.putpixel((128, 64), (40, 60, 80, 0))
    check(folder, rgba, exif=exif, icc_profile=profile)
    # Insert a private chunk after IHDR. Only ancillary chunks can be ignored.
    src = folder / 'private.png'
    rgba.save(src)
    png = src.read_bytes()
    for kind in (b'vpAg', b'VpAg'):
        chunk = bytes(4) + kind + zlib.crc32(kind).to_bytes(4, 'big')
        data = png[:33] + chunk + png[33:]
        result = subprocess.run([root / 'xcmp', '-e', '-', '-'], input=data, capture_output=True)
        if kind == b'vpAg':
            assert result.returncode == 0
            assert resim.unpack(result.stdout) == resim.read(src, metadata=True)
        else:
            assert result.returncode > 0 and not result.stdout

    src = folder / 'invalid-profile.png'
    rgba.save(src, icc_profile=b'invalid ICC', exif=exif)
    run('-e', src, folder / 'invalid.xpxl', success=False)
    clean = subprocess.check_output([root / 'xcmp', '-es', src, '-'])
    assert resim.unpack(clean) == (resim.read(src), (b'', b''))

    src = folder / 'bad.png'
    Image.new('I;16', (3, 5)).save(src)
    run('--encode', src, folder / 'wide.xpxl')
    rgba.save(src, save_all=True, append_images=[Image.new('RGBA', rgba.size)])
    run('--encode', src, folder / 'bad.xpxl', success=False)
    assert not (folder / 'bad.xpxl').exists()
    previous = Path.cwd()

    os.chdir(folder)
    Image.new('RGB', (4, 4)).save('-input.png')
    run('-m', 'r16', '-e', '--', '-input.png', '-packet')
    run('--decode', '--', '-packet', '-out.png')
    run('-ed', 'a', 'b', success=False)
    run('-d', '-m', 'r16', 'a', 'b', success=False)
    run('-e', '--engine=r8', 'a', 'b', success=False)
    run('--help')
    os.chdir(previous)
print('Native PNG and XPXL round trips OK')


for raw in (b'', b'CMT2' + bytes(range(256)), bytes(65537)):
    packed = subprocess.check_output([root / 'xcmp', 'c', '-', '-'], input=raw,
                                     stderr=subprocess.PIPE)
    restored = subprocess.check_output([root / 'xcmp', 'd', '-', '-'], input=packed,
                                       stderr=subprocess.PIPE)
    assert restored == raw
bad = subprocess.run([root / 'xcmp', '-d', '-', '-'], input=b'bad', capture_output=True)
assert bad.returncode > 0 and not bad.stdout
