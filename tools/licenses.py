"""The licenses and copyright notices of PCC, for the packages."""
import re
import sys


def copyrights(pcc_dirpath):
    """The copyright notices of the sources that the compiler is built from."""
    found = set()
    for dirname in ("cc/ccom", "cc/cpp", "mip", "common", "arch/ns32k", "os/panos"):
        for filepath in (pcc_dirpath / dirname).iterdir():
            if filepath.suffix in (".c", ".h", ".y", ".l") and filepath.name != "strtodg.c":     # not compiled
                lines = [line.strip(" \t*/") for line in filepath.read_text("utf-8", "replace").splitlines()]
                for line, following in zip(lines, lines[1:] + [""]):
                    if re.match(r"copyright *(\(c\)|\d)", line, re.IGNORECASE):
                        found.add(f"{line} {following}" if re.search(r"\d$", line) else line)
    return "\n".join(sorted(found))


def pcc_licenses(pcc_dirpath):
    """The parts of the fork's LICENSE.md that apply to the compiler, and not to its configure scripts."""
    parts = re.split(r"^## ", (pcc_dirpath / "LICENSE.md").read_text(), flags=re.MULTILINE)
    wanted = [part for name in ("Caldera", "BSD-3", "BSD-2", "ISC") for part in parts if part.startswith(name)]
    if len(wanted) != 4:
        sys.exit("LICENSE.md of PCC does not have the four parts expected")
    return "\n".join(re.sub(r"^```.*\n", "", part, flags=re.MULTILINE).strip() + "\n" for part in wanted)


def library_licenses(root_dirpath):
    """The license of this project, and the notices of the mathematical functions that came from elsewhere."""
    return "\n".join((root_dirpath / name).read_text() for name in ("LICENSE", "lib/LICENSE-maths.txt"))
