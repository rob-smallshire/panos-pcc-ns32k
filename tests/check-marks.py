#!/usr/bin/env python3
"""Check that the headers mark just those functions with _ACORN that PCC's library doesn't define.

They come from Acorn's library, and may change every register. A program compiled with -xkeepregs goes wrong if it isn't
told. Run tools/build-pcc.sh first.
"""

import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parent.parent
INCLUDE_DIRPATH = ROOT_DIRPATH / "lib/include"
TOOL = str(ROOT_DIRPATH / "build/one/ns32k-acorn-panos-")
DECLARATION = re.compile(
    r"""\b(\w+)\s*\((?:[^()]|\([^()]*\))*\)      # a name and its parameters
        \s*(?:_RENAMED\("(\w+)"\)|__asm__\("_(\w+)"\))?
        \s*(_ACORN)?\s*(?=[,;])""", re.VERBOSE)


def exports(c_filepath, work_dirpath):
    i_filepath, s_filepath = (work_dirpath / f"{c_filepath.stem}{suffix}" for suffix in (".i", ".s"))
    subprocess.run([TOOL + "cpp", "-D__PCC__=1", "-D__ns32k__=1", "-D__panos__=1", "-Dmain=ansi_main", "-S", INCLUDE_DIRPATH,
                    c_filepath, i_filepath], check=True)
    subprocess.run([TOOL + "ccom", "-xuchar", i_filepath, s_filepath], check=True, stderr=subprocess.DEVNULL)
    return re.findall(r"^\t\.exportp? \S+ = '(\S+)'", s_filepath.read_text(), re.MULTILINE)


def main():
    with tempfile.TemporaryDirectory() as work_dirname, ThreadPoolExecutor(4) as pool:
        c_filepaths = sorted((ROOT_DIRPATH / "lib").glob("*.c"))
        defined = {name for names in pool.map(lambda path: exports(path, Path(work_dirname)), c_filepaths) for name in names}
    marked, wrong = 0, []
    for h_filepath in sorted(INCLUDE_DIRPATH.rglob("*.h")):
        if h_filepath.name == "panos.h":
            continue        # those are all stdcall, which says the same
        text = re.sub(r"/\*.*?\*/", "", h_filepath.read_text(), flags=re.DOTALL).replace("\\\n", " ")
        text = "\n".join(line for line in text.splitlines() if not re.match(r"\s*(#|typedef)", line))
        for name, renamed, label, mark in DECLARATION.findall(text):
            link_name = f"ansi_{renamed}" if renamed else label or name
            marked += bool(mark)
            if (link_name in defined) == bool(mark):
                wrong.append(f"{h_filepath.name}: {name} is {'marked but in' if mark else 'not marked and not in'} PCC's library")
    print("\n".join(wrong + [f"{marked} functions marked, {len(wrong)} wrong"]))
    sys.exit(bool(wrong) or not marked)


main()
