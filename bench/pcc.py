"""Measure PCC compiling itself on Panos, by one or more versions of the compiler and its library.

    uv run --locked python bench/pcc.py OUTPUT_DIRPATH NAME=PANOS_PCC ...

NAME is for the table, and PANOS_PCC the cross-compiler's bin/panos-pcc, with Acorn's libraries in lib/acorn or PANOS_LIBRARIES_DIRPATH. Each
one builds the same sources: those of PCC in ../pcc (or PCC_DIRPATH), and of the assembler in ../panasm (or PANASM_DIRPATH). Then each
result compiles some of these sources on an emulated 32016 of 6 MHz. The seconds are from the emulator's count of cycles, and include loading
the programs. All the results must be the same. Run tools/build-pcc.sh first, for the generated sources.

A build that is there is used again: delete OUTPUT_DIRPATH/NAME if the compiler or the sources have changed.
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

from beebium.console.session import Console
from oaknut.adfs import ADFS

ROOT_DIRPATH = Path(__file__).resolve().parent.parent
PCC_DIRPATH = Path(os.environ.get("PCC_DIRPATH", ROOT_DIRPATH.parent / "pcc")).resolve()
PANASM_DIRPATH = Path(os.environ.get("PANASM_DIRPATH", ROOT_DIRPATH.parent / "panasm")).resolve()
GENERATED_DIRPATH = ROOT_DIRPATH / "build" / "two" / "obj" / "cc"
PRESET = "model-b-plus-32016-copro"
FLAGS = ["-xuchar", "-xtemps", "-xdeljumps", "-xinline", "-xkeepregs"]
TARGET = ["-D__PCC__=1", "-D__ns32k__=1", "-D__panos__=1"]
# what is compiled on Panos, on a machine for each
SOURCES = {"order": "arch/ns32k/order.c", "tempfile": "cc/cpp/tempfile.c", "match": "mip/match.c"}
PASSES = ("pcpp", "pcc0", "pcc1", "panasm")


def modules():
    """The modules of each program, as tools/build-self.sh has them"""
    text = (ROOT_DIRPATH / "tools" / "build-self.sh").read_text()
    return {program: re.search(rf'^{program}="(.*)"', text, re.M)[1].split() for program in PASSES}


def source_of(module, own_dirpath):
    """The source of a module of PCC, and its definitions: see tools/try-pcc-sources.sh"""
    if module in ("cpp", "bltin", "cpc", "token", "tempfile"):
        definitions = []
    elif module.endswith("2") or module in ("match", "order", "reader", "regs", "table"):
        definitions = ["-DTWOPASS", "-DPASS2"]
    else:
        definitions = ["-DTWOPASS", "-DPASS1"]
    name = {"main2": "main", "common2": "common"}.get(module, module) + ".c"
    for dirpath in (own_dirpath, GENERATED_DIRPATH / "ccom", GENERATED_DIRPATH / "cpp", *(PCC_DIRPATH / part for part in ("arch/ns32k", "mip", "common"))):
        if (dirpath / name).exists():
            return dirpath / name, definitions
    return PCC_DIRPATH / ("cc/cpp" if not definitions else "cc/ccom") / name, definitions


def includes(own_dirpath):
    dirpaths = [ROOT_DIRPATH / "lib" / "panos", own_dirpath, GENERATED_DIRPATH / "ccom"]
    dirpaths += [PCC_DIRPATH / part for part in ("cc/ccom", "cc/cpp", "mip", "arch/ns32k", "os/panos", "common")]
    return [f"-I{dirpath}" for dirpath in dirpaths]


def build(name, panos_pcc, output_dirpath):
    work_dirpath = output_dirpath / name
    if (work_dirpath / "panasm.rif").exists():
        return
    shutil.rmtree(work_dirpath, ignore_errors=True)
    own_dirpath = work_dirpath / "gen"
    own_dirpath.mkdir(parents=True)
    subprocess.run([GENERATED_DIRPATH / "ccom" / "mkext", "-32"], cwd=own_dirpath, check=True)
    root_dirpath = panos_pcc.parent.parent
    programs = modules()

    def compile_module(module):
        stem = work_dirpath / module
        if module == "pccmain":
            source_filepath, options = ROOT_DIRPATH / "lib" / "panos" / "pccmain.c", ["-Dmain=ansi_main"]
        elif module in programs["panasm"]:
            source_filepath, options = PANASM_DIRPATH / "core" / f"{module}.c", ["-Dmain=pcc_main", f"-i{ROOT_DIRPATH}/lib/panos/pccnames.h"]
        else:
            source_filepath, options = source_of(module, own_dirpath)
            options = ["-Dmain=pcc_main", f"-i{ROOT_DIRPATH}/lib/panos/pccnames.h", "-Dos_panos", "-Dmach_ns32k", "-DGCC_COMPAT", *options, *includes(own_dirpath)]
        for command in (["cpp", *TARGET, *options, "-S", root_dirpath / "include", source_filepath, f"{stem}.i"],
                        ["ccom", *FLAGS, f"{stem}.i", f"{stem}.s"], ["panasm", "-aof", "-o", f"{stem}.aof", f"{stem}.s"]):
            result = subprocess.run([root_dirpath / "libexec" / command[0], *command[1:]], capture_output=True, text=True)
            if result.returncode:
                sys.exit(f"{name}: {module} failed in {command[0]}:\n{result.stderr[-1000:]}{result.stdout[-1000:]}")

    with ThreadPoolExecutor(4) as pool:
        list(pool.map(compile_module, sorted({module for parts in programs.values() for module in parts})))
    for program, parts in programs.items():
        subprocess.run([panos_pcc, "--link", "-o", f"{program}.rif", *(f"{module}.aof" for module in parts)], cwd=work_dirpath, check=True)


def prepare(output_dirpath):
    """The sources to compile, with their headers in them"""
    own_dirpath = output_dirpath / "gen"
    own_dirpath.mkdir(exist_ok=True)
    subprocess.run([GENERATED_DIRPATH / "ccom" / "mkext", "-32"], cwd=own_dirpath, check=True)
    for source, path in SOURCES.items():
        subprocess.run([ROOT_DIRPATH / "build/one/ns32k-acorn-panos-cpp", "-P", *TARGET, "-Dmain=pcc_main", f"-i{ROOT_DIRPATH}/lib/panos/pccnames.h", "-Dos_panos",
                        "-Dmach_ns32k", "-DGCC_COMPAT", *source_of(source, own_dirpath)[1], *includes(own_dirpath), f"-I{ROOT_DIRPATH}/lib/include",
                        PCC_DIRPATH / path, output_dirpath / f"{source}.c"], check=True)


def measure(name, source, output_dirpath):
    """Compile a source on a machine of its own: ({pass: seconds}, the object)"""
    work_dirpath = output_dirpath / name / f"run-{source}"
    shutil.rmtree(work_dirpath, ignore_errors=True)
    work_dirpath.mkdir()
    for suffix in ("dat", "dsc"):
        shutil.copy(ROOT_DIRPATH / "build" / "blank" / f"panos.{suffix}", work_dirpath / f"disc.{suffix}")
    with ADFS.from_file(work_dirpath / "disc.dat") as disc:
        (disc.root / "b").mkdir()
        for dirname in ("_rif", "_c", "_i", "_m", "_s", "_aof"):
            (disc.root / "b" / dirname).mkdir()
        for program in PASSES:
            (disc.root / "b" / "_rif" / program).write_bytes((output_dirpath / name / f"{program}.rif").read_bytes())
        (disc.root / "b" / "_c" / "x").write_bytes((output_dirpath / f"{source}.c").read_bytes())
    os.environ["BEEBIUM_CONSOLE_DIRPATH"] = str(output_dirpath)
    console = Console.launch(f"pcc-{name}-{source}", preset=PRESET,
                             server_args=["--speed", "50", "--scsi-hdd", f"id=disc:image={work_dirpath / 'disc.dat'}"])
    flags, times = " ".join(FLAGS), {}
    try:
        console.run("*Panos", prompt="->", timeout=120)
        console.run("set dir adfs::0.$.b", prompt="->")
        for program, arguments in zip(PASSES, ("x-c x-i", f"{flags} x-i x-m", f"{flags} x-m x-s", "-aof -o x-aof x-s")):
            start = console._bbc.debugger.cycle_count
            result = console.run(f'{program} "{arguments}"', prompt="->", timeout=600)
            times[program] = (console._bbc.debugger.cycle_count - start) / 2_000_000
            text = result.data.decode("latin-1").replace("\r", "").partition("\n")[2].replace("->", "").strip()
            if not result.at_prompt or "error" in text:
                print(f"{name}: {program} of {source}: {text[-500:]}", file=sys.stderr)
    finally:
        console.stop()
    with ADFS.from_file(work_dirpath / "disc.dat") as disc:
        return times, (disc.root / "b" / "_aof" / "x").read_bytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("output", type=Path)
    parser.add_argument("compilers", nargs="+", metavar="NAME=PANOS_PCC")
    arguments = parser.parse_args()
    output_dirpath = arguments.output.resolve()
    output_dirpath.mkdir(parents=True, exist_ok=True)
    compilers = {name: Path(path).resolve() for name, path in (item.split("=", 1) for item in arguments.compilers)}
    for name, panos_pcc in compilers.items():
        build(name, panos_pcc, output_dirpath)
    prepare(output_dirpath)
    jobs = [(name, source) for name in compilers for source in SOURCES]
    with ThreadPoolExecutor(6) as pool:
        measured = dict(zip(jobs, pool.map(lambda job: measure(*job, output_dirpath), jobs)))
    lines = ["| | " + " | ".join(compilers) + " |", "|---" * (1 + len(compilers)) + "|"]
    for source, path in SOURCES.items():
        for program in PASSES:
            lines.append(f"| `{Path(path).name}`, `{program}`, seconds | " + " | ".join(f"{measured[name, source][0][program]:.1f}" for name in compilers) + " |")
        if len({measured[name, source][1] for name in compilers}) > 1:
            print(f"{source}: the objects differ", file=sys.stderr)
    lines.append("| all of it, seconds | " + " | ".join(f"{sum(sum(measured[name, source][0].values()) for source in SOURCES):.1f}" for name in compilers) + " |")
    for program in PASSES:
        lines.append(f"| `{program}`, bytes | " + " | ".join(f"{(output_dirpath / name / f'{program}.rif').stat().st_size:,}" for name in compilers) + " |")
    (output_dirpath / "pcc.json").write_text(json.dumps({f"{name} {source}": times for (name, source), (times, _) in measured.items()}, indent=1))
    (output_dirpath / "pcc.md").write_text("\n".join(lines) + "\n")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
