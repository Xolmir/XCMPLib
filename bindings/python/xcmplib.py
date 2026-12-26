# SPDX-License-Identifier: MIT
"""In-process XPXL bindings for libxcmplib. No Pillow dependency."""
import ctypes as ct
import os
import sys
from typing import NamedTuple


class Image(NamedTuple):
    pixels: bytes
    width: int
    height: int
    channels: int
    exif: bytes = b""
    icc: bytes = b""

    @property
    def depth(self):
        return 8 * len(self.pixels) // (self.width * self.height * self.channels)


_default = {"darwin": "libxcmplib.dylib", "win32": "libxcmplib.dll"}
_path = os.environ.get("XCMPLIB_LIBRARY", _default.get(sys.platform, "libxcmplib.so"))
try:
    _lib = ct.CDLL(_path)
except OSError as exc:
    raise ImportError(f"Cannot load {_path}. Set XCMPLIB_LIBRARY to the absolute "
                      f"path of the matching native library. {exc}") from exc


class _Image(ct.Structure):
    _fields_ = [
        ('width', ct.c_uint), ('height', ct.c_uint), ('channels', ct.c_uint),
        ('exif', ct.c_void_p), ('exif_size', ct.c_size_t),
        ('icc', ct.c_void_p), ('icc_size', ct.c_size_t),
    ]


_image_ptr = ct.POINTER(_Image)
_lib.xcmp_xpxl_bound.argtypes = [_image_ptr]
_lib.xcmp_xpxl_bound.restype = ct.c_size_t
_lib.xcmp_xpxl_encode.argtypes = [
    _image_ptr, ct.c_char_p, ct.c_size_t, ct.c_uint, ct.c_void_p, ct.c_size_t,
]
_lib.xcmp_xpxl_encode.restype = ct.c_size_t
_lib.xcmp_xpxl_info.argtypes = [ct.c_char_p, ct.c_size_t, _image_ptr]
_lib.xcmp_xpxl_info.restype = ct.c_size_t
_lib.xcmp_xpxl_decode.argtypes = [ct.c_char_p, ct.c_size_t, ct.c_void_p, ct.c_size_t]
_lib.xcmp_xpxl_decode.restype = ct.c_int


for _suffix in ("bound", "encode", "info", "decode"):
    _source = getattr(_lib, "xcmp_xpxl_" + _suffix)
    _wide = getattr(_lib, "xcmp_xp16_" + _suffix)
    _wide.argtypes = _source.argtypes
    _wide.restype = _source.restype


def encode(image: Image, engine: str = "r16", *, depth: int = 8) -> bytes:
    """Encode interleaved bytes. For depth=16, supply MSB-first samples."""
    pixels, w, h, channels, exif, icc = image
    if not all(isinstance(x, bytes) for x in (pixels, exif, icc)):
        raise TypeError("pixels and metadata must be bytes")
    if (engine not in ("r16", "a16") or channels not in (1, 3, 4)
            or not 1 <= w <= 65535 or not 1 <= h <= 65535
            or depth not in (8, 16) or len(pixels) != w * h * channels * (depth // 8)):
        raise ValueError("invalid engine or image dimensions")
    info = _Image(w, h, channels, ct.cast(exif, ct.c_void_p), len(exif),
                  ct.cast(icc, ct.c_void_p), len(icc))
    bound = _lib.xcmp_xp16_bound if depth == 16 else _lib.xcmp_xpxl_bound
    pack = _lib.xcmp_xp16_encode if depth == 16 else _lib.xcmp_xpxl_encode
    capacity = bound(ct.byref(info))
    if not capacity:
        raise ValueError("image exceeds XPXL limits")
    out = ct.create_string_buffer(capacity)
    size = pack(ct.byref(info), pixels, len(pixels), 1 if engine == "r16" else 2, out, capacity)
    if not size:
        raise ValueError("encoding failed")
    return out[:size]


def decode(packet: bytes, *, max_bytes: int = 512 << 20) -> Image:
    """Limit decoded pixel bytes and copy metadata before releasing the packet."""
    if not isinstance(packet, bytes):
        raise TypeError("packet must be bytes")
    info = _Image()
    wide = packet.startswith(b"XP16")
    inspect = _lib.xcmp_xp16_info if wide else _lib.xcmp_xpxl_info
    unpack = _lib.xcmp_xp16_decode if wide else _lib.xcmp_xpxl_decode
    size = inspect(packet, len(packet), ct.byref(info))
    if not 0 < size <= max_bytes:
        raise ValueError("invalid packet or pixel limit exceeded")
    out = ct.create_string_buffer(size)
    if not unpack(packet, len(packet), out, size):
        raise ValueError("decoding failed")
    return Image(out.raw, info.width, info.height, info.channels,
                 ct.string_at(info.exif, info.exif_size),
                 ct.string_at(info.icc, info.icc_size))
