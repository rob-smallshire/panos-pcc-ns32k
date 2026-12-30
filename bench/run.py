"""Measure code and library on an emulated Acorn 32016, against Acorn's C library and Acorn's C compiler.

    uv run --locked python bench/run.py PANOS_PCC OUTPUT_DIRPATH [--baseline RESULTS.json] [--only NAME ...] [--variant V ...]

PANOS_PCC is a cross-compiler's bin/panos-pcc, whose lib/acorn (or PANOS_LIBRARIES_DIRPATH) has Acorn's libraries. The variants are

    pcc      compiled by PCC with --keep-registers, and linked with its library
    acornlib the same, linked with Acorn's library
    acorn    compiled by Acorn's compiler on Panos, and linked with Acorn's library: only bench/programs, whose C is old enough

Each program of each runs on a machine of its own. A program prints "@ name hundredths times check". OUTPUT_DIRPATH/results.json has the figures, and
OUTPUT_DIRPATH/results.md a table of them, with those of an earlier run if --baseline names its results.json.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from oaknut.adfs import ADFS

BENCH_DIRPATH = Path(__file__).resolve().parent
ROOT_DIRPATH = BENCH_DIRPATH.parent
PRESET = "model-b-plus-32016-copro"
PROGRAMS = ("integer", "structs", "floats")
LIBRARY = ("strings", "heap", "files", "maths")
VARIANTS = ("pcc", "acornlib", "acorn")


def libraries(panos_pcc):
    dirpath = Path(os.environ.get("PANOS_LIBRARIES_DIRPATH", panos_pcc.parent.parent / "lib" / "acorn"))
    return [next(path for path in sorted(dirpath.iterdir()) if re.fullmatch(rf"{name}[.-]lib", path.name, re.I))
            for name in ("C", "Pas", "Panos")]


def compile_ticks(panos_pcc, work_dirpath):
    ticks_filepath = work_dirpath / "ticks.aof"
    subprocess.run([panos_pcc, "--keep-registers=library", "-o", ticks_filepath, BENCH_DIRPATH / "ticks.c"], check=True)
    return ticks_filepath


def build(panos_pcc, name, variant, work_dirpath):
    """The program linked on this computer: its path, and the size of its own code and data"""
    source_filepath = next(BENCH_DIRPATH.glob(f"*/{name}.c"))
    object_filepath, program_filepath = work_dirpath / f"{name}.aof", work_dirpath / f"{name}.rif"
    # Acorn's functions don't keep registers
    options = ["-I", BENCH_DIRPATH] + ([] if variant == "acornlib" else ["--keep-registers"])
    if variant == "acornlib":       # the names of Acorn's functions, and its start-up, which calls main
        header_dirpath = work_dirpath / "include"
        header_dirpath.mkdir(exist_ok=True)
        with ADFS.from_file(ROOT_DIRPATH / "build" / "blank" / "panos.dat", read_only=True) as disc:
            for header in ("STDIO", "CTYPE"):
                (header_dirpath / f"{header.lower()}.h").write_bytes((disc.root / "PanosLib" / "_h" / header).read_bytes())
        options += ["--acorn-main", "-DACORN=1", '-D_RENAMED(name)=__asm__("_" name) __attribute__((no_callee_saved_registers))', "-I", header_dirpath]
    subprocess.run([panos_pcc, *options, "-o", object_filepath, source_filepath], check=True)
    ticks_filepath = compile_ticks(panos_pcc, work_dirpath)
    ours, acorns = panos_pcc.parent.parent / "lib" / "pcc.lib", libraries(panos_pcc)
    order = [ours, *acorns] if variant == "pcc" else acorns     # not ours after Acorn's: it would be measured without a word
    subprocess.run([panos_pcc.parent.parent / "libexec" / "panlink", "-o", program_filepath, "-m", work_dirpath / f"{name}.map",
                    object_filepath, ticks_filepath, *(argument for path in order for argument in ("-l", path))], check=True)
    return program_filepath


class Machine:
    def __init__(self, name, disc_filepath):
        self.name, self.environment = name, {**os.environ, "BEEBIUM_CONSOLE_DIRPATH": str(disc_filepath.parent)}
        self.console("launch", "--preset", PRESET, "--", "--speed", "50", "--scsi-hdd", f"id=disc:image={disc_filepath}")

    def console(self, *arguments):
        return subprocess.run(["beebium-console", "--name", self.name, *arguments], env=self.environment, capture_output=True,
                              text=True).stdout.replace("\r", "")

    def run(self, line, timeout=300):       # without a prompt in that time, all that came
        return self.console("run", line, "--prompt", "->", "--timeout", str(timeout))


def measure(panos_pcc, variant, name, output_dirpath):
    """One program on a machine of its own: ((variant, name), its times, its sizes)"""
    work_dirpath = output_dirpath / variant / name
    shutil.rmtree(work_dirpath, ignore_errors=True)
    work_dirpath.mkdir(parents=True)
    disc_filepath = work_dirpath / "disc.dat"
    for suffix in ("dat", "dsc"):
        shutil.copy(ROOT_DIRPATH / "build" / "blank" / f"panos.{suffix}", work_dirpath / f"disc.{suffix}")
    if variant == "acorn":
        source = (BENCH_DIRPATH / "programs" / f"{name}.c").read_text().replace('"bench.h"', '"bench-h"')
        files = {("_aof", "ticks"): compile_ticks(panos_pcc, work_dirpath).read_bytes(),
                 ("_h", "bench"): (BENCH_DIRPATH / "bench.h").read_bytes(), ("_c", name): source.encode("latin-1")}
    else:
        files = {("_rif", name): build(panos_pcc, name, variant, work_dirpath).read_bytes()}
    with ADFS.from_file(disc_filepath) as disc:
        (disc.root / "b").mkdir()
        for (kind, leaf), data in files.items():
            (disc.root / "b" / kind).mkdir()
            (disc.root / "b" / kind / leaf).write_bytes(data)
    machine, log = Machine(f"bench-{variant}-{name}", disc_filepath), ""
    try:
        machine.run("*Panos")
        machine.run("set dir adfs::0.$.b")
        if variant == "acorn":
            log += machine.run(f"cc {name}") + machine.run(f"link {name},ticks panos,c,pas")
        log += machine.run(name)
    finally:
        machine.console("stop")
        (work_dirpath / "log.txt").write_text(log)
    times = {f"{name}/{case}": [int(ticks), int(count), int(check)]
             for case, ticks, count, check in re.findall(r"^@ (\S+) (-?\d+) (\d+) (-?\d+)", log, re.M)}
    if not times or not log.endswith("-> \n"):
        print(f"{variant}: {name} didn't finish:\n{log[-600:]}", file=sys.stderr)
    size = 0
    if variant == "acorn":
        with ADFS.from_file(disc_filepath, read_only=True) as disc:
            path = disc.root / "b" / "_rif" / name
            size = len(path.read_bytes()) if path.exists() else 0
            (work_dirpath / f"{name}.aof").write_bytes((disc.root / "b" / "_aof" / name).read_bytes())
    else:
        size = (work_dirpath / f"{name}.rif").stat().st_size
    return (variant, name), times, [size, code_size(panos_pcc, name, work_dirpath)]


def code_size(panos_pcc, name, work_dirpath):
    """The bytes of the program's own code and constants, from the map of a link by panlink, for Acorn's compiler too"""
    map_filepath = work_dirpath / f"{name}.map"
    if not map_filepath.exists():
        options = [argument for path in libraries(panos_pcc) for argument in ("-l", path)]
        subprocess.run([panos_pcc.parent.parent / "libexec" / "panlink", "-o", work_dirpath / "size.rif", "-m", map_filepath,
                        work_dirpath / f"{name}.aof", work_dirpath / "ticks.aof", *options], check=True, stderr=subprocess.DEVNULL)
    own = map_filepath.read_text(errors="replace").split("\n\n")
    module = next(part for part in own if re.match(rf"{name}, in ", part, re.I))
    return int(re.search(r"^pure\s+\S+\s+size (\w+)", module, re.M)[1], 16)


def table(results, baseline):
    """A line for each case: microseconds for one"""
    columns = [variant for variant in VARIANTS if variant in results]
    lines = ["| | " + " | ".join((["before"] if baseline else []) + columns) + " |", "|---" * (1 + len(columns) + bool(baseline)) + "|"]
    cases = list(dict.fromkeys(case for variant in columns for case in results[variant]["times"]))

    def figure(times, case):
        if case not in times:
            return "-"
        ticks, count, check = times[case]
        return str(check) if count == 1 and ticks == 0 and "percent" in case else f"{ticks * 10000 / count:,.0f}"
    for case in cases:
        row = [figure(baseline["pcc"]["times"], case)] if baseline else []
        lines.append(f"| {case} | " + " | ".join(row + [figure(results[variant]["times"], case) for variant in columns]) + " |")
    for name in dict.fromkeys(name for variant in columns for name in results[variant]["sizes"]):
        for i, what in enumerate(("program", "its own code")):
            sizes = ([baseline["pcc"]] if baseline else []) + [results[variant] for variant in columns]
            lines.append(f"| {name}, bytes of {what} | " + " | ".join(f"{size['sizes'][name][i]:,}" if name in size["sizes"] else "-" for size in sizes) + " |")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("panos_pcc", type=Path)
    parser.add_argument("output_dirpath", type=Path)
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--only", nargs="*")
    parser.add_argument("--variant", nargs="*", choices=VARIANTS, default=VARIANTS)
    arguments = parser.parse_args()
    output_dirpath = arguments.output_dirpath.resolve()
    output_dirpath.mkdir(parents=True, exist_ok=True)

    def names(variant):
        return [name for name in PROGRAMS + (() if variant == "acorn" else LIBRARY) if not arguments.only or name in arguments.only]
    results = {}
    with ThreadPoolExecutor(8) as pool:
        for (variant, name), times, size in pool.map(lambda job: measure(arguments.panos_pcc.resolve(), *job, output_dirpath),
                                                     [(variant, name) for variant in arguments.variant for name in names(variant)]):
            result = results.setdefault(variant, {"times": {}, "sizes": {}})
            result["times"].update(times)
            result["sizes"][name] = size
    checks = {}
    for variant, result in results.items():
        for case, (_, _, check) in result["times"].items():
            if case.startswith(PROGRAMS) and checks.setdefault(case, check) != check:
                print(f"{case}: {variant} gives {check}, not {checks[case]}", file=sys.stderr)
    (output_dirpath / "results.json").write_text(json.dumps(results, indent=1) + "\n")
    text = table(results, json.loads(arguments.baseline.read_text()) if arguments.baseline else None)
    (output_dirpath / "results.md").write_text(text)
    print(text, end="")


if __name__ == "__main__":
    main()
