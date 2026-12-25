# PCC for Acorn Panos

The [Portable C Compiler](https://github.com/PortableCC) for the Acorn 32016 second processor of the BBC Micro,
under Panos. One source makes two compilers:

- a **cross-compiler**, which runs on a modern computer, and
- a **native compiler**, which runs on Panos itself in 1 MB. The cross-compiler builds it.

The compiler's own source is in a clone of PCC beside this directory, `../pcc`, on the branch `ns32k`. Here are the
C library that Panos programs need beyond Acorn's, the tools and the tests.

## What works

- Code follows the conventions of Acorn's own compiler, cc 1.6, so objects of both can be linked in one program.
- On Panos 1.40 the native `cpp`, `cc0` and `cc1` give exactly the same results as the cross-compiler, for the test
  programs and for all but one of PCC's own sources. The largest is `trees.c`, 78,550 bytes after preprocessing.
- The native compiler can't compile `cgram.c`, PCC's own parser: it runs out of memory. What counts is mostly the size of
  the largest function, and of a file's initialised tables.

There is no `cc` command for Panos yet: the passes are run one by one. Objects are made with
[panasm](https://github.com/rob-smallshire/panasm).

## Use

    tools/build-pcc.sh                  build the cross-compiler, in build/one (one pass) and build/two (two passes)
    tools/panos-compile.sh OUT FILE.c   compile for Panos, to OUT/FILE.aof
    tools/build-self.sh                 build the native compiler, and link it on an emulated machine

On Panos, link a program with the library objects and `c,pas`. Compile a file with the native compiler like this:

    cpp "hello-c hello-i"
    cc0 "-xuchar -xtemps -xdeljumps hello-i hello-m"
    cc1 "-xuchar -xtemps -xdeljumps hello-m hello-s"

The quotes matter: without them Panos takes the `-c` of `hello-c` for an option of its own.

## Tests

| command | what it tests |
|---|---|
| `tests/run-pandora.py` | the code of both compilers, run on an emulated 32016 without Panos |
| `tests/run-pandora.py --random N` | the same with random programs, compared with the host's compiler |
| `tests/run-panos.sh` | linking, calls to and from code by cc 1.6, floating point, and the library, on Panos |
| `tests/run-self.sh [FILE ...]` | the native compiler: its results must be the same as the cross-compiler's |

The emulator is [Beebium](https://github.com/rob-smallshire/beebium), in `../beebium`.

## The library

`lib` adds to Acorn's C library what ANSI C needs, and replaces its streams, `free` and `realloc`. Acorn's streams are slow,
and its `free` damages the heap when it is given `NULL`. The headers give the new functions names like `ansi_printf`,
because Panos's linker refuses a name that is defined both in a program and in a library.
