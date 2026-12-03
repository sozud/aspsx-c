# options: -G8
	.sdata
gs:	.word	0,0
	.lcomm	gb,4
	.text
	swc2	$1,4
	lwc2	$2,8
	swc2	$1,gs
	lwc2	$1,gs+4
	swc2	$3,gb
