$set noverify
$!
$ arch_name=f$getsyi("ARCH_NAME")
$!
$ mac/nodebug/object=FSPEC_PT_'arch_name'.OBJ -
			[.SRC]FSPEC_PT_'arch_name'.MAR
$!
$ cc/nodebug/object=Vfm_'arch_name'.OBJ [.SRC]Vfm.C
$!
$ link/nodebug/notraceback/executable=Vfm_'arch_name'.EXE -
			Vfm_'arch_name'.OBJ,FSPEC_PT_'arch_name'.OBJ
$!
$ delete *'arch_name'.OBJ;*
$ purge Vfm_'arch_name'.EXE
$!
$exit
