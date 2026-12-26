$ .key Dir[adfs::0.$.pcc],From[adfs::4.$]
$ . Install PCC @VERSION@ from its two ADFS floppies. This is disc 2: install disc 1 first.
$ create -dir PanosLib:pcc
$ create -dir PanosLib:pcc.sys
$ copy <From>.pcc-lib -to PanosLib: -force
$ copy <From>.*-h -to PanosLib:pcc -force
$ copy <From>.stat-txt -to PanosLib:pcc.sys.stat-h -force
$ copy <From>.types-txt -to PanosLib:pcc.sys.types-h -force
$ set dir <Dir>
$ .echo PCC is installed. The current directory has an example. Type: pcc hello
