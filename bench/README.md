# How fast, and how large?

These programs measure PCC's code and its library on an emulated Acorn 32016 of 6 MHz with Panos 1.40, against Acorn's C library, and
against Acorn's own C compiler. All the figures are from Beebium, not from a real machine. The clock counts hundredths of a second,
and the last digit or two of the longer times mean nothing.

```sh
uv run --locked python bench/run.py ../panos-pcc/bin/panos-pcc build/bench
uv run --locked python bench/micropython.py ../panos-micropython build/bench-mp NAME=../panos-pcc/bin/panos-pcc
uv run --locked python bench/pcc.py build/bench-pcc NAME=../panos-pcc/bin/panos-pcc
```

`--baseline build/old/results.json` puts an earlier run beside it, and `--only heap strings` runs only some.

## Programs

Microseconds for one run of each. The first column is what `panos-pcc` makes with PCC's library. The second is
PCC's code with Acorn's library, without that option, as Acorn's functions don't keep registers. The sources are in [programs](programs).

| | PCC | PCC, Acorn's library | Acorn's cc 1.6 |
|---|--:|--:|--:|
| `sieve` | 334,000 | 332,000 | 676,000 |
| `queens` | 470,000 | 660,000 | 720,000 |
| `fib` | 420,000 | 390,000 | 430,000 |
| `matrix` | 370,000 | 365,000 | 765,000 |
| `crc` | 310,000 | 320,000 | 670,000 |
| `shellsort` | 460,000 | 460,000 | 820,000 |
| `words` | 700 | 850 | 990 |
| `tree` | 960 | 920 | 940 |
| `interpreter` | 250,000 | 250,000 | 710,000 |
| `mandelbrot` | 460,000 | 460,000 | 610,000 |
| `planets` | 9,000 | 11,000 | 9,500 |
| `functions` | 1,133 | 1,600 | 1,567 |

Their sizes in bytes. A whole program has the parts of the libraries that it uses, and about 16 KB of that are Acorn's Pascal library.
PCC's library makes a program larger: the mathematical functions have tables, `printf` is exact, and the heap and the streams do more.

| | PCC | PCC, Acorn's library | Acorn's cc 1.6 |
|---|--:|--:|--:|
| `integer`, program | 54,368 | 47,124 | 47,992 |
| `integer`, its own code | 1,022 | 1,063 | 1,893 |
| `structs`, program | 37,364 | 30,316 | 31,104 |
| `structs`, its own code | 767 | 834 | 1,614 |
| `floats`, program | 61,020 | 40,444 | 40,496 |
| `floats`, its own code | 1,269 | 1,413 | 1,609 |

## The library

Microseconds for one call, with the loop around it. A number at the end is the length of the string or block in bytes. A dash means
that Acorn's library doesn't have the function. The sources are in [library](library).

### Strings, numbers and sorting

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `empty-loop` | 10 | 10 |
| `strlen-0` | 70 | 60 |
| `strcpy-0` | 70 | 70 |
| `strcmp-0` | 80 | 70 |
| `strncmp-0` | 90 | 70 |
| `strncpy-0` | 240 | 1,940 |
| `strcat-0` | 90 | 70 |
| `strlen-8` | 100 | 160 |
| `strcpy-8` | 110 | 250 |
| `strcmp-8` | 140 | 300 |
| `strncmp-8` | 140 | 390 |
| `strncpy-8` | 310 | 1,940 |
| `strcat-8` | 130 | 260 |
| `strlen-64` | 400 | 890 |
| `strcpy-64` | 400 | 1,540 |
| `strcmp-64` | 540 | 2,010 |
| `strncmp-64` | 550 | 2,670 |
| `strncpy-64` | 410 | 1,970 |
| `strcat-64` | 410 | 1,550 |
| `isalpha-toupper` | 66 | 98 |
| `atoi` | 170 | 320 |
| `atof` | 1,400 | 1,400 |
| `sprintf-d` | 600 | 1,150 |
| `sprintf-s` | 1,200 | 2,100 |
| `sprintf-x` | 2,050 | 2,450 |
| `sprintf-f` | 2,400 | 4,200 |
| `sprintf-e` | 2,500 | 4,600 |
| `sscanf-d` | 2,650 | 2,800 |
| `qsort-500` | 360,000 | - |
| `qsort-sorted` | 210,000 | - |
| `memcpy-8` | 80 | - |
| `memcpy-256` | 390 | - |
| `memcpy-odd-256` | 440 | - |
| `memset-8` | 120 | - |
| `memset-256` | 360 | - |
| `memcmp-64` | 220 | - |
| `memchr-64` | 410 | - |
| `strchr-64` | 620 | - |
| `strrchr-64` | 760 | - |
| `strstr-64` | 950 | - |
| `bsearch-500` | 900 | - |
| `strtol` | 380 | - |
| `rand` | 60 | - |

### The heap

`replace-random` frees one of 400 blocks and asks for another, most of them small. `heap-span-percent` is then the memory from the first
block to the last, in percent of what was asked for. `free-all` frees them in order. `calloc-4000` and `realloc-doubling` are mostly
clearing and copying.

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `same-size` | 120 | 315 |
| `fill` | 350 | 300 |
| `replace-random` | 450 | 3,355 |
| `heap-span-percent` | 259 | 282 |
| `free-all` | 150 | 2,025 |
| `stack-order` | 380 | 490 |
| `queue-order` | 380 | 480 |
| `realloc-doubling` | 1,438 | 27,875 |
| `calloc-4000` | 5,000 | 77,500 |
| `large` | 700 | 850 |

### Files

A character with `putc` and `getc`, a line with the next three, and 20,000 bytes in one call.

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `putc` | 85 | 108 |
| `getc` | 76 | 88 |
| `fgets` | 3,675 | 5,675 |
| `fputs` | 2,900 | 5,750 |
| `fprintf` | 1,767 | 2,467 |
| `fwrite-large` | 510,000 | 2,530,000 |
| `fread-large` | 500,000 | 2,540,000 |

### Mathematics

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `none` | 100 | 133 |
| `sqrt` | 467 | 767 |
| `sin` | 633 | 833 |
| `cos` | 633 | 867 |
| `tan` | 700 | 933 |
| `asin` | 1,000 | 1,200 |
| `acos` | 900 | 1,200 |
| `atan` | 667 | 833 |
| `sinh` | 667 | 933 |
| `cosh` | 700 | 1,000 |
| `tanh` | 800 | 900 |

## MicroPython

[MicroPython for Panos](https://github.com/rob-smallshire/panos-micropython), built with floating point, runs some
of its own benchmarks. Acorn's compiler is too old for its sources, so this compares versions of PCC.

| | PCC 0.9.2 | this version |
|---|--:|--:|
| misc_pystone, seconds | 43.66 | 29.62 |
| bm_float, seconds | 15.48 | 10.78 |
| bm_nqueens, seconds | 23.48 | 17.95 |
| bm_fannkuch, seconds | 13.84 | 9.42 |
| bm_pidigits, seconds | 20.73 | 15.40 |
| bm_wordcount, seconds | 13.29 | 9.85 |
| core_str, seconds | 18.56 | 13.53 |
| program, bytes | 351,244 | 316,600 |
| objects, bytes | 369,072 | 334,171 |

## PCC itself

Here each version of PCC has built the same sources, which are PCC and the assembler for Panos. The programs that it made then compile three
of PCC's own files on Panos, of 8 KB to 27 KB with their headers. The times are for each pass, and include loading the program from the disc.

| | PCC 0.9.2 | this version |
|---|--:|--:|
| `order.c`, `pcpp`, seconds | 11.7 | 11.0 |
| `order.c`, `pcc0`, seconds | 62.6 | 52.5 |
| `order.c`, `pcc1`, seconds | 50.7 | 37.1 |
| `order.c`, `panasm`, seconds | 29.3 | 25.1 |
| `tempfile.c`, `pcpp`, seconds | 8.5 | 7.9 |
| `tempfile.c`, `pcc0`, seconds | 29.7 | 26.4 |
| `tempfile.c`, `pcc1`, seconds | 19.6 | 16.7 |
| `tempfile.c`, `panasm`, seconds | 12.1 | 11.0 |
| `match.c`, `pcpp`, seconds | 15.0 | 14.1 |
| `match.c`, `pcc0`, seconds | 110.9 | 90.0 |
| `match.c`, `pcc1`, seconds | 141.1 | 99.5 |
| `match.c`, `panasm`, seconds | 74.5 | 62.3 |
| all of it, seconds | 565.8 | 453.6 |
| `pcpp`, bytes | 79,256 | 75,852 |
| `pcc0`, bytes | 215,852 | 199,368 |
| `pcc1`, bytes | 148,376 | 139,912 |
| `panasm`, bytes | 140,204 | 131,784 |
