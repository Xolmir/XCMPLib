# Local Linux PC · AMD Ryzen 5 5500

x86_64, 12 logical CPUs available, Linux 7.3.10-zen1-1-zen.
Build: GCC 16.2.1 -O3 Make. Python 3.13.16.
Peak RSS across this entire run: 250.8 MiB.

[Raw data and dependency versions](local.json) · [Method](../README.md)

Timings are medians in milliseconds. Device, software and input all affect them.

## Real inputs

| Input | Channels | Codec | Bytes | Encode | Decode |
|---|---:|---|---:|---:|---:|
| astronaut.png | 3 | r16 | 349,160 | 10.551 | 13.572 |
| astronaut.png | 3 | a16 | 372,748 | 160.682 | 169.868 |
| astronaut.png | 3 | png | 424,520 | 61.654 | 6.250 |
| astronaut.png | 3 | webp | 340,954 | 100.422 | 4.293 |
| astronaut.png | 3 | qoi | 510,161 | 262.489 | 246.299 |
| astronaut.png | 3 | jxl | 328,926 | 154.738 | 47.797 |
| brick.png | 1 | r16 | 89,957 | 3.135 | 4.227 |
| brick.png | 1 | a16 | 96,733 | 50.235 | 52.418 |
| brick.png | 1 | png | 108,424 | 32.856 | 2.240 |
| brick.png | 1 | jxl | 86,678 | 36.172 | 14.389 |
| camera.png | 1 | r16 | 126,096 | 3.165 | 4.284 |
| camera.png | 1 | a16 | 133,145 | 57.408 | 60.401 |
| camera.png | 1 | png | 142,314 | 26.472 | 2.472 |
| camera.png | 1 | jxl | 121,210 | 41.571 | 15.663 |
| coffee.png | 3 | r16 | 357,552 | 10.346 | 13.535 |
| coffee.png | 3 | a16 | 384,235 | 151.291 | 163.136 |
| coffee.png | 3 | png | 449,225 | 62.584 | 5.677 |
| coffee.png | 3 | webp | 339,252 | 92.810 | 4.343 |
| coffee.png | 3 | qoi | 505,136 | 249.794 | 236.798 |
| coffee.png | 3 | jxl | 337,917 | 131.873 | 44.816 |
| grass.png | 1 | r16 | 212,640 | 3.394 | 4.427 |
| grass.png | 1 | a16 | 217,161 | 70.656 | 67.538 |
| grass.png | 1 | png | 217,893 | 9.664 | 3.059 |
| grass.png | 1 | jxl | 205,332 | 48.060 | 17.175 |
| gravel.png | 1 | r16 | 185,660 | 3.327 | 4.460 |
| gravel.png | 1 | a16 | 191,411 | 65.951 | 60.127 |
| gravel.png | 1 | png | 194,247 | 10.524 | 3.030 |
| gravel.png | 1 | jxl | 178,299 | 46.122 | 16.415 |

## Synthetic inputs

| Input | Channels | Codec | Bytes | Encode | Decode |
|---|---:|---|---:|---:|---:|
| gradient | 4 | r16 | 13,753 | 1.584 | 1.967 |
| gradient | 4 | a16 | 3,591 | 44.579 | 44.819 |
| gradient | 4 | png | 1,606 | 2.292 | 0.849 |
| gradient | 4 | webp | 1,108 | 34.192 | 0.390 |
| gradient | 4 | qoi | 327,698 | 35.436 | 24.707 |
| gradient | 4 | jxl | 5,433 | 26.662 | 9.190 |
| solid | 1 | r16 | 100 | 0.723 | 0.679 |
| solid | 1 | a16 | 64 | 10.127 | 10.395 |
| solid | 1 | png | 566 | 0.685 | 0.204 |
| solid | 1 | jxl | 31 | 6.771 | 1.885 |
| solid | 3 | r16 | 175 | 0.475 | 0.619 |
| solid | 3 | a16 | 106 | 30.511 | 31.157 |
| solid | 3 | png | 760 | 1.129 | 0.540 |
| solid | 3 | webp | 44 | 0.595 | 0.278 |
| solid | 3 | qoi | 1,084 | 15.830 | 0.594 |
| solid | 3 | jxl | 60 | 19.122 | 5.320 |
| solid | 4 | r16 | 212 | 0.589 | 0.810 |
| solid | 4 | a16 | 127 | 40.564 | 41.680 |
| solid | 4 | png | 857 | 1.417 | 0.674 |
| solid | 4 | webp | 44 | 0.613 | 0.292 |
| solid | 4 | qoi | 1,085 | 13.132 | 0.490 |
| solid | 4 | jxl | 71 | 25.897 | 7.084 |
| horizontal | 1 | r16 | 168 | 0.693 | 0.679 |
| horizontal | 1 | a16 | 82 | 10.133 | 10.356 |
| horizontal | 1 | png | 564 | 0.665 | 0.203 |
| horizontal | 1 | jxl | 101 | 5.662 | 2.287 |
| horizontal | 3 | r16 | 180 | 0.476 | 0.620 |
| horizontal | 3 | a16 | 163 | 30.595 | 31.237 |
| horizontal | 3 | png | 756 | 1.126 | 0.546 |
| horizontal | 3 | webp | 74 | 6.055 | 0.259 |
| horizontal | 3 | qoi | 131,093 | 73.589 | 79.175 |
| horizontal | 3 | jxl | 862 | 11.092 | 2.598 |
| horizontal | 4 | r16 | 212 | 0.571 | 0.826 |
| horizontal | 4 | a16 | 202 | 40.438 | 41.726 |
| horizontal | 4 | png | 854 | 1.391 | 0.677 |
| horizontal | 4 | webp | 76 | 6.104 | 0.293 |
| horizontal | 4 | qoi | 327,702 | 35.570 | 24.615 |
| horizontal | 4 | jxl | 1,101 | 11.800 | 2.810 |
| vertical | 1 | r16 | 108 | 0.223 | 0.225 |
| vertical | 1 | a16 | 300 | 10.163 | 10.395 |
| vertical | 1 | png | 516 | 0.774 | 0.330 |
| vertical | 1 | jxl | 101 | 5.361 | 1.830 |
| vertical | 3 | r16 | 187 | 0.512 | 0.673 |
| vertical | 3 | a16 | 818 | 30.650 | 31.480 |
| vertical | 3 | png | 764 | 1.667 | 0.828 |
| vertical | 3 | webp | 86 | 5.383 | 0.286 |
| vertical | 3 | qoi | 1,813 | 15.875 | 1.000 |
| vertical | 3 | jxl | 830 | 10.808 | 2.511 |
| vertical | 4 | r16 | 224 | 0.615 | 0.891 |
| vertical | 4 | a16 | 1,075 | 40.742 | 41.774 |
| vertical | 4 | png | 863 | 2.105 | 1.076 |
| vertical | 4 | webp | 88 | 5.451 | 0.272 |
| vertical | 4 | qoi | 2,582 | 13.388 | 0.679 |
| vertical | 4 | jxl | 1,088 | 11.288 | 2.649 |
| radial | 1 | r16 | 8,908 | 0.699 | 0.866 |
| radial | 1 | a16 | 6,820 | 12.225 | 12.314 |
| radial | 1 | png | 5,936 | 2.716 | 0.454 |
| radial | 1 | jxl | 7,635 | 7.103 | 2.717 |
| radial | 3 | r16 | 19,153 | 1.948 | 2.323 |
| radial | 3 | a16 | 21,123 | 37.060 | 37.315 |
| radial | 3 | png | 9,556 | 4.252 | 0.823 |
| radial | 3 | webp | 5,560 | 17.108 | 0.487 |
| radial | 3 | qoi | 66,999 | 33.236 | 33.980 |
| radial | 3 | jxl | 10,848 | 13.741 | 3.564 |
| radial | 4 | r16 | 27,894 | 2.532 | 3.083 |
| radial | 4 | a16 | 27,900 | 49.793 | 50.093 |
| radial | 4 | png | 10,207 | 4.669 | 1.017 |
| radial | 4 | webp | 5,698 | 16.531 | 0.442 |
| radial | 4 | qoi | 161,762 | 27.452 | 21.278 |
| radial | 4 | jxl | 12,936 | 14.837 | 3.967 |
| checker | 1 | r16 | 668 | 0.263 | 0.284 |
| checker | 1 | a16 | 339 | 10.204 | 10.444 |
| checker | 1 | png | 597 | 0.635 | 0.219 |
| checker | 1 | jxl | 384 | 6.102 | 2.359 |
| checker | 3 | r16 | 1,199 | 0.617 | 0.812 |
| checker | 3 | a16 | 912 | 30.467 | 31.497 |
| checker | 3 | png | 869 | 1.189 | 0.521 |
| checker | 3 | webp | 62 | 3.144 | 0.279 |
| checker | 3 | qoi | 16,345 | 18.582 | 6.928 |
| checker | 3 | jxl | 401 | 8.767 | 2.537 |
| checker | 4 | r16 | 1,767 | 0.776 | 1.075 |
| checker | 4 | a16 | 1,208 | 40.702 | 41.697 |
| checker | 4 | png | 991 | 1.519 | 0.649 |
| checker | 4 | webp | 62 | 3.152 | 0.268 |
| checker | 4 | qoi | 16,352 | 15.386 | 6.015 |
| checker | 4 | jxl | 409 | 9.267 | 2.887 |
| stripes | 1 | r16 | 188 | 0.714 | 0.673 |
| stripes | 1 | a16 | 108 | 10.172 | 10.455 |
| stripes | 1 | png | 590 | 0.687 | 0.207 |
| stripes | 1 | jxl | 145 | 5.876 | 2.346 |
| stripes | 3 | r16 | 211 | 0.467 | 0.624 |
| stripes | 3 | a16 | 236 | 30.424 | 31.264 |
| stripes | 3 | png | 774 | 1.109 | 0.537 |
| stripes | 3 | webp | 58 | 16.333 | 0.333 |
| stripes | 3 | qoi | 32,799 | 21.326 | 13.979 |
| stripes | 3 | jxl | 159 | 8.841 | 2.513 |
| stripes | 4 | r16 | 258 | 0.571 | 0.824 |
| stripes | 4 | a16 | 301 | 40.561 | 41.820 |
| stripes | 4 | png | 873 | 1.434 | 0.683 |
| stripes | 4 | webp | 58 | 16.347 | 0.347 |
| stripes | 4 | qoi | 98,326 | 21.398 | 10.926 |
| stripes | 4 | jxl | 167 | 9.158 | 2.673 |
| white-noise | 1 | r16 | 65,562 | 1.062 | 0.056 |
| white-noise | 1 | a16 | 65,562 | 21.517 | 0.076 |
| white-noise | 1 | png | 65,916 | 2.181 | 0.401 |
| white-noise | 1 | jxl | 70,855 | 14.047 | 5.073 |
| white-noise | 3 | r16 | 196,634 | 2.227 | 0.152 |
| white-noise | 3 | a16 | 196,634 | 66.087 | 0.176 |
| white-noise | 3 | png | 197,174 | 6.810 | 0.999 |
| white-noise | 3 | webp | 196,688 | 14.419 | 1.008 |
| white-noise | 3 | qoi | 262,054 | 75.692 | 39.120 |
| white-noise | 3 | jxl | 212,697 | 46.306 | 15.239 |
| white-noise | 4 | r16 | 262,170 | 2.867 | 0.198 |
| white-noise | 4 | a16 | 262,170 | 85.177 | 0.217 |
| white-noise | 4 | png | 262,802 | 9.027 | 1.309 |
| white-noise | 4 | webp | 262,238 | 19.149 | 0.983 |
| white-noise | 4 | qoi | 327,453 | 36.150 | 25.112 |
| white-noise | 4 | jxl | 282,892 | 63.201 | 20.631 |
| low-noise | 1 | r16 | 29,034 | 0.909 | 1.114 |
| low-noise | 1 | a16 | 28,768 | 12.622 | 13.674 |
| low-noise | 1 | png | 29,538 | 6.820 | 0.645 |
| low-noise | 1 | jxl | 26,494 | 8.441 | 3.394 |
| low-noise | 3 | r16 | 95,170 | 2.836 | 3.321 |
| low-noise | 3 | a16 | 98,182 | 39.778 | 42.565 |
| low-noise | 3 | png | 88,379 | 23.276 | 1.196 |
| low-noise | 3 | webp | 70,206 | 8.430 | 0.905 |
| low-noise | 3 | qoi | 121,757 | 65.557 | 67.603 |
| low-noise | 3 | jxl | 75,127 | 24.553 | 5.453 |
| low-noise | 4 | r16 | 124,350 | 3.574 | 4.319 |
| low-noise | 4 | a16 | 127,053 | 52.494 | 56.677 |
| low-noise | 4 | png | 117,861 | 31.312 | 1.419 |
| low-noise | 4 | webp | 93,622 | 7.718 | 0.923 |
| low-noise | 4 | qoi | 294,162 | 41.121 | 32.325 |
| low-noise | 4 | jxl | 101,504 | 33.507 | 8.444 |
| perlin | 1 | r16 | 14,651 | 0.925 | 1.151 |
| perlin | 1 | a16 | 12,249 | 12.441 | 13.058 |
| perlin | 1 | png | 18,296 | 7.235 | 0.658 |
| perlin | 1 | jxl | 11,195 | 8.315 | 3.248 |
| perlin | 3 | r16 | 38,301 | 2.743 | 3.115 |
| perlin | 3 | a16 | 41,508 | 37.929 | 39.453 |
| perlin | 3 | png | 27,104 | 8.815 | 1.033 |
| perlin | 3 | webp | 25,146 | 12.694 | 0.665 |
| perlin | 3 | qoi | 85,591 | 35.896 | 35.270 |
| perlin | 3 | jxl | 18,345 | 15.752 | 4.166 |
| perlin | 4 | r16 | 52,413 | 3.460 | 4.097 |
| perlin | 4 | a16 | 53,714 | 50.219 | 51.585 |
| perlin | 4 | png | 28,457 | 8.772 | 1.170 |
| perlin | 4 | webp | 25,152 | 12.694 | 0.604 |
| perlin | 4 | qoi | 176,968 | 29.236 | 25.323 |
| perlin | 4 | jxl | 20,716 | 16.301 | 4.218 |
| xor | 1 | r16 | 9,671 | 0.833 | 0.895 |
| xor | 1 | a16 | 2,660 | 11.834 | 11.682 |
| xor | 1 | png | 797 | 0.708 | 0.267 |
| xor | 1 | jxl | 4,669 | 6.914 | 2.608 |
| xor | 3 | r16 | 40,953 | 2.016 | 2.350 |
| xor | 3 | a16 | 8,674 | 35.040 | 35.145 |
| xor | 3 | png | 2,392 | 1.879 | 0.555 |
| xor | 3 | webp | 4,134 | 3.795 | 0.327 |
| xor | 3 | qoi | 174,709 | 74.338 | 68.086 |
| xor | 3 | jxl | 10,443 | 15.416 | 3.481 |
| xor | 4 | r16 | 52,716 | 2.599 | 3.173 |
| xor | 4 | a16 | 11,291 | 46.876 | 46.752 |
| xor | 4 | png | 2,746 | 2.370 | 0.653 |
| xor | 4 | webp | 4,134 | 3.939 | 0.325 |
| xor | 4 | qoi | 327,574 | 36.866 | 25.885 |
| xor | 4 | jxl | 14,713 | 17.390 | 3.959 |
| mandelbrot | 1 | r16 | 6,392 | 0.500 | 0.576 |
| mandelbrot | 1 | a16 | 6,562 | 11.783 | 12.107 |
| mandelbrot | 1 | png | 7,938 | 1.988 | 0.338 |
| mandelbrot | 1 | jxl | 5,037 | 9.207 | 2.758 |
| mandelbrot | 3 | r16 | 13,471 | 1.310 | 1.588 |
| mandelbrot | 3 | a16 | 18,392 | 35.097 | 36.389 |
| mandelbrot | 3 | png | 13,195 | 3.293 | 0.576 |
| mandelbrot | 3 | webp | 5,812 | 4.444 | 0.339 |
| mandelbrot | 3 | qoi | 20,169 | 20.124 | 6.044 |
| mandelbrot | 3 | jxl | 6,051 | 13.510 | 3.185 |
| mandelbrot | 4 | r16 | 19,604 | 1.685 | 2.082 |
| mandelbrot | 4 | a16 | 24,911 | 47.056 | 48.874 |
| mandelbrot | 4 | png | 15,247 | 3.813 | 0.695 |
| mandelbrot | 4 | webp | 5,816 | 4.467 | 0.339 |
| mandelbrot | 4 | qoi | 31,477 | 16.128 | 4.760 |
| mandelbrot | 4 | jxl | 5,659 | 13.545 | 3.192 |
| sparse | 1 | r16 | 453 | 0.252 | 0.240 |
| sparse | 1 | a16 | 462 | 11.110 | 11.231 |
| sparse | 1 | png | 521 | 0.514 | 0.200 |
| sparse | 1 | jxl | 223 | 7.620 | 2.248 |
| sparse | 3 | r16 | 688 | 0.569 | 0.736 |
| sparse | 3 | a16 | 1,313 | 33.400 | 34.093 |
| sparse | 3 | png | 1,477 | 1.535 | 0.532 |
| sparse | 3 | webp | 326 | 0.778 | 0.284 |
| sparse | 3 | qoi | 1,428 | 15.919 | 0.767 |
| sparse | 3 | jxl | 238 | 8.391 | 0.876 |
| sparse | 4 | r16 | 1,080 | 0.740 | 0.964 |
| sparse | 4 | a16 | 1,732 | 44.601 | 45.229 |
| sparse | 4 | png | 1,577 | 1.996 | 0.657 |
| sparse | 4 | webp | 326 | 0.788 | 0.269 |
| sparse | 4 | qoi | 1,435 | 13.062 | 0.592 |
| sparse | 4 | jxl | 244 | 10.765 | 2.686 |
| palette | 1 | r16 | 30,428 | 1.179 | 1.235 |
| palette | 1 | a16 | 27,743 | 13.300 | 14.289 |
| palette | 1 | png | 24,199 | 13.686 | 0.480 |
| palette | 1 | jxl | 22,516 | 8.906 | 3.488 |
| palette | 3 | r16 | 98,601 | 2.727 | 2.943 |
| palette | 3 | a16 | 89,504 | 41.414 | 44.968 |
| palette | 3 | png | 34,527 | 12.532 | 0.625 |
| palette | 3 | webp | 21,412 | 5.777 | 0.404 |
| palette | 3 | qoi | 63,798 | 27.582 | 30.593 |
| palette | 3 | jxl | 22,554 | 13.175 | 3.876 |
| palette | 4 | r16 | 128,906 | 3.533 | 3.884 |
| palette | 4 | a16 | 117,204 | 53.288 | 59.288 |
| palette | 4 | png | 34,523 | 12.369 | 0.636 |
| palette | 4 | webp | 21,412 | 5.729 | 0.386 |
| palette | 4 | qoi | 63,804 | 24.428 | 27.129 |
| palette | 4 | jxl | 22,472 | 13.607 | 4.122 |
| tiles | 1 | r16 | 9,365 | 0.821 | 0.893 |
| tiles | 1 | a16 | 2,836 | 12.151 | 12.031 |
| tiles | 1 | png | 759 | 0.644 | 0.254 |
| tiles | 1 | jxl | 27,149 | 6.686 | 2.819 |
| tiles | 3 | r16 | 45,139 | 2.087 | 2.353 |
| tiles | 3 | a16 | 7,480 | 36.680 | 36.663 |
| tiles | 3 | png | 1,701 | 1.929 | 0.698 |
| tiles | 3 | webp | 118 | 8.340 | 0.310 |
| tiles | 3 | qoi | 89,480 | 33.431 | 34.400 |
| tiles | 3 | jxl | 33,607 | 12.908 | 3.148 |
| tiles | 4 | r16 | 53,736 | 2.710 | 3.043 |
| tiles | 4 | a16 | 10,273 | 49.001 | 48.689 |
| tiles | 4 | png | 3,084 | 2.644 | 0.848 |
| tiles | 4 | webp | 126 | 8.454 | 0.299 |
| tiles | 4 | qoi | 97,458 | 26.556 | 29.439 |
| tiles | 4 | jxl | 42,648 | 14.280 | 3.677 |
| rainbow | 3 | r16 | 319 | 0.479 | 0.633 |
| rainbow | 3 | a16 | 236 | 30.632 | 31.195 |
| rainbow | 3 | png | 799 | 1.116 | 0.541 |
| rainbow | 3 | webp | 124 | 5.724 | 0.297 |
| rainbow | 3 | qoi | 130,583 | 73.228 | 80.815 |
| rainbow | 3 | jxl | 1,075 | 12.660 | 3.133 |
| rainbow | 4 | r16 | 319 | 0.543 | 0.664 |
| rainbow | 4 | a16 | 257 | 40.761 | 41.846 |
| rainbow | 4 | png | 900 | 1.476 | 0.669 |
| rainbow | 4 | qoi | 130,583 | 69.592 | 77.747 |
| rainbow | 4 | jxl | 1,205 | 12.971 | 3.280 |
| alpha-gradient | 4 | r16 | 13,754 | 1.197 | 1.521 |
| alpha-gradient | 4 | a16 | 3,609 | 44.771 | 45.156 |
| alpha-gradient | 4 | png | 1,605 | 2.291 | 0.856 |
| alpha-gradient | 4 | webp | 1,120 | 34.395 | 0.452 |
| alpha-gradient | 4 | qoi | 327,698 | 35.028 | 24.312 |
| alpha-gradient | 4 | jxl | 5,523 | 26.505 | 8.980 |
| binary-alpha | 4 | r16 | 14,015 | 1.185 | 1.566 |
| binary-alpha | 4 | a16 | 3,927 | 46.481 | 47.130 |
| binary-alpha | 4 | png | 3,032 | 2.462 | 0.868 |
| binary-alpha | 4 | webp | 2,476 | 34.696 | 0.460 |
| binary-alpha | 4 | qoi | 99,400 | 58.295 | 51.463 |
| binary-alpha | 4 | jxl | 4,931 | 26.689 | 9.301 |
| random-alpha | 4 | r16 | 79,975 | 1.781 | 2.189 |
| random-alpha | 4 | a16 | 69,107 | 57.431 | 36.808 |
| random-alpha | 4 | png | 121,334 | 24.978 | 1.827 |
| random-alpha | 4 | webp | 93,692 | 67.979 | 1.044 |
| random-alpha | 4 | qoi | 326,807 | 35.561 | 24.725 |
| random-alpha | 4 | jxl | 75,125 | 34.053 | 11.183 |
| hidden-rgb | 4 | r16 | 13,753 | 1.198 | 1.524 |
| hidden-rgb | 4 | a16 | 3,572 | 35.173 | 35.453 |
| hidden-rgb | 4 | png | 1,606 | 2.291 | 0.847 |
| hidden-rgb | 4 | webp | 1,120 | 34.501 | 0.436 |
| hidden-rgb | 4 | qoi | 98,278 | 58.386 | 52.015 |
| hidden-rgb | 4 | jxl | 5,394 | 24.756 | 7.211 |
| opaque | 4 | r16 | 13,719 | 1.160 | 1.341 |
| opaque | 4 | a16 | 3,591 | 44.475 | 45.053 |
| opaque | 4 | png | 1,607 | 2.276 | 0.842 |
| opaque | 4 | qoi | 98,278 | 58.753 | 51.860 |
| opaque | 4 | jxl | 5,408 | 24.630 | 7.232 |

## Metadata inputs

| Input | Channels | Codec | Bytes | Encode | Decode |
|---|---:|---|---:|---:|---:|
| markers | 4 | r16 | 13,759 | 1.608 | 1.966 |
| markers | 4 | a16 | 3,597 | 44.236 | 44.638 |

## R16 worker caps on a 6 MiB synthetic image

| Cap | Encode ms | Decode ms | Encode × | Decode × |
|---:|---:|---:|---:|---:|
| 1 | 11.620 | 19.277 | 1.00 | 1.00 |
| 2 | 10.901 | 14.121 | 1.07 | 1.36 |
| 4 | 9.445 | 9.399 | 1.23 | 2.05 |
| 6 | 8.687 | 9.267 | 1.34 | 2.08 |
| 12 | 8.818 | 9.011 | 1.32 | 2.14 |

![Median times by worker cap](local.svg)
