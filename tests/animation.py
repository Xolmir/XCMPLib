# SPDX-License-Identifier: MIT
import ctypes as ct
import io
from pathlib import Path
import tempfile
from PIL import Image

import xcmp_animation as anim
import xcmplib as xc


class Frame(ct.Structure):
    _fields_ = [(k, ct.c_uint) for k in ("count", "loop", "width", "height", "ms")] + [
        ("packet", ct.c_void_p), ("size", ct.c_size_t)]


lookup = xc._lib.xcmp_animation_frame
lookup.argtypes = [ct.c_char_p, ct.c_size_t, ct.c_uint, ct.POINTER(Frame)]
lookup.restype = ct.c_size_t
a = xc.Image(bytes([4, 2, 1, 0, 5, 9, 11, 255])*150, 30, 10, 4)
b = xc.Image(bytes([1, 2, 3, 127])*300, 30, 10, 4)
frames = [(a, 20), (b, 33), (b, 41), (a, 100)]
for engine in ("r16", "a16"):
    packet = anim.encode(frames, 3, engine)
    assert anim.decode(packet) == (frames, 3)
    native = Frame()
    for i, (im, duration) in enumerate(frames):
        assert lookup(packet, len(packet), i, native) == len(im.pixels)
        assert native.ms == duration and native.count == 4 and native.loop == 3
        assert xc.decode(ct.string_at(native.packet, native.size)) == im
    assert not lookup(packet, len(packet), 4, native)
    for bad in [b"", packet[:-1], packet+b"x", b"BAD!"+packet[4:]]:
        assert not lookup(bad, len(bad), 0, native)
        try:
            anim.decode(bad)
        except ValueError:
            continue
        raise AssertionError("Accepted invalid animation")
    out = io.BytesIO()
    anim.write_apng(packet, out)
    with tempfile.TemporaryDirectory() as d:
        path = Path(d)/"out.png"
        path.write_bytes(out.getvalue())
        assert anim.decode(anim.import_image(path)) == (frames, 3)
        gif = Path(d)/"in.gif"
        Image.new("RGB", (4, 4), "red").save(gif, save_all=True,
            append_images=[Image.new("RGB", (4, 4), "blue")], loop=1, duration=[30, 70])
        images, loop = anim.decode(anim.import_image(gif))
        assert loop == 2 and [ms for _, ms in images] == [30, 70]
# Packet overhead still counts towards the independent file size limit.
previous = anim.MAX_FILE
try:
    anim.MAX_FILE = len(anim.encode(frames)) - 1
    try:
        anim.encode(frames)
    except ValueError:
        pass
    else:
        raise AssertionError("Encoded an oversized animation")
finally:
    anim.MAX_FILE = previous
print("XAN1 and APNG round trips OK")
