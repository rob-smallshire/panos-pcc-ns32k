"""Install PCC from its floppies as their readme-txt says, on Panos on an emulated BBC Micro with a 32016.

    uv run --locked python tests/run-floppies.py FLOPPIES_DIRPATH

The hard disc is one with Panos alone. Every file installed must be the one that was built, and the example must compile,
link and run. DRIVE=1 puts the floppies in drive 1. Run tools/make-floppies.py first.
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
DRIVE = int(os.environ.get("DRIVE", "0"))
WORK_DIRPATH = ROOT_DIRPATH / f"build/floppytest{DRIVE}"
shutil.rmtree(WORK_DIRPATH, ignore_errors=True)
(WORK_DIRPATH / "console").mkdir(parents=True)
os.environ["BEEBIUM_CONSOLE_DIRPATH"] = str(WORK_DIRPATH / "console")

from beebium.console.session import Console
from oaknut.adfs import ADFS

disc_filepaths = sorted(Path(sys.argv[1]).glob("*-disc[12].dsd"))
if len(disc_filepaths) != 2:
    sys.exit(f"{len(disc_filepaths)} floppies in {sys.argv[1]}, not 2")
floppy_filepaths = [Path(shutil.copy(path, WORK_DIRPATH)) for path in disc_filepaths]
subprocess.run([sys.executable, ROOT_DIRPATH / "tools/panos-disc.py", WORK_DIRPATH / "disc"], check=True)

console = Console.launch(f"floppies{DRIVE}", preset=os.environ.get("PRESET", "model-b-plus-32016-copro"), server_args=[
    "--speed", "50", "--scsi-hdd", f"id=disc:image={WORK_DIRPATH / 'disc.dat'}", "--floppy", f"{DRIVE}:{floppy_filepaths[0]}"])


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


times = []        # emulated
install = f"dfs::{DRIVE}.install" + (f" -this dfs::{DRIVE} -other dfs::{DRIVE + 2}" if DRIVE else "")
try:
    panos("*Panos")
    panos(f"copy dfs::{DRIVE}.readme-txt", "TO INSTALL IT", "Caldera")
    panos(install, "Disc 1 is done")
    drive = console._bbc.disc.drive(DRIVE)
    drive.eject()
    if not drive.wait_for_eject():
        sys.exit("disc 1 was not ejected")
    drive.insert(floppy_filepaths[1])
    panos(install, "PCC is installed")
    if os.environ.get("AGAIN"):     # as for an upgrade
        panos(install, "PCC is installed")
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
