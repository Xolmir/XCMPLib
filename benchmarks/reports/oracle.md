# Oracle Cloud VM · Neoverse-N1

aarch64, 2 logical CPUs available, Linux 7.0.0-1013-oracle.
Build: Zig 0.13.0 -O3 PORTABLE=1 aarch64-linux-gnu.2.31. Python 3.12.3.
Peak RSS across this entire run: 81.5 MiB.

[Raw data and dependency versions](oracle.json) · [Method](../README.md)

Timings are medians in milliseconds. Device, software and input all affect them.

## Real inputs

| Input | Channels | Codec | Bytes | Encode | Decode |
|---|---:|---|---:|---:|---:|
| astronaut.png | 3 | r16 | 349,160 | 19.873 | 17.015 |
| astronaut.png | 3 | a16 | 372,748 | 314.626 | 358.479 |
| brick.png | 1 | r16 | 89,957 | 6.166 | 5.168 |
| brick.png | 1 | a16 | 96,733 | 90.305 | 105.499 |
| camera.png | 1 | r16 | 126,096 | 6.280 | 5.240 |
| camera.png | 1 | a16 | 133,145 | 106.536 | 121.710 |
| coffee.png | 3 | r16 | 357,552 | 19.642 | 16.904 |
| coffee.png | 3 | a16 | 384,235 | 298.301 | 339.609 |
| grass.png | 1 | r16 | 212,640 | 7.578 | 5.454 |
| grass.png | 1 | a16 | 217,161 | 137.659 | 129.235 |
| gravel.png | 1 | r16 | 185,660 | 7.292 | 5.456 |
| gravel.png | 1 | a16 | 191,411 | 127.226 | 119.954 |

## Synthetic inputs

| Input | Channels | Codec | Bytes | Encode | Decode |
|---|---:|---|---:|---:|---:|
| gradient | 4 | r16 | 13,753 | 3.740 | 2.901 |
| gradient | 4 | a16 | 3,591 | 74.203 | 90.763 |
| solid | 1 | r16 | 100 | 1.094 | 0.867 |
| solid | 1 | a16 | 64 | 16.685 | 20.926 |
| solid | 3 | r16 | 175 | 1.214 | 0.936 |
| solid | 3 | a16 | 106 | 49.965 | 62.924 |
| solid | 4 | r16 | 212 | 1.568 | 1.246 |
| solid | 4 | a16 | 127 | 66.550 | 83.782 |
| horizontal | 1 | r16 | 168 | 1.071 | 0.865 |
| horizontal | 1 | a16 | 82 | 16.681 | 20.929 |
| horizontal | 3 | r16 | 180 | 1.223 | 0.955 |
| horizontal | 3 | a16 | 163 | 50.005 | 62.893 |
| horizontal | 4 | r16 | 212 | 1.586 | 1.242 |
| horizontal | 4 | a16 | 202 | 66.597 | 83.696 |
| vertical | 1 | r16 | 108 | 0.419 | 0.311 |
| vertical | 1 | a16 | 300 | 16.694 | 20.930 |
| vertical | 3 | r16 | 187 | 1.318 | 1.037 |
| vertical | 3 | a16 | 818 | 50.126 | 62.900 |
| vertical | 4 | r16 | 224 | 1.687 | 1.354 |
| vertical | 4 | a16 | 1,075 | 66.780 | 83.796 |
| radial | 1 | r16 | 8,908 | 1.096 | 0.864 |
| radial | 1 | a16 | 6,820 | 20.396 | 24.353 |
| radial | 3 | r16 | 19,153 | 3.774 | 3.190 |
| radial | 3 | a16 | 21,123 | 60.848 | 72.717 |
| radial | 4 | r16 | 27,894 | 4.948 | 4.108 |
| radial | 4 | a16 | 27,900 | 81.219 | 96.977 |
| checker | 1 | r16 | 668 | 0.502 | 0.375 |
| checker | 1 | a16 | 339 | 16.738 | 20.939 |
| checker | 3 | r16 | 1,199 | 1.580 | 1.256 |
| checker | 3 | a16 | 912 | 50.202 | 62.913 |
| checker | 4 | r16 | 1,767 | 2.057 | 1.660 |
| checker | 4 | a16 | 1,208 | 66.909 | 83.808 |
| stripes | 1 | r16 | 188 | 1.076 | 0.873 |
| stripes | 1 | a16 | 108 | 16.697 | 20.947 |
| stripes | 3 | r16 | 211 | 1.221 | 0.953 |
| stripes | 3 | a16 | 236 | 50.012 | 62.888 |
| stripes | 4 | r16 | 258 | 1.587 | 1.241 |
| stripes | 4 | a16 | 301 | 66.608 | 83.716 |
| white-noise | 1 | r16 | 65,562 | 1.409 | 0.070 |
| white-noise | 1 | a16 | 65,562 | 35.458 | 0.096 |
| white-noise | 3 | r16 | 196,634 | 4.893 | 0.203 |
| white-noise | 3 | a16 | 196,634 | 118.802 | 0.214 |
| white-noise | 4 | r16 | 262,170 | 7.124 | 0.386 |
| white-noise | 4 | a16 | 262,170 | 147.436 | 0.268 |
| low-noise | 1 | r16 | 29,034 | 1.286 | 1.011 |
| low-noise | 1 | a16 | 28,768 | 25.241 | 29.271 |
| low-noise | 3 | r16 | 95,170 | 4.852 | 4.072 |
| low-noise | 3 | a16 | 98,182 | 83.742 | 94.854 |
| low-noise | 4 | r16 | 124,350 | 6.360 | 5.242 |
| low-noise | 4 | a16 | 127,053 | 111.774 | 127.639 |
| perlin | 1 | r16 | 14,651 | 1.364 | 1.104 |
| perlin | 1 | a16 | 12,249 | 20.434 | 24.404 |
| perlin | 3 | r16 | 38,301 | 4.772 | 4.142 |
| perlin | 3 | a16 | 41,508 | 61.554 | 73.372 |
| perlin | 4 | r16 | 52,413 | 6.196 | 5.350 |
| perlin | 4 | a16 | 53,714 | 81.780 | 97.778 |
| xor | 1 | r16 | 9,671 | 1.205 | 0.950 |
| xor | 1 | a16 | 2,660 | 19.912 | 24.047 |
| xor | 3 | r16 | 40,953 | 4.484 | 3.432 |
| xor | 3 | a16 | 8,674 | 57.455 | 69.772 |
| xor | 4 | r16 | 52,716 | 5.946 | 4.521 |
| xor | 4 | a16 | 11,291 | 77.385 | 93.681 |
| mandelbrot | 1 | r16 | 6,392 | 0.790 | 0.673 |
| mandelbrot | 1 | a16 | 6,562 | 19.590 | 23.583 |
| mandelbrot | 3 | r16 | 13,471 | 2.540 | 2.221 |
| mandelbrot | 3 | a16 | 18,392 | 57.575 | 69.724 |
| mandelbrot | 4 | r16 | 19,604 | 3.330 | 2.960 |
| mandelbrot | 4 | a16 | 24,911 | 77.033 | 93.099 |
| sparse | 1 | r16 | 453 | 0.424 | 0.322 |
| sparse | 1 | a16 | 462 | 18.521 | 22.609 |
| sparse | 3 | r16 | 688 | 1.420 | 1.131 |
| sparse | 3 | a16 | 1,313 | 55.500 | 67.900 |
| sparse | 4 | r16 | 1,080 | 1.815 | 1.475 |
| sparse | 4 | a16 | 1,732 | 74.001 | 90.368 |
| palette | 1 | r16 | 30,428 | 1.308 | 1.029 |
| palette | 1 | a16 | 27,743 | 24.958 | 29.073 |
| palette | 3 | r16 | 98,601 | 4.941 | 3.861 |
| palette | 3 | a16 | 89,504 | 72.158 | 84.324 |
| palette | 4 | r16 | 128,906 | 6.455 | 4.965 |
| palette | 4 | a16 | 117,204 | 96.600 | 112.923 |
| tiles | 1 | r16 | 9,365 | 1.183 | 0.952 |
| tiles | 1 | a16 | 2,836 | 19.746 | 23.944 |
| tiles | 3 | r16 | 45,139 | 4.535 | 3.551 |
| tiles | 3 | a16 | 7,480 | 60.070 | 73.099 |
| tiles | 4 | r16 | 53,736 | 5.964 | 4.584 |
| tiles | 4 | a16 | 10,273 | 79.835 | 96.982 |
| rainbow | 3 | r16 | 319 | 1.236 | 0.958 |
| rainbow | 3 | a16 | 236 | 50.065 | 62.907 |
| rainbow | 4 | r16 | 319 | 1.316 | 1.013 |
| rainbow | 4 | a16 | 257 | 66.677 | 83.749 |
| alpha-gradient | 4 | r16 | 13,754 | 2.819 | 2.240 |
| alpha-gradient | 4 | a16 | 3,609 | 74.266 | 90.683 |
| binary-alpha | 4 | r16 | 14,015 | 2.871 | 2.266 |
| binary-alpha | 4 | a16 | 3,927 | 78.507 | 94.558 |
| random-alpha | 4 | r16 | 79,975 | 4.071 | 3.029 |
| random-alpha | 4 | a16 | 69,107 | 95.914 | 71.890 |
| hidden-rgb | 4 | r16 | 13,753 | 2.818 | 2.193 |
| hidden-rgb | 4 | a16 | 3,572 | 58.676 | 70.427 |
| opaque | 4 | r16 | 13,719 | 2.558 | 1.976 |
| opaque | 4 | a16 | 3,591 | 74.277 | 90.728 |

## Metadata inputs

| Input | Channels | Codec | Bytes | Encode | Decode |
|---|---:|---|---:|---:|---:|
| markers | 4 | r16 | 13,759 | 3.752 | 2.902 |
| markers | 4 | a16 | 3,597 | 74.109 | 90.727 |

## R16 worker caps on a 6 MiB synthetic image

| Cap | Encode ms | Decode ms | Encode × | Decode × |
|---:|---:|---:|---:|---:|
| 1 | 34.159 | 28.449 | 1.00 | 1.00 |
| 2 | 32.041 | 22.249 | 1.07 | 1.28 |

![Median times by worker cap](oracle.svg)
