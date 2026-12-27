#!/usr/bin/env python3
"""Compile C with the NS32000 PCC and run it on an emulated Acorn 32016, under Pandora alone.

This tests the code generator without Panos or an object format. The compiler's output is written for a
linker: calls go through a module's link table. Here every file is flattened into one assembler source,
with one module table entry and one link table, which panasm turns into a program that Pandora can run.

The program must fit below 64 KB, as procedure descriptors hold 16-bit offsets. What it writes with
putchar is saved in a file on the emulated disc, and printed on standard output by this script.
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parent.parent
BUILD_DIRPATH = Path(os.environ.get("PCC_BUILD_DIRPATH", ROOT_DIRPATH / "build"))
# A released version, as the working tree of panasm may be in the middle of a change
PANASM = [os.environ["PANASM"]] if "PANASM" in os.environ else ["uv", "run", "--quiet", "--locked", "--project", ROOT_DIRPATH, "panasm"]
RUN_DISC = [ROOT_DIRPATH / "tools/beebium.sh", "python", ROOT_DIRPATH / "tools/pandora-disc.py"]

START = """
        .org    H'1000
        .entry  start
mod_table: .double 0, link_table, 0, 0
start:  lprw    mod, mod_table_address
        cxp     ext({main})
        adjspd  0
        addr    out_buffer, r6
        movd    out_next, r7
        addr    out_name, r2
        movd    6, r3
        movqd   0, r4
        movqd   0, r5
        movqd   0, r1
        svc
        .byte   10
        svc
        .byte   17
mod_table_address: .word mod_table
        .align  4
out_name: .byte 'OUTPUT', 13
        .align  4
; int putchar(int c)
_putchar: enter [], 0
        movd    out_next, r1
        movb    12(fp), 0(r1)
        addqd   1, out_next
        movd    12(fp), r0
        exit    []
        rxp     0
; void clobber(void) changes every register, as Acorn's functions may
_clobber: enter [], 0
        movd    H'5A5A5A5A, r0
        movd    r0, r1
        movd    r0, r2
        movd    r0, r3
        movd    r0, r4
        movd    r0, r5
        movd    r0, r6
        movd    r0, r7
        movdl   r0, f0
        movl    f0, f2
        movl    f0, f4
        movl    f0, f6
        exit    []
        rxp     0
; void __ieee_start(void), for a main() compiled with -xieee
___ieee_start: rxp 0
"""


def run(arguments, **options):
    result = subprocess.run([str(argument) for argument in arguments], capture_output=True, text=True, **options)
    if result.returncode != 0:
        sys.exit(f"{Path(arguments[0]).name} failed ({result.returncode}):\n{result.stdout[-3000:]}{result.stderr[-3000:]}")
    return result.stdout


def tool(build, name):
    return BUILD_DIRPATH / build / f"ns32k-acorn-panos-{name}"


def compile_c(c_filepath, work_dirpath, build, options):
    """Compile one C file to assembler text."""
    i_filepath = work_dirpath / (c_filepath.stem + ".i")
    s_filepath = work_dirpath / (c_filepath.stem + ".s")
    run([tool(build, "cpp"), "-D__PCC__=1", "-D__ns32k__=1", "-DPANDORA=1", "-I", ROOT_DIRPATH / "tests/pandora",
         "-I", ROOT_DIRPATH / "lib/include", c_filepath, i_filepath])
    if c_filepath.parent == ROOT_DIRPATH / "lib":
        options = [option for option in options if option != "-xieee"]      # which does what that needs with the FPU
    options = ["-xuchar", *options]         # as the cc driver does for this target
    if build == "two":
        mid_filepath = work_dirpath / (c_filepath.stem + ".mid")
        run([tool(build, "cc0"), *options, i_filepath, mid_filepath])
        run([tool(build, "cc1"), *options, mid_filepath, s_filepath])
    else:
        run([tool(build, "ccom"), *options, i_filepath, s_filepath])
    return s_filepath.read_text()


def flatten(sources):
    """Join assembler sources, and resolve calls through one link table."""
    exported = {"_putchar", "_clobber", "___ieee_start"}
    for text in sources:
        exported |= set(re.findall(r"^\t\.exportp? (\w+) =", text, re.M))
    links, lines = [], []

    def link(name):
        if name not in links:
            links.append(name)
        return links.index(name)

    main = link("_main")
    for number, text in enumerate(sources):
        private = set(re.findall(r"^(_\w+|\.L\d+):", text, re.M)) - exported

        def rename(match):
            return f"{match[0]}.{number}" if match[0] in private else match[0]

        for line in text.splitlines():
            if re.match(r"\s*\.(program|static|exportp?|importp?)\b", line):
                continue
            line = re.sub(r"(?<![\w.])(_\w+|\.L\d+)\b", rename, line)
            line = re.sub(r"^(\t(?:cxp|lxpd)) (_[\w.]+)", lambda m: f"{m[1]} ext({link(m[2])})", line)
            line = re.sub(r"^\t\.descriptor (_[\w.]+)", r"\t.word mod_table, \1", line)
            lines.append(line)
    table = "".join(f"        .word mod_table, {name}\n" for name in links)
    return (START.format(main=main) + "\n".join(lines) + "\n        .align 4\nlink_table:\n" + table
            + "        .align 4\nout_next: .double out_buffer\nout_buffer: .blkb 1\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("c_filepaths", nargs="+", type=Path, metavar="FILE.c")
    parser.add_argument("--build", choices=("one", "two"), default="one", help="one-pass or two-pass compiler")
    parser.add_argument("--option", action="append", default=[], help="option for the compiler proper, e.g. -xtemps")
    parser.add_argument("--keep", dest="keep_dirpath", type=Path, help="directory to keep the working files in")
    parser.add_argument("--seconds", type=float, default=300, help="emulated seconds to allow")
    parser.add_argument("--no-run", action="store_true", help="only compile and assemble")
    parser.add_argument("--no-compile", action="store_true", help="run what an earlier --no-run left in --keep")
    arguments = parser.parse_args()
    with tempfile.TemporaryDirectory() as temporary_dirpath:
        work_dirpath = arguments.keep_dirpath or Path(temporary_dirpath)
        work_dirpath.mkdir(parents=True, exist_ok=True)
        disc_filepath = work_dirpath / "test.ssd"
        if not arguments.no_compile:
            sources = [compile_c(c_filepath, work_dirpath, arguments.build, arguments.option)
                       for c_filepath in arguments.c_filepaths]
            flat_filepath = work_dirpath / "test.flat.s"
            flat_filepath.write_text(flatten(sources))
            disc_filepath.unlink(missing_ok=True)
            message = run([*PANASM, "asm", flat_filepath, "-o", work_dirpath / "test", "--disc", disc_filepath])
            if arguments.no_run:
                print(message.strip())
                return
        screen = run([*RUN_DISC, disc_filepath, "TEST", "OUTPUT", "--raw",
                      "--output", work_dirpath, "--seconds", arguments.seconds, "--quiet-seconds", 60])
        (work_dirpath / "screen.txt").write_text(screen)
        sys.stdout.write((work_dirpath / "OUTPUT").read_text(encoding="latin-1"))


if __name__ == "__main__":
    main()
