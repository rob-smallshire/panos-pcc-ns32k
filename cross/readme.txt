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

TO MAKE A PROGRAM, you need three of Acorn's libraries. They are not here, as
they are Acorn's: C-lib, Pas-lib and Panos-lib, in the directory PanosLib of a
Panos disc. (On ADFS they are C, Pas and Panos in PanosLib._lib, and on a DFS
floppy in the directory q.) Copy them, as they are, to the directory lib/acorn
beside lib/pcc.lib, or to one that the variable PANOS_LIBRARIES_DIRPATH names.
Then:

    bin/panos-pcc --link hello.c

makes hello.rif, for Panos to run. It can link several sources and objects:
see bin/panos-pcc --help.

TO RUN IT, copy it to Panos, where its name must be hello-rif. On a DFS floppy
that is the file hello in the directory r, "r.hello"; on ADFS it is hello in a
directory called _rif. Then, on Panos:

    hello

TO LINK ON PANOS instead, with Acorn's linker, copy the object there as
hello-aof: "o.hello" on DFS, and hello in _aof on ADFS. If PCC is not installed
on Panos, copy lib/pcc.lib to PanosLib:pcc-lib too: on ADFS that is pcc in
PanosLib._lib, and on a DFS floppy q.pcc. Then:

    link hello PanosLib:pcc,panos,c,pas

WHAT IS HERE
  bin/panos-pcc   the command, a shell script
  libexec         its programs: preprocessor, compiler, assembler and linker
  include         the headers; panos.h has the prototypes of Panos's procedures
  lib             PCC's library; put Acorn's in lib/acorn
@NOTE@
More, and where to report faults:
https://github.com/rob-smallshire/panos-pcc-ns32k

This product includes software developed or owned by Caldera
International, Inc. The licenses are in LICENSES.txt.
