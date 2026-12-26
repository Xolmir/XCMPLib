# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# public.py
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

"""Download public scikit-image PNGs and verify native XPXL round trips."""
import io
from pathlib import Path
import subprocess
import urllib.request

from PIL import Image

import xpxl

BASE = 'https://raw.githubusercontent.com/scikit-image/scikit-image/v0.24.0/skimage/data/'
SAMPLES = ('astronaut', 'camera', 'chelsea', 'coffee', 'logo',
           'brick', 'coins', 'grass', 'gravel', 'horse', 'moon', 'page', 'text')
CLI = Path(__file__).resolve().parents[1] / 'xcmp'


def pixels(data):
    with Image.open(io.BytesIO(data), formats=['PNG']) as im:
        im.load()
        if im.mode not in ('L', 'RGB', 'RGBA'):
            raise ValueError('Unexpected sample mode')
        return (im.tobytes(), im.width, im.height, len(im.mode)), xpxl.tags(im)


def convert(data, *flags):
    return subprocess.check_output([CLI, *flags, '-', '-'], input=data, timeout=120)


def main():
    totals = [0, 0, 0]
    print('sample,png_bytes,r16_bytes,a16_bytes')
    for name in SAMPLES:
        with urllib.request.urlopen(BASE + name + '.png', timeout=30) as response:
            data = response.read(2**21 + 1)
        if len(data) > 2**21:
            raise ValueError('Unexpected sample size')
        original = pixels(data)
        sizes = [len(data)]
        for mode in ('r16', 'a16'):
            packet = xpxl.pack(*original, engine=mode)[0]
            if xpxl.unpack(packet) != original:
                raise ValueError(f'{name}: {mode} packet round trip failed')
            # page.png contains a malformed ICC rendering intent. The C API
            # carries the bytes verbatim. Test the PNG adapter without tags.
            strip = ['--strip'] if name == 'page' else []
            expected = (original[0], (b'', b'')) if strip else original
            cli_packet = convert(data, '-e', '-m', mode, *strip)
            if pixels(convert(cli_packet, '-d')) != expected:
                raise ValueError(f'{name}: {mode} PNG round trip failed')
            if not strip and cli_packet != packet:
                raise ValueError(f'{name}: {mode} CLI and library packets differ')
            sizes.append(len(packet))
        print(name, *sizes, sep=',', flush=True)
        totals = [a + b for a, b in zip(totals, sizes)]
    print('total', *totals, sep=',')


if __name__ == '__main__':
    main()
