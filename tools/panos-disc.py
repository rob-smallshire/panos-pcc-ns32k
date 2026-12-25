"""Copy the hard disc with Panos out of Beebium's preset, to PATH.dat and PATH.dsc.

    uv run --locked python tools/panos-disc.py PATH
"""
import sys
import zipfile
from pathlib import Path

import beebium.server

preset_filepath = Path(beebium.server.preset_dirpath()) / "model-b-plus-32016-copro.beebium-preset"
with zipfile.ZipFile(preset_filepath) as preset:
    for name in preset.namelist():
        suffix = Path(name).suffix
        if suffix in (".dat", ".dsc"):
            Path(sys.argv[1] + suffix).write_bytes(preset.read(name))
