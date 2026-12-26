$ .key Dir[adfs::0.$.pcc],From[adfs::4.$]
$ . Install PCC @VERSION@ from its ADFS floppy.
$ .    adfs::4.$.install                      with the disc in drive 0, ADFS's 4
$ .    adfs::5.$.install -from adfs::5.$      or in drive 1, ADFS's 5
$ . The programs go to PanosLib, and readme-txt and an example to adfs::0.$.pcc, or to
$ . another directory with -dir.
$ create -dir PanosLib:pcc
$ create -dir PanosLib:pcc.sys
$ copy <From>.*-rif,<From>.pcc-cmd -to PanosLib: -force
$ copy <From>.*-aof,<From>.*-h -to PanosLib:pcc -force
$ copy <From>.stat-txt -to PanosLib:pcc.sys.stat-h -force
$ copy <From>.types-txt -to PanosLib:pcc.sys.types-h -force
$ create -dir <Dir>
$ copy <From>.readme-txt,<From>.license-txt -to <Dir> -force
$ copy <From>.hello-txt -to <Dir>.hello-c -force
$ set dir <Dir>
$ .echo PCC is installed. The current directory has an example. Type: pcc hello
