# CMA100 · verified RGB round trips

AMD Ryzen 5 5500 · x86_64 · Arch Linux 7.3.10-zen1-1-zen

Python 3.13.16 · Pillow 13.0.0 · NumPy 2.5.5 · imagecodecs 2026.11.11

204,587,592 pixel bytes across 100 unscaled web JPEGs. [Method and licenses](../cma100/README.md) · [Raw rows](originals.json)

## Encoded size

| Codec | Bytes | Raw ÷ encoded | Bits/pixel | Smaller than R16 |
|---|---:|---:|---:|---:|
| R16 | 55,554,153 | 3.683 | 6.517 | — |
| A16 | 57,862,349 | 3.536 | 6.788 | 2 |
| PNG | 88,668,557 | 2.307 | 10.402 | 0 |
| WebP | 58,803,144 | 3.479 | 6.898 | 1 |
| QOI | 96,996,834 | 2.109 | 11.379 | 0 |
| JPEG XL | 54,720,490 | 3.739 | 6.419 | 80 |

## Time and memory

Times sum per-image medians. Throughput uses decimal MB of raw pixels per second. RSS includes the interpreter, adapters, image loader and native workspaces.

| Codec | Encode ms | Decode ms | Encode MB/s | Decode MB/s |
|---|---:|---:|---:|---:|
| R16 | 2078.36 | 2739.65 | 98.44 | 74.68 |
| A16 | 40037.83 | 40831.77 | 5.11 | 5.01 |
| PNG | 14299.35 | 1310.11 | 14.31 | 156.16 |
| WebP | 25988.52 | 939.38 | 7.87 | 217.79 |
| QOI | 432.33 | 351.72 | 473.23 | 581.67 |
| JPEG XL | 25551.79 | 8868.41 | 8.01 | 23.07 |

| Codec | Before inputs (MiB) | Peak RSS (MiB) |
|---|---:|---:|
| R16 | 23.55 | 48.23 |
| A16 | 23.47 | 84.62 |
| PNG | 21.02 | 44.77 |
| WebP | 21.38 | 94.77 |
| QOI | 36.46 | 59.19 |
| JPEG XL | 37.78 | 104.13 |

## Bytes by object type

| Category | Count | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---:|---:|---:|---:|---:|---:|---:|
| Ceramic | 10 | 3,922,265 | 4,224,930 | 5,563,357 | 4,197,096 | 7,006,159 | 3,899,371 |
| Drawing | 10 | 6,719,056 | 6,973,337 | 10,514,428 | 7,145,454 | 11,734,795 | 6,676,356 |
| Glass | 10 | 4,315,736 | 4,583,436 | 6,490,898 | 4,527,626 | 7,564,658 | 4,126,635 |
| Jewelry | 10 | 3,475,326 | 3,691,771 | 5,454,934 | 3,628,400 | 6,090,684 | 3,405,782 |
| Painting | 10 | 7,037,420 | 7,374,554 | 10,695,739 | 7,516,766 | 12,236,237 | 7,003,639 |
| Photograph | 20 | 12,861,229 | 13,189,439 | 21,736,699 | 13,668,444 | 23,284,648 | 12,810,738 |
| Print | 10 | 5,875,256 | 5,988,066 | 10,381,759 | 6,237,536 | 10,147,217 | 5,755,914 |
| Sculpture | 10 | 2,613,306 | 2,823,590 | 4,426,136 | 2,828,890 | 4,895,225 | 2,582,201 |
| Textile | 10 | 8,734,559 | 9,013,226 | 13,404,607 | 9,052,932 | 14,037,211 | 8,459,854 |

## Inputs and packet bytes

Each object ID links to its museum record. Dimensions link to the exact JPEG tested.

### Ceramic

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [155665](https://clevelandart.org/art/1991.1) | [811×900](https://openaccess-cdn.clevelandart.org/1991.1/1991.1_web.jpg) | 394,784 | 438,293 | 555,363 | 423,126 | 659,386 | 391,744 |
| [137198](https://clevelandart.org/art/1962.154) | [900×848](https://openaccess-cdn.clevelandart.org/1962.154/1962.154_web.jpg) | 415,412 | 455,249 | 592,668 | 452,994 | 709,044 | 406,652 |
| [137298](https://clevelandart.org/art/1962.23) | [766×900](https://openaccess-cdn.clevelandart.org/1962.23/1962.23_web.jpg) | 1,295,808 | 1,391,112 | 1,577,501 | 1,371,474 | 2,135,590 | 1,284,729 |
| [152017](https://clevelandart.org/art/1984.68) | [784×900](https://openaccess-cdn.clevelandart.org/1984.68/1984.68_web.jpg) | 371,285 | 397,388 | 569,355 | 393,468 | 610,378 | 363,636 |
| [161427](https://clevelandart.org/art/2000.118.1) | [623×900](https://openaccess-cdn.clevelandart.org/2000.118.1/2000.118.1_web.jpg) | 316,044 | 354,093 | 429,520 | 331,236 | 581,040 | 310,703 |
| [135007](https://clevelandart.org/art/1957.61) | [750×642](https://openaccess-cdn.clevelandart.org/1957.61/1957.61_web.jpg) | 123,648 | 127,261 | 201,617 | 130,112 | 304,653 | 125,324 |
| [146147](https://clevelandart.org/art/1971.46) | [1152×893](https://openaccess-cdn.clevelandart.org/1971.46/1971.46_web.jpg) | 342,996 | 363,890 | 586,685 | 398,434 | 809,429 | 374,223 |
| [134843](https://clevelandart.org/art/1957.40) | [900×481](https://openaccess-cdn.clevelandart.org/1957.40/1957.40_web.jpg) | 158,582 | 162,882 | 259,393 | 171,794 | 299,827 | 152,656 |
| [142277](https://clevelandart.org/art/1966.114) | [577×900](https://openaccess-cdn.clevelandart.org/1966.114/1966.114_web.jpg) | 195,125 | 215,991 | 306,842 | 205,816 | 335,310 | 194,564 |
| [110059](https://clevelandart.org/art/1928.660) | [536×893](https://openaccess-cdn.clevelandart.org/1928.660/1928.660_web.jpg) | 308,581 | 318,771 | 484,413 | 318,642 | 561,502 | 295,140 |

### Drawing

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [148753](https://clevelandart.org/art/1926.1976) | [900×705](https://openaccess-cdn.clevelandart.org/1926.1976/1926.1976_web.jpg) | 790,554 | 830,905 | 1,165,887 | 826,150 | 1,340,769 | 761,674 |
| [108544](https://clevelandart.org/art/1926.25) | [744×900](https://openaccess-cdn.clevelandart.org/1926.25/1926.25_web.jpg) | 679,046 | 708,587 | 1,020,601 | 728,788 | 1,126,124 | 675,703 |
| [173965](https://clevelandart.org/art/1930.851) | [900×582](https://openaccess-cdn.clevelandart.org/1930.851/1930.851_web.jpg) | 440,247 | 465,257 | 663,517 | 468,668 | 766,541 | 445,513 |
| [109042](https://clevelandart.org/art/1927.208) | [667×900](https://openaccess-cdn.clevelandart.org/1927.208/1927.208_web.jpg) | 498,814 | 519,507 | 894,767 | 527,082 | 995,935 | 496,859 |
| [109295](https://clevelandart.org/art/1927.437) | [707×893](https://openaccess-cdn.clevelandart.org/1927.437/1927.437_web.jpg) | 494,120 | 504,209 | 780,826 | 537,372 | 777,667 | 500,679 |
| [110565](https://clevelandart.org/art/1929.13) | [1212×893](https://openaccess-cdn.clevelandart.org/1929.13/1929.13_web.jpg) | 1,135,144 | 1,152,987 | 1,745,802 | 1,183,914 | 1,827,349 | 1,124,225 |
| [127227](https://clevelandart.org/art/1949.544) | [587×900](https://openaccess-cdn.clevelandart.org/1949.544/1949.544_web.jpg) | 424,673 | 443,262 | 749,479 | 453,506 | 918,848 | 425,822 |
| [157331](https://clevelandart.org/art/1994.195) | [672×893](https://openaccess-cdn.clevelandart.org/1994.195/1994.195_web.jpg) | 635,816 | 649,599 | 990,117 | 654,774 | 1,001,333 | 629,075 |
| [173263](https://clevelandart.org/art/1925.1409) | [734×900](https://openaccess-cdn.clevelandart.org/1925.1409/1925.1409_web.jpg) | 856,972 | 910,887 | 1,172,651 | 914,056 | 1,415,118 | 855,530 |
| [107189](https://clevelandart.org/art/1925.1188) | [1263×827](https://openaccess-cdn.clevelandart.org/1925.1188/1925.1188_web.jpg) | 763,670 | 788,137 | 1,330,781 | 851,144 | 1,565,111 | 761,276 |

### Glass

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [142716](https://clevelandart.org/art/1966.432) | [455×900](https://openaccess-cdn.clevelandart.org/1966.432/1966.432_web.jpg) | 642,009 | 681,305 | 825,969 | 656,004 | 1,073,637 | 606,819 |
| [99417](https://clevelandart.org/art/1919.1.1) | [401×893](https://openaccess-cdn.clevelandart.org/1919.1.1/1919.1.1_web.jpg) | 272,108 | 297,844 | 421,529 | 282,038 | 484,300 | 253,960 |
| [102417](https://clevelandart.org/art/1921.106) | [392×893](https://openaccess-cdn.clevelandart.org/1921.106/1921.106_web.jpg) | 283,608 | 303,492 | 488,734 | 297,102 | 552,939 | 269,371 |
| [165186](https://clevelandart.org/art/2007.180) | [900×653](https://openaccess-cdn.clevelandart.org/2007.180/2007.180_web.jpg) | 218,887 | 232,172 | 371,553 | 229,676 | 400,312 | 214,711 |
| [123703](https://clevelandart.org/art/1944.235) | [1192×893](https://openaccess-cdn.clevelandart.org/1944.235/1944.235_web.jpg) | 917,257 | 950,065 | 1,354,781 | 946,810 | 1,528,303 | 867,365 |
| [136970](https://clevelandart.org/art/1961.44) | [1006×893](https://openaccess-cdn.clevelandart.org/1961.44/1961.44_web.jpg) | 387,920 | 423,941 | 604,116 | 431,084 | 793,041 | 376,946 |
| [99418](https://clevelandart.org/art/1919.1.2) | [396×893](https://openaccess-cdn.clevelandart.org/1919.1.2/1919.1.2_web.jpg) | 264,617 | 289,033 | 414,125 | 274,154 | 474,153 | 246,628 |
| [370537](https://clevelandart.org/art/2019.244) | [684×900](https://openaccess-cdn.clevelandart.org/2019.244/2019.244_web.jpg) | 202,045 | 218,922 | 307,415 | 216,480 | 397,980 | 199,644 |
| [143744](https://clevelandart.org/art/1968.188.1) | [593×893](https://openaccess-cdn.clevelandart.org/1968.188.1/1968.188.1_web.jpg) | 697,536 | 727,916 | 1,061,095 | 726,578 | 1,125,439 | 668,030 |
| [141925](https://clevelandart.org/art/1965.465) | [884×900](https://openaccess-cdn.clevelandart.org/1965.465/1965.465_web.jpg) | 429,749 | 458,746 | 641,581 | 467,700 | 734,554 | 423,161 |

### Jewelry

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [117824](https://clevelandart.org/art/1938.431) | [900×652](https://openaccess-cdn.clevelandart.org/1938.431/1938.431_web.jpg) | 299,114 | 321,845 | 462,193 | 309,638 | 501,086 | 296,204 |
| [115163](https://clevelandart.org/art/1935.310) | [808×900](https://openaccess-cdn.clevelandart.org/1935.310/1935.310_web.jpg) | 378,581 | 400,904 | 569,873 | 390,240 | 581,110 | 366,943 |
| [112320](https://clevelandart.org/art/1930.742) | [515×900](https://openaccess-cdn.clevelandart.org/1930.742/1930.742_web.jpg) | 62,245 | 74,531 | 98,759 | 65,134 | 105,961 | 59,481 |
| [132047](https://clevelandart.org/art/1954.602) | [598×893](https://openaccess-cdn.clevelandart.org/1954.602/1954.602_web.jpg) | 319,493 | 339,598 | 541,785 | 338,060 | 557,464 | 307,770 |
| [123778](https://clevelandart.org/art/1944.290) | [900×824](https://openaccess-cdn.clevelandart.org/1944.290/1944.290_web.jpg) | 336,403 | 358,536 | 504,067 | 346,336 | 534,819 | 326,111 |
| [125586](https://clevelandart.org/art/1947.507) | [749×893](https://openaccess-cdn.clevelandart.org/1947.507/1947.507_web.jpg) | 417,460 | 438,957 | 718,000 | 448,376 | 801,932 | 410,367 |
| [94681](https://clevelandart.org/art/1915.338) | [900×636](https://openaccess-cdn.clevelandart.org/1915.338/1915.338_web.jpg) | 375,845 | 409,773 | 496,543 | 394,042 | 621,319 | 365,418 |
| [125583](https://clevelandart.org/art/1947.504) | [632×900](https://openaccess-cdn.clevelandart.org/1947.504/1947.504_web.jpg) | 197,065 | 230,106 | 285,031 | 207,794 | 382,975 | 194,604 |
| [150488](https://clevelandart.org/art/1981.49) | [639×893](https://openaccess-cdn.clevelandart.org/1981.49/1981.49_web.jpg) | 353,751 | 356,390 | 587,520 | 375,314 | 692,979 | 365,054 |
| [129836](https://clevelandart.org/art/1952.265) | [1263×786](https://openaccess-cdn.clevelandart.org/1952.265/1952.265_web.jpg) | 735,369 | 761,131 | 1,191,163 | 753,466 | 1,311,039 | 713,830 |

### Painting

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [94979](https://clevelandart.org/art/1915.534) | [748×893](https://openaccess-cdn.clevelandart.org/1915.534/1915.534_web.jpg) | 524,957 | 534,137 | 828,254 | 546,938 | 924,410 | 530,133 |
| [102578](https://clevelandart.org/art/1921.1239) | [939×893](https://openaccess-cdn.clevelandart.org/1921.1239/1921.1239_web.jpg) | 818,335 | 857,738 | 1,274,367 | 889,014 | 1,454,512 | 811,100 |
| [92937](https://clevelandart.org/art/1922.1133) | [1194×893](https://openaccess-cdn.clevelandart.org/1922.1133/1922.1133_web.jpg) | 602,859 | 643,488 | 1,076,919 | 685,126 | 1,266,145 | 605,492 |
| [151904](https://clevelandart.org/art/1927.1984) | [1263×835](https://openaccess-cdn.clevelandart.org/1927.1984/1927.1984_web.jpg) | 1,061,909 | 1,098,476 | 1,559,807 | 1,117,250 | 1,676,326 | 1,060,057 |
| [110180](https://clevelandart.org/art/1928.8) | [900×711](https://openaccess-cdn.clevelandart.org/1928.8/1928.8_web.jpg) | 500,590 | 511,292 | 862,543 | 538,402 | 958,541 | 504,633 |
| [141639](https://clevelandart.org/art/1965.233) | [900×562](https://openaccess-cdn.clevelandart.org/1965.233/1965.233_web.jpg) | 559,490 | 592,522 | 719,617 | 585,880 | 890,295 | 562,237 |
| [149112](https://clevelandart.org/art/1977.43) | [750×626](https://openaccess-cdn.clevelandart.org/1977.43/1977.43_web.jpg) | 235,721 | 256,395 | 412,920 | 260,248 | 592,973 | 239,015 |
| [135299](https://clevelandart.org/art/1958.31) | [900×897](https://openaccess-cdn.clevelandart.org/1958.31/1958.31_web.jpg) | 1,129,858 | 1,206,717 | 1,575,905 | 1,206,224 | 1,831,791 | 1,117,451 |
| [93014](https://clevelandart.org/art/1917.1335) | [1263×775](https://openaccess-cdn.clevelandart.org/1917.1335/1917.1335_web.jpg) | 1,027,760 | 1,059,414 | 1,442,038 | 1,062,166 | 1,589,087 | 997,811 |
| [135382](https://clevelandart.org/art/1958.39) | [723×900](https://openaccess-cdn.clevelandart.org/1958.39/1958.39_web.jpg) | 575,941 | 614,375 | 943,369 | 625,518 | 1,052,157 | 575,710 |

### Photograph

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [156283](https://clevelandart.org/art/1992.12) | [1109×893](https://openaccess-cdn.clevelandart.org/1992.12/1992.12_web.jpg) | 956,217 | 986,276 | 1,716,082 | 1,018,430 | 1,683,088 | 939,773 |
| [151356](https://clevelandart.org/art/1983.198) | [666×893](https://openaccess-cdn.clevelandart.org/1983.198/1983.198_web.jpg) | 375,903 | 374,392 | 613,219 | 394,202 | 712,019 | 410,664 |
| [151948](https://clevelandart.org/art/1984.24) | [864×893](https://openaccess-cdn.clevelandart.org/1984.24/1984.24_web.jpg) | 589,115 | 601,080 | 1,035,748 | 630,914 | 1,180,055 | 575,371 |
| [155859](https://clevelandart.org/art/1991.162) | [1263×850](https://openaccess-cdn.clevelandart.org/1991.162/1991.162_web.jpg) | 744,113 | 756,457 | 1,260,112 | 808,254 | 1,448,063 | 725,214 |
| [156101](https://clevelandart.org/art/1991.35) | [1263×839](https://openaccess-cdn.clevelandart.org/1991.35/1991.35_web.jpg) | 908,683 | 923,270 | 1,482,031 | 937,600 | 1,518,065 | 909,323 |
| [680650](https://clevelandart.org/art/2024.80) | [900×687](https://openaccess-cdn.clevelandart.org/2024.80/2024.80_web.jpg) | 539,291 | 558,484 | 929,649 | 571,694 | 986,842 | 532,956 |
| [152264](https://clevelandart.org/art/1985.144) | [684×893](https://openaccess-cdn.clevelandart.org/1985.144/1985.144_web.jpg) | 432,561 | 446,222 | 794,747 | 473,446 | 916,979 | 411,306 |
| [155006](https://clevelandart.org/art/1989.56) | [704×893](https://openaccess-cdn.clevelandart.org/1989.56/1989.56_web.jpg) | 586,491 | 597,003 | 966,816 | 614,236 | 1,036,230 | 592,604 |
| [153597](https://clevelandart.org/art/1987.130) | [900×658](https://openaccess-cdn.clevelandart.org/1987.130/1987.130_web.jpg) | 637,291 | 663,556 | 958,826 | 676,424 | 978,514 | 636,665 |
| [154075](https://clevelandart.org/art/1988.191) | [1247×893](https://openaccess-cdn.clevelandart.org/1988.191/1988.191_web.jpg) | 818,455 | 820,924 | 1,335,371 | 859,478 | 1,456,867 | 831,910 |
| [360442](https://clevelandart.org/art/2019.185) | [900×764](https://openaccess-cdn.clevelandart.org/2019.185/2019.185_web.jpg) | 597,657 | 628,664 | 918,551 | 646,764 | 1,093,814 | 603,637 |
| [156525](https://clevelandart.org/art/1992.236) | [1122×893](https://openaccess-cdn.clevelandart.org/1992.236/1992.236_web.jpg) | 762,718 | 778,627 | 1,339,421 | 821,986 | 1,416,333 | 773,601 |
| [152349](https://clevelandart.org/art/1985.203) | [707×893](https://openaccess-cdn.clevelandart.org/1985.203/1985.203_web.jpg) | 441,221 | 443,966 | 737,119 | 474,556 | 763,923 | 440,352 |
| [153706](https://clevelandart.org/art/1987.218) | [1263×889](https://openaccess-cdn.clevelandart.org/1987.218/1987.218_web.jpg) | 1,187,671 | 1,226,354 | 1,958,047 | 1,271,246 | 1,948,352 | 1,172,235 |
| [157339](https://clevelandart.org/art/1994.201) | [1138×893](https://openaccess-cdn.clevelandart.org/1994.201/1994.201_web.jpg) | 864,732 | 883,990 | 1,450,687 | 895,502 | 1,473,750 | 851,886 |
| [157680](https://clevelandart.org/art/1995.179) | [750×646](https://openaccess-cdn.clevelandart.org/1995.179/1995.179_web.jpg) | 291,360 | 299,872 | 557,717 | 326,134 | 717,914 | 291,808 |
| [159470](https://clevelandart.org/art/1996.245) | [701×893](https://openaccess-cdn.clevelandart.org/1996.245/1996.245_web.jpg) | 430,841 | 439,993 | 726,861 | 457,582 | 810,002 | 440,677 |
| [160087](https://clevelandart.org/art/1997.56) | [685×900](https://openaccess-cdn.clevelandart.org/1997.56/1997.56_web.jpg) | 451,816 | 479,558 | 796,774 | 478,012 | 963,485 | 450,096 |
| [152859](https://clevelandart.org/art/1985.94) | [1263×747](https://openaccess-cdn.clevelandart.org/1985.94/1985.94_web.jpg) | 814,646 | 837,473 | 1,405,685 | 857,396 | 1,407,705 | 808,163 |
| [159071](https://clevelandart.org/art/1995.27) | [647×893](https://openaccess-cdn.clevelandart.org/1995.27/1995.27_web.jpg) | 430,447 | 443,278 | 753,236 | 454,588 | 772,648 | 412,497 |

### Print

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [109147](https://clevelandart.org/art/1927.306) | [693×893](https://openaccess-cdn.clevelandart.org/1927.306/1927.306_web.jpg) | 525,445 | 529,144 | 931,099 | 555,476 | 850,543 | 508,171 |
| [108501](https://clevelandart.org/art/1926.211) | [707×893](https://openaccess-cdn.clevelandart.org/1926.211/1926.211_web.jpg) | 719,484 | 736,885 | 1,311,605 | 762,506 | 1,247,422 | 704,179 |
| [128048](https://clevelandart.org/art/1950.72) | [631×893](https://openaccess-cdn.clevelandart.org/1950.72/1950.72_web.jpg) | 675,028 | 693,582 | 1,180,571 | 686,342 | 1,112,534 | 664,837 |
| [112932](https://clevelandart.org/art/1931.50) | [793×893](https://openaccess-cdn.clevelandart.org/1931.50/1931.50_web.jpg) | 603,918 | 610,545 | 895,540 | 642,904 | 930,321 | 597,091 |
| [143203](https://clevelandart.org/art/1967.167) | [676×893](https://openaccess-cdn.clevelandart.org/1967.167/1967.167_web.jpg) | 588,275 | 595,068 | 963,033 | 626,076 | 1,035,563 | 581,658 |
| [142356](https://clevelandart.org/art/1966.177) | [900×677](https://openaccess-cdn.clevelandart.org/1966.177/1966.177_web.jpg) | 572,044 | 579,884 | 1,051,817 | 646,394 | 1,107,315 | 571,597 |
| [107520](https://clevelandart.org/art/1925.21) | [676×893](https://openaccess-cdn.clevelandart.org/1925.21/1925.21_web.jpg) | 632,825 | 639,870 | 1,146,062 | 684,684 | 1,073,907 | 617,233 |
| [108403](https://clevelandart.org/art/1926.140.8) | [634×893](https://openaccess-cdn.clevelandart.org/1926.140.8/1926.140.8_web.jpg) | 470,039 | 480,778 | 856,973 | 488,966 | 831,211 | 453,699 |
| [108408](https://clevelandart.org/art/1926.140.13) | [695×893](https://openaccess-cdn.clevelandart.org/1926.140.13/1926.140.13_web.jpg) | 533,156 | 549,669 | 1,010,929 | 559,374 | 957,115 | 518,874 |
| [108401](https://clevelandart.org/art/1926.140.6) | [701×893](https://openaccess-cdn.clevelandart.org/1926.140.6/1926.140.6_web.jpg) | 555,042 | 572,641 | 1,034,130 | 584,814 | 1,001,286 | 538,575 |

### Sculpture

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [135539](https://clevelandart.org/art/1958.67) | [734×900](https://openaccess-cdn.clevelandart.org/1958.67/1958.67_web.jpg) | 176,670 | 192,602 | 312,251 | 196,354 | 371,465 | 173,852 |
| [111811](https://clevelandart.org/art/1930.331) | [804×900](https://openaccess-cdn.clevelandart.org/1930.331/1930.331_web.jpg) | 285,446 | 315,414 | 513,199 | 314,410 | 497,029 | 279,774 |
| [135920](https://clevelandart.org/art/1959.42) | [629×893](https://openaccess-cdn.clevelandart.org/1959.42/1959.42_web.jpg) | 201,405 | 219,888 | 371,313 | 221,946 | 428,174 | 199,828 |
| [98823](https://clevelandart.org/art/1918.501) | [900×675](https://openaccess-cdn.clevelandart.org/1918.501/1918.501_web.jpg) | 248,248 | 266,585 | 420,445 | 260,236 | 420,436 | 245,994 |
| [145412](https://clevelandart.org/art/1970.67) | [678×900](https://openaccess-cdn.clevelandart.org/1970.67/1970.67_web.jpg) | 282,278 | 301,136 | 524,063 | 319,026 | 604,111 | 282,106 |
| [119143](https://clevelandart.org/art/1940.129) | [688×900](https://openaccess-cdn.clevelandart.org/1940.129/1940.129_web.jpg) | 191,615 | 204,549 | 319,853 | 208,214 | 387,896 | 188,352 |
| [142560](https://clevelandart.org/art/1966.30) | [685×900](https://openaccess-cdn.clevelandart.org/1966.30/1966.30_web.jpg) | 186,094 | 208,094 | 301,398 | 195,996 | 342,238 | 182,512 |
| [129799](https://clevelandart.org/art/1952.233) | [900×631](https://openaccess-cdn.clevelandart.org/1952.233/1952.233_web.jpg) | 515,011 | 547,819 | 694,274 | 536,572 | 829,170 | 511,098 |
| [148021](https://clevelandart.org/art/1975.101) | [607×893](https://openaccess-cdn.clevelandart.org/1975.101/1975.101_web.jpg) | 182,482 | 199,229 | 336,738 | 200,282 | 398,678 | 181,874 |
| [127239](https://clevelandart.org/art/1949.555) | [900×839](https://openaccess-cdn.clevelandart.org/1949.555/1949.555_web.jpg) | 344,057 | 368,274 | 632,602 | 375,854 | 616,028 | 336,811 |

### Textile

| Record | Pixels | R16 | A16 | PNG | WebP | QOI | JPEG XL |
|---|---|---:|---:|---:|---:|---:|---:|
| [143165](https://clevelandart.org/art/1967.144) | [573×900](https://openaccess-cdn.clevelandart.org/1967.144/1967.144_web.jpg) | 818,760 | 879,891 | 1,071,426 | 863,606 | 1,370,169 | 817,173 |
| [124739](https://clevelandart.org/art/1946.226) | [1263×682](https://openaccess-cdn.clevelandart.org/1946.226/1946.226_web.jpg) | 1,098,138 | 1,140,712 | 1,677,778 | 1,182,708 | 1,768,369 | 1,059,125 |
| [125229](https://clevelandart.org/art/1947.192) | [915×893](https://openaccess-cdn.clevelandart.org/1947.192/1947.192_web.jpg) | 1,260,292 | 1,269,094 | 1,931,884 | 1,239,482 | 1,862,458 | 1,183,451 |
| [151044](https://clevelandart.org/art/1982.73) | [621×893](https://openaccess-cdn.clevelandart.org/1982.73/1982.73_web.jpg) | 731,640 | 758,576 | 1,157,098 | 761,166 | 1,146,578 | 708,035 |
| [144696](https://clevelandart.org/art/1969.38) | [765×900](https://openaccess-cdn.clevelandart.org/1969.38/1969.38_web.jpg) | 788,185 | 839,537 | 1,092,365 | 824,430 | 1,482,809 | 811,739 |
| [161684](https://clevelandart.org/art/2000.5) | [376×893](https://openaccess-cdn.clevelandart.org/2000.5/2000.5_web.jpg) | 346,032 | 361,940 | 557,362 | 362,644 | 581,389 | 334,692 |
| [129204](https://clevelandart.org/art/1952.102) | [872×893](https://openaccess-cdn.clevelandart.org/1952.102/1952.102_web.jpg) | 1,049,640 | 1,048,181 | 1,754,644 | 1,079,882 | 1,613,619 | 1,000,580 |
| [129206](https://clevelandart.org/art/1952.104) | [933×893](https://openaccess-cdn.clevelandart.org/1952.104/1952.104_web.jpg) | 1,195,474 | 1,220,852 | 1,917,879 | 1,227,550 | 1,807,061 | 1,140,615 |
| [148336](https://clevelandart.org/art/1975.6) | [564×893](https://openaccess-cdn.clevelandart.org/1975.6/1975.6_web.jpg) | 500,458 | 518,274 | 800,794 | 520,756 | 815,474 | 497,819 |
| [119675](https://clevelandart.org/art/1940.514) | [780×893](https://openaccess-cdn.clevelandart.org/1940.514/1940.514_web.jpg) | 945,940 | 976,169 | 1,443,377 | 990,708 | 1,589,285 | 906,625 |
