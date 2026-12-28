"""Put the cross-compiler in an archive for one kind of computer, with its headers, library, licenses and an example.

    python3 tools/package-cross.py PLATFORM OUTPUT_DIRPATH

makes OUTPUT_DIRPATH/panos-pcc-VERSION-cross-PLATFORM.tar.gz. Run tools/make-cross.sh PLATFORM first. The library is compiled by
the package itself, so this must run on that kind of computer. PCC_DIRPATH, PANASM_DIRPATH and PANLINK_DIRPATH are as for that.
"""
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import tomllib
from pathlib import Path

from licenses import copyrights, library_licenses, pcc_licenses

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
PCC_DIRPATH = Path(os.environ.get("PCC_DIRPATH", ROOT_DIRPATH / "../pcc"))
PANASM_DIRPATH = Path(os.environ.get("PANASM_DIRPATH", ROOT_DIRPATH / "../panasm"))
PANLINK_DIRPATH = Path(os.environ.get("PANLINK_DIRPATH", ROOT_DIRPATH / "../panlink"))
CROSS_DIRPATH = ROOT_DIRPATH / "cross"
VERSION = tomllib.loads((ROOT_DIRPATH / "pyproject.toml").read_text())["project"]["version"]
SYSTEMS = {
    "macos-universal": "macOS 11 and later, on Apple and Intel processors",
    "linux-x86_64": "any Linux with an x86-64 processor",
    "linux-aarch64": "any Linux with a 64-bit ARM processor",
}
MACOS_NOTE = """
macOS may refuse to run programs that a browser downloaded, as these are not
signed by a registered developer. If so, run this in this directory:

    xattr -dr com.apple.quarantine .
"""
MUSL_NOTE = """
The programs contain parts of the C library musl, copyright 2005-2020 Rich
Felker, et al., under the MIT License: the text of part 3, with that notice.
"""


def text(filename, **values):
    result = (CROSS_DIRPATH / filename).read_text()
    for name, value in {"VERSION": VERSION, **values}.items():
        result = result.replace(f"@{name}@", value)
    return result


def main(platform, output_dirpath):
    linux = platform.startswith("linux")
    library = re.search(r'^library="(.*)"', (ROOT_DIRPATH / "tools/build-self.sh").read_text(), re.MULTILINE)[1].split()
    package_name = f"panos-pcc-{VERSION}-cross-{platform}"
    output_dirpath.mkdir(parents=True, exist_ok=True)
    for old_filepath in output_dirpath.glob(f"panos-pcc-*-cross-{platform}.tar.gz"):
        old_filepath.unlink()
    with tempfile.TemporaryDirectory() as temporary_dirname:
        package_dirpath = Path(temporary_dirname) / package_name
        for name in ("bin", "libexec", "lib"):
            (package_dirpath / name).mkdir(parents=True)
        command_filepath = package_dirpath / "bin/panos-pcc"
        command_filepath.write_text(text("panos-pcc"))
        command_filepath.chmod(0o755)
        for name in ("cpp", "ccom", "panasm", "panlink"):
            shutil.copy(ROOT_DIRPATH / "build/cross" / platform / name, package_dirpath / "libexec")
        shutil.copytree(ROOT_DIRPATH / "lib/include", package_dirpath / "include")
        shutil.copy(ROOT_DIRPATH / "floppy/hello.c", package_dirpath)
        (package_dirpath / "README.txt").write_text(
            text("readme.txt", SYSTEM=SYSTEMS[platform], NOTE="" if linux else MACOS_NOTE))
        (package_dirpath / "LICENSES.txt").write_text(
            text("licenses.txt", MUSL=MUSL_NOTE if linux else "", COPYRIGHTS=copyrights(PCC_DIRPATH),
                 PCC=pcc_licenses(PCC_DIRPATH), LIBRARY=library_licenses(ROOT_DIRPATH),
                 PANASM=(PANASM_DIRPATH / "LICENSE").read_text(),
                 PANLINK=(PANLINK_DIRPATH / "LICENSE").read_text()))
        subprocess.run([command_filepath, "--keep-registers=library", *(ROOT_DIRPATH / "lib" / f"{name}.c" for name in library)],
                       cwd=temporary_dirname, check=True)
        # A library is its objects, one after another
        (package_dirpath / "lib/pcc.lib").write_bytes(
            b"".join((Path(temporary_dirname) / f"{name}.aof").read_bytes() for name in library))
        archive_filepath = output_dirpath / f"{package_name}.tar.gz"
        with tarfile.open(archive_filepath, "w:gz") as archive:
            def anonymous(info):
                info.uid = info.gid = 0
                info.uname = info.gname = ""
                return info
            archive.add(package_dirpath, package_name, filter=anonymous)
    print(f"{archive_filepath.name}: {archive_filepath.stat().st_size} bytes")


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in SYSTEMS:
        sys.exit(__doc__)
    main(sys.argv[1], Path(sys.argv[2]).resolve())
