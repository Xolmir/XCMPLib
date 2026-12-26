# XCMPLib for Python

This wheel contains the ctypes interface only. Build the matching Linux
library with `make libxcmplib.so` in the XCMPLib source tree. Install the
wrapper with `python -m pip install ./bindings/python` and either install
the library on the loader path or set the absolute path before import.

```sh
export XCMPLIB_LIBRARY="$PWD/libxcmplib.so"
```

```python
import xcmplib as xc
im = xc.Image(bytes([1, 2, 3, 0]), 1, 1, 4)
packet = xc.encode(im, engine="r16")
assert xc.decode(packet, max_bytes=1024) == im
```

Image takes tightly packed pixel bytes, width, height, channels (1, 3 or 4),
then optional EXIF and ICC bytes. The pixel limit excludes workspace and
metadata. Keep originals while the format is experimental.
