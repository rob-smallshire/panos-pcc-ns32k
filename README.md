# PCC for Acorn Panos

[![Test](https://github.com/rob-smallshire/panos-pcc-ns32k/actions/workflows/test.yml/badge.svg)](https://github.com/rob-smallshire/panos-pcc-ns32k/actions/workflows/test.yml)

A C99 compiler for a computer of 1985, with much of C11 too: the [Portable C Compiler](https://github.com/PortableCC/pcc) for Acorn's 32016
Second Processor for the BBC Micro, running the Panos operating system. One source makes two compilers:

- a **cross-compiler**, which [runs on a modern computer](#compiling-on-a-modern-computer), with macOS or Linux, and
- a **native compiler**, which [runs on Panos itself](#getting-started), in 1 MB of memory. The cross-compiler builds it, and it can also build itself on
  Panos with 4 MB of memory.

```
-> pcc hello
-> link hello PanosLib:pcc,c,pas
-> hello
```

- [The machine](#the-machine)
- [Where to run it](#where-to-run-it)
- [Getting started](#getting-started)
- [Using `pcc` on Panos](#using-pcc-on-panos)
- [Compiling on a modern computer](#compiling-on-a-modern-computer)
- [The library](#the-library)
- [What works, and what doesn't](#what-works-and-what-doesnt)
- [How it fits together](#how-it-fits-together)
- [Building it yourself](#building-it-yourself)
- [See also](#see-also)

## The machine

The BBC Micro has a connector, the Tube, for a second processor: a computer in a box of its own, for which the BBC Micro
handles the keyboard, the screen and the discs. Acorn's 32016 Second Processor, later sold as the
[Cambridge Co-Processor](https://chrisacorns.computinghistory.org.uk/8bit_Upgrades/Acorn_ANC06_CamCoPro.html), has a National
Semiconductor NS32016 at 6 MHz, a 32-bit processor with a 16-bit bus, and at most 1 MB of memory. It can have an NS32081
for floating point, which this compiler's code needs for `float` and `double`.

Its firmware is Pandora. Panos, the operating system, is loaded from disc. It came with compilers for C, FORTRAN 77 and
Pascal, with Lisp and with BASIC. Acorn's C compiler, "cc version 1.6", is of the time before ANSI C, runs out of memory on
large files, and has [faults that give wrong code](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/languages/c/compiler-faults.md).
That is what this project is for.

## Where to run it

Everything here was developed and tested on **[Beebium](https://github.com/rob-smallshire/beebium)**, an emulator made for
developing software. Its machine "Model B+, 32016 Copro (6 MHz)" has Panos 1.40 on a hard disc, ready to use. There are
apps for macOS, Linux and Windows. It should also run on other 32016-capable BBC Micro emulators.

The compiled programs are ordinary Panos programs. The compiler itself is too big for floppies to be practical. On a
6 MHz 32016, an ordinary ADFS [may lose the end of a file](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/filing-systems/adfs.md)
when it is loaded: use ADFS 1.40. At 8 or 10 MHz any ADFS should do. Under emulation 1.30
and 1.40 lost nothing at those speeds, and the Master's 1.50 and 2.03 transfer data in the same way as 1.30.

## Getting started

This puts the compiler on the hard disc of a machine that runs Panos, and compiles a program there. You need

- a 32016 with 1 MB of memory,
- Panos on a hard disc, with Acorn's linker and its C and Pascal libraries, and
- 800 KB free on that disc.

### 1. Get the floppies

Download them from the [latest release](https://github.com/rob-smallshire/panos-pcc-ns32k/releases/latest). Which ones depends on
the machine:

| your machine | download | |
|---|---|---|
| any | `disc1.dsd` and `disc2.dsd` | two DFS floppies, of 80 tracks and two sides |
| a 32016 of 8 or 10 MHz, with an ADFS that reads floppies | `disc1.adl` and `disc2.adl` | two ADFS floppies, of 640 KB |
| Panos on an Econet file server | `.zip` | see [below](#from-a-file-server) |

A 6 MHz 32016 needs ADFS 1.40, which can't read floppies, so there it must be the DFS pair. For a real machine, write the images to
floppies; in an emulator, put them in its drives.

### 2. Install

Start Panos, if it isn't running, with `*Panos`. Its prompt is `->`.

**From the DFS floppies:** put disc 1 in drive 0, and type

```
-> dfs::0.install
```

It lists the files as it copies them, and ends with

```
Disc 1 is done. Now put disc 2 in the same drive, and give the same command again.
```

So change the disc, and type `dfs::0.install` again. It takes three or four minutes in all. If your floppy drive is drive 1, type
this for both discs instead:

```
-> dfs::1.install -this dfs::1 -other dfs::3
```

**From the ADFS floppies:** put disc 1 in drive 0, which ADFS calls drive 4 when there is a hard disc, and type

```
-> adfs::4.$.install
```

When it says that disc 1 is done, change the disc and type the same again.

Either way, it is done when you see

```
PCC is installed. The current directory has an example. Type: pcc hello
```

### 3. Compile the example

The installer leaves you in the directory `$.pcc`, which has the example `hello-c`. Compile it, link it, and run it:

```
-> pcc hello
-> link hello PanosLib:pcc,c,pas
-> hello there
Hello from the 32016
argument 1 is there
```

`pcc` shows each of its passes as it goes. For this small program it takes 40 seconds at 6 MHz, and the linker 20. The linker's
warnings, `no use made of file`, are harmless.

### 4. Write a program of your own

Make a directory for it, and start Panos's editor with a new file. A name ending in `-c` is a C source:

```
-> create -dir adfs::0.$.work
-> set dir adfs::0.$.work
-> edit squares-c -new
```

SHIFT with ESCAPE shows the editor's help. Type this in, and save it:

```c
#include <stdio.h>

int main(void)
{
	int i;

	for (i = 1; i <= 5; i++)
		printf("%d squared is %d\n", i, i * i);
	return 0;
}
```

Leave the editor, and then:

```
-> pcc squares
-> link squares PanosLib:pcc,c,pas
-> squares
```

That is all there is to it. [Using `pcc` on Panos](#using-pcc-on-panos) has the options.

### From a file server

Unpack the `.zip` on the file server, with an archiver that keeps RISC OS file types, so that its `PanosLib` joins the one that is
there. There is no installer to run: set the current directory to the zip's `pcc`, and go on with step 3. This has been tried with
the files on a hard disc, but not yet on a file server.

### What it installs

The compiler's programs and the command `pcc` go to `PanosLib`, with the library `pcc-lib`, and the headers to `PanosLib:pcc`.
A `pcpp`, `pcc0`, `pcc1`, `pcc` or `panasm` that is there already is replaced, so a new version goes over an old one. Acorn's
`cc` is left as it is.
`readme-txt`, `license-txt` and the example go to `adfs::0.$.pcc`; to put them elsewhere, add `-dir` and a directory to the command.

## Using `pcc` on Panos

`pcc NAME` compiles `NAME-c` to the object `NAME-aof`. With macros and a directory of headers, each of which may be a list in
quotes:

    pcc hello -define "DEBUG,SIZE=100" -include adfs::0.$.headers

For a program that needs infinities and NaNs, compile all of it with `-float ieee`: see [below](#infinities-and-nans).

It stops at the first error, and then leaves the files `-i`, `-m` and `-s` of the passes that ran.

`#include "sys/stat.h"` reads `sys.stat-h`: from the current directory, not the source's, then from the `-include`
directories, then `PanosLib:pcc`.

Link with `link NAME PanosLib:pcc,c,pas`: PCC's library, then Acorn's C library, and the Pascal library that it needs.
Several objects can be listed, with commas, before the space. For the shorter `link NAME pcc,c,pas`, tell the linker where the
library is, as `$.!Panos` does for Acorn's: add the line `.Set Link$Lib:pcc PanosLib:pcc` there.
Acorn's `cc` is still there, under its own name.

To run a pass by hand, write `+` for the `-` of an option, and `hello.i` for `hello-i`, as the command does. Otherwise Panos
takes the `-i` for an option of its own. Quotes round all the arguments also prevent that.

## Compiling on a modern computer

The cross-compiler makes the same objects as `pcc` does on Panos, in an instant. Get it from the
[latest release](https://github.com/rob-smallshire/panos-pcc-ns32k/releases/latest):

| your computer | download |
|---|---|
| a Mac, with macOS 11 or later | `cross-macos-universal.tar.gz` |
| Linux on a PC | `cross-linux-x86_64.tar.gz` |
| Linux on a 64-bit ARM processor, such as a Raspberry Pi | `cross-linux-aarch64.tar.gz` |

It needs nothing else. Unpack it where you like, and compile the example:

```sh
tar xzf panos-pcc-*-cross-*.tar.gz
cd panos-pcc-*-cross-*/
bin/panos-pcc hello.c
```

This makes `hello.aof`, an Acorn object. Put `bin` on your `PATH` to have the command `panos-pcc` everywhere; `panos-pcc --help` lists
its options. If macOS refuses to run it, as it isn't signed, run `xattr -dr com.apple.quarantine .` in its directory.

### Making a program

`panos-pcc --link` makes a program for Panos of one or more sources and objects. For that it needs three of Acorn's libraries, which are
not in the package as they are Acorn's: `C-lib`, `Pas-lib` and `Panos-lib`, from the directory `PanosLib` of a Panos disc. Copy them to
`lib/acorn` in the package, or to a directory that the variable `PANOS_LIBRARIES_DIRPATH` names. From an image of a hard disc or an ADFS
floppy, [oaknut-disc](https://pypi.org/project/oaknut-disc/) can do it:

```sh
mkdir lib/acorn
for name in C Pas Panos; do disc cat "panos.dat:\$.PanosLib._lib.$name" > lib/acorn/$name-lib; done
```

Then

```sh
bin/panos-pcc --link hello.c
```

makes `hello.rif`, the same as Acorn's linker would. Copy it to Panos under the name `hello-rif`: on a DFS floppy that is the file
`r.hello`, and on ADFS `hello` in a directory `_rif`. There, `hello` runs it. The linker is
[panlink](https://github.com/rob-smallshire/panlink), which tells how it differs from Acorn's.

You can also link on Panos, with Acorn's linker or with panlink, which has downloads for Panos too: copy the object there as `hello-aof`, which is `o.hello` on DFS and `hello` in `_aof` on
ADFS. PCC's library is [installed with PCC](#getting-started), or is in the package, `lib/pcc.lib`, to copy to `PanosLib:pcc-lib`:

```
-> link hello PanosLib:pcc,c,pas
-> hello
```

## The library

`lib` adds to Acorn's C library what ANSI C needs, and replaces its streams, its heap, `printf` and `scanf`, and its functions
for strings, sorting, numbers and mathematics. Most of them are faster than Acorn's: see [the measurements](bench/README.md). For the linker the new functions have names like
`ansi_printf`, because it refuses a name that is defined both in a program and in a library. In C they have their usual names,
if the header is included: without it, a call goes to Acorn's.

All the functions of ANSI C are there, but for those on multibyte characters and `localeconv`, and with them `snprintf`, `strtoll`,
`stdint.h`, `stdbool.h` and some others of C99 and POSIX. Some things depend on the machine:

- `time` gives -1 if Panos's clock isn't set, and Panos accepts no year after 1999. `clock` counts hundredths of a second of real
  time, by the BBC Micro's own clock, which always runs.
- The floating point unit has no infinities or NaNs: see [below](#infinities-and-nans).
- `signal` does nothing.

It also replaces the start of a program, Acorn's module `C_INIT`, which can overwrite a byte of Panos when a program is run
from a command file with a `.key` line
([issue 31](https://github.com/rob-smallshire/acorn-32016-notes/issues/31)). A program linked without this library still has that fault.

Compile all of a program, and link it, with the same release of PCC: the names and the library can differ between releases.

### Memory

`malloc` and `free` are this library's own, for Acorn's functions and code by Acorn's compilers too, if this library comes before
Acorn's when the program is linked. The time that they take doesn't depend on how many blocks there are, but for the first request
after many blocks were freed, which may join them. A block takes 4 bytes more than its size, and is at a multiple of 4. The size of a
block that is written past its end is lost, and then `free` or a later call goes wrong.

Acorn's own `malloc` takes memory from Panos until there is none, though Panos needs some itself, to read a directory for example
([issue 32](https://github.com/rob-smallshire/acorn-32016-notes/issues/32)). With this library, `malloc` gives `NULL` while Panos still has
32 KB. `stdlib.h` declares two things for that:

- `_panosreserve` is what `malloc` leaves to Panos, in bytes. A program can change it at any time; with 0 it can use everything.
- `_panosfree()` gives the size of the largest block that `malloc` could get from Panos now. It is the size for a program that manages
  a heap of its own, on a machine with any amount of memory: `heap = malloc(size = _panosfree() - 16384);`. The 16 KB are for other
  calls of `malloc`, such as those for the buffers of files. In a test 4 KB was enough for three open files and a directory, and with
  nothing left the second file couldn't be opened. A file that is never closed keeps its memory, so close them all.

`free` gives a piece of memory back to Panos when nothing in it is used, but keeps one for the next `malloc`.

### Directories

`dirent.h`, `sys/stat.h` and `unistd.h` have `opendir`, `readdir`, `rewinddir`, `closedir`, `stat`, `mkdir`, `rmdir`, `chdir` and `getcwd`.

- Names are Panos's. A path that begins with a device, `adfs::0.$.work`, or with `$` is absolute, and an alias such as `PanosLib:` works too.
  Others begin at the current directory, `@`, and `^` is the directory outside. `.` and `..` alone also mean these.
- `readdir` gives the names that `fopen` takes, such as `tracker-py`, in alphabetical order, with `d_type`. There is no entry for `.` or `..`.
  Put a dot between the directory and the name, unless the directory ends with a colon.
- `getcwd` gives the whole name, with the device and drive.
- `st_mtime` is 0 for a file without a date. Panos gives files dates only if its clock is set.
- `rmdir` deletes a directory if it is empty, though ADFS makes them all locked.
- A DFS floppy has one directory, `dfs::0`. In it, Panos shows files whose DFS directory has no type in `File$dfs:` as in a directory of that
  letter: `B.TOOL`. Such a name can be used with `fopen` and `opendir`, but `&` and `#` can't: `dfs::0.&` is the main directory again,
  so a program that looks in every directory must not go into it. `mkdir` fails with `EPERM`.

### Variables in registers

In Acorn's convention a function may change every register, so a variable that is needed after a call has to be in memory. Functions that
PCC compiles keep R4 to R7, and rely on the functions that they call to do so. PCC's headers mark the functions of Acorn's library, which
don't, and `panos.h` Panos's procedures. A function that is called without a prototype, and isn't defined in the same file, is taken for one
of those, and PCC warns if it isn't declared at all. Others by Acorn's compilers, and those in assembler that change R4 to R7, need a mark
in their declarations:

```c
int sum(int, int) __attribute__((no_callee_saved_registers));
```

The mark works only in calls by name, and PCC warns if the address of such a function is used: write a function that calls it, and use a
pointer to that. PCC's functions may be called from anywhere.

With the option `--no-keep-registers` for `panos-pcc`, or `-registers acorn` for `pcc` on Panos, functions don't rely on others. A
program that calls much code by other compilers can be compiled in that way, and is then larger and slower. PCC's library works for both.

Acorn's `setjmp` doesn't put R4 to R7 in its `jmp_buf`. `longjmp` is still right, as a function that calls `setjmp` saves them itself.
But a garbage collector that looks for pointers in a `jmp_buf` misses those registers. Call `setjmp` in one function, and scan the
stack from another that it calls: the registers are then in the frame of the first.

### Functions put in the place of their calls

PCC treats a small `static` function as if it were declared `inline`, and so a larger one that is called at one place only: a call takes
about as long as 15 other instructions. A function with a `switch`, a `goto`, `volatile` or `static` variables, or assembler in it is left
as it is, and so is one with an attribute. This keeps a function apart, for example if it looks at its own stack frame:

```c
static int __attribute__((noinline)) depth(void) { ... }
```

### Mathematical functions

`math.h` and `tgmath.h` have all the functions and macros of C99, for `double`, `float` and `long double`, which is the same as
`double`. They replace Acorn's too: its `floor` and `ceil` return an `int`, unlike those of Unix and ANSI C, and its `sqrt(4.0)` is less than
2 ([issue 36](https://github.com/rob-smallshire/acorn-32016-notes/issues/36)). There is no `fenv.h` and no `complex.h`.

#### Infinities and NaNs

The NS32081 stops the program when it calculates with an infinity or a NaN, or would make one. A program that needs them can be
compiled with an option, `--ieee` for `panos-pcc` or `-float ieee` for `pcc` on Panos. Then they work as in IEEE 754, in arithmetic,
comparisons and conversions, and a result that is too large is an infinity. `HUGE_VAL` is then an infinity too, and `errno` is still
set. The macro `__PCC_ieee__` is defined. It is slower, as a function does each operation: in a loop on the emulated machine,
adding two `double`s took 155 µs rather than 35, comparing them 180 rather than 22, and adding two `float`s 480 rather than 27.

Use it for all the files of a program, or at least for the one with `main` and for every one that may meet such a number. Denormal
numbers are zeros either way.

Without the option:

- `INFINITY` and `NAN` can be stored, passed, returned and printed, and given to the functions and macros of `math.h`. Anything else
  stops the program, such as adding, comparing with `<` or `==`, negating, or converting between `float` and `double`. Use
  `isgreater`, `isless` and the others, and `copysign`, if a number may be one of them.
- A result that is too large is `HUGE_VAL`, the largest number, not an infinity, and `errno` is `ERANGE`. It is the same for a pole,
  such as `log(0)`. A result that is too small is 0, as there are no denormal numbers.
- An argument with no result, such as `sqrt(-1)`, gives a NaN, and `errno` is `EDOM`.

These functions are exact, or correctly rounded: `sqrt`, `fma`, `fmod`, `remainder`, `remquo`, `floor`, `ceil`, `trunc`, `round`,
`rint`, `nearbyint`, `lround`, `lrint`, `llround`, `llrint`, `modf`, `frexp`, `ldexp`, `scalbn`, `scalbln`, `logb`, `ilogb`, `fabs`,
`copysign`, `nextafter`, `nexttoward`, `fdim`, `fmax`, `fmin`, and their `float` versions. The others are approximate. This is the
largest error found in some thousands of arguments, in units in the last place, where correct rounding gives 0.5:

| functions | largest error |
|---|---|
| `exp`, `exp2`, `log2`, `log10`, `pow` | 0.6 |
| `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `expm1`, `log`, `log1p`, `cbrt`, `hypot`, `sinh`, `cosh`, `tanh`, `erf` | 0.9 |
| `acosh`, `atan2`, `asinh` | 1.2 |
| `atanh`, `erfc` | 2.1 |
| `tgamma` | 6.2 |
| `lgamma` | 1,300, near its zeros at negative arguments |

`sin`, `cos` and `tan` are as good for large arguments. The `float` versions calculate in `double`, so all but `lgammaf` are nearly
always correctly rounded.

Times on the emulated 6 MHz 32016, in milliseconds:

| function | time |
|---|---|
| `sin`, `cos` | 0.24 and 0.33 up to π/4, then 0.55 |
| `tan` | 0.5 up to π/4, then 0.8 |
| `atan`, `asin`, `acos` | 0.4 to 1.4 |
| `exp`, `exp2`, `log`, `sqrt` | 0.4 |
| `sinh`, `cosh`, `tanh` | 0.6 to 0.7 |
| `log2`, `log10` | 0.8 |
| `atan2` | 0.9 |
| `hypot` | 1.1 |
| `pow` | 1.6 |
| `tgamma` | 4 |
| `fma` | 12 |
| `fmod` | 0.5 for each bit that the quotient has |

### Calling Panos

`panos.h` declares Panos's own procedures, as the
[Panos Programmer's Reference Manual](https://chrisacorns.computinghistory.org.uk/docs/Acorn/Sci/AcornScientific_PRM.pdf)
describes them.

```c
#include <stdio.h>
#include <string.h>
#include <panos.h>

int main(void)
{
    static const char name[] = "Sys$Version";
    char value[128];
    unsigned length;

    if (GetGlobalString(value, sizeof value, &length, name, strlen(name)) < 0)
        return 1;
    printf("This is Panos %.*s\n", (int)length, value);
    return 0;
}
```

Name Panos's library before C's when you link such a program. The linker's warning that it is specified more than once is harmless:

    link version PanosLib:pcc,panos,c,pas

- A procedure's first result is the function's own, and a negative one is an error. Any other results come back through
  pointers, which go before the arguments.
- A `STRING` is two arguments: its characters and its length. As a result it is a buffer, its size, and a pointer to where the
  length goes, except that a `STRING` that is the first result, as of `Arguments`, has no such pointer: the function returns
  its length. Panos puts no 0 at its end.
- A record, such as the `BTim` of `BinaryTime`, is a `struct`, always given by a pointer to it.
- Call the procedures by name, not through pointers to them. Don't give Panos a function of yours to call with
  arguments, as for `Expand`: PCC's functions leave them on the stack, and Panos expects them to be removed.
- The versions whose names start with `X` aren't in `panos.h`, as they would double the time that it takes to compile. On a
  6 MHz 32016 it adds about 20 seconds. `tools/make-panos-h.py NAME ...` prints the prototypes of any procedures, those too.

Some of the procedures have faults: see the notes on [Panos's library](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/panos/library-faults.md)
and [its files](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/panos/file-faults.md). The notes on
[calling Panos from C](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/panos/calling-panos-from-c.md) have useful
calls, but in the dialect of Acorn's cc, which declares the procedures with `asm`; with PCC, include `panos.h` instead.

## What works, and what doesn't

- The language is that of PCC, which is still developed: C99, much of C11, such as `_Generic`, `_Static_assert` and anonymous
  unions, and many of GNU C's extensions, such as `typeof`, statement expressions, computed `goto` and ranges in `case`.
  `__attribute__((weak))` makes an ordinary symbol, with a warning, as Acorn's object format has no weak ones: another
  definition of the same name is an error when linking. The [library](#the-library) has all of ANSI C and part of C99.
- PCC compiles itself on Panos. The native `pcpp`, `pcc0` and `pcc1` give exactly the same results as the cross-compiler
  for all of PCC's own sources, and for the test programs. 1 MB of memory is enough for all of them but one. The largest of
  those is `trees.c`, 78,550 bytes after preprocessing.
- The one that needs more is `cgram.c`, PCC's own parser, 127,244 bytes. In 1 MB `pcc0` compiles it, but `pcc1` runs out of
  memory. The whole of a function is in memory at once, and for its largest, `yyparse`, `pcc1` needs 1,178 KB, or 802 KB
  without optimisation. The most that has fitted is 610 KB, for `yylex` in `scan.c`, and that only just. `cgram.c` compiles
  on the 4 MB board of the Acorn Cambridge Workstation, as Beebium emulates it.
- On that board PCC builds itself: compiled, assembled and linked on Panos, its three programs are the same, byte for byte, as
  those that the cross-compiler's objects give. The sources that `bison`, `flex` and PCC's own generators write are made
  beforehand on a modern computer.
- Code follows the conventions of Acorn's cc 1.6, so objects of both can be linked in one program.
- PCC can call Panos's own procedures by name, but not through a pointer (see [above](#calling-panos)).
- It is slow. These are times in Beebium's model of the two boards, with loading and the disc
  included. The panasm project measured all but PCC's own, with version 0.1.0. Nobody has timed it on real hardware.

  | | 6 MHz, 1 MB | 10 MHz, 4 MB |
  |---|---|---|
  | `pcc` on panasm's table of instructions, `patab.c` | 5 min 10 s | 3 min 34 s |
  | `pcc` on the slowest of panasm's files, `paenc.c` | 16 min 26 s | 11 min 20 s |
  | all 12 files of panasm, compiled and linked | 77 min | 53 min |
  | PCC itself and its library: 46 files compiled, 3 programs linked | not possible | 3 h 45 min |
  | `panasm` alone, on the 138 KB that the compiler makes of `trees.c` | 6 min 6 s | 4 min 13 s |

## How it fits together

Each pass is a program of its own, to fit in 1 MB:

| program | reads | writes | |
|---|---|---|---|
| `pcpp` | `hello-c` | `hello-i` | the preprocessor |
| `pcc0` | `hello-i` | `hello-m` | pass 1: C to PCC's intermediate code |
| `pcc1` | `hello-m` | `hello-s` | pass 2: assembly language |
| `panasm` | `hello-s` | `hello-aof` | the assembler, an Acorn object |
| Acorn's `link` | `hello-aof` | `hello-rif` | the linker, a program |

`pcc` is a Panos command file, [`pcc.cmd`](lib/panos/pcc.cmd), which runs the first four, so nothing of it stays in memory with them.
panasm's core is in C. The cross-compiler uses it through the Python package; the native compiler, as a program compiled by PCC.

On the disc, `$.PanosLib` has the programs, the command and the library, and `$.PanosLib.pcc` the headers.

The compiler's target is in the [fork of PCC](https://github.com/rob-smallshire/pcc), in `arch/ns32k` and `os/panos`.

## Building it yourself

[DEVELOPING.md](DEVELOPING.md) tells how to build both compilers from source, run the tests, and make a release.

## See also

- [Notes on the Acorn 32016 Second Processor](https://github.com/rob-smallshire/acorn-32016-notes): faults and quirks of Panos and
  Acorn's compilers, and how to port a program. What this project finds is reported there.
- [NS32000 Guide](https://rob-smallshire.github.io/ns32000-guide/): the processors.
- [panasm](https://rob-smallshire.github.io/panasm/): the assembler.
- [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess) and [CambZ](https://github.com/rob-smallshire/cambz): a chess
  program and a player of Infocom's games for Panos, both compiled by Acorn's cc.
- [Chris's Acorns](https://chrisacorns.computinghistory.org.uk/8bit_Upgrades/Acorn_ANC05_320162ndproc.html): pictures of the hardware,
  and Acorn's manuals.

## Reporting problems

| the problem | where |
|---|---|
| the library, `pcc`, `panos-pcc`, installing, Panos, or you can't tell | [this project](https://github.com/rob-smallshire/panos-pcc-ns32k/issues) |
| the compiler, only for the NS32K: wrong code, or a crash | [our fork of PCC](https://github.com/rob-smallshire/pcc/issues) |
| the compiler, and upstream's PCC does the same for another machine, such as C that it wrongly refuses | [upstream PCC](https://github.com/PortableCC/pcc/issues) |

A small C file that shows the problem helps most, with the version and the command. If you haven't got upstream's PCC to compare with, report
it here.

## Licence

[BSD 2-Clause](LICENSE). `tools/pandora-disc.py` comes from [ns32k-probe](https://github.com/rob-smallshire/ns32k-probe), by the same author.
PCC, panasm and Beebium have licences of their own. Panos is Acorn's: no part of it is here.
