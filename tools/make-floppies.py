"""Make the floppies that install PCC on Panos, from build/self: two for DFS, or one for ADFS; and a zip for a file server.

    uv run --locked python tools/make-floppies.py OUTPUT_DIRPATH

They are panos-pcc-VERSION-disc1.dsd and -disc2.dsd, of 80 tracks and two sides, with the tracks of the two alternating,
and panos-pcc-VERSION.adl, of ADFS's format L, 640 KB, for a 32016 fast enough for an ADFS with a floppy driver.
panos-pcc-VERSION.zip has the files as they are when installed, with their RISC OS types, to unpack on an Econet file server.
Run tools/build-self.sh first. PCC_DIRPATH and PANASM_DIRPATH are as for that.

Panos keeps a file NAME-TYPE on a DFS floppy as NAME, of up to seven characters, in the directory whose letter is the
type's: pcpp-rif is r.pcpp. A side has 31 files and 798 sectors. pcc0 is too big for one, so install-cmd joins its two
parts, as Panos's copy appends each file after the first. On ADFS, NAME-TYPE is NAME in the directory _TYPE.
"""
import datetime
import os
import re
import sys
import tomllib
from pathlib import Path

from oaknut.adfs import ADFS, ADFS_L
from oaknut.dfs import ACORN_DFS_80T_DOUBLE_SIDED_INTERLEAVED, DFS
from oaknut.disc.mount import resolve_mount
from oaknut.file import AcornMeta
from oaknut.filesystem import create_filesystem, creating_filesystem
from oaknut.filesystem.host import import_host_file

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
PCC_DIRPATH = Path(os.environ.get("PCC_DIRPATH", ROOT_DIRPATH / "../pcc"))
PANASM_DIRPATH = Path(os.environ.get("PANASM_DIRPATH", ROOT_DIRPATH / "../panasm"))
SELF_DIRPATH = ROOT_DIRPATH / "build/self"
FLOPPY_DIRPATH = ROOT_DIRPATH / "floppy"
VERSION = tomllib.loads((ROOT_DIRPATH / "pyproject.toml").read_text())["project"]["version"]
LETTERS = {"c": "c", "h": "h", "aof": "o", "rif": "r", "cmd": "e", "dat": "d", "txt": "t"}
SECTOR = 256
# In the zip, as Panos makes files on a server: of type Text, read and write for the owner, and read for others. The date
# is of 1986, as Panos 1.40 shows none after 1999.
ZIP_FILETYPE = 0xFFF
ZIP_ACCESS = 0x13
ZIP_DATESTAMP = datetime.datetime(1986, 12, 20, 12, 0)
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


DFS_INSTALL = """put disc 1 in drive 0 and type

   dfs::0.install

When that is done, put in disc 2 and type the same again. For drive 1:

   dfs::1.install -this dfs::1 -other dfs::3
"""
ADFS_INSTALL = """put the disc in drive 0, which is 4 to ADFS, and type

   adfs::4.$.install

or for drive 1:

   adfs::5.$.install -from adfs::5.$
"""
ZIP_INSTALL = """unpack the zip on the file server, with an archiver that
keeps the files' types, such as SparkFS, so that its PanosLib joins the
PanosLib that is there. The directory pcc has this file and an example.
"""


def documents(install):
    license_text = text("license.txt", COPYRIGHTS=copyrights(), PCC=pcc_licenses(),
                        LIBRARY=(ROOT_DIRPATH / "LICENSE").read_text(), PANASM=(PANASM_DIRPATH / "LICENSE").read_text())
    return {"readme-txt": text("readme.txt", INSTALL=install), "license-txt": license_text, "hello-c": text("hello.c"),
            "pcc-cmd": (ROOT_DIRPATH / "lib/panos/pcc.cmd").read_bytes()}


def program(name):
    return (SELF_DIRPATH / f"{name}.rif").read_bytes()


def library():
    """The modules of the library, as tools/build-self.sh lists them, and the headers, by their paths."""
    names = re.search(r'^library="(.*)"', (ROOT_DIRPATH / "tools/build-self.sh").read_text(), re.MULTILINE)[1].split()
    include_dirpath = ROOT_DIRPATH / "lib/include"
    return ({name: (SELF_DIRPATH / f"{name}.aof").read_bytes() for name in names},
            {path.relative_to(include_dirpath).with_suffix("").as_posix(): path.read_bytes()
             for path in sorted(include_dirpath.rglob("*.h"))})


def sectors(data):
    return -(-len(data) // SECTOR)


def discs():
    """The files of each side of each disc, by their names on Panos."""
    all_objects, all_headers = library()
    objects = {f"{SHORT_NAMES.get(name, name)}-aof": data for name, data in all_objects.items()}
    headers = {f"{SHORT_NAMES.get(name, name)}-h": data for name, data in all_headers.items() if "/" not in name}
    system_headers = {f"{name[4:]}-h": data for name, data in all_headers.items() if name.startswith("sys/")}

    disc1 = [{"install-cmd": text("install1.cmd"), **documents(DFS_INSTALL),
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


def panos_library():
    """What goes into PanosLib, but for pcc-cmd, by its path there."""
    objects, headers = library()
    return {**{f"{name}-rif": program(name) for name in ("pcpp", "pcc0", "pcc1", "panasm")},
            **{f"pcc/{name}-aof": data for name, data in objects.items()},
            **{f"pcc/{name}-h": data for name, data in headers.items()}}


def typed_path(name):
    """Where Panos keeps DIRECTORY/NAME-TYPE on ADFS and file servers: the directories, then the leaf."""
    *dirnames, leaf = name.split("/")
    stem, kind = leaf.rsplit("-", 1)
    return [*dirnames, f"_{kind}"], stem


def write_zip(filepath):
    """The zip: PanosLib with PCC's files alone, and the directory pcc with the documents and example."""
    files = {f"pcc/{name}": data for name, data in documents(ZIP_INSTALL).items()}
    files["PanosLib/pcc-cmd"] = files.pop("pcc/pcc-cmd")
    files.update({f"PanosLib/{name}": data for name, data in panos_library().items()})
    filepath.unlink(missing_ok=True)
    filesystem = create_filesystem(creating_filesystem(".zip"))
    filesystem.create(filepath, filesystem.default_geometry(".zip"), title="")
    with resolve_mount(f"{filepath}:", writable=True) as resolved:
        mount = resolved.mount
        made = set()
        for name, data in files.items():
            dirnames, stem = typed_path(name)
            directory = mount.default_directory()
            for depth, dirname in enumerate(dirnames, 1):
                directory = mount.join(directory, dirname)
                if tuple(dirnames[:depth]) not in made:
                    mount.make_directory(directory, datestamp=ZIP_DATESTAMP)
                    made.add(tuple(dirnames[:depth]))
            import_host_file(mount, mount.join(directory, stem), data, AcornMeta(access=ZIP_ACCESS),
                             filetype=ZIP_FILETYPE, datestamp=ZIP_DATESTAMP)
    print(f"{filepath.name}: {len(files)} files, {filepath.stat().st_size} bytes")


def write_adfs(filepath, title):
    """The one ADFS floppy: PanosLib's files at the root, and its directory pcc."""
    files = {"install-cmd": text("install-adfs.cmd"), **documents(ADFS_INSTALL), **panos_library()}
    filepath.unlink(missing_ok=True)
    with ADFS.create_file(filepath, ADFS_L, title=title) as disc:
        for name, data in files.items():
            dirnames, stem = typed_path(name)
            path = disc.root
            for dirname in dirnames:
                path = path / dirname
                if not path.exists():
                    path.mkdir()
            (path / stem).write_bytes(data)
        print(f"{filepath.name}: {len(files)} files, {disc.free_space} bytes free")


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
    for old_filepath in output_dirpath.glob("panos-pcc-*"):
        old_filepath.unlink()
    for number, sides in enumerate(discs(), 1):
        write(output_dirpath / f"panos-pcc-{VERSION}-disc{number}.dsd", f"PCC {VERSION} {number}"[:12], sides)
    write_adfs(output_dirpath / f"panos-pcc-{VERSION}.adl", f"PCC {VERSION}")
    write_zip(output_dirpath / f"panos-pcc-{VERSION}.zip")
