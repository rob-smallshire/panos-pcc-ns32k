# PCC for Acorn Panos

The [Portable C Compiler](https://github.com/PortableCC) for the Acorn 32016 second processor of the BBC Micro,
under Panos. One source makes two compilers:

- a **cross-compiler**, which runs on a modern computer, and
- a **native compiler**, which runs on Panos itself in 1 MB. The cross-compiler builds it.

The compiler's own source is in a clone of PCC beside this directory, `../pcc`, on the branch `ns32k`. Here are the
C library that Panos programs need beyond Acorn's, the tools and the tests.

## What works

- Code follows the conventions of Acorn's own compiler, cc 1.6, so objects of both can be linked in one program.
- On Panos 1.40 the native `pcpp`, `pcc0` and `pcc1` give exactly the same results as the cross-compiler, for the test
  programs and for all but one of PCC's own sources. The largest is `trees.c`, 78,550 bytes after preprocessing.
- The native compiler can't compile `cgram.c`, PCC's own parser, or `patab.c`, panasm's table of
  instructions: it runs out of memory. What counts is mostly the size of
  the largest function, and of a file's initialised tables.
- The command `pcc` compiles a file on Panos, and Panos's `link` makes a program of it. The assembler is
  [panasm](https://github.com/rob-smallshire/panasm)'s C version, from a clone in `../panasm`.

## Use

    tools/build-pcc.sh                  build the cross-compiler, in build/one (one pass) and build/two (two passes)
    tools/panos-compile.sh OUT FILE.c   compile for Panos, to OUT/FILE.aof
    tools/build-self.sh                 build the native compiler, and link it on an emulated machine

The last makes `build/self/panos.dat` (and `.dsc`), a hard disc with Panos 1.40 and the compiler. In `$.PanosLib` it has
`pcc-cmd`, `pcpp-rif`, `pcc0-rif`, `pcc1-rif` and `panasm-rif`, and in `$.PanosLib.pcc` the headers and the library's objects.
Compile `hello-c` and run it like this:

    pcc hello
    link hello,PanosLib:pcc.* c,pas
    hello

Or with macros and a directory of headers, each of which may be a list in quotes:

    pcc hello -define "DEBUG,SIZE=100" -include adfs::0.$.headers

`pcc` is a command file, so nothing of it stays in memory with the compiler. It stops at the first error, and then leaves the
files `-i`, `-m` and `-s` of the passes that ran. `#include "sys/stat.h"` reads `sys.stat-h`: from the current directory, not
the source's, then from the `-include` directories, then `PanosLib:pcc`.

To run a pass by hand, write `+` for the `-` of an option, and `hello.i` for `hello-i`, as `pcc-cmd` does. Otherwise Panos
takes the `-i` for an option of its own. Quotes round all the arguments also prevent that.

## Tests

| command | what it tests |
|---|---|
| `tests/run-pandora.py` | the code of both compilers, run on an emulated 32016 without Panos |
| `tests/run-pandora.py --random N` | the same with random programs, compared with the host's compiler |
| `tests/run-panos.sh` | linking, calls to and from code by cc 1.6, floating point, and the library, on Panos |
| `tests/run-pcc.sh` | the command `pcc`: compile, link and run a program on Panos, and stop at errors |
| `tests/run-self.sh [FILE ...]` | the native compiler: its results must be the same as the cross-compiler's |

The emulator is [Beebium](https://github.com/rob-smallshire/beebium), in `../beebium`.

## The library

`lib` adds to Acorn's C library what ANSI C needs, and replaces its streams, `free` and `realloc`. Acorn's streams are slow,
and its `free` damages the heap when it is given `NULL`. The headers give the new functions names like `ansi_printf`,
because Panos's linker refuses a name that is defined both in a program and in a library.

It also replaces the start of a program, Acorn's module `C_INIT`, which can overwrite a byte of Panos when a program is run
from a command file with a `.key` line. A program linked without this library still has that fault.

PCC can call Panos's own procedures, which remove their arguments themselves. Declare them so:

    int SaveFile(const char *name, size_t length, size_t size, const char *data) __attribute__((stdcall));

Acorn's compiler has `asm` for this. It works for calls by name, not through a pointer.

## Licence

[BSD 2-Clause](LICENSE). PCC itself, panasm and the emulator have licences of their own, and Panos is Acorn's: no part of it is here.
