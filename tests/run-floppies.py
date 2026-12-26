"""Install PCC from its floppies, or its zip, as their readme-txt says, on Panos on an emulated BBC Micro with a 32016.

    uv run --locked python tests/run-floppies.py FLOPPIES_DIRPATH

The hard disc is one with Panos alone. Every file installed must be the one that was built, and the example must compile,
link and run. DRIVE=1 puts the floppies in drive 1, and AGAIN=1 installs twice. Run tools/make-floppies.py first.

FORMAT is dfs, the default, adfs or zip. adfs uses the 32016 of 10 MHz, as the ADFS for 6 MHz can't read floppies. zip puts the
files on the hard disc, in place of a file server. To use a Beebium source tree, set BEEBIUM_DIRPATH and run this with
tools/beebium.sh python.
"""
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
DRIVE = int(os.environ.get("DRIVE", "0"))
FORMAT = os.environ.get("FORMAT", "dfs")
SUFFIXES = {"dfs": "-disc[12].dsd", "adfs": ".adl", "zip": ".zip"}
PRESET = "model-b-plus-large-32016-copro" if FORMAT == "adfs" else "model-b-plus-32016-copro"
WORK_DIRPATH = ROOT_DIRPATH / f"build/floppytest-{FORMAT}{DRIVE}"
shutil.rmtree(WORK_DIRPATH, ignore_errors=True)
(WORK_DIRPATH / "console").mkdir(parents=True)
os.environ["BEEBIUM_CONSOLE_DIRPATH"] = str(WORK_DIRPATH / "console")

from beebium.console.session import Console
from oaknut.adfs import ADFS

disc_filepaths = sorted(Path(sys.argv[1]).glob(f"panos-pcc-*{SUFFIXES[FORMAT]}"))
if len(disc_filepaths) != (2 if FORMAT == "dfs" else 1):
    sys.exit(f"{len(disc_filepaths)} files for {FORMAT} in {sys.argv[1]}")
floppy_filepaths = [Path(shutil.copy(path, WORK_DIRPATH)) for path in disc_filepaths]
# The disc is in the released Beebium, not in a source tree
subprocess.run(["uv", "run", "--quiet", "--locked", "--project", ROOT_DIRPATH, "python", ROOT_DIRPATH / "tools/panos-disc.py",
                WORK_DIRPATH / "disc"], check=True)
floppy_args = ["--floppy", f"{DRIVE}:{floppy_filepaths[0]}"]
if FORMAT == "zip":
    floppy_args = []
    with ADFS.from_file(WORK_DIRPATH / "disc.dat") as disc, zipfile.ZipFile(floppy_filepaths[0]) as archive:
        for info in archive.infolist():
            path = disc.root
            for part in info.filename.rstrip("/").split("/"):
                if path != disc.root and not path.exists():
                    path.mkdir()
                path = path / part.split(",")[0]        # NAME,TYPE, if the archive has the types in the names
            if not info.is_dir():
                path.write_bytes(archive.read(info))

console = Console.launch(f"{FORMAT}{DRIVE}", preset=os.environ.get("PRESET", PRESET), server_args=[
    "--speed", "50", "--scsi-hdd", f"id=disc:image={WORK_DIRPATH / 'disc.dat'}", *floppy_args])


def panos(line, *expected, timeout=400):
    start = console._bbc.debugger.cycle_count
    result = console.run(line, prompt="->", timeout=timeout)
    seconds = (console._bbc.debugger.cycle_count - start) / (console._bbc.system.clock_speed_hz or 2_000_000)
    times.append(f"{seconds:6.0f} s  {line}")
    text = result.text.replace("\r", "")
    print(text, end="", flush=True)
    if not result.at_prompt:
        sys.exit(f"\n{line}: no prompt after {timeout} emulated seconds")
    for wanted in expected:
        if wanted not in text:
            sys.exit(f"\n{line}: did not print {wanted!r}")


AGAIN = "AGAIN" in os.environ     # as for an upgrade
times = []        # emulated


def install_from_dfs():
    install = f"dfs::{DRIVE}.install" + (f" -this dfs::{DRIVE} -other dfs::{DRIVE + 2}" if DRIVE else "")
    panos(f"copy dfs::{DRIVE}.readme-txt", "TO INSTALL IT", "Caldera")
    panos(install, "Disc 1 is done")
    drive = console._bbc.disc.drive(DRIVE)
    drive.eject()
    if not drive.wait_for_eject():
        sys.exit("disc 1 was not ejected")
    drive.insert(floppy_filepaths[1])
    panos(install, "PCC is installed")
    if AGAIN:
        panos(install, "PCC is installed")


def install_from_adfs():
    root = f"adfs::{DRIVE + 4}.$"
    panos(f"copy {root}.readme-txt", "TO INSTALL IT", "Caldera")
    for _ in range(1 + AGAIN):
        panos(f"{root}.install" + (f" -from {root}" if DRIVE else ""), "PCC is installed")


try:
    panos("*Panos")
    if FORMAT == "dfs":
        install_from_dfs()
    elif FORMAT == "adfs":
        install_from_adfs()
    else:
        panos("set dir adfs::0.$.pcc")
    panos("pcc hello", timeout=600)
    panos("link hello,PanosLib:pcc.* c,pas")
    panos("hello there", "Hello from the 32016", "argument 1 is there")
finally:
    console.stop()

expected = {f"PanosLib/_rif/{name}": ROOT_DIRPATH / f"build/self/{name}.rif" for name in ("pcpp", "pcc0", "pcc1", "panasm")}
expected["PanosLib/_cmd/pcc"] = ROOT_DIRPATH / "lib/panos/pcc.cmd"
for path in (ROOT_DIRPATH / "lib/include").rglob("*.h"):
    parent = path.parent.relative_to(ROOT_DIRPATH / "lib/include")
    expected[f"PanosLib/pcc/{parent}/_h/{path.stem}".replace("/./", "/")] = path
expected["PanosLib/pcc/_h/panos"] = ROOT_DIRPATH / "build/self/panos.h"
for path in [ROOT_DIRPATH / "lib/C_INIT.c", *(ROOT_DIRPATH / "lib").glob("[cl]*.c")]:
    expected[f"PanosLib/pcc/_aof/{path.stem}"] = ROOT_DIRPATH / f"build/self/{path.stem}.aof"
print("\nEmulated times:", *times, sep="\n")
wrong = 0
with ADFS.from_file(WORK_DIRPATH / "disc.dat", read_only=True) as disc:
    for name, filepath in expected.items():
        path = disc.root
        for part in name.split("/"):
            path = path / part
        if not path.exists() or path.read_bytes() != filepath.read_bytes():
            print(f"{name}: {'DIFFERENT' if path.exists() else 'MISSING'}")
            wrong += 1
    for name in ("_h", "_aof"):
        count = len(list((disc.root / "PanosLib" / "pcc" / name).iterdir()))
        if count != sum(key.startswith(f"PanosLib/pcc/{name}/") for key in expected):
            print(f"PanosLib.pcc.{name}: {count} files, not as expected")
            wrong += 1
print(f"{len(expected)} files installed, {wrong} wrong")
sys.exit(bool(wrong))
