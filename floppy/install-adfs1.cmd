$ .key Dir[adfs::0.$.pcc],From[adfs::4.$]
$ . Install PCC @VERSION@ from its two ADFS floppies. This is disc 1.
$ .    adfs::4.$.install                      with the disc in drive 0, ADFS's 4
$ .    adfs::5.$.install -from adfs::5.$      or in drive 1, ADFS's 5
$ . The programs go to PanosLib, and readme-txt and an example to adfs::0.$.pcc, or to
$ . another directory with -dir.
$ create -dir PanosLib:pcc
$ copy <From>.*-rif,<From>.pcc-cmd -to PanosLib: -force
$ create -dir <Dir>
$ copy <From>.readme-txt,<From>.license-txt,<From>.hello-c -to <Dir> -force
$ set dir <Dir>
$ .echo Disc 1 is done. Now put disc 2 in the same drive, and give the same command again.
