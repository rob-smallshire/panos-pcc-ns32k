#!/usr/bin/env python3
"""Compile test programs with the NS32000 PCC, run them on an emulated 32016, and compare with the host's C.

Usage: run-pandora.py [--jobs N] [--random COUNT] [--seed FIRST] [NAME ...]
Each program is tried with both forms of the compiler, and with and without optimisation.
"""
import argparse
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TESTS_DIRPATH = Path(__file__).resolve().parent
ROOT_DIRPATH = TESTS_DIRPATH.parent
WORK_DIRPATH = ROOT_DIRPATH / "build/tests"
VARIANTS = {
    "one": ["--build", "one"],
    "two": ["--build", "two"],
    "one-O": ["--build", "one", "--option=-xtemps", "--option=-xdeljumps", "--option=-xinline"],
    "two-O": ["--build", "two", "--option=-xtemps", "--option=-xdeljumps", "--option=-xinline"],
    "one-I": ["--build", "one", "--option=-xtemps", "--option=-xdeljumps", "--option=-xinline", "--option=-xieee"],
    "two-I": ["--build", "two", "--option=-xieee"],
    "one-K": ["--build", "one", "--option=-xtemps", "--option=-xdeljumps", "--option=-xinline", "--option=-xkeepregs"],
    "two-K": ["--build", "two", "--option=-xtemps", "--option=-xdeljumps", "--option=-xkeepregs"],
}
IEEE_ONLY = {"ieee"}        # programs that the FPU would stop


def expected(c_filepath):
    program_filepath = WORK_DIRPATH / c_filepath.stem / "host"
    program_filepath.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cc", "-w", "-O1", "-funsigned-char", "-fwrapv", "-ffp-contract=off", "-I", TESTS_DIRPATH / "pandora", c_filepath,
                    "-o", program_filepath], check=True)
    return subprocess.run([program_filepath], capture_output=True, encoding="latin-1", check=True).stdout


def pandora_run(c_filepath, variant, *options):
    command = [sys.executable, ROOT_DIRPATH / "tools/pandora-run.py", c_filepath, ROOT_DIRPATH / "lib/longlong.c", ROOT_DIRPATH / "lib/longflt.c",
               ROOT_DIRPATH / "lib/cieee.c",
               "--keep", WORK_DIRPATH / c_filepath.stem / variant, *VARIANTS[variant], *options]
    return subprocess.run([str(argument) for argument in command], capture_output=True, encoding="latin-1")


def failure(result):
    lines = (result.stdout + result.stderr).splitlines()
    return "FAILED\n    " + "\n    ".join([line for line in lines if line.strip()][:7])


def check(c_filepath, variants, wanted):
    """Return the outcome for each variant. Variants with the same assembler output are run once."""
    outcomes, ran = {}, {}
    if c_filepath.stem in IEEE_ONLY:
        variants = [variant for variant in variants if "--option=-xieee" in VARIANTS[variant]]
    for variant in variants:
        result = pandora_run(c_filepath, variant, "--no-run")
        if result.returncode != 0:
            outcomes[variant] = failure(result)
            continue
        flat = (WORK_DIRPATH / c_filepath.stem / variant / "test.flat.s").read_text()
        if flat not in ran:
            ran[flat] = (variant, compare(pandora_run(c_filepath, variant, "--no-compile"), wanted))
            outcomes[variant] = ran[flat][1]
        else:
            first, outcome = ran[flat]
            outcomes[variant] = f"{outcome} (same code as {first})"
    return outcomes


def compare(result, wanted):
    if result.returncode != 0:
        return failure(result)
    if result.stdout == wanted:
        return "ok"
    for number, (got, want) in enumerate(zip(result.stdout.splitlines() + [""] * 999, wanted.splitlines()), 1):
        if got != want:
            return f"WRONG at line {number}: got {got!r}, expected {want!r}"
    return "WRONG: too much output"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--random", type=int, default=0)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--variant", action="append", choices=VARIANTS)
    arguments = parser.parse_args()
    WORK_DIRPATH.mkdir(parents=True, exist_ok=True)
    if arguments.names:
        c_filepaths = [TESTS_DIRPATH / "pandora" / f"{name}.c" for name in arguments.names]
    else:
        c_filepaths = [] if arguments.random else sorted((TESTS_DIRPATH / "pandora").glob("*.c"))
    for seed in range(arguments.seed, arguments.seed + arguments.random):
        c_filepath = WORK_DIRPATH / f"random{seed}.c"
        with c_filepath.open("w") as c_file:
            subprocess.run([sys.executable, TESTS_DIRPATH / "random-c.py", str(seed), *(["ll"], ["fp"], [])[seed % 3]],
                           stdout=c_file, check=True)
        c_filepaths.append(c_filepath)
    failures = cases = 0
    with ThreadPoolExecutor(arguments.jobs) as pool:
        wanted = dict(zip(c_filepaths, pool.map(expected, c_filepaths)))
        variants = arguments.variant or list(VARIANTS)
        for c_filepath, outcomes in zip(c_filepaths, pool.map(lambda path: check(path, variants, wanted[path]), c_filepaths)):
            for variant, outcome in outcomes.items():
                cases += 1
                failures += not outcome.startswith("ok")
                print(f"{c_filepath.stem:12} {variant:6} {outcome}", flush=True)
    print(f"{cases} cases, {failures} failed")
    sys.exit(failures != 0)


main()
