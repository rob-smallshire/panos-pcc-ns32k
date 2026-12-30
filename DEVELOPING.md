# Developing PCC for Panos

How to build the compilers on a modern computer, test them, and release them. To install and use PCC on Panos, see the
[README](README.md#getting-started).

- [Build the compilers](#build-the-compilers)
- [Compile and run a program on Panos](#compile-and-run-a-program-on-panos)
- [Cross-compile](#cross-compile)
- [What is where](#what-is-where)
- [Tests](#tests)
- [Versions and releases](#versions-and-releases)

Panos runs in the emulator [Beebium](https://github.com/rob-smallshire/beebium), which the tools install for themselves.

## Build the compilers

You need a Mac, or Linux with glibc 2.41 or newer (such as Ubuntu 26.04 or Debian 13), and `git`, `make`, a C compiler, `bison`,
`flex`, `python3` and [uv](https://docs.astral.sh/uv/). On Ubuntu or Debian:

```sh
sudo apt install git build-essential bison flex python3
```

Clone four repositories side by side: this one, the [fork of PCC](https://github.com/rob-smallshire/pcc) with the NS32016
target, at the commit in `pcc-commit.txt`, the assembler [panasm](https://github.com/rob-smallshire/panasm), and the linker
[panlink](https://github.com/rob-smallshire/panlink), which only the packages for other computers need:

```sh
git clone -b ns32k https://github.com/rob-smallshire/pcc.git
git clone -b v0.7.2 https://github.com/rob-smallshire/panasm.git
git clone -b v0.2.1 https://github.com/rob-smallshire/panlink.git
git clone https://github.com/rob-smallshire/panos-pcc-ns32k.git
cd panos-pcc-ns32k
git -C ../pcc checkout $(cat pcc-commit.txt)
```

If they are somewhere else, set `PCC_DIRPATH`, `PANASM_DIRPATH` and `PANLINK_DIRPATH`. Then build both compilers, which takes a minute or two:

```sh
tools/build-pcc.sh      # the cross-compiler, in build/one (one pass) and build/two (two passes)
tools/build-self.sh     # the native compiler, linked by Acorn's linker on an emulated machine
```

uv fetches the emulator, the disc with Panos, and panasm, in the versions that `uv.lock` gives, when they are first needed.

The result is `build/self/panos.dat`, with `panos.dsc`: a hard disc with Panos 1.40 and the compiler. The programs alone are
`build/self/*.rif`.

## Compile and run a program on Panos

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
tools/console.sh run 'link hello PanosLib:pcc,c,pas' --prompt '->' --timeout 300
tools/console.sh run 'hello' --prompt '->'
tools/console.sh stop
```

`tools/console.sh` is Beebium's `beebium-console`; `tools/console.sh --help` tells more. `--speed 1` gives the speed of the real
machine. `tools/build-self.sh` makes the disc anew, so keep a copy of anything you want from it: `tools/adfs-file.sh get`
copies a file back.

## Cross-compile

```sh
tools/panos-compile.sh out hello.c
```

This makes `out/hello.aof`, an Acorn object. Copy it to the disc as `work.hello-aof`, and link it there as above. `panos-pcc --link`,
in the packages below, makes the program too.

### The packages for other computers

Releases have the cross-compiler ready to use, as the command `panos-pcc`. To make such an archive in `build/downloads`, and test it:

```sh
tools/make-cross.sh macos-universal              # on a Mac
tools/make-cross-linux.sh linux-aarch64          # or linux-x86_64: in Docker
python3 tools/package-cross.py linux-aarch64 build/downloads        # on that kind of computer
tests/run-cross.sh build/downloads/panos-pcc-*-cross-linux-aarch64.tar.gz build/crosstest/linux-aarch64
tests/compare-cross.sh build/crosstest/linux-aarch64
tests/run-link.sh build/downloads/panos-pcc-*-cross-linux-aarch64.tar.gz
```

`compare-cross.sh` compares the objects with those of the cross-compiler in `build/one`. They have panasm's version in them, so `../panasm`
must be at the version in `pyproject.toml`.

## What is where

| | |
|---|---|
| `lib/panos/panos-api.txt` | the definitions of Panos's procedures, from which `tools/make-panos-h.py` makes `panos.h`: run it after a change |
| `lib/` | the C library, its headers, and in `lib/panos/` what the native compiler needs to run on Panos |
| `cross/`, `floppy/` | what only the downloads have: commands, readmes and licenses |
| `tests/` | the tests, below |
| `bench/` | what measures the speed and size of the code and the library, with [the results](bench/README.md) |
| `tools/build-pcc.sh`, `build-self.sh` | build the compilers |
| `tools/panos-compile.sh` | the cross-compiler and assembler in one command |
| `tools/make-maths-tables.py` | `lib/maths_tables.h`, the tables and polynomials of the mathematical functions |
| `tools/make-floppies.py` | the downloads for Panos |
| `tools/local-cross.sh PLATFORM` | the cross-compiler from the working copies, at a fixed path, to try changes before a release |
| `tools/make-cross.sh`, `make-cross-linux.sh`, `package-cross.py` | the downloads for other computers |
| `tools/console.sh`, `adfs-file.sh` | an emulated machine, and files on its hard disc |

The compiler's target is in the fork of PCC, in `arch/ns32k` and `os/panos`.

## Tests

| command | what it tests |
|---|---|
| `tests/run-pandora.py` | the code of both forms of the cross-compiler, run on an emulated 32016 without Panos |
| `tests/run-pandora.py --random N` | the same with random programs, compared with the host's compiler. A third have 64-bit integers, and a third floating point |
| `tests/check-marks.py` | the headers mark the functions of Acorn's library, which may change every register |
| `tests/check-panos-api.py` | the words of arguments of each procedure in `panos.h`, against the table in Panos 1.40 |
| `tests/check-maths.sh` | the mathematical functions, on this computer. `accuracy` measures their errors, and `update` makes `maths.expected`, which Panos must then give too |
| `tests/run-panos.sh` | linking, calls to and from code by cc 1.6, floating point, the library (compared with a modern computer's), and the procedures of `panos.h`, on Panos |
| `tests/run-pcc.sh` | the command `pcc`: compile, link and run a program on Panos, and stop at errors |
| `tests/run-self.sh [FILE ...]` | the native compiler: its results must be the same as the cross-compiler's |
| `tests/run-floppies.py build/floppies` | the floppies: install from them, compare every file, and compile the example. `FORMAT=zip` and `FORMAT=adfs` test the others |
| `tests/run-cross.sh ARCHIVE` | an archive of the cross-compiler, on this computer |
| `tests/run-link.sh ARCHIVE` | its `--link`: the programs must be the same as those of Acorn's linker on Panos, and run there |
| `tests/compare-cross.sh DIRPATH ...` | the objects which that made: they must be the same as those of the cross-compiler built here |

The mathematical functions are C, not assembler, so that they can be checked on any computer. PCC's code for a polynomial is what one
would write by hand, if it's in Horner's form and needs no more than the four registers that the NS32081 has for `double`s. A `sin`
in assembler was only 10 to 16% faster. So count the variables that are needed at the same time, change them in place, and keep unions
and arrays out of `inline` functions: PCC inlines only functions without variables in memory. To make the tables again:

```
uv run -q --no-project --with mpmath python tools/make-maths-tables.py > lib/maths_tables.h
```

`tests/run-panos.sh` runs four machines at once, and leaves what each did in `build/panos`. The three from `run-pcc.sh` to
`run-floppies.py` need `tools/build-self.sh` first, and the floppies `tools/make-floppies.py build/floppies` too: run both
Python scripts with `uv run --locked python`. To try the native compiler on its own sources, give `tests/run-self.sh` files from `build/self/*.i`. `cgram.i` needs the 4 MB board:

```
PRESET=model-b-plus-large-32016-copro LIMIT=6000 tests/run-self.sh build/self/cgram.i
```

[GitHub Actions](.github/workflows/test.yml) runs all of them for every change, on Panos in Beebium. To use a Beebium that you have
built yourself, set `BEEBIUM_DIRPATH` to its source tree.

## Versions and releases

A tag `v<version>` of this repository stands for one compiler: `pcc-commit.txt` has the commit of the fork of PCC that it is
built from, `pyproject.toml` the versions of panasm and Beebium, and `.github/workflows/test.yml` those of panasm and panlink. To use a known version from another project, check out
the tag, then the other two as above.

After a change to the fork, push it, put its new commit in `pcc-commit.txt`, and run the tests. To release:

```sh
uv run bump-my-version bump minor       # or patch, or major: edits the version, commits and tags
git push --follow-tags
```

GitHub Actions then runs all the tests, and if they pass, publishes the release with the floppies, the zip and the
cross-compilers.
