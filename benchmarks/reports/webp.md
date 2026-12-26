# Lossless WebP gallery · RGBA

All five lossless files from [Google's gallery](https://developers.google.com/speed/webp/gallery2). The source column shows the downloaded file size. The other columns are complete new packets from the same unscaled RGBA pixels. All three encoders passed byte-for-byte decode checks, including RGB under transparent pixels.

Pillow 13.0.0, libwebp 1.6.0, lossless, exact, method 4. Run `make benchmark-webp` with Pillow, WebP support and curl. The [runner](../webp_gallery.py) pins file hashes and caches inputs outside Git.

| File | Pixels | Source bytes | WebP bytes | R16 bytes | A16 bytes |
|---|---|---:|---:|---:|---:|
| [1](https://www.gstatic.com/webp/gallery3/1_webp_ll.webp) | 400×301 | 81,836 | 87,794 | 90,142 | 97,448 |
| [2](https://www.gstatic.com/webp/gallery3/2_webp_ll.webp) | 386×395 | 27,650 | 28,752 | 34,558 | 38,228 |
| [3](https://www.gstatic.com/webp/gallery3/3_webp_ll.webp) | 800×600 | 152,614 | 158,962 | 161,313 | 189,192 |
| [4](https://www.gstatic.com/webp/gallery3/4_webp_ll.webp) | 421×163 | 33,986 | 35,188 | 45,584 | 48,429 |
| [5](https://www.gstatic.com/webp/gallery3/5_webp_ll.webp) | 300×300 | 99,434 | 100,454 | 123,706 | 133,759 |
| Total | | 395,520 | 411,150 | 455,303 | 507,056 |
