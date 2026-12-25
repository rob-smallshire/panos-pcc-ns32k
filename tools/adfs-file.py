"""Put files on an emulated hard disc, or get them, while no machine is using it.

    adfs-file.py put IMAGE HOSTFILE PANOSNAME ...
    adfs-file.py get IMAGE PANOSNAME HOSTFILE ...

Panos keeps a file NAME-TYPE of a directory as NAME in the ADFS directory _TYPE. PANOSNAME is a path such as
work.trees-c, from the root. Run this with tools/adfs-file.sh.
"""
import sys
from pathlib import Path

from oaknut.adfs import ADFS


def panos_path(disc, panos_name, make=False):
    *directories, leaf = panos_name.split(".")
    name, _, kind = leaf.rpartition("-")
    path = disc.root
    for directory in [*directories, "_" + kind]:
        path = path / directory
        if make and not path.exists():
            path.mkdir()
    return path / name


command, image, *names = sys.argv[1:]
missing = 0
with ADFS.from_file(image, read_only=command == "get") as disc:
    for first, second in zip(names[::2], names[1::2]):
        if command == "put":
            panos_path(disc, second, make=True).write_bytes(Path(first).read_bytes())
        else:
            path = panos_path(disc, first)
            if path.exists():
                Path(second).write_bytes(path.read_bytes())
            else:
                missing = 1
sys.exit(missing)
