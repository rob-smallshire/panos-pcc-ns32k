PCC @VERSION@: the Portable C Compiler for Acorn Panos, as a cross-compiler

It runs on @SYSTEM@, and makes
objects for Panos on Acorn's 32016 Second Processor for the BBC Micro.

Keep the files of this directory together, wherever you like. To have the
command panos-pcc everywhere, put bin on your PATH, or make a link to
bin/panos-pcc from a directory that is on it.

TO COMPILE A PROGRAM, such as the example:

    bin/panos-pcc hello.c

makes hello.aof, an Acorn object. bin/panos-pcc --help lists the options.
If the program needs infinities and NaNs, compile all of it with --ieee.

With --keep-registers a program is smaller and faster. Compile all of it so,
and link it with the library of this version of PCC or a later one. Functions
from another compiler must then be declared with
__attribute__((no_callee_saved_registers)), and not be called through pointers.

TO LINK IT you need Panos, as only Acorn's linker can do it. Copy the object
to Panos, where its name must be hello-aof. On a DFS floppy that is the file
hello in the directory o, "o.hello"; on ADFS it is hello in a directory
called _aof. If PCC is installed on Panos, its library is there. If not,
copy lib/pcc.lib to PanosLib:pcc-lib: on ADFS that is pcc in PanosLib._lib,
and on a DFS floppy q.pcc. Then, on Panos:

    link hello PanosLib:pcc,c,pas
    hello

For a program that includes panos.h, to call Panos itself, name Panos's
library too:

    link NAME PanosLib:pcc,panos,c,pas

WHAT IS HERE
  bin/panos-pcc   the command, a shell script
  libexec         its programs: the preprocessor, compiler and assembler
  include         the headers; panos.h has the prototypes of Panos's procedures
  lib             the library, for the linker on Panos
@NOTE@
More, and where to report faults:
https://github.com/rob-smallshire/panos-pcc-ns32k

This product includes software developed or owned by Caldera
International, Inc. The licenses are in LICENSES.txt.
