$ .key Dir[adfs::0.$.pcc],This[dfs::0],Other[dfs::2]
$ . Install PCC @VERSION@ from its two floppies. This is disc 1.
$ .    dfs::0.install                            with the disc in drive 0
$ .    dfs::1.install -this dfs::1 -other dfs::3    or in drive 1
$ . The programs go to PanosLib, and readme-txt and an example to adfs::0.$.pcc, or to
$ . another directory with -dir.
$ create -dir PanosLib:pcc
$ copy <This>.pcpp-rif,<This>.pcc-cmd -to PanosLib: -force
$ copy <Other>.pcc1-rif -to PanosLib: -force
$ copy <This>.*-aof,<This>.panos-h -to PanosLib:pcc -force
$ copy <Other>.longlng-aof -to PanosLib:pcc.longlong-aof -force
$ create -dir <Dir>
$ copy <This>.readme-txt,<This>.license-txt,<This>.hello-c -to <Dir> -force
$ set dir <Dir>
$ .echo Disc 1 is done. Now put disc 2 in the same drive, and give the same command again.
