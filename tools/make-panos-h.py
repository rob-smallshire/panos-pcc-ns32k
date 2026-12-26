#!/usr/bin/env python3
"""Make panos.h, the C declarations of Panos's procedures, from the definitions in lib/panos/panos-api.txt.

    tools/make-panos-h.py            writes lib/include/panos.h, for the cross-compiler
    tools/make-panos-h.py --check    only says whether that is as it should be
    tools/make-panos-h.py --brief    prints the same declarations for the compiler on Panos
    tools/make-panos-h.py NAME ...   prints the prototypes of these procedures, for a program without panos.h

The brief form has no names of parameters, to fit on the floppies and to be quicker to compile. Neither form has the versions
whose names start with X, which would double the time it takes on Panos.

A procedure's first result is the function's own, if it fits in a register. The other results become pointers, which come
before the arguments. A STRING is a pointer and a length; as a result it is a buffer, its size, and, unless it is the first
result, a pointer to where its length goes.
"""
import re
import sys
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parents[1]
API_FILEPATH = ROOT_DIRPATH / "lib/panos/panos-api.txt"
HEADER_FILEPATH = ROOT_DIRPATH / "lib/include/panos.h"
SCALARS = {"INTEGER": "int ", "CARDINAL": "unsigned ", "BOOLEAN": "int ", "HIDDEN": "int ", "ADDRESS": "void *"}
RECORDS = {"BTim", "FileData", "InfoRec", "StoreInfo", "IOCapabilities", "ENVIRONMENT"}

HEADER = """\
/* Panos's procedures. Made by tools/make-panos-h.py: don't change it here.
 * A STRING is its characters and its length, and has no 0 at its end. A negative result is an error.
 * Call them by name, not through pointers. In the link command, put panos before c: link prog,PanosLib:pcc.* panos,c,pas */
#ifndef _PANOS_H
#define _PANOS_H
#define _P __attribute__((stdcall))
struct BTim { unsigned Low, High; };	/* 1/100 s since 1900 */
struct FileData { unsigned Load, Execute, Length, Attributes; };
struct InfoRec { int IsDirectory; struct FileData File; struct BTim DateStamp; };
struct StoreInfo { void *Heap; unsigned Size, Free, LargestFree, ModuleFree, LargestModuleFree; };
struct IOCapabilities { unsigned Operations, Width, Height; };
struct ENVIRONMENT;
typedef void (*PROCEDURE)();
"""


BRIEF_HEADER = """\
/* Panos's procedures: see the Panos Programmer's Reference Manual */
#define _P __attribute__((stdcall))
#define _U unsigned
#define _S const char*,_U
#define _B char*,_U
#define _R _B,_U*
"""


def fields(text):
    return [tuple(field.split()) for field in text.split(",") if field.strip()]


def argument(kind, name):
    if kind == "STRING":
        return [f"const char *{name}", f"unsigned {name}Length"]
    if kind == "IN":
        return [f"const void *{name}"]
    if kind == "PROCEDURE":
        return [f"PROCEDURE {name}"]
    if kind in RECORDS:
        return [f"struct {kind} *{name}" if kind == "ENVIRONMENT" else f"const struct {kind} *{name}"]
    return [f"{SCALARS[kind]}{name}"]


def result(kind, name, first):
    if kind == "STRING":
        return [f"char *{name}", f"unsigned {name}Size"] + ([] if first else [f"unsigned *{name}Length"])
    if kind in RECORDS:
        return [f"struct {kind} *{name}"]
    return [f"{SCALARS[kind]}*{name}"]


def prototype(name, arguments, results):
    """The type of the function's result, and its parameters."""
    kind, parameters = "void ", []
    if results and results[0][0] in SCALARS:
        kind = SCALARS[results[0][0]]
        results = results[1:]
        parameters = [text for field in results for text in result(*field, first=False)]
    elif results:
        kind = "unsigned " if results[0][0] == "STRING" else "void "
        parameters = [text for number, field in enumerate(results) for text in result(*field, first=number == 0)]
    names = {}
    for text in parameters + [text for field in arguments for text in argument(*field)]:
        name_part = re.search(r"\w+$", text)[0]
        if name_part in names:
            sys.exit(f"{name}: two parameters called {name_part}")
        names[name_part] = text
    return kind, list(names.values())


def read_api(text):
    """Each entry of the definitions: its kind, its name, and what else it has."""
    for number, line in enumerate(text.splitlines(), 1):
        line = line.split("#")[0].rstrip()
        procedure = re.fullmatch(r"(\w+)\((.*?)\)([^|]*)(?:\|(.*))?", line)
        if procedure:
            name, arguments, results, x_results = procedure.groups()
            yield "PROCEDURE", name, prototype(name, fields(arguments), fields(results))
            if x_results is not None:
                yield "PROCEDURE", "X" + name, prototype("X" + name, fields(arguments), fields(x_results))
        elif line:
            kind, *words = line.split()
            if kind == "DATA":
                yield kind, words[1], words[0]
            elif kind in ("MODULE", "NOT"):
                yield kind, words[0], None
            elif kind == "UNDOCUMENTED":
                for word in words:
                    yield kind, word, None
            else:
                sys.exit(f"{API_FILEPATH.name}, line {number}: {line}")


def is_x_version(kind, name):
    return kind == "PROCEDURE" and re.match("X[A-Z]", name)


def make_header(text):
    entries = list(read_api(text))
    left_out = {name for kind, name, _ in entries if kind == "NOT" or is_x_version(kind, name)}
    lines = []
    for kind, name, value in entries:
        if kind == "MODULE":
            lines.append(f"/* {name} */")
        elif kind == "DATA":
            lines.append(f"extern {SCALARS[value]}{name};")
        elif kind == "PROCEDURE" and name not in left_out:
            result_type, parameters = value
            lines.append(f"{result_type}{name}({', '.join(parameters) or 'void'}) _P;")
    lines = [line for line, following in zip(lines, [*lines[1:], "/*"]) if not (line.startswith("/*") and following.startswith("/*"))]
    return HEADER + "\n".join(lines) + "\n#undef _P\n#endif\n"


def brief_type(text):
    """A parameter without its name, and without spaces that aren't needed."""
    text = re.sub(r"\w+$", "", text).strip() if text != "void" else text
    return re.sub(r" ?\* ?", "*", text).replace("unsigned", "_U")


def brief_parameters(parameters):
    text = "," + ",".join(map(brief_type, parameters)) + ","
    text = text.replace("const char*,_U", "_S").replace("char*,_U,_U*", "_R").replace("char*,_U", "_B")
    return f"({text[1:-1] or 'void'})"


def make_brief_header(text):
    entries = list(read_api(text))
    left_out = {name for kind, name, _ in entries if kind == "NOT" or is_x_version(kind, name)}
    lines = []
    for kind, name, value in entries:
        if kind == "DATA":
            lines.append(f"extern {SCALARS[value]}{name};")
        elif kind == "PROCEDURE" and name not in left_out:
            result_type, parameters = value
            lines.append(f"{brief_type(result_type + 'x')} {name}{brief_parameters(parameters)}_P;")
    declarations = "".join(line + "\n" for line in HEADER.splitlines() if line.startswith(("#ifndef", "#define _PANOS_H")))
    declarations += BRIEF_HEADER
    declarations += "".join(re.sub(r"\t*/\*.*", "", line) + "\n" for line in HEADER.splitlines() if line.startswith(("struct", "typedef")))
    names = re.findall(r"#define (_\w)\b", BRIEF_HEADER)
    return declarations + "\n".join(lines) + "\n" + "".join(f"#undef {name}\n" for name in names) + "#endif\n"


if __name__ == "__main__":
    if sys.argv[1:] and all(re.fullmatch(r"\w+", name) for name in sys.argv[1:]):
        found = {name: value for kind, name, value in read_api(API_FILEPATH.read_text()) if kind == "PROCEDURE"}
        broken = {name for kind, name, _ in read_api(API_FILEPATH.read_text()) if kind == "NOT"}
        for wanted in sys.argv[1:]:
            if wanted not in found or wanted in broken:
                sys.exit(f"{wanted}: {'does not work in Panos 1.40' if wanted in broken else 'not in panos-api.txt'}")
            print(f"{found[wanted][0]}{wanted}({', '.join(found[wanted][1]) or 'void'}) __attribute__((stdcall));")
        sys.exit()
    if sys.argv[1:] not in ([], ["--check"], ["--brief"]):
        sys.exit(__doc__)
    if sys.argv[1:] == ["--brief"]:
        sys.stdout.write(make_brief_header(API_FILEPATH.read_text()))
        sys.exit()
    header = make_header(API_FILEPATH.read_text())
    if sys.argv[1:]:
        if not HEADER_FILEPATH.exists() or HEADER_FILEPATH.read_text() != header:
            sys.exit("lib/include/panos.h is out of date: run tools/make-panos-h.py")
    else:
        HEADER_FILEPATH.write_text(header)
