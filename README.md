# PCC for Acorn Panos

[![Test](https://github.com/rob-smallshire/panos-pcc-ns32k/actions/workflows/test.yml/badge.svg)](https://github.com/rob-smallshire/panos-pcc-ns32k/actions/workflows/test.yml)

An ANSI C compiler for a computer of 1985: the [Portable C Compiler](https://github.com/PortableCC/pcc) for Acorn's 32016
Second Processor for the BBC Micro, running the Panos operating system. One source makes two compilers:

- a **cross-compiler**, which runs on a modern computer, and
- a **native compiler**, which runs on Panos itself, in 1 MB of memory. The cross-compiler builds it, and it can also build itself on
  Panos with 4 MB of memory.

```
-> pcc hello
-> link hello,PanosLib:pcc.* c,pas
-> hello
```

- [The machine](#the-machine)
- [Where to run it](#where-to-run-it)
- [What works, and what doesn't](#what-works-and-what-doesnt)
- [Getting started](#getting-started)
- [Using `pcc` on Panos](#using-pcc-on-panos)
- [How it fits together](#how-it-fits-together)
- [The library](#the-library)
- [Tests](#tests)
- [See also](#see-also)

## The machine

The BBC Micro has a connector, the Tube, for a second processor: a computer in a box of its own, for which the BBC Micro
handles the keyboard, the screen and the discs. Acorn's 32016 Second Processor, later sold as the
[Cambridge Co-Processor](https://chrisacorns.computinghistory.org.uk/8bit_Upgrades/Acorn_ANC06_CamCoPro.html), has a National
Semiconductor NS32016 at 6 MHz, a 32-bit processor with a 16-bit bus, and at most 1 MB of memory. It can have an NS32081
for floating point, which this compiler's code needs for `float` and `double`.

Its firmware is Pandora. Panos, the operating system, is loaded from disc. It came with compilers for C, FORTRAN 77 and
Pascal, with Lisp and with BASIC. Acorn's C compiler, "cc version 1.6", is of the time before ANSI C, runs out of memory on
large files, and has [faults that give wrong code](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/c/compiler-faults.md).
That is what this project is for.

## Where to run it

Everything here was developed and tested on **[Beebium](https://github.com/rob-smallshire/beebium)**, an emulator made for
developing software. Its machine "Model B+, 32016 Copro (6 MHz)" has Panos 1.40 on a hard disc, ready to use. The tools here
install Beebium for themselves, from PyPI. It also has apps for macOS and Linux.

These should be able to run it too, but **nobody has tried yet**. Please open an issue if you do, whatever happens.

| | |
|---|---|
| Original hardware | a BBC Micro or Master with a 32016 Second Processor or Cambridge Co-Processor, 1 MB, and a hard disc or a file server for Panos |
| [PiTubeDirect](https://github.com/hoglet67/PiTubeDirect/wiki) | a Raspberry Pi on the Tube of a real BBC Micro: its co-processor 13 is a 32016, which can have more than 1 MB |
| [B-Em](https://github.com/stardot/b-em) | an emulator of the BBC Micro, which has a 32016 second processor |
| [MAME](https://www.mamedev.org/) | it has Acorn's 32016 second processor among the BBC Micro's Tube devices |

The compiled programs are ordinary Panos programs. The compiler itself is too big for floppies to be practical. On a
6 MHz 32016, an ordinary ADFS [may lose the end of a file](https://github.com/rob-smallshire/acorn-32016-notes/blob/master/panos/adfs.md)
when it is loaded: use ADFS 1.40. At 8 or 10 MHz any ADFS will do.

## What works, and what doesn't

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
- PCC can call Panos's own procedures by name, but not through a pointer (see [below](#calling-panos)).
- The clock isn't read yet: `time` always gives 0.
- It is slow. These are times in Beebium's model of the two boards, with loading and the disc
  included. The panasm project measured all but PCC's own, with version 0.1.0. Nobody has timed it on real hardware.

  | | 6 MHz, 1 MB | 10 MHz, 4 MB |
  |---|---|---|
  | `pcc` on panasm's table of instructions, `patab.c` | 5 min 10 s | 3 min 34 s |
  | `pcc` on the slowest of panasm's files, `paenc.c` | 16 min 26 s | 11 min 20 s |
  | all 12 files of panasm, compiled and linked | 77 min | 53 min |
  | PCC itself and its library: 46 files compiled, 3 programs linked | 4 h 35 min, without `pcc1` and `panasm` on `cgram.c`, and the links | 3 h 45 min |
  | `panasm` alone, on the 138 KB that the compiler makes of `trees.c` | 6 min 6 s | 4 min 13 s |

## Install it on Panos

Each [release](https://github.com/rob-smallshire/panos-pcc-ns32k/releases) from 0.2.0 has PCC, its library and panasm in three forms:

| | for | to install |
|---|---|---|
| `disc1.dsd`, `disc2.dsd` | any machine: two DFS floppies of 80 tracks and two sides | `dfs::0.install`, first with disc 1 in drive 0, then with disc 2 |
| `.adl` | a 32016 of 8 or 10 MHz, with ADFS 1.30 for instance: one ADFS floppy of 640 KB | `adfs::4.$.install`, with the disc in drive 0 |
| `.zip` | an Econet file server | unpack it with an archiver that keeps RISC OS file types, so that its `PanosLib` joins the one there |

Then `pcc hello` compiles the example. The file `readme-txt` tells more. A 6 MHz 32016 needs ADFS 1.40, which can't read floppies.
The zip has been tried on a hard disc, but not yet on a file server. To build it all yourself, read on.

## Getting started

You need a Mac, or Linux with glibc 2.41 or newer (such as Ubuntu 26.04 or Debian 13), and `git`, `make`, a C compiler, `bison`,
`flex`, `python3` and [uv](https://docs.astral.sh/uv/). On Ubuntu or Debian:

```sh
sudo apt install git build-essential bison flex python3
```

Clone three repositories side by side: this one, the [fork of PCC](https://github.com/rob-smallshire/pcc) with the NS32016
target, at the commit in `pcc-commit.txt`, and the assembler [panasm](https://github.com/rob-smallshire/panasm):

```sh
git clone -b ns32k https://github.com/rob-smallshire/pcc.git
git clone -b v0.5.0 https://github.com/rob-smallshire/panasm.git
git clone https://github.com/rob-smallshire/panos-pcc-ns32k.git
cd panos-pcc-ns32k
git -C ../pcc checkout $(cat pcc-commit.txt)
```

If they are somewhere else, set `PCC_DIRPATH` and `PANASM_DIRPATH`. Then build both compilers, which takes a minute or two:

```sh
tools/build-pcc.sh      # the cross-compiler, in build/one (one pass) and build/two (two passes)
tools/build-self.sh     # the native compiler, linked by Acorn's linker on an emulated machine
```

uv fetches the emulator, the disc with Panos, and panasm, in the versions that `uv.lock` gives, when they are first needed.

The result is `build/self/panos.dat`, with `panos.dsc`: a hard disc with Panos 1.40 and the compiler. The programs alone are
`build/self/*.rif`.

### Compile and run a program on Panos

Write a program, `hello.c`:

```c
#include <stdio.h>

int main(int argc, char **argv)
{
	printf("Hello from the %d\n", 32016);
	return 0;
}
```

Copy it to the hard disc, where Panos will call it `hello-c`, in the directory `work`. Do this while no machine is using the disc:

```sh
tools/adfs-file.sh put build/self/panos.dat hello.c work.hello-c
```

Start a machine with that disc, at 20 times its real speed, and type at it from the shell:

```sh
tools/console.sh launch --preset model-b-plus-32016-copro -- --speed 20 --scsi-hdd "id=disc:image=$PWD/build/self/panos.dat"
tools/console.sh run '*Panos' --prompt '->' --timeout 120
tools/console.sh run 'set dir adfs::0.$.work' --prompt '->'
tools/console.sh run 'pcc hello' --prompt '->' --timeout 600
tools/console.sh run 'link hello,PanosLib:pcc.* c,pas' --prompt '->' --timeout 300
tools/console.sh run 'hello' --prompt '->'
tools/console.sh stop
```

`tools/console.sh` is Beebium's `beebium-console`; `tools/console.sh --help` tells more. `--speed 1` gives the speed of the real
machine. `tools/build-self.sh` makes the disc anew, so keep a copy of anything you want from it: `tools/adfs-file.sh get`
copies a file back.

### Cross-compile

```sh
tools/panos-compile.sh out hello.c
```

This makes `out/hello.aof`, an Acorn object. There is no linker for it outside Panos, so copy it to the disc as `work.hello-aof`,
and link it there as above.

## Using `pcc` on Panos

`pcc NAME` compiles `NAME-c` to the object `NAME-aof`. With macros and a directory of headers, each of which may be a list in
quotes:

    pcc hello -define "DEBUG,SIZE=100" -include adfs::0.$.headers

It stops at the first error, and then leaves the files `-i`, `-m` and `-s` of the passes that ran.

`#include "sys/stat.h"` reads `sys.stat-h`: from the current directory, not the source's, then from the `-include`
directories, then `PanosLib:pcc`.

Link with `link NAME,PanosLib:pcc.* c,pas`: the library's modules here, then Acorn's C library, and the Pascal library that it needs.
Several objects can be listed, with commas. The linker's warnings of "no use made of file" are harmless: it leaves out the
modules of the library that the program doesn't use. Acorn's `cc` is still there, under its own name.

To run a pass by hand, write `+` for the `-` of an option, and `hello.i` for `hello-i`, as the command does. Otherwise Panos
takes the `-i` for an option of its own. Quotes round all the arguments also prevent that.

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

On the disc, `$.PanosLib` has the programs and the command, and `$.PanosLib.pcc` the headers and the library's objects.

| | |
|---|---|
| `lib/` | the C library, its headers, and in `lib/panos/` what the native compiler needs to run on Panos |
| `tests/` | the tests, below |
| `tools/build-pcc.sh`, `build-self.sh` | build the compilers |
| `tools/panos-compile.sh` | the cross-compiler and assembler in one command |
| `tools/console.sh`, `adfs-file.sh` | an emulated machine, and files on its hard disc |

The compiler's target is in the fork of PCC, in `arch/ns32k` and `os/panos`.

## The library

`lib` adds to Acorn's C library what ANSI C needs, and replaces its streams, `free` and `realloc`. Acorn's streams are slow,
and its `free` damages the heap when it is given `NULL`. The headers give the new functions names like `ansi_printf`,
because Panos's linker refuses a name that is defined both in a program and in a library.

It also replaces the start of a program, Acorn's module `C_INIT`, which can overwrite a byte of Panos when a program is run
from a command file with a `.key` line
([issue 31](https://github.com/rob-smallshire/acorn-32016-notes/issues/31)). A program linked without this library still has that fault.

### Calling Panos

Panos's own procedures remove their arguments themselves. Declare them so:

```c
int SaveFile(const char *name, size_t length, size_t size, const char *data) __attribute__((stdcall));
```

Acorn's compiler has `asm` for this. It works for calls by name, not through a pointer.

## Tests

| command | what it tests |
|---|---|
| `tests/run-pandora.py` | the code of both forms of the cross-compiler, run on an emulated 32016 without Panos |
| `tests/run-pandora.py --random N` | the same with random programs, compared with the host's compiler |
| `tests/run-panos.sh` | linking, calls to and from code by cc 1.6, floating point, and the library, on Panos |
| `tests/run-pcc.sh` | the command `pcc`: compile, link and run a program on Panos, and stop at errors |
| `tests/run-self.sh [FILE ...]` | the native compiler: its results must be the same as the cross-compiler's |
| `tests/run-floppies.py build/floppies` | the floppies: install from them, compare every file, and compile the example. `FORMAT=zip` and `FORMAT=adfs` test the others |

`tests/run-panos.sh` leaves its machine running: `tools/console.sh stop` stops it. The last three need `tools/build-self.sh` first,
and the floppies `tools/make-floppies.py build/floppies` too: run both Python scripts with `uv run --locked python`. To try
the native compiler on its own sources, give `tests/run-self.sh` files from `build/self/*.i`. `cgram.i` needs the 4 MB board,
which no released Beebium has yet, so it takes one built from source (see below):

```
BEEBIUM_DIRPATH=../beebium PRESET=model-b-plus-large-32016-copro LIMIT=6000 tests/run-self.sh build/self/cgram.i
```

[GitHub Actions](.github/workflows/test.yml) runs all of them for every change, on Panos in Beebium. To use a Beebium that you have
built yourself, set `BEEBIUM_DIRPATH` to its source tree.

## Versions

A tag `v<version>` of this repository stands for one compiler: `pcc-commit.txt` has the commit of the fork of PCC that it is
built from, and `pyproject.toml` the versions of panasm and Beebium. To use a known version from another project, check out
the tag, then the other two as above.

After a change to the fork, push it, put its new commit in `pcc-commit.txt`, and run the tests. To release:

```sh
uv run bump-my-version bump minor       # or patch, or major: edits the version, commits and tags
git push --follow-tags
```

GitHub Actions then runs all the tests, and if they pass, publishes the release with the floppies and the zip. It can't test the
ADFS floppy, which needs a faster 32016 than any released Beebium has, so try that first with a Beebium built from source:

```sh
BEEBIUM_DIRPATH=../beebium FORMAT=adfs tools/beebium.sh python tests/run-floppies.py build/floppies
```

## See also

- [Notes on the Acorn 32016 Second Processor](https://github.com/rob-smallshire/acorn-32016-notes): faults and quirks of Panos and
  Acorn's compilers, and how to port a program. What this project finds is reported there.
- [NS32000 Guide](https://rob-smallshire.github.io/ns32000-guide/): the processors.
- [panasm](https://rob-smallshire.github.io/panasm/): the assembler.
- [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess) and [CambZ](https://github.com/rob-smallshire/cambz): a chess
  program and a player of Infocom's games for Panos, both compiled by Acorn's cc.
- [Chris's Acorns](https://chrisacorns.computinghistory.org.uk/8bit_Upgrades/Acorn_ANC05_320162ndproc.html): pictures of the hardware,
  and Acorn's manuals.

## Licence

[BSD 2-Clause](LICENSE). `tools/pandora-disc.py` comes from [ns32k-probe](https://github.com/rob-smallshire/ns32k-probe), by the same author.
PCC, panasm and Beebium have licences of their own. Panos is Acorn's: no part of it is here.
