#!/usr/bin/env python3
"""Make an empty DFS floppy with two sides: 80 tracks of 10 sectors on each, the tracks of the two alternating."""
import sys

catalogue = bytes(256) + bytes(5) + bytes([0, 800 >> 8, 800 & 255]) + bytes(248)
track = bytes(2560)
with open(sys.argv[1], "wb") as floppy:
    floppy.write((catalogue + track[512:]) * 2 + track * 158)
