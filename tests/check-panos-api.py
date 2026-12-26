"""Check lib/panos/panos-api.txt against Panos 1.40 itself, as it comes with Beebium.

    uv run --locked python tests/check-panos-api.py

Panos passes on the arguments of its procedures by a table with the number of words of each. The names in Panos's library are in
the same order. A procedure removes its own arguments, so a declaration with too many or too few would damage the stack.
"""
import re
import subprocess
import sys
import tempfile
from importlib.machinery import SourceFileLoader
from pathlib import Path

from oaknut.adfs import ADFS

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
api = SourceFileLoader("make_panos_h", str(ROOT_DIRPATH / "tools/make-panos-h.py")).load_module()
TABLE_OFFSET = 0x1A4BC       # in PanosData of 1.40, dated 1985-06-21 in its library
TABLE_LENGTH = 284
# Those whose X version is the same procedure, and has no entry of its own
SHARED = set("""SetErrorInformation ClearErrorInformationCache IsWild Random SetRandomSeed Signal CallHandler Stop Name FileName Arguments
Verbosity IdentifyRequired HelpRequired SwitchRequired VerbosityRequired""".split())

with tempfile.TemporaryDirectory() as temporary_dirname:
    disc_filepath = Path(temporary_dirname) / "panos"
    subprocess.run([sys.executable, ROOT_DIRPATH / "tools/panos-disc.py", disc_filepath], check=True)
    with ADFS.from_file(disc_filepath.with_suffix(".dat"), read_only=True) as disc:
        system = (disc.root / "PanosLib" / "PanosData").read_bytes()
        library = (disc.root / "PanosLib" / "_lib" / "Panos").read_bytes()

names = []
for record in re.finditer(rb"\x05\x02\x00(.)", library, re.DOTALL):
    name = library[record.end():record.end() + record[1][0]].decode("ascii", "replace")
    if re.fullmatch(r"\w+", name) and name != "CurrentHeapEnd":
        names.append(name)
table = system[TABLE_OFFSET:TABLE_OFFSET + TABLE_LENGTH]
counted = [name for name in names if not (name.startswith("X") and name[1:] in SHARED)]
if len(counted) != len(table):
    sys.exit(f"{len(counted)} names for {len(table)} entries")
words = dict(zip(counted, table))
words.update({"X" + name: words[name] for name in SHARED})

entries = list(api.read_api(api.API_FILEPATH.read_text()))
declared = {name: len(value[1]) for kind, name, value in entries if kind == "PROCEDURE"}
undocumented = {prefix + name for kind, name, _ in entries if kind == "UNDOCUMENTED" for prefix in ("", "X")} | {"XStop"}
wrong = 0
for name in sorted(set(names) | set(declared)):
    if name not in names:
        problem = "not in Panos's library"
    elif name in undocumented:
        continue
    elif name not in declared:
        problem = "not in panos-api.txt"
    elif declared[name] != words[name]:
        problem = f"{declared[name]} words of arguments, and Panos has {words[name]}"
    else:
        continue
    print(f"{name}: {problem}")
    wrong += 1
print(f"{len(declared)} procedures checked, {wrong} wrong")
sys.exit(bool(wrong))
