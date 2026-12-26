$ .key Dir[adfs::0.$.pcc],This[dfs::0],Other[dfs::2]
$ . Install PCC @VERSION@ from its two floppies. This is disc 2: install disc 1 first.
$ copy <This>.pcc0a-dat,<Other>.pcc0b-dat -to PanosLib:pcc0-rif -force
$ copy <Other>.panasm-rif -to PanosLib: -force
$ create -dir PanosLib:pcc.sys
$ copy <This>.*-h -to PanosLib:pcc -force
$ copy <Other>.inttyps-h -to PanosLib:pcc.inttypes-h -force
$ copy <Other>.stat-h,<Other>.types-h -to PanosLib:pcc.sys -force
$ set dir <Dir>
$ .echo PCC is installed. The current directory has an example. Type: pcc hello
