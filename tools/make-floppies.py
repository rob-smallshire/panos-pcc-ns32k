"""Make the two DFS floppies that install PCC on Panos, from build/self:

    uv run --locked python tools/make-floppies.py OUTPUT_DIRPATH

They are panos-pcc-VERSION-disc1.dsd and -disc2.dsd, of 80 tracks and two sides, with the tracks of the two alternating.
Run tools/build-self.sh first. PCC_DIRPATH and PANASM_DIRPATH are as for that.

Panos keeps a file NAME-TYPE on a DFS floppy as NAME, of up to seven characters, in the directory whose letter is the
type's: pcpp-rif is r.pcpp. A side has 31 files and 798 sectors. pcc0 is too big for one, so install-cmd joins its two
parts, as Panos's copy appends each file after the first.
"""
import os
import re
import sys
import tomllib
from pathlib import Path

from oaknut.dfs import ACORN_DFS_80T_DOUBLE_SIDED_INTERLEAVED, DFS

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
PCC_DIRPATH = Path(os.environ.get("PCC_DIRPATH", ROOT_DIRPATH / "../pcc"))
PANASM_DIRPATH = Path(os.environ.get("PANASM_DIRPATH", ROOT_DIRPATH / "../panasm"))
SELF_DIRPATH = ROOT_DIRPATH / "build/self"
FLOPPY_DIRPATH = ROOT_DIRPATH / "floppy"
VERSION = tomllib.loads((ROOT_DIRPATH / "pyproject.toml").read_text())["project"]["version"]
LETTERS = {"c": "c", "h": "h", "aof": "o", "rif": "r", "cmd": "e", "dat": "d", "txt": "t"}
SECTOR = 256
SIDE_SECTORS = 80 * 10 - 2
SIDE_FILES = 31
# Names too long for DFS, which the installers put right
SHORT_NAMES = {"longlong": "longlng", "inttypes": "inttyps"}


def copyrights():
    """The copyright notices of the sources that the compiler is built from."""
    found = set()
    for dirname in ("cc/ccom", "cc/cpp", "mip", "common", "arch/ns32k", "os/panos"):
        for filepath in (PCC_DIRPATH / dirname).iterdir():
            if filepath.suffix in (".c", ".h", ".y", ".l") and filepath.name != "strtodg.c":     # not compiled
                lines = [line.strip(" \t*/") for line in filepath.read_text("utf-8", "replace").splitlines()]
                for line, following in zip(lines, lines[1:] + [""]):
                    if re.match(r"copyright *(\(c\)|\d)", line, re.IGNORECASE):
                        found.add(f"{line} {following}" if re.search(r"\d$", line) else line)
    return "\n".join(sorted(found))


def pcc_licenses():
    """The parts of the fork's LICENSE.md that apply to the compiler, and not to its configure scripts."""
    parts = re.split(r"^## ", (PCC_DIRPATH / "LICENSE.md").read_text(), flags=re.MULTILINE)
    wanted = [part for name in ("Caldera", "BSD-3", "BSD-2", "ISC") for part in parts if part.startswith(name)]
    if len(wanted) != 4:
        sys.exit("LICENSE.md of PCC does not have the four parts expected")
    return "\n".join(re.sub(r"^```.*\n", "", part, flags=re.MULTILINE).strip() + "\n" for part in wanted)


def text(filename, **values):
    result = (FLOPPY_DIRPATH / filename).read_text()
    for name, value in {"VERSION": VERSION, **values}.items():
        result = result.replace(f"@{name}@", value)
    return result.encode("ascii")


def sectors(data):
    return -(-len(data) // SECTOR)


def discs():
    """The files of each side of each disc, by their names on Panos."""
    program = lambda name: (SELF_DIRPATH / f"{name}.rif").read_bytes()
    license_text = text("license.txt", COPYRIGHTS=copyrights(), PCC=pcc_licenses(),
                        LIBRARY=(ROOT_DIRPATH / "LICENSE").read_text(), PANASM=(PANASM_DIRPATH / "LICENSE").read_text())
    library = re.search(r'^library="(.*)"', (ROOT_DIRPATH / "tools/build-self.sh").read_text(), re.MULTILINE)[1].split()
    objects = {f"{SHORT_NAMES.get(name, name)}-aof": (SELF_DIRPATH / f"{name}.aof").read_bytes() for name in library}
    include_dirpath = ROOT_DIRPATH / "lib/include"
    headers = {f"{SHORT_NAMES.get(path.stem, path.stem)}-h": path.read_bytes() for path in include_dirpath.glob("*.h")}
    system_headers = {f"{path.stem}-h": path.read_bytes() for path in (include_dirpath / "sys").glob("*.h")}

    disc1 = [{"install-cmd": text("install1.cmd"), "readme-txt": text("readme.txt"), "license-txt": license_text,
              "hello-c": text("hello.c"), "pcc-cmd": (ROOT_DIRPATH / "lib/panos/pcc.cmd").read_bytes(),
              "pcpp-rif": program("pcpp"), **objects},
             {"pcc1-rif": program("pcc1"), "longlng-aof": objects["longlng-aof"]}]
    del disc1[0]["longlng-aof"]
    disc2 = [{"install-cmd": text("install2.cmd"), **headers},
             {"panasm-rif": program("panasm"), "inttyps-h": headers["inttyps-h"], **system_headers}]
    del disc2[0]["inttyps-h"]
    pcc0 = program("pcc0")
    room = (SIDE_SECTORS - sum(map(sectors, disc2[0].values()))) * SECTOR
    disc2[0]["pcc0a-dat"], disc2[1]["pcc0b-dat"] = pcc0[:room], pcc0[room:]
    return [disc1, disc2]


def write(filepath, title, sides):
    for files in sides:
        needed = sum(map(sectors, files.values()))
        if needed > SIDE_SECTORS or len(files) > SIDE_FILES or not all(files.values()):
            sys.exit(f"{filepath.name}: {len(files)} files, {needed} sectors, on a side of {SIDE_FILES} and {SIDE_SECTORS}")
    filepath.unlink(missing_ok=True)
    with DFS.create_file(filepath, ACORN_DFS_80T_DOUBLE_SIDED_INTERLEAVED, title=title):
        pass
    for side, files in enumerate(sides):
        with DFS.from_file(filepath, ACORN_DFS_80T_DOUBLE_SIDED_INTERLEAVED, side=side) as disc:
            disc.title = title
            for name, data in files.items():
                stem, kind = name.rsplit("-", 1)
                disc.path(f"{LETTERS[kind]}.{stem}").write_bytes(data)
            print(f"{filepath.name} side {side * 2}: {len(files):2} files, {disc.free_sectors:3} of {SIDE_SECTORS} sectors free")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    output_dirpath = Path(sys.argv[1])
    output_dirpath.mkdir(parents=True, exist_ok=True)
    for old_filepath in output_dirpath.glob("panos-pcc-*-disc[12].dsd"):
        old_filepath.unlink()
    for number, sides in enumerate(discs(), 1):
        write(output_dirpath / f"panos-pcc-{VERSION}-disc{number}.dsd", f"PCC {VERSION} {number}"[:12], sides)
