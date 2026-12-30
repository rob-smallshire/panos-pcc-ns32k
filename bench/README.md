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
| `matrix` | 365,000 | 365,000 | 765,000 |
| `crc` | 310,000 | 310,000 | 670,000 |
| `shellsort` | 460,000 | 460,000 | 820,000 |
| `words` | 710 | 850 | 990 |
| `tree` | 940 | 920 | 940 |
| `interpreter` | 250,000 | 250,000 | 710,000 |
| `mandelbrot` | 450,000 | 460,000 | 610,000 |
| `planets` | 9,000 | 11,000 | 9,500 |
| `functions` | 1,133 | 1,600 | 1,567 |

Their sizes in bytes. A whole program has the parts of the libraries that it uses, and about 16 KB of that are Acorn's Pascal library.
PCC's library makes a program larger: the mathematical functions have tables, `printf` is exact, and the heap and the streams do more.

| | PCC | PCC, Acorn's library | Acorn's cc 1.6 |
|---|--:|--:|--:|
| `integer`, program | 54,256 | 47,124 | 47,992 |
| `integer`, its own code | 1,022 | 1,063 | 1,893 |
| `structs`, program | 37,252 | 30,316 | 31,104 |
| `structs`, its own code | 767 | 834 | 1,614 |
| `floats`, program | 60,972 | 40,444 | 40,496 |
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
| `strlen-8` | 110 | 160 |
| `strcpy-8` | 120 | 250 |
| `strcmp-8` | 130 | 300 |
| `strncmp-8` | 140 | 390 |
| `strncpy-8` | 310 | 1,940 |
| `strcat-8` | 130 | 260 |
| `strlen-64` | 400 | 890 |
| `strcpy-64` | 400 | 1,540 |
| `strcmp-64` | 540 | 2,000 |
| `strncmp-64` | 550 | 2,680 |
| `strncpy-64` | 410 | 1,970 |
| `strcat-64` | 410 | 1,550 |
| `isalpha-toupper` | 64 | 96 |
| `atoi` | 180 | 320 |
| `atof` | 1,400 | 1,400 |
| `sprintf-d` | 600 | 1,100 |
| `sprintf-s` | 1,200 | 2,100 |
| `sprintf-x` | 2,100 | 2,450 |
| `sprintf-f` | 2,300 | 4,200 |
| `sprintf-e` | 2,500 | 4,600 |
| `sscanf-d` | 2,750 | 2,800 |
| `qsort-500` | 370,000 | - |
| `qsort-sorted` | 220,000 | - |
| `memcpy-8` | 80 | - |
| `memcpy-256` | 390 | - |
| `memcpy-odd-256` | 440 | - |
| `memset-8` | 110 | - |
| `memset-256` | 350 | - |
| `memcmp-64` | 230 | - |
| `memchr-64` | 410 | - |
| `strchr-64` | 620 | - |
| `strrchr-64` | 770 | - |
| `strstr-64` | 950 | - |
| `bsearch-500` | 950 | - |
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
| `replace-random` | 495 | 3,405 |
| `heap-span-percent` | 259 | 282 |
| `free-all` | 125 | 2,025 |
| `stack-order` | 415 | 525 |
| `queue-order` | 410 | 515 |
| `realloc-doubling` | 1,438 | 27,875 |
| `calloc-4000` | 5,000 | 77,500 |
| `large` | 2,000 | 1,000 |

### Files

A character with `putc` and `getc`, a line with the next three, and 20,000 bytes in one call.

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `putc` | 86 | 108 |
| `getc` | 76 | 88 |
| `fgets` | 3,700 | 5,675 |
| `fputs` | 2,900 | 5,750 |
| `fprintf` | 1,767 | 2,467 |
| `fwrite-large` | 510,000 | 2,530,000 |
| `fread-large` | 500,000 | 2,530,000 |

### Mathematics

| | PCC | PCC, Acorn's library |
|---|--:|--:|
| `none` | 100 | 133 |
| `sqrt` | 500 | 767 |
| `sin` | 600 | 833 |
| `cos` | 600 | 867 |
| `tan` | 700 | 933 |
| `asin` | 1,033 | 1,200 |
| `acos` | 900 | 1,200 |
| `atan` | 633 | 833 |
| `sinh` | 667 | 967 |
| `cosh` | 700 | 1,000 |
| `tanh` | 767 | 900 |

## MicroPython

[MicroPython for Panos](https://github.com/rob-smallshire/panos-micropython), built with floating point, runs some
of its own benchmarks. Acorn's compiler is too old for its sources, so this compares versions of PCC.

| | PCC 0.9.2 | this version |
|---|--:|--:|
| misc_pystone, seconds | 43.76 | 32.51 |
| bm_float, seconds | 15.45 | 11.67 |
| bm_nqueens, seconds | 23.49 | 18.73 |
| bm_fannkuch, seconds | 13.90 | 10.48 |
| bm_pidigits, seconds | 20.76 | 16.27 |
| bm_wordcount, seconds | 13.37 | 10.24 |
| core_str, seconds | 18.56 | 14.47 |
| program, bytes | 350,844 | 315,272 |
| objects, bytes | 368,296 | 332,724 |

## PCC itself

Here each version of PCC has built the same sources, which are PCC and the assembler for Panos. The programs that it made then compile three
of PCC's own files on Panos, of 8 KB to 27 KB with their headers. The times are for each pass, and include loading the program from the disc.

| | PCC 0.9.2 | this version |
|---|--:|--:|
| `order.c`, `pcpp`, seconds | 11.8 | 10.9 |
| `order.c`, `pcc0`, seconds | 57.4 | 48.4 |
| `order.c`, `pcc1`, seconds | 48.6 | 36.4 |
| `order.c`, `panasm`, seconds | 28.6 | 25.0 |
| `tempfile.c`, `pcpp`, seconds | 8.5 | 7.9 |
| `tempfile.c`, `pcc0`, seconds | 27.9 | 24.9 |
| `tempfile.c`, `pcc1`, seconds | 19.6 | 16.9 |
| `tempfile.c`, `panasm`, seconds | 12.0 | 11.1 |
| `match.c`, `pcpp`, seconds | 15.1 | 14.1 |
| `match.c`, `pcc0`, seconds | 104.4 | 84.8 |
| `match.c`, `pcc1`, seconds | 140.9 | 102.2 |
| `match.c`, `panasm`, seconds | 74.6 | 63.8 |
| all of it, seconds | 549.4 | 446.3 |
| `pcpp`, bytes | 79,256 | 75,476 |
| `pcc0`, bytes | 214,192 | 197,584 |
| `pcc1`, bytes | 148,296 | 139,564 |
| `panasm`, bytes | 140,204 | 129,164 |
