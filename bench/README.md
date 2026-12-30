# How fast, and how large?

These programs measure PCC's code and its library on an emulated Acorn 32016 of 6 MHz with Panos 1.40, against Acorn's C library, and
against Acorn's own C compiler. All the figures are from Beebium, not from a real machine. The clock counts hundredths of a second,
and the last digit or two of the longer times mean nothing.

```sh
uv run --locked python bench/run.py ../panos-pcc/bin/panos-pcc build/bench
uv run --locked python bench/micropython.py ../panos-micropython build/bench-mp NAME=../panos-pcc/bin/panos-pcc
```

`--baseline build/old/results.json` puts an earlier run beside it, and `--only heap strings` runs only some.

## Programs

Microseconds for one run of each. The first column is what `panos-pcc --keep-registers` makes with PCC's library. The second is
PCC's code with Acorn's library, without that option, as Acorn's functions don't keep registers. The sources are in [programs](programs).

| | PCC | PCC, Acorn's library | Acorn's cc 1.6 |
|---|--:|--:|--:|
| `sieve` | 332,000 | 332,000 | 676,000 |
| `queens` | 470,000 | 660,000 | 720,000 |
| `fib` | 420,000 | 390,000 | 430,000 |
| `matrix` | 370,000 | 365,000 | 765,000 |
| `crc` | 340,000 | 340,000 | 670,000 |
| `shellsort` | 450,000 | 460,000 | 820,000 |
| `words` | 730 | 840 | 990 |
| `tree` | 960 | 960 | 940 |
| `interpreter` | 250,000 | 250,000 | 710,000 |
| `mandelbrot` | 450,000 | 460,000 | 610,000 |
| `planets` | 9,000 | 11,500 | 9,500 |
| `functions` | 1,133 | 1,600 | 1,567 |

Their sizes in bytes. A whole program has the parts of the libraries that it uses, and about 16 KB of that are Acorn's Pascal library.
PCC's library makes a program larger: the mathematical functions have tables, `printf` is exact, and the heap and the streams do more.

| | PCC | PCC, Acorn's library | Acorn's cc 1.6 |
|---|--:|--:|--:|
| `integer`, program | 54,544 | 47,124 | 47,992 |
| `integer`, its own code | 1,022 | 1,063 | 1,893 |
| `structs`, program | 37,540 | 30,348 | 31,104 |
| `structs`, its own code | 767 | 874 | 1,614 |
| `floats`, program | 61,596 | 40,444 | 40,496 |
| `floats`, its own code | 1,269 | 1,413 | 1,609 |

## The library

Microseconds for one call, with the loop around it. A number at the end is the length of the string or block in bytes. A dash means
that Acorn's library doesn't have the function. The sources are in [library](library).

### Strings, numbers and sorting

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `empty-loop` | 10 | 10 |
| `strlen-0` | 70 | 60 |
| `strcpy-0` | 80 | 70 |
| `strcmp-0` | 80 | 60 |
| `strncmp-0` | 100 | 70 |
| `strncpy-0` | 260 | 1,940 |
| `strcat-0` | 90 | 80 |
| `strlen-8` | 110 | 170 |
| `strcpy-8` | 110 | 250 |
| `strcmp-8` | 140 | 310 |
| `strncmp-8` | 150 | 400 |
| `strncpy-8` | 320 | 1,950 |
| `strcat-8` | 130 | 260 |
| `strlen-64` | 400 | 890 |
| `strcpy-64` | 400 | 1,550 |
| `strcmp-64` | 550 | 2,010 |
| `strncmp-64` | 550 | 2,680 |
| `strncpy-64` | 420 | 1,970 |
| `strcat-64` | 420 | 1,560 |
| `isalpha-toupper` | 66 | 76 |
| `atoi` | 180 | 320 |
| `atof` | 1,400 | 1,400 |
| `sprintf-d` | 950 | 1,100 |
| `sprintf-s` | 1,600 | 2,100 |
| `sprintf-x` | 2,200 | 2,450 |
| `sprintf-f` | 2,500 | 4,100 |
| `sprintf-e` | 2,600 | 4,600 |
| `sscanf-d` | 2,850 | 2,800 |
| `qsort-500` | 360,000 | 370,000 |
| `qsort-sorted` | 220,000 | 230,000 |
| `memcpy-8` | 90 | - |
| `memcpy-256` | 390 | - |
| `memcpy-odd-256` | 440 | - |
| `memset-8` | 110 | - |
| `memset-256` | 350 | - |
| `memcmp-64` | 230 | - |
| `memchr-64` | 420 | - |
| `strchr-64` | 620 | - |
| `strrchr-64` | 770 | - |
| `strstr-64` | 950 | - |
| `bsearch-500` | 900 | - |
| `strtol` | 400 | - |
| `rand` | 60 | - |

### The heap

`replace-random` frees one of 400 blocks and asks for another, most of them small. `heap-span-percent` is then the memory from the first
block to the last, in percent of what was asked for. `free-all` frees them in order. `calloc-4000` and `realloc-doubling` are mostly
clearing and copying.

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `same-size` | 120 | 315 |
| `fill` | 375 | 350 |
| `replace-random` | 500 | 3,405 |
| `heap-span-percent` | 259 | 282 |
| `free-all` | 150 | 2,025 |
| `stack-order` | 410 | 530 |
| `queue-order` | 410 | 520 |
| `realloc-doubling` | 1,375 | 27,938 |
| `calloc-4000` | 4,500 | 77,500 |
| `large` | 1,000 | 1,000 |

### Files

A character with `putc` and `getc`, a line with the next three, and 20,000 bytes in one call.

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `putc` | 89 | 111 |
| `getc` | 80 | 90 |
| `fgets` | 3,700 | 5,675 |
| `fputs` | 2,925 | 5,750 |
| `fprintf` | 2,300 | 2,467 |
| `fwrite-large` | 520,000 | 2,530,000 |
| `fread-large` | 510,000 | 2,540,000 |

### Mathematics

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `none` | 100 | 133 |
| `sqrt` | 467 | 767 |
| `sin` | 600 | 833 |
| `cos` | 600 | 867 |
| `tan` | 800 | 933 |
| `asin` | 1,033 | 1,200 |
| `acos` | 900 | 1,200 |
| `atan` | 667 | 833 |
| `sinh` | 667 | 933 |
| `cosh` | 700 | 1,000 |
| `tanh` | 800 | 900 |

## MicroPython

[MicroPython for Panos](https://github.com/rob-smallshire/panos-micropython), built with floating point and `--keep-registers`, runs some
of its own benchmarks. Acorn's compiler is too old for its sources, so this compares versions of PCC.

| | PCC 0.9.2 | this version |
|---|--:|--:|
| misc_pystone, seconds | 43.85 | 37.96 |
| bm_float, seconds | 15.35 | 13.56 |
| bm_nqueens, seconds | 23.35 | 21.20 |
| bm_fannkuch, seconds | 13.93 | 12.10 |
| bm_pidigits, seconds | 20.75 | 18.47 |
| bm_wordcount, seconds | 13.11 | 11.63 |
| core_str, seconds | 18.60 | 15.95 |
| program, bytes | 350,844 | 326,492 |
| objects, bytes | 368,296 | 342,873 |
