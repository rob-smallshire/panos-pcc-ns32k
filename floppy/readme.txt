PCC @VERSION@: the Portable C Compiler, for Panos on Acorn's 32016

YOU NEED a 32016 with 1 MB of memory, Panos with Acorn's linker and its C
and Pascal libraries, and 750 KB of a hard disc. With a 6 MHz 32016 use
ADFS 1.40, as others can lose the end of a file; at 8 or 10 MHz any ADFS
will do. The two floppies have two sides of 80 tracks each. PCC can't be
run from them.

TO COMPILE A PROGRAM, such as the example hello-c:

   pcc hello
   link hello,PanosLib:pcc.* c,pas
   hello

pcc makes the object hello-aof, and link the program hello-rif. The linker's
warnings "no use made of file" are harmless.

With macros, and a directory of headers of your own:

   pcc hello -define "DEBUG,SIZE=100" -include adfs::0.$.headers

pcc stops at the first error, and leaves the files -i, -m and -s that it
made so far.

IT IS SLOW. By Beebium's emulation of a 6 MHz 32016, pcc takes 40 seconds
for the example, and 5 to 16 minutes for large sources. It has not been
tried on a real machine yet. If you do, please say how it went.

WHAT IT RUNS
  pcpp     the preprocessor: hello-c to hello-i
  pcc0     pass 1: hello-i to hello-m
  pcc1     pass 2: hello-m to the assembly language hello-s
  panasm   the assembler: hello-s to the object hello-aof

More, and where to report faults:
https://github.com/rob-smallshire/panos-pcc-ns32k

This product includes software developed or owned by Caldera
International, Inc. The licenses are in license-txt.

TO INSTALL IT, put disc 1 in drive 0 and type

   dfs::0.install

When that is done, put in disc 2 and type the same again. For drive 1:

   dfs::1.install -this dfs::1 -other dfs::3

The programs go to PanosLib, where a pcpp, pcc0, pcc1, pcc or panasm that
is there already is replaced. Acorn's cc is left as it is. This file and
an example go to $.pcc; to put them elsewhere, add -dir and a directory to
both commands.
