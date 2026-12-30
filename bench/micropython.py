"""Measure MicroPython, a large program, by one or more versions of the compiler and its library.

    uv run --locked python bench/micropython.py MICROPYTHON_DIRPATH OUTPUT_DIRPATH NAME=PANOS_PCC ...

MICROPYTHON_DIRPATH is a clone of https://github.com/rob-smallshire/panos-micropython, of which each compiler gets a copy, so that nothing
changes there. NAME is for the table, and PANOS_PCC the compiler's bin/panos-pcc, with Acorn's libraries in lib/acorn or PANOS_LIBRARIES_DIRPATH.

It runs scripts of MicroPython's tests/perf_bench on an emulated 32016 of 6 MHz, and gives the seconds from the emulator's count of cycles,
without those that an empty script takes. OUTPUT_DIRPATH/micropython.md has the table, with the sizes of the program and of its objects.
A build that is there is used again: delete OUTPUT_DIRPATH/NAME if the compiler has changed.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from beebium.console.session import Console
from oaknut.adfs import ADFS

ROOT_DIRPATH = Path(__file__).resolve().parent.parent
PRESET = "model-b-plus-32016-copro"
VARIANT = "float"
# with the arguments for bm_setup, which take from some seconds to a minute
SCRIPTS = {
    "empty": None,
    "misc_pystone": "(60,)",
    "bm_chaos": "(0.25, 40, 20, 20, 25, 1234)",
    "bm_nqueens": "(1, 5)",
    "bm_fannkuch": "(5,)",
    "bm_pidigits": "(1, 30)",
    "bm_wordcount": "(2,)",
    "core_str": "(1,)",
    "misc_raytrace": "(3, 3, 1)",
}
GROUPS = 3


def build(micropython_dirpath, name, panos_pcc, output_dirpath):
    work_dirpath = output_dirpath / name
    program_filepath, objects_filepath = work_dirpath / "micropy.rif", work_dirpath / "objects.lib"
    if program_filepath.exists():
        return
    shutil.rmtree(work_dirpath, ignore_errors=True)
    tree_dirpath = work_dirpath / "tree"
    shutil.copytree(micropython_dirpath, tree_dirpath, ignore=shutil.ignore_patterns("build", "build-*", ".venv", "dist", ".git"))
    mpy_cross_dirpath = Path("micropython/mpy-cross/build")
    if (micropython_dirpath / mpy_cross_dirpath).exists():
        shutil.copytree(micropython_dirpath / mpy_cross_dirpath, tree_dirpath / mpy_cross_dirpath)
    port_dirpath = tree_dirpath / "ports" / "panos"
    with (work_dirpath / "make.log").open("w") as log:
        if subprocess.run(["make", "-j4", f"VARIANT={VARIANT}"], cwd=port_dirpath, env={**os.environ, "PANOS_PCC": str(panos_pcc)},
                          stdout=log, stderr=log).returncode:
            sys.exit(f"{name}: the build failed, see {work_dirpath}/make.log")
    objects = [port_dirpath / line for line in (port_dirpath / f"build-panos-{VARIANT}" / "objects.txt").read_text().split()]
    main_filepath = next(path for path in objects if path.name == "main.o")
    shutil.copy(main_filepath, work_dirpath / "main.aof")
    objects_filepath.write_bytes(b"".join(path.read_bytes() for path in objects if path != main_filepath))
    subprocess.run([panos_pcc, "--link", "-o", "micropy.rif", "--map", "micropy.map", "main.aof", "-l", "objects.lib"], cwd=work_dirpath, check=True)
    shutil.rmtree(tree_dirpath)


def measure(micropython_dirpath, name, group, scripts, output_dirpath):
    """The scripts on one machine: {script: (seconds, what it printed)}"""
    work_dirpath = output_dirpath / name / f"group{group}"
    shutil.rmtree(work_dirpath, ignore_errors=True)
    work_dirpath.mkdir()
    for suffix in ("dat", "dsc"):
        shutil.copy(ROOT_DIRPATH / "build" / "blank" / f"panos.{suffix}", work_dirpath / f"disc.{suffix}")
    with ADFS.from_file(work_dirpath / "disc.dat") as disc:
        for path in ("b", "b/_rif", "b/_py"):
            (disc.root / path).mkdir()
        (disc.root / "b" / "_rif" / "micropy").write_bytes((output_dirpath / name / "micropy.rif").read_bytes())
        for number, script in enumerate(scripts):
            text = ""
            if SCRIPTS[script]:
                text = (micropython_dirpath / "micropython/tests/perf_bench" / f"{script}.py").read_text()
                text += f"\nrun, result = bm_setup({SCRIPTS[script]})\nrun()\nprint(result())\n"
            (disc.root / "b" / "_py" / f"s{number}").write_bytes(text.encode())
    os.environ["BEEBIUM_CONSOLE_DIRPATH"] = str(output_dirpath)
    console = Console.launch(f"mp-{name}-{group}", preset=PRESET,
                             server_args=["--speed", "50", "--scsi-hdd", f"id=disc:image={work_dirpath / 'disc.dat'}"])
    times = {}
    try:
        console.run("*Panos", prompt="->", timeout=120)
        console.run("set dir adfs::0.$.b", prompt="->")
        for number, script in enumerate(scripts):
            start = console._bbc.debugger.cycle_count
            result = console.run(f"micropy s{number}-py", prompt="->", timeout=300)
            seconds = (console._bbc.debugger.cycle_count - start) / 2_000_000
            text = result.data.decode("latin-1").replace("\r", "").partition("\n")[2]
            if not result.at_prompt or "Traceback" in text:
                print(f"{name}: {script} failed:\n{text[-500:]}", file=sys.stderr)
            else:
                times[script] = seconds, text.replace("->", "").strip()
    finally:
        console.stop()
    return times


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("micropython", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("compilers", nargs="+", metavar="NAME=PANOS_PCC")
    arguments = parser.parse_args()
    output_dirpath, micropython_dirpath = arguments.output.resolve(), arguments.micropython.resolve()
    output_dirpath.mkdir(parents=True, exist_ok=True)
    compilers = {name: Path(path).resolve() for name, path in (item.split("=", 1) for item in arguments.compilers)}
    for name, panos_pcc in compilers.items():
        build(micropython_dirpath, name, panos_pcc, output_dirpath)
    scripts = [script for script in SCRIPTS if SCRIPTS[script]]
    jobs = [(name, group, ["empty", *scripts[group::GROUPS]]) for name in compilers for group in range(GROUPS)]
    with ThreadPoolExecutor(6) as pool:
        measured = list(pool.map(lambda job: measure(micropython_dirpath, *job, output_dirpath), jobs))
    results = {name: {} for name in compilers}
    for (name, _, _), times in zip(jobs, measured):
        for script, (seconds, text) in times.items():
            if script != "empty":
                results[name][script] = [seconds - times["empty"][0], text]
    lines = ["| | " + " | ".join(compilers) + " |", "|---" * (1 + len(compilers)) + "|"]
    for script in scripts:
        lines.append(f"| {script}, seconds | " + " | ".join(f"{results[name][script][0]:.2f}" if script in results[name] else "-" for name in compilers) + " |")
        if len({results[name][script][1] for name in compilers if script in results[name]}) > 1:
            print(f"{script}: the results differ", file=sys.stderr)
    for what, filename in (("program", "micropy.rif"), ("objects", "objects.lib")):
        lines.append(f"| {what}, bytes | " + " | ".join(f"{(output_dirpath / name / filename).stat().st_size:,}" for name in compilers) + " |")
    (output_dirpath / "micropython.json").write_text(json.dumps(results, indent=1))
    (output_dirpath / "micropython.md").write_text("\n".join(lines) + "\n")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
