#!/usr/bin/env python3
"""Check that PCC's assembler files link together with Acorn's C library: a quick look before trying it on Panos.

Reports names that are used but defined nowhere, and names defined twice, also in the library.
"""
import re
import sys
from pathlib import Path

# What c.lib exports, apart from its internal names, found by disassembling it
LIBRARY = set("""_exit abs acos asin assert atan atan2 atof atoi atol calloc ceil cfree clearerr close cos cosh creat ecvt
errno exit exp fabs fclose fcvt fdopen fflush fgetc fgets floor fopen fprintf fputc fputs fread free freopen fscanf fseek
ftell fwrite gcvt getchar getenv gets getw isatty log log10 longjmp lseek malloc open perror pow printf putchar puts putw
rand read realloc rewind sbrk scanf setbuf setjmp sin sinh sprintf sqrt srand sscanf strcat strcmp strcpy strlen strncat
strncmp strncpy system tan tanh tolower toupper ungetc write""".split())
# Panos's own procedures, which the linker also finds
PANOS = {"_initio", "_allocp"} | set(re.findall(r"^\w[\w *]*?(\w+)\(", (Path(__file__).parents[1] / "lib/include/panos.h").read_text(), re.MULTILINE))

defined, used, problems = {}, {}, []
for s_filepath in map(Path, sys.argv[1:]):
    text = s_filepath.read_text()
    for name in re.findall(r"^\t\.exportp? \S+ = '(\S+)'", text, re.M):
        # the linker ignores case when it compares with Panos's libraries, but not among our own names
        if name in defined:
            problems.append(f"{name}: defined in {defined[name]} and {s_filepath.stem}")
        elif name in LIBRARY and not s_filepath.stem.startswith("C_"):  # such a module takes the place of Acorn's
            problems.append(f"{name}: defined in {s_filepath.stem} and Acorn's library")
        defined[name] = s_filepath.stem
    for name in re.findall(r"^\t\.importp? \S+ = '(\S+)'", text, re.M):
        used.setdefault(name, s_filepath.stem)
problems += [f"{name}: used in {user} but not defined" for name, user in used.items() if name not in LIBRARY | PANOS | set(defined)]
for problem in problems:
    print(problem)
sys.exit(1 if problems else 0)
