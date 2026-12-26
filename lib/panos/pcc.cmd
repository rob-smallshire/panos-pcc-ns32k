$ .key Source/A,Define/K[''],Include/K['']
$ . Portable C Compiler: <Source>-c to <Source>-aof
$ PanosLib:pcpp +D__PCC__=1,__ns32k__=1,__panos__=1,main=ansi_main +D<Define> +I<Include> +SPanosLib:pcc <Source>.c <Source>.i
$ PanosLib:pcc0 +xuchar +xtemps +xdeljumps +xinline <Source>.i <Source>.m
$ PanosLib:pcc1 +xuchar +xtemps +xdeljumps +xinline <Source>.m <Source>.s
$ PanosLib:panasm +aof +o <Source>.aof <Source>.s
$ delete <Source>-i,<Source>-m,<Source>-s -noconfirm -noverbose
